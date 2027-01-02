// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/editor_workspace.h"
#include "editor/editor_theme.h"
#include "editor/cmake_generator.h"
#include "editor/docks/editor_dock.h"
#include "editor/docks/filesystem_dock.h"
#include "editor/docks/script_editor_dock.h"
#include "editor/docks/scene_tree_dock.h"
#include "editor/docks/viewport_2d_dock.h"
#include "editor/docks/inspector_dock.h"
#include "editor/docks/history_dock.h"
#include "editor/docks/cmake_dock.h"
#include "editor/docks/debbuger_dock.h"
#include "classes/interface/margin_container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/split_container.h"
#include "classes/interface/tab_container.h"
#include "classes/interface/button.h"
#include "classes/interface/label.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/popup_menu.h"
#include "classes/extra/file_dialog.h"
#include "classes/file_access.h"
#include "classes/interface/text_edit.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "classes/interface/resource_picker.h"
#include "classes/resources/font_resource.h"
#include "globals/input/input.h"
#include "core/project_settings.h"
#include "core/scene_tree.h"
#include "core/class_db.h"
#include "editor/editor_settings.h"
#include "editor/settings_dialog.h"
#include "globals/rendering_global/rendering_global.h"
#include "editor/project_builder.h"
#include <algorithm>
#include <cmath>
#include <filesystem>

/*ciclo de vida*/

EditorWorkspace::EditorWorkspace(const String& p_name) : Interface(p_name) {
    set_anchors_preset(LayoutPreset::FullRect);
    set_process_input(true);
    
    // margen exterior sutil para separar barra superior y docks de los bordes de la ventana
    root_margin = new MarginContainer("EWRootMargin");
    root_margin->set_anchors_preset(LayoutPreset::FullRect);
    root_margin->set_margins(8.0f, 6.0f, 8.0f, 6.0f);
    add_child(root_margin);

    root_vbox = new VBoxContainer("EWRootVBox");
    root_vbox->set_separation(6.0f);
    root_margin->add_child(root_vbox);

    _build_topbar();
    _build_topbar_menus();
    _build_dock_layout();
    _connect_docks();

    set_workspace_mode(WorkspaceMode::Mode2D);
    _update_responsive_layout();
}

EditorWorkspace::~EditorWorkspace() {
    _close_settings_dialog();
}

/*construccion de interfaz*/

void EditorWorkspace::_build_topbar() {
    topbar_hbox = new HBoxContainer("EWTopBar");
    topbar_hbox->set_separation(12.0f);
    root_vbox->add_child(topbar_hbox);

    // menus principales a la izquierda
    menu_hbox = new HBoxContainer("EWMenuHBox");
    menu_hbox->set_separation(4.0f);
    topbar_hbox->add_child(menu_hbox);

    btn_menu_scene = new Button("BtnMenuScene");
    btn_menu_scene->set_text("Escena");
    btn_menu_scene->set_custom_minimum_size(Vector2(74.0f, 30.0f));
    _apply_button_theme(btn_menu_scene, false, false);
    menu_hbox->add_child(btn_menu_scene);

    btn_menu_project = new Button("BtnMenuProject");
    btn_menu_project->set_text("Proyecto");
    btn_menu_project->set_custom_minimum_size(Vector2(82.0f, 30.0f));
    _apply_button_theme(btn_menu_project, false, false);
    menu_hbox->add_child(btn_menu_project);

    btn_menu_editor = new Button("BtnMenuEditor");
    btn_menu_editor->set_text("Editor");
    btn_menu_editor->set_custom_minimum_size(Vector2(70.0f, 30.0f));
    _apply_button_theme(btn_menu_editor, false, false);
    menu_hbox->add_child(btn_menu_editor);

    // selector de espacio de trabajo centrado (2D, 3D oculto internamente, Script)
    mode_hbox = new HBoxContainer("EWModeHBox");
    mode_hbox->set_separation(8.0f);
    mode_hbox->set_alignment(BoxContainer::AlignmentMode::Center);
    topbar_hbox->add_child(mode_hbox);

    btn_mode_2d = new Button("BtnMode2D");
    btn_mode_2d->set_text("2D");
    btn_mode_2d->set_custom_minimum_size(Vector2(76.0f, 30.0f));
    mode_hbox->add_child(btn_mode_2d);

    // el boton 3D existe internamente pero queda oculto y desactivado para la fase futura
    btn_mode_3d = new Button("BtnMode3D");
    btn_mode_3d->set_text("3D");
    btn_mode_3d->set_custom_minimum_size(Vector2(76.0f, 30.0f));
    btn_mode_3d->set_disabled(true);
    btn_mode_3d->set_visible(false);
    mode_hbox->add_child(btn_mode_3d);

    btn_mode_script = new Button("BtnModeScript");
    btn_mode_script->set_text("Script");
    btn_mode_script->set_custom_minimum_size(Vector2(88.0f, 30.0f));
    mode_hbox->add_child(btn_mode_script);

    // controles de ejecucion de proyecto, escena activa y selector de plataforma a la derecha
    play_hbox = new HBoxContainer("EWPlayHBox");
    play_hbox->set_separation(6.0f);
    play_hbox->set_alignment(BoxContainer::AlignmentMode::End);
    topbar_hbox->add_child(play_hbox);

    btn_play = new Button("BtnPlay");
    btn_play->set_text("Play");
    btn_play->set_custom_minimum_size(Vector2(64.0f, 30.0f));
    _apply_button_theme(btn_play, false, true);
    play_hbox->add_child(btn_play);

    btn_play_scene = new Button("BtnPlayScene");
    btn_play_scene->set_text("Escena");
    btn_play_scene->set_custom_minimum_size(Vector2(74.0f, 30.0f));
    _apply_button_theme(btn_play_scene, true, false);
    play_hbox->add_child(btn_play_scene);

    // boton desplegable junto a Escena para elegir destino: Sistema o Web
    btn_run_platform = new Button("BtnRunPlatform");
    btn_run_platform->set_text("Sistema v");
    btn_run_platform->set_custom_minimum_size(Vector2(88.0f, 30.0f));
    _apply_button_theme(btn_run_platform, false, false);
    play_hbox->add_child(btn_run_platform);

    btn_stop = new Button("BtnStop");
    btn_stop->set_text("Stop");
    btn_stop->set_custom_minimum_size(Vector2(62.0f, 30.0f));
    btn_stop->set_disabled(true);
    _apply_button_theme(btn_stop, false, false);
    play_hbox->add_child(btn_stop);

    /*eventos de barra superior*/

    btn_mode_2d->set_on_pressed([this]()     { set_workspace_mode(WorkspaceMode::Mode2D); });
    btn_mode_script->set_on_pressed([this]() { set_workspace_mode(WorkspaceMode::Script); });
    btn_play->set_on_pressed([this]()        { run_project(); });
    btn_play_scene->set_on_pressed([this]()  { run_current_scene(); });
    btn_stop->set_on_pressed([this]()        { stop_execution(); });
}

void EditorWorkspace::_build_topbar_menus() {
    /*menu desplegable: Escena*/
    popup_menu_scene = new PopupMenu("EWPopupScene");
    _apply_popup_theme(popup_menu_scene);
    popup_menu_scene->add_item("Nueva escena",              SCENE_NEW,               "Ctrl+N");
    popup_menu_scene->add_separator();
    popup_menu_scene->add_item("Guardar escena",            SCENE_SAVE,              "Ctrl+S");
    popup_menu_scene->add_item("Guardar escena como...",    SCENE_SAVE_AS,           "Ctrl+Shift+S");
    popup_menu_scene->add_item("Guardar todas las escenas", SCENE_SAVE_ALL,          "Ctrl+Alt+S");
    popup_menu_scene->add_separator();
    popup_menu_scene->add_item("Recargar escena guardada",  SCENE_RELOAD);
    popup_menu_scene->add_separator();
    popup_menu_scene->add_item("Volver al Gestor de Proyectos", SCENE_RETURN_TO_MANAGER);
    popup_menu_scene->add_item("Salir de Puzzle Engine",        SCENE_QUIT,          "Ctrl+Q");
    popup_menu_scene->set_on_id_pressed([this](int64_t p_id) { _on_scene_menu_action(p_id); });
    add_child(popup_menu_scene);

    /*menu desplegable: Proyecto*/
    popup_menu_project = new PopupMenu("EWPopupProject");
    _apply_popup_theme(popup_menu_project);
    popup_menu_project->add_item("Configuracion del proyecto...", PROJECT_SETTINGS);
    popup_menu_project->add_separator();
    popup_menu_project->add_item("Ejecutar proyecto",             PROJECT_RUN,               "F5");
    popup_menu_project->add_item("Ejecutar escena actual",        PROJECT_RUN_CURRENT_SCENE, "F6");
    popup_menu_project->add_separator();
    popup_menu_project->add_item("Recargar proyecto actual",      PROJECT_RELOAD);
    popup_menu_project->add_item("Exportar...",                   PROJECT_EXPORT);
    popup_menu_project->add_separator();
    popup_menu_project->add_item("Salir al Gestor de Proyectos",  PROJECT_RETURN_TO_MANAGER);
    popup_menu_project->set_on_id_pressed([this](int64_t p_id) { _on_project_menu_action(p_id); });
    add_child(popup_menu_project);

    /*menu desplegable: Editor*/
    popup_menu_editor = new PopupMenu("EWPopupEditor");
    _apply_popup_theme(popup_menu_editor);
    popup_menu_editor->add_item("Configuracion del editor...", EDITOR_SETTINGS);
    popup_menu_editor->add_separator();
    popup_menu_editor->add_item("Deshacer",                    EDITOR_UNDO, "Ctrl+Z");
    popup_menu_editor->add_item("Rehacer",                     EDITOR_REDO, "Ctrl+Y");
    popup_menu_editor->add_separator();
    popup_menu_editor->add_item("Salir de Puzzle Engine",      EDITOR_QUIT, "Ctrl+Q");
    popup_menu_editor->set_on_id_pressed([this](int64_t p_id) { _on_editor_menu_action(p_id); });
    add_child(popup_menu_editor);

    /*menu desplegable: destino de ejecucion (Sistema / Web)*/
    popup_run_platform = new PopupMenu("EWPopupRunPlatform");
    _apply_popup_theme(popup_run_platform);
    popup_run_platform->add_check_item("Ejecutar en Sistema", RUN_PLATFORM_SYSTEM, true);
    popup_run_platform->add_check_item("Ejecutar en Web",     RUN_PLATFORM_WEB,    false);
    popup_run_platform->set_on_id_pressed([this](int64_t p_id) { _on_run_platform_action(p_id); });
    add_child(popup_run_platform);

    /*conexion de botones superiores*/
    btn_menu_scene->set_on_pressed([this]()   { _toggle_topbar_menu(popup_menu_scene, btn_menu_scene); });
    btn_menu_project->set_on_pressed([this]() { _toggle_topbar_menu(popup_menu_project, btn_menu_project); });
    btn_menu_editor->set_on_pressed([this]()  { _toggle_topbar_menu(popup_menu_editor, btn_menu_editor); });
    btn_run_platform->set_on_pressed([this]() { _toggle_topbar_menu(popup_run_platform, btn_run_platform); });

    _refresh_run_platform_button();
}

void EditorWorkspace::_close_topbar_menus() {
    if (popup_menu_scene)   popup_menu_scene->hide_popup();
    if (popup_menu_project) popup_menu_project->hide_popup();
    if (popup_menu_editor)  popup_menu_editor->hide_popup();
    if (popup_run_platform) popup_run_platform->hide_popup();
}

void EditorWorkspace::_toggle_topbar_menu(PopupMenu* p_menu, Button* p_anchor_btn) {
    if (!p_menu || !p_anchor_btn) return;

    bool was_open = p_menu->is_open();
    _close_topbar_menus();
    if (was_open) return;

    Rect2 btn_rect = p_anchor_btn->get_global_rect();
    float popup_x = std::floor(btn_rect.position.x);
    float max_x   = std::max(0.0f, get_size().x - p_menu->get_size().x - 8.0f);
    popup_x = std::min(popup_x, max_x);

    p_menu->popup(Vector2(popup_x, std::floor(btn_rect.position.y + btn_rect.size.y + 2.0f)));
}

void EditorWorkspace::_on_run_platform_action(int64_t p_id) {
    if (p_id == RUN_PLATFORM_WEB) {
        set_run_platform(RunPlatform::Web);
    } else {
        set_run_platform(RunPlatform::System);
    }
}

void EditorWorkspace::set_run_platform(RunPlatform p_platform) {
    current_run_platform = p_platform;
    _refresh_run_platform_button();
}

void EditorWorkspace::_refresh_run_platform_button() {
    bool is_web = (current_run_platform == RunPlatform::Web);
    if (popup_run_platform) {
        popup_run_platform->set_item_checked(0, !is_web);
        popup_run_platform->set_item_checked(1, is_web);
    }
    if (btn_run_platform) {
        btn_run_platform->set_text(is_web ? "Web v" : "Sistema v");
    }
}

void EditorWorkspace::_on_scene_menu_action(int64_t p_id) {
    switch (p_id) {
        case SCENE_NEW:
            if (workspace_2d) {
                workspace_2d->new_scene();
                set_workspace_mode(WorkspaceMode::Mode2D);
            }
            break;

        case SCENE_SAVE:
            if (dock_scene_tree) dock_scene_tree->save_scene();
            break;

        case SCENE_SAVE_AS:
            if (dock_scene_tree) dock_scene_tree->open_save_scene_dialog();
            break;

        case SCENE_SAVE_ALL:
            if (dock_scene_tree && dock_scene_tree->get_scene_root()) {
                dock_scene_tree->save_scene();
            }
            emit_signal("save_all_scenes_requested");
            break;

        case SCENE_RELOAD:
            if (dock_scene_tree && !dock_scene_tree->get_scene_res_path().empty()) {
                dock_scene_tree->load_scene(dock_scene_tree->get_scene_res_path());
            }
            break;

        case SCENE_RETURN_TO_MANAGER:
            stop_execution();
            emit_signal("return_to_project_manager");
            break;

        case SCENE_QUIT:
            stop_execution();
            emit_signal("quit_editor_requested");
            SceneTree::get().quit();
            break;

        default:
            break;
    }
}

void EditorWorkspace::_on_project_menu_action(int64_t p_id) {
    switch (p_id) {
        case PROJECT_SETTINGS:
            _open_project_settings();
            emit_signal("open_project_settings_requested");
            break;

        case PROJECT_RUN:
            run_project();
            break;

        case PROJECT_RUN_CURRENT_SCENE:
            run_current_scene();
            break;

        case PROJECT_RELOAD:
            open_active_project();
            break;

        case PROJECT_EXPORT:
            emit_signal("open_export_dialog_requested");
            break;

        case PROJECT_RETURN_TO_MANAGER:
            stop_execution();
            _close_settings_dialog();
            emit_signal("return_to_project_manager");
            break;

        default:
            break;
    }
}

void EditorWorkspace::_on_editor_menu_action(int64_t p_id) {
    switch (p_id) {
        case EDITOR_SETTINGS:
            _open_editor_settings();
            emit_signal("open_editor_settings_requested");
            break;

        case EDITOR_UNDO:
            if (EditorUndoRedo* ur = workspace_2d ? workspace_2d->get_active_undo_redo() : nullptr) {
                ur->undo();
            }
            break;

        case EDITOR_REDO:
            if (EditorUndoRedo* ur = workspace_2d ? workspace_2d->get_active_undo_redo() : nullptr) {
                ur->redo();
            }
            break;

        case EDITOR_QUIT:
            stop_execution();
            _close_settings_dialog();
            emit_signal("quit_editor_requested");
            SceneTree::get().quit();
            break;

        default:
            break;
    }
}

/*ventanas de configuracion*/

void EditorWorkspace::_close_settings_dialog() {
    if (active_settings_dialog) {
        RenderingGlobal::get().destroy_window(active_settings_dialog);
        active_settings_dialog.reset();
    }
    if (active_script_dialog) {
        RenderingGlobal::get().destroy_window(active_script_dialog);
        active_script_dialog.reset();
    }
}

void EditorWorkspace::_open_project_settings() {
    _close_settings_dialog();

    // abre la ventana generica cargando el esquema de ProjectSettings
    active_settings_dialog = std::make_shared<SettingsDialog>();
    if (active_settings_dialog->popup(ProjectSettings::get().build_schema())) {
        RenderingGlobal::get().register_window(active_settings_dialog);
    } else {
        active_settings_dialog.reset();
    }
}

void EditorWorkspace::_open_editor_settings() {
    _close_settings_dialog();

    // abre la ventana generica cargando el esquema de EditorSettings
    active_settings_dialog = std::make_shared<SettingsDialog>();
    if (active_settings_dialog->popup(EditorSettings::get().build_schema())) {
        RenderingGlobal::get().register_window(active_settings_dialog);
    } else {
        active_settings_dialog.reset();
    }
}

void EditorWorkspace::_open_script_in_editor(const String& p_res_path) {
    if (p_res_path.empty()) return;

    if (dock_filesystem) dock_filesystem->refresh();
    if (!workspace_script) return;

    workspace_script->refresh_workspace_index();

    // prioriza abrir el cpp hermano si existe para empezar a programar directo
    String target_to_open = p_res_path;
    std::filesystem::path p(p_res_path);
    String ext = p.extension().generic_string();
    if (ext == ".h" || ext == ".hpp") {
        std::filesystem::path cpp_res = p;
        cpp_res.replace_extension(".cpp");
        String cpp_abs = ProjectSettings::get().resolve_path(cpp_res.generic_string());
        if (FileAccess::file_exists(cpp_abs)) {
            target_to_open = cpp_res.generic_string();
        }
    }

    if (workspace_script->open_file(target_to_open)) {
        set_workspace_mode(WorkspaceMode::Script);
    }
}

void EditorWorkspace::_open_new_script_dialog(const String& p_dir_res_path) {
    if (active_script_dialog) {
        RenderingGlobal::get().destroy_window(active_script_dialog);
        active_script_dialog.reset();
    }

    String start_dir = p_dir_res_path.empty() ? String("res://") : p_dir_res_path;

    active_script_dialog = std::make_shared<FileDialog>();
    active_script_dialog->set_file_mode(FileDialog::FileMode::SaveFile);
    active_script_dialog->set_access(FileDialog::Access::Resources);
    active_script_dialog->clear_filters();
    active_script_dialog->add_filter("*.h", "Script C++ de Puzzle (*.h)");

    active_script_dialog->set_on_file_selected([this](const String& p_selected_path) {
        String target_res = p_selected_path;
        std::filesystem::path p_obj(target_res);
        String ext = p_obj.extension().generic_string();
        if (ext == ".cpp" || ext == ".cc") {
            p_obj.replace_extension(".h");
            target_res = p_obj.generic_string();
        } else if (ext != ".h" && ext != ".hpp") {
            target_res += ".h";
        }

        String abs_h = ProjectSettings::get().resolve_path(target_res);
        if (!FileAccess::file_exists(abs_h)) {
            String stem = std::filesystem::path(abs_h).stem().generic_string();
            String err;
            if (!ProjectBuilder::create_script_files(abs_h, stem, "Node", err)) {
                return;
            }
        }
        _open_script_in_editor(target_res);
    });

    if (active_script_dialog->popup(Size2i(860, 520), Point2i(200, 120), start_dir)) {
        active_script_dialog->set_title("Nuevo script C++");
        active_script_dialog->set_current_file("nuevo_script.h");
        active_script_dialog->set_title_bar_gradient(EditorTheme::SURFACE_HOVER, EditorTheme::BG_DARKEST, true);
        active_script_dialog->set_title_bar_border_color(EditorTheme::BORDER_SUBTLE);
        active_script_dialog->set_title_bar_text_color(EditorTheme::TEXT_MAIN);
        active_script_dialog->set_title_bar_button_hover_color(EditorTheme::SURFACE_ACTIVE);
        RenderingGlobal::get().register_window(active_script_dialog);
    }
}

void EditorWorkspace::_build_dock_layout() {
    // divisor principal: columna izquierda fija en X | resto del editor
    main_hsplit = new HSplitContainer("EWMainHSplit");
    main_hsplit->set_split_offset(260.0f);
    main_hsplit->set_dragger_thickness(8.0f);
    root_vbox->add_child(main_hsplit);

    /*columna izquierda: Escena arriba, Sistema de Archivos abajo*/

    left_vsplit = new VSplitContainer("EWLeftVSplit");
    left_vsplit->set_split_offset(360.0f);
    left_vsplit->set_dragger_thickness(8.0f);
    left_vsplit->set_custom_minimum_size(Vector2(180.0f, 200.0f));
    main_hsplit->add_child(left_vsplit);

    left_top_tabs = new TabContainer("EWLeftTopTabs");
    left_top_tabs->set_custom_minimum_size(Vector2(180.0f, 140.0f));
    left_vsplit->add_child(left_top_tabs);

    dock_scene_tree = new SceneTreeDock("Escena");
    left_top_tabs->add_child(dock_scene_tree);

    dock_import = new EditorDock("Importar", "Opciones de importacion");
    left_top_tabs->add_child(dock_import);

    left_bottom_tabs = new TabContainer("EWLeftBottomTabs");
    left_bottom_tabs->set_custom_minimum_size(Vector2(180.0f, 140.0f));
    left_vsplit->add_child(left_bottom_tabs);

    dock_filesystem = new FileSystemDock("Sistema de Archivos");
    left_bottom_tabs->add_child(dock_filesystem);

    /*zona centro + derecha*/

    right_hsplit = new HSplitContainer("EWRightHSplit");
    right_hsplit->set_split_offset(700.0f);
    right_hsplit->set_dragger_thickness(8.0f);
    right_hsplit->set_custom_minimum_size(Vector2(420.0f, 200.0f));
    main_hsplit->add_child(right_hsplit);

    /*zona central: Viewport arriba, Panel Inferior abajo*/

    center_vsplit = new VSplitContainer("EWCenterVSplit");
    center_vsplit->set_split_offset(470.0f);
    center_vsplit->set_dragger_thickness(8.0f);
    center_vsplit->set_custom_minimum_size(Vector2(280.0f, 200.0f));
    right_hsplit->add_child(center_vsplit);

    // contenedor central sin pestanas visibles (se controla desde los botones 2D / Script)
    center_tabs = new TabContainer("EWCenterTabs");
    center_tabs->set_tabs_visible(false);
    center_tabs->set_custom_minimum_size(Vector2(280.0f, 180.0f));
    center_vsplit->add_child(center_tabs);

    workspace_2d = new Viewport2DDock("2D");
    center_tabs->add_child(workspace_2d);

    workspace_script = new ScriptEditorDock("Script");
    center_tabs->add_child(workspace_script);

    // workspace 3D instanciado internamente pero desconectado de las pestanas visibles
    workspace_3d = new EditorDock("3D", "");
    workspace_3d->set_visible(false);

    bottom_tabs = new TabContainer("EWBottomTabs");
    bottom_tabs->set_custom_minimum_size(Vector2(280.0f, 110.0f));
    center_vsplit->add_child(bottom_tabs);

    dock_output = new CMakeDock("Salida");
    bottom_tabs->add_child(dock_output);

    dock_debugger = new DebuggerDock("Depurador");
    bottom_tabs->add_child(dock_debugger);

    /*columna derecha: Inspector, Senales e Historial*/

    right_tabs = new TabContainer("EWRightTabs");
    right_tabs->set_custom_minimum_size(Vector2(210.0f, 200.0f));
    right_hsplit->add_child(right_tabs);

    dock_inspector = new InspectorDock("Inspector");
    right_tabs->add_child(dock_inspector);

    dock_signals = new EditorDock("Senales", "Conexiones de senales del nodo");
    right_tabs->add_child(dock_signals);

    dock_history = new HistoryDock("Historial");
    right_tabs->add_child(dock_history);

    /*eventos de arrastre manual*/

    right_hsplit->connect("dragged",  [this](const std::vector<Variant>&) { _sync_dock_sizes_from_splits(); });
    center_vsplit->connect("dragged", [this](const std::vector<Variant>&) { _sync_dock_sizes_from_splits(); });
    left_vsplit->connect("dragged", [this](const std::vector<Variant>&) {
        if (!updating_layout) {
            left_split_user_resized = true;
            _sync_dock_sizes_from_splits();
        }
    });
}

void EditorWorkspace::_connect_docks() {
    // abre escenas (.pzs) como pestanas independientes en Viewport 2D, y codigo/config en ScriptEditorDock
    dock_filesystem->set_on_file_activated([this](const String& p_res_path) {
        if (p_res_path.size() >= 4 && p_res_path.substr(p_res_path.size() - 4) == ".pzs") {
            if (workspace_2d && workspace_2d->open_scene(p_res_path)) {
                set_workspace_mode(WorkspaceMode::Mode2D);
            }
        } else if (workspace_script && workspace_script->open_file(p_res_path)) {
            set_workspace_mode(WorkspaceMode::Script);
        }
    });

    // al cambiar de pestana en el Viewport 2D, actualiza SceneTreeDock, Inspector e Historial
    workspace_2d->set_on_active_scene_changed([this](Node* p_root, Node* p_selected, const String& p_res_path, bool p_dirty) {
        EditorUndoRedo* active_ur = workspace_2d ? workspace_2d->get_active_undo_redo() : nullptr;

        if (dock_scene_tree) {
            dock_scene_tree->set_undo_redo(active_ur);
            dock_scene_tree->set_scene_context(p_root, p_selected, p_res_path, p_dirty);
        }
        if (dock_inspector) {
            dock_inspector->set_undo_redo(active_ur);
            dock_inspector->inspect_node(p_selected);
        }
        if (dock_history) {
            dock_history->set_undo_redo(active_ur);
        }
    });

    // sincroniza el nodo seleccionado con la pestana activa del Viewport 2D e Inspector
    dock_scene_tree->set_on_node_selected([this](Node* p_node) {
        if (workspace_2d) {
            workspace_2d->set_scene_root(dock_scene_tree->get_scene_root());
            workspace_2d->set_selected_node(p_node);
        }
        if (dock_inspector) {
            dock_inspector->inspect_node(p_node);
        }
    });

    // sincroniza raiz, ruta y estado dirty con la pestana activa del Viewport e Inspector
    dock_scene_tree->set_on_scene_modified([this]() {
        if (workspace_2d && dock_scene_tree) {
            workspace_2d->sync_active_scene_state(
                dock_scene_tree->get_scene_root(),
                dock_scene_tree->get_selected_node(),
                dock_scene_tree->get_scene_res_path(),
                dock_scene_tree->is_scene_dirty()
            );
        }
        if (dock_inspector) {
            dock_inspector->refresh();
        }
        if (dock_filesystem && dock_scene_tree && !dock_scene_tree->is_scene_dirty()) {
            dock_filesystem->refresh();
        }
    });

    dock_scene_tree->set_on_script_open_requested([this](const String& p_res_path) {
     _open_script_in_editor(p_res_path);
 });

    dock_scene_tree->set_multi_select_enabled(true);

    dock_scene_tree->set_on_nodes_selected([this](const std::vector<Node*>& p_nodes) {
        if (workspace_2d) {
            workspace_2d->set_scene_root(dock_scene_tree->get_scene_root());
            workspace_2d->set_selected_nodes(p_nodes);
        }
        if (dock_inspector) {
            dock_inspector->inspect_node(p_nodes.empty() ? nullptr : p_nodes.back());
        }
    });

    // al editar propiedades en el Inspector: repinta el Viewport y marca la escena como modificada
    dock_inspector->set_on_property_changed([this](Node*, const String& p_prop_name) {
        if (dock_scene_tree) {
            dock_scene_tree->refresh_tree(true);
        }
        if (workspace_2d && dock_scene_tree) {
            workspace_2d->sync_active_scene_state(
                dock_scene_tree->get_scene_root(),
                dock_scene_tree->get_selected_node(),
                dock_scene_tree->get_scene_res_path(),
                dock_scene_tree->is_scene_dirty()
            );
            workspace_2d->refresh_canvas();
        }
        (void)p_prop_name;
    });

    workspace_2d->set_on_node_selected([this](Node* p_node) {
        if (dock_scene_tree) {
            dock_scene_tree->select_node(p_node);
        }
    });

    workspace_2d->set_on_nodes_selected([this](const std::vector<Node*>& p_nodes) {
        if (dock_scene_tree) {
            dock_scene_tree->select_nodes(p_nodes);
        }
        if (dock_inspector) {
            dock_inspector->inspect_node(p_nodes.empty() ? nullptr : p_nodes.back());
        }
    });

    workspace_2d->set_on_node_transformed([this](Node*) {
        if (dock_inspector) {
            dock_inspector->refresh();
        }
    });

    workspace_2d->set_on_transform_committed([this]() {
        if (dock_scene_tree && workspace_2d) {
            dock_scene_tree->refresh_tree(true);
            workspace_2d->sync_active_scene_state(
                dock_scene_tree->get_scene_root(),
                dock_scene_tree->get_selected_node(),
                dock_scene_tree->get_scene_res_path(),
                dock_scene_tree->is_scene_dirty()
            );
        }
    });

    // cambia a la pestana Depurador al terminar bien una compilacion y habilita/deshabilita Stop
    if (dock_output) {
        dock_output->set_on_build_finished([this](bool p_ok) {
            if (p_ok && bottom_tabs) {
                bottom_tabs->set_current_tab(1);
            }
        });
        dock_output->set_on_session_state_changed([this](bool p_active) {
            if (btn_stop) {
                btn_stop->set_disabled(!p_active);
            }
        });
    }

    dock_filesystem->connect("new_scene_requested", [this](const std::vector<Variant>&) {
        if (workspace_2d) {
            workspace_2d->new_scene();
            set_workspace_mode(WorkspaceMode::Mode2D);
        }
    });

    dock_filesystem->set_on_new_script_requested([this](const String& p_dir_res) {
     _open_new_script_dialog(p_dir_res);
    });

    // atajos globales del editor sobre la pestana de escena activa

    global_commands.register_command("new_scene", Key::N, true, false, false, [this]() {
        _on_scene_menu_action(SCENE_NEW);
    });
    global_commands.register_command("save_all", Key::S, true, false, true, [this]() {
        _on_scene_menu_action(SCENE_SAVE_ALL);
    });
    global_commands.register_command("quit_editor", Key::Q, true, false, false, [this]() {
        _on_scene_menu_action(SCENE_QUIT);
    });
    global_commands.register_command("run_project", Key::F5, false, false, false, [this]() {
        run_project();
    });
    global_commands.register_command("run_scene", Key::F6, false, false, false, [this]() {
        run_current_scene();
    });
}

/*proyecto, ejecucion y navegacion de workspaces*/

bool EditorWorkspace::load_step_prepare_sdk() {
    stop_execution();

    // asegura que el sdk reservado y el runtime/main.cpp con BootSplash esten actualizados
    const String& proj_dir = ProjectSettings::get().get_project_dir();
    if (!proj_dir.empty()) {
        String sdk_err;
        CMakeGenerator::ensure_sdk_files(proj_dir, sdk_err);
        ProjectBuilder::ensure_runtime_entry(proj_dir, sdk_err);
    }
    return true;
}


bool EditorWorkspace::load_step_refresh_filesystem() {
    if (dock_filesystem) {
        dock_filesystem->refresh();
    }
    return true;
}

bool EditorWorkspace::load_step_open_initial_scene() {
    if (workspace_2d) {
        workspace_2d->clear_all_scenes();

        String main_scene = ProjectSettings::get().get_main_scene();
        if (main_scene.empty() || !workspace_2d->open_scene(main_scene)) {
            workspace_2d->new_scene();
        }
    }
    return true;
}

void EditorWorkspace::open_active_project() {
    load_step_prepare_sdk();
    load_step_refresh_filesystem();
    load_step_open_initial_scene();
}

void EditorWorkspace::run_project() {
    if (!dock_output) return;

    const String& proj_dir = ProjectSettings::get().get_project_dir();
    if (!proj_dir.empty()) {
        String err;
        ProjectBuilder::ensure_runtime_entry(proj_dir, err);
    }

    // auto-guarda la escena activa si ya tiene archivo y cambios pendientes
    if (dock_scene_tree && dock_scene_tree->is_scene_dirty() && !dock_scene_tree->get_scene_res_path().empty()) {
        dock_scene_tree->save_scene();
    }
    if (workspace_script) {
        workspace_script->save_all();
    }
    if (bottom_tabs) bottom_tabs->set_current_tab(0);
    CMakeDock::RunTarget target = (current_run_platform == RunPlatform::Web)
        ? CMakeDock::RunTarget::Web
        : CMakeDock::RunTarget::System;
    dock_output->run_build_and_run("", target);
}

void EditorWorkspace::run_current_scene() {
    if (!dock_output || !dock_scene_tree) return;

    const String& proj_dir = ProjectSettings::get().get_project_dir();
    if (!proj_dir.empty()) {
        String err;
        ProjectBuilder::ensure_runtime_entry(proj_dir, err);
    }

    String active_scene = dock_scene_tree->get_scene_res_path();
    if (active_scene.empty()) {
        dock_scene_tree->save_scene();
        return;
    }

    if (dock_scene_tree->is_scene_dirty()) {
        dock_scene_tree->save_scene();
    }

    if (bottom_tabs) bottom_tabs->set_current_tab(0);
    CMakeDock::RunTarget target = (current_run_platform == RunPlatform::Web)
        ? CMakeDock::RunTarget::Web
        : CMakeDock::RunTarget::System;
    dock_output->run_build_and_run(active_scene, target);
}

void EditorWorkspace::stop_execution() {
    if (dock_output) {
        dock_output->stop_running_process();
    }
}

void EditorWorkspace::set_workspace_mode(WorkspaceMode p_mode) {
    if (p_mode == WorkspaceMode::Mode3D) return;

    current_mode = p_mode;
    if (center_tabs) {
        center_tabs->set_current_tab(current_mode == WorkspaceMode::Mode2D ? 0 : 1);
    }
    if (dock_scene_tree) {
        dock_scene_tree->set_shortcuts_enabled(current_mode != WorkspaceMode::Script);
    }
    _refresh_mode_buttons();
}

void EditorWorkspace::_refresh_mode_buttons() {
    _apply_button_theme(btn_mode_2d,     current_mode == WorkspaceMode::Mode2D, false);
    _apply_button_theme(btn_mode_script, current_mode == WorkspaceMode::Script, false);
}

/*layout adaptable*/

void EditorWorkspace::_sync_dock_sizes_from_splits() {
    if (updating_layout) return;

    if (right_hsplit) {
        float rw = right_hsplit->get_size().x;
        if (rw > 1.0f) {
            float off = right_hsplit->get_clamped_split_offset();
            right_dock_width = std::max(210.0f, rw - right_hsplit->get_dragger_thickness() - off);
        }
    }

    if (center_vsplit) {
        float ch = center_vsplit->get_size().y;
        if (ch > 1.0f) {
            float off = center_vsplit->get_clamped_split_offset();
            bottom_dock_height = std::max(110.0f, ch - center_vsplit->get_dragger_thickness() - off);
        }
    }

    if (left_vsplit) {
        float lh = left_vsplit->get_size().y;
        if (lh > 1.0f) {
            float off = left_vsplit->get_clamped_split_offset();
            left_bottom_height = std::max(140.0f, lh - left_vsplit->get_dragger_thickness() - off);
        }
    }
}

void EditorWorkspace::_update_responsive_layout() {
    if (Interface* parent_ui = Object::cast_to<Interface>(get_parent())) {
        Vector2 parent_sz = parent_ui->get_size();
        if (parent_sz.x > 1.0f && parent_sz.y > 1.0f && get_size() != parent_sz) {
            set_size(parent_sz);
        }
    }

    Vector2 sz = get_size();
    if (sz.x <= 1.0f || sz.y <= 1.0f || sz == last_layout_size) return;
    last_layout_size = sz;

    updating_layout = true;

    constexpr float MARGIN_X = 16.0f;
    constexpr float MARGIN_Y = 12.0f;
    constexpr float TOPBAR_H = 34.0f;
    constexpr float V_SEP    = 6.0f;

    float content_w = std::floor(std::max(640.0f, sz.x - MARGIN_X));
    float content_h = std::floor(std::max(360.0f, sz.y - MARGIN_Y));
    float body_h    = std::floor(std::max(240.0f, content_h - TOPBAR_H - V_SEP));

    root_margin->set_size(sz);
    root_vbox->set_size(Vector2(content_w, content_h));

    // distribuye la barra superior: menus izquierda, modos centrados y ejecucion + plataforma derecha
    topbar_hbox->set_custom_minimum_size(Vector2(content_w, TOPBAR_H));
    topbar_hbox->set_size(Vector2(content_w, TOPBAR_H));

    float left_w  = 240.0f;
    float right_w = 310.0f;
    float mid_w   = std::floor(std::max(160.0f, content_w - left_w - right_w - 24.0f));

    menu_hbox->set_custom_minimum_size(Vector2(left_w, 30.0f));
    menu_hbox->set_size(Vector2(left_w, 30.0f));
    mode_hbox->set_custom_minimum_size(Vector2(mid_w, 30.0f));
    mode_hbox->set_size(Vector2(mid_w, 30.0f));
    play_hbox->set_custom_minimum_size(Vector2(right_w, 30.0f));
    play_hbox->set_size(Vector2(right_w, 30.0f));

    main_hsplit->set_custom_minimum_size(Vector2(content_w, body_h));
    main_hsplit->set_size(Vector2(content_w, body_h));

    float main_sep     = main_hsplit->get_dragger_thickness();
    float left_col_w   = main_hsplit->get_clamped_split_offset();
    float right_area_w = std::max(420.0f, content_w - left_col_w - main_sep);

    float right_sep = right_hsplit->get_dragger_thickness();
    float target_right_offset = std::floor(std::max(280.0f, right_area_w - right_sep - right_dock_width));
    right_hsplit->set_split_offset(target_right_offset);

    float center_sep = center_vsplit->get_dragger_thickness();
    float target_center_offset = std::floor(std::max(180.0f, body_h - center_sep - bottom_dock_height));
    center_vsplit->set_split_offset(target_center_offset);

    float left_sep = left_vsplit->get_dragger_thickness();
    if (!left_split_user_resized) {
        left_bottom_height = std::floor(std::max(140.0f, (body_h - left_sep) * 0.5f));
    }
    float target_left_offset = std::floor(std::max(140.0f, body_h - left_sep - left_bottom_height));
    left_vsplit->set_split_offset(target_left_offset);

    updating_layout = false;
    queue_redraw();
}

void EditorWorkspace::_apply_button_theme(Button* p_btn, bool p_accent, bool p_positive) {
    if (!p_btn) return;

    if (p_positive) {
        p_btn->set_style_normal(EditorTheme::make_flat(EditorTheme::DETAIL_GREEN_DIM, EditorTheme::DETAIL_GREEN, 1.0f, 6.0f));
        p_btn->set_style_hover(EditorTheme::make_flat(EditorTheme::DETAIL_GREEN_DIM.lightened(0.12f), EditorTheme::DETAIL_GREEN, 1.0f, 6.0f));
        p_btn->set_style_pressed(EditorTheme::make_flat(EditorTheme::DETAIL_GREEN, EditorTheme::TEXT_MAIN, 1.0f, 6.0f));
    } else if (p_accent) {
        p_btn->set_style_normal(EditorTheme::make_flat(EditorTheme::ACCENT_DARK, EditorTheme::ACCENT_MID, 1.0f, 6.0f));
        p_btn->set_style_hover(EditorTheme::make_flat(EditorTheme::ACCENT_MID, EditorTheme::ACCENT_LIGHT, 1.0f, 6.0f));
        p_btn->set_style_pressed(EditorTheme::make_flat(EditorTheme::ACCENT_LIGHT, EditorTheme::TEXT_MAIN, 1.0f, 6.0f));
    } else {
        p_btn->set_style_normal(EditorTheme::button_normal());
        p_btn->set_style_hover(EditorTheme::button_hover());
        p_btn->set_style_pressed(EditorTheme::button_pressed());
    }

    p_btn->set_style_disabled(EditorTheme::button_disabled());
    p_btn->set_style_focus(EditorTheme::button_focus());
}

void EditorWorkspace::_apply_popup_theme(PopupMenu* p_menu) {
    if (!p_menu) return;

    static Ref<StyleBox> s_popup_panel = EditorTheme::make_flat(
        Color(0.095f, 0.112f, 0.148f, 0.98f),
        EditorTheme::BORDER_SUBTLE,
        1.0f,
        6.0f
    );
    static Ref<StyleBox> s_popup_hover = EditorTheme::make_flat(
        EditorTheme::ACCENT_DARK,
        EditorTheme::ACCENT_MID,
        1.0f,
        4.0f
    );

    p_menu->set_font(FontResource::get_default_font(12));
    p_menu->add_theme_stylebox_override("panel", s_popup_panel);
    p_menu->add_theme_stylebox_override("hover", s_popup_hover);
    p_menu->add_theme_color_override("font_color", EditorTheme::TEXT_MAIN);
    p_menu->add_theme_color_override("font_accelerator_color", EditorTheme::TEXT_SECONDARY);
}


/*procesamiento y render*/

void EditorWorkspace::_input(const Variant& p_event) {
    (void)p_event;
    if (!is_visible_in_tree()) return;

    const Input::Event& ev = Input::get_current_event();
    if (ev.type != Input::EventType::Key || !ev.pressed || Input::is_input_handled()) return;
    if (!Input::is_ctrl_pressed() || Input::is_alt_pressed()) return;

    // no intercepta si el usuario esta escribiendo en un campo de texto
    Interface* focused = Interface::get_focused_node();
    if (focused && (Object::cast_to<LineEdit>(focused) != nullptr ||
                    Object::cast_to<TextEdit>(focused) != nullptr)) {
        return;
    }

    EditorUndoRedo* ur = workspace_2d ? workspace_2d->get_active_undo_redo() : nullptr;
    if (!ur) return;

    if (ev.key == Key::Y) {
        if (ur->redo()) {
            Input::set_input_as_handled();
        }
    } else if (ev.key == Key::Z) {
        bool ok = Input::is_shift_pressed() ? ur->redo() : ur->undo();
        if (ok) {
            Input::set_input_as_handled();
        }
    }
}

void EditorWorkspace::_process(float p_delta) {
    Interface::_process(p_delta);
    _update_responsive_layout();

    // libera la referencia local cuando la ventana de configuracion se cierra
    if (active_settings_dialog && active_settings_dialog->should_close()) {
        active_settings_dialog.reset();
    }

    if (active_script_dialog && active_script_dialog->should_close()) {
        active_script_dialog.reset();
    }

    if (is_visible_in_tree()) {
        Interface* focused = Interface::get_focused_node();
        bool typing = focused && (Object::cast_to<LineEdit>(focused) != nullptr ||
                                  Object::cast_to<TextEdit>(focused) != nullptr);
        if (!typing) {
            global_commands.poll_shortcuts();
        }
    }
}

void EditorWorkspace::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;
    p_geometry->draw_rect(get_global_rect(), EditorTheme::BG_DARKEST * get_global_modulate(), true);
}

bool EditorWorkspace::has_overlay() const {
    return ResourcePicker::is_file_dragging();
}

void EditorWorkspace::_draw_overlay(RenderingGeometry* p_geometry) {
    if (!p_geometry || !ResourcePicker::is_file_dragging()) return;

    const String& dragged = ResourcePicker::get_dragged_file_path();
    if (dragged.empty()) return;

    String filename = std::filesystem::path(dragged).filename().generic_string();
    Ref<FontResource> font = FontResource::get_default_font(12);
    Vector2 txt_sz = font.is_valid() ? font->get_string_size(filename) : Vector2(80.0f, 14.0f);

    Vector2 mouse_pos = Input::get_mouse_position();
    float pad_x = 10.0f;
    float pad_y = 5.0f;
    Rect2 chip_rect(
        std::floor(mouse_pos.x + 14.0f),
        std::floor(mouse_pos.y + 14.0f),
        std::floor(txt_sz.x + pad_x * 2.0f),
        std::floor(txt_sz.y + pad_y * 2.0f)
    );

    Color mod = get_global_modulate();
    p_geometry->draw_rect(chip_rect, Color(0.11f, 0.14f, 0.20f, 0.94f) * mod, true);
    p_geometry->draw_rect(chip_rect, EditorTheme::ACCENT_LIGHT * mod, false, 1.0f);

    if (font.is_valid()) {
        font->draw_text(
            p_geometry,
            Vector2(std::floor(chip_rect.position.x + pad_x), std::floor(chip_rect.position.y + pad_y)),
            filename,
            EditorTheme::TEXT_MAIN * mod
        );
    }
}

/*registro de clase*/

void EditorWorkspace::_bind_methods() {
    ClassDB::add_signal<EditorWorkspace>("return_to_project_manager");
    ClassDB::add_signal<EditorWorkspace>("open_project_settings_requested");
    ClassDB::add_signal<EditorWorkspace>("open_export_dialog_requested");
    ClassDB::add_signal<EditorWorkspace>("open_editor_settings_requested");
    ClassDB::add_signal<EditorWorkspace>("save_all_scenes_requested");
    ClassDB::add_signal<EditorWorkspace>("quit_editor_requested");
}