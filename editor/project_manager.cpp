// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/project_manager.h"
#include "editor/editor_theme.h"
#include "editor/project_builder.h"
#include "editor/project_item.h"
#include "editor/create_project_dialog.h"
#include "editor/editor_settings.h"
#include "editor/settings_dialog.h"
#include "core/project_settings.h"
#include "classes/extra/file_dialog.h"
#include "classes/extra/accept_dialog.h"
#include "classes/interface/panel_container.h"
#include "classes/interface/margin_container.h"
#include "classes/interface/center_container.h"
#include "classes/interface/scroll_container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/texture_rect.h"
#include "classes/interface/label.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/button.h"
#include "classes/interface/option_button.h"
#include "classes/interface/separator.h"
#include "classes/resources/font_resource.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "core/class_db.h"
#include <algorithm>
#include <cmath>

/*ciclo de vida*/

ProjectManager::ProjectManager(const String& p_name) : Interface(p_name) {
    set_anchors_preset(LayoutPreset::FullRect);

    root_margin = new MarginContainer("PMRootMargin");
    root_margin->set_anchors_preset(LayoutPreset::FullRect);
    root_margin->set_margins(18.0f, 14.0f, 18.0f, 12.0f);
    add_child(root_margin);

    main_vbox = new VBoxContainer("PMMainVBox");
    main_vbox->set_separation(12.0f);
    root_margin->add_child(main_vbox);

    /*barra superior*/

    header_hbox = new HBoxContainer("PMHeaderHBox");
    header_hbox->set_separation(16.0f);
    main_vbox->add_child(header_hbox);

    brand_hbox = new HBoxContainer("PMBrandHBox");
    brand_hbox->set_separation(10.0f);
    header_hbox->add_child(brand_hbox);

    header_logo = new TextureRect("PMHeaderLogo");
    header_logo->set_texture(EditorTheme::load_engine_logo());
    header_logo->set_expand_mode(TextureRect::ExpandMode::IgnoreSize);
    header_logo->set_stretch_mode(TextureRect::StretchMode::KeepAspectCentered);
    header_logo->set_custom_minimum_size(Vector2(32.0f, 32.0f));
    brand_hbox->add_child(header_logo);

    header_brand = new Label("PMHeaderBrand");
    header_brand->set_text("PUZZLE ENGINE");
    header_brand->set_font(FontResource::get_default_font(19));
    header_brand->set_font_color(EditorTheme::TEXT_MAIN);
    header_brand->set_vertical_alignment(Label::VALIGN_CENTER);
    header_brand->set_custom_minimum_size(Vector2(190.0f, 34.0f));
    brand_hbox->add_child(header_brand);

    // Pestanas centradas en la barra superior
    nav_hbox = new HBoxContainer("PMNavHBox");
    nav_hbox->set_separation(10.0f);
    nav_hbox->set_alignment(BoxContainer::AlignmentMode::Center);
    header_hbox->add_child(nav_hbox);

    btn_tab_projects = new Button("BtnTabProjects");
    btn_tab_projects->set_text("Proyectos");
    btn_tab_projects->set_custom_minimum_size(Vector2(130.0f, 34.0f));
    _apply_button_theme(btn_tab_projects, true, false);
    nav_hbox->add_child(btn_tab_projects);

    btn_tab_assets = new Button("BtnTabAssets");
    btn_tab_assets->set_text("Recursos");
    btn_tab_assets->set_custom_minimum_size(Vector2(130.0f, 34.0f));
    _apply_button_theme(btn_tab_assets, false, false);
    nav_hbox->add_child(btn_tab_assets);

    btn_settings = new Button("BtnSettings");
    btn_settings->set_text("Configuracion");
    btn_settings->set_custom_minimum_size(Vector2(142.0f, 34.0f));
    _apply_button_theme(btn_settings, false, false);
    header_hbox->add_child(btn_settings);

    /*barra de herramientas*/

    toolbar_hbox = new HBoxContainer("PMToolbarHBox");
    toolbar_hbox->set_separation(8.0f);
    main_vbox->add_child(toolbar_hbox);

    btn_create = new Button("BtnCreate");
    btn_create->set_text("+ Crear");
    btn_create->set_custom_minimum_size(Vector2(98.0f, 34.0f));
    _apply_button_theme(btn_create, false, true);
    toolbar_hbox->add_child(btn_create);

    btn_import = new Button("BtnImport");
    btn_import->set_text("Importar");
    btn_import->set_custom_minimum_size(Vector2(102.0f, 34.0f));
    _apply_button_theme(btn_import, false, false);
    toolbar_hbox->add_child(btn_import);

    btn_scan = new Button("BtnScan");
    btn_scan->set_text("Escanear");
    btn_scan->set_custom_minimum_size(Vector2(102.0f, 34.0f));
    _apply_button_theme(btn_scan, false, false);
    toolbar_hbox->add_child(btn_scan);

    search_input = new LineEdit("SearchProjects");
    search_input->set_placeholder_text("Filtrar proyectos...");
    search_input->set_style_normal(EditorTheme::input_normal());
    search_input->set_style_focus(EditorTheme::input_focus());
    search_input->set_style_read_only(EditorTheme::input_read_only());
    toolbar_hbox->add_child(search_input);

    sort_label = new Label("SortLabel");
    sort_label->set_text("Ordenar:");
    sort_label->set_font(FontResource::get_default_font(14));
    sort_label->set_font_color(EditorTheme::TEXT_SECONDARY);
    sort_label->set_vertical_alignment(Label::VALIGN_CENTER);
    sort_label->set_custom_minimum_size(Vector2(68.0f, 34.0f));
    toolbar_hbox->add_child(sort_label);

    sort_option = new OptionButton("SortOption");
    sort_option->set_custom_minimum_size(Vector2(210.0f, 34.0f));
    _apply_button_theme(sort_option, false, false);
    sort_option->add_item("Ultimo editado");
    sort_option->add_item("Nombre");
    sort_option->add_item("Ruta");
    toolbar_hbox->add_child(sort_option);

    /*cuerpo central: lista de proyectos + barra lateral derecha*/

    body_hbox = new HBoxContainer("PMBodyHBox");
    body_hbox->set_separation(12.0f);
    main_vbox->add_child(body_hbox);

    list_panel = new PanelContainer("ProjectListPanel");
    list_panel->set_panel_style(EditorTheme::make_flat(EditorTheme::BG_DARKEST, EditorTheme::BORDER_MUTED, 1.0f, 12.0f));
    body_hbox->add_child(list_panel);

    list_scroll = new ScrollContainer("ProjectListScroll");
    list_scroll->set_horizontal_scroll_mode(ScrollContainer::ScrollMode::Disabled);
    list_panel->add_child(list_scroll);

    list_vbox = new VBoxContainer("ProjectListVBox");
    list_vbox->set_separation(8.0f);
    list_scroll->add_child(list_vbox);

    empty_center = new CenterContainer("EmptyListCenter");
    list_panel->add_child(empty_center);

    empty_vbox = new VBoxContainer("EmptyListVBox");
    empty_vbox->set_separation(10.0f);
    empty_vbox->set_alignment(BoxContainer::AlignmentMode::Center);
    empty_center->add_child(empty_vbox);

    empty_title = new Label("EmptyListTitle");
    empty_title->set_text("No hay proyectos disponibles");
    empty_title->set_font(FontResource::get_default_font(20));
    empty_title->set_font_color(EditorTheme::TEXT_MAIN);
    empty_title->set_horizontal_alignment(Label::ALIGN_CENTER);
    empty_title->set_custom_minimum_size(Vector2(480.0f, 30.0f));
    empty_vbox->add_child(empty_title);

    empty_subtitle = new Label("EmptyListSubtitle");
    empty_subtitle->set_text("Usa Crear, Importar o Escanear para agregar proyectos (.pzl).");
    empty_subtitle->set_font(FontResource::get_default_font(14));
    empty_subtitle->set_font_color(EditorTheme::TEXT_SECONDARY);
    empty_subtitle->set_horizontal_alignment(Label::ALIGN_CENTER);
    empty_subtitle->set_custom_minimum_size(Vector2(480.0f, 24.0f));
    empty_vbox->add_child(empty_subtitle);

    // Barra lateral derecha de acciones sobre el proyecto seleccionado
    side_panel = new PanelContainer("SideActionsPanel");
    side_panel->set_panel_style(EditorTheme::make_flat(EditorTheme::BG_DARK, EditorTheme::BORDER_SUBTLE, 1.0f, 10.0f));
    body_hbox->add_child(side_panel);

    side_vbox = new VBoxContainer("SideActionsVBox");
    side_vbox->set_separation(8.0f);
    side_panel->add_child(side_vbox);

    btn_edit = new Button("BtnEdit");
    btn_edit->set_text("Editar");
    btn_edit->set_custom_minimum_size(Vector2(200.0f, 36.0f));
    _apply_button_theme(btn_edit, true, false);
    side_vbox->add_child(btn_edit);

    btn_run = new Button("BtnRun");
    btn_run->set_text("Ejecutar");
    btn_run->set_custom_minimum_size(Vector2(200.0f, 36.0f));
    _apply_button_theme(btn_run, false, true);
    side_vbox->add_child(btn_run);

    HSeparator* side_sep = new HSeparator("SideSep");
    side_sep->set_color(EditorTheme::BORDER_SUBTLE);
    side_sep->set_custom_minimum_size(Vector2(200.0f, 10.0f));
    side_vbox->add_child(side_sep);

    btn_rename = new Button("BtnRename");
    btn_rename->set_text("Renombrar");
    btn_rename->set_custom_minimum_size(Vector2(200.0f, 34.0f));
    _apply_button_theme(btn_rename, false, false);
    side_vbox->add_child(btn_rename);

    btn_duplicate = new Button("BtnDuplicate");
    btn_duplicate->set_text("Duplicar");
    btn_duplicate->set_custom_minimum_size(Vector2(200.0f, 34.0f));
    _apply_button_theme(btn_duplicate, false, false);
    side_vbox->add_child(btn_duplicate);

    btn_tags = new Button("BtnTags");
    btn_tags->set_text("Administrar Etiquetas");
    btn_tags->set_custom_minimum_size(Vector2(200.0f, 34.0f));
    _apply_button_theme(btn_tags, false, false);
    side_vbox->add_child(btn_tags);

    btn_remove = new Button("BtnRemove");
    btn_remove->set_text("Eliminar");
    btn_remove->set_custom_minimum_size(Vector2(200.0f, 34.0f));
    _apply_button_theme(btn_remove, false, false);
    side_vbox->add_child(btn_remove);

    btn_remove_missing = new Button("BtnRemoveMissing");
    btn_remove_missing->set_text("Eliminar Faltantes");
    btn_remove_missing->set_custom_minimum_size(Vector2(200.0f, 34.0f));
    _apply_button_theme(btn_remove_missing, false, false);
    side_vbox->add_child(btn_remove_missing);

    /*pie de estado y version*/

    footer_hbox = new HBoxContainer("PMFooterHBox");
    footer_hbox->set_separation(12.0f);
    main_vbox->add_child(footer_hbox);

    footer_status = new Label("PMFooterStatus");
    footer_status->set_text("Listo.");
    footer_status->set_font(FontResource::get_default_font(13));
    footer_status->set_font_color(EditorTheme::TEXT_SECONDARY);
    footer_hbox->add_child(footer_status);

    footer_version = new Label("PMFooterVersion");
    footer_version->set_text("Puzzle Engine v0.1.0-dev");
    footer_version->set_font(FontResource::get_default_font(13));
    footer_version->set_font_color(EditorTheme::DETAIL_YELLOW);
    footer_version->set_horizontal_alignment(Label::ALIGN_RIGHT);
    footer_hbox->add_child(footer_version);

    /*eventos*/

    btn_tab_projects->set_on_pressed([this]() {
        _set_status("Vista activa: Proyectos locales.", EditorTheme::ACCENT_LIGHT);
    });
    btn_tab_assets->set_on_pressed([this]() {
        _set_status("Vista conceptual: Biblioteca de recursos.", EditorTheme::DETAIL_YELLOW);
    });
    btn_settings->set_on_pressed([this]() {
        _open_settings_dialog();
    });

    btn_create->set_on_pressed([this]() { _open_create_dialog(); });
    btn_import->set_on_pressed([this]() { _open_import_dialog(); });
    btn_scan->set_on_pressed([this]()   { _open_scan_dialog(); });

    search_input->connect("text_changed", [this](const std::vector<Variant>&) {
        _rebuild_project_list();
    });

    sort_option->set_on_item_selected([this](int p_idx) {
        if (p_idx == 1)      current_sort = ProjectRegistry::SortMode::Name;
        else if (p_idx == 2) current_sort = ProjectRegistry::SortMode::Path;
        else                 current_sort = ProjectRegistry::SortMode::LastEdited;
        _rebuild_project_list();
    });

    btn_edit->set_on_pressed([this]() { _open_selected_project(); });

    btn_run->set_on_pressed([this]() {
        if (selected_project_path.empty()) return;
        _set_status("Ejecucion directa pendiente del runtime del editor: " + selected_project_path, EditorTheme::DETAIL_GREEN);
    });

    btn_rename->set_on_pressed([this]() {
        if (selected_project_path.empty()) return;
        _set_status("Renombrado disponible proximamente en el dialogo de edicion.", EditorTheme::TEXT_SECONDARY);
    });

    btn_duplicate->set_on_pressed([this]() {
        if (selected_project_path.empty()) return;
        _set_status("Duplicacion disponible proximamente en el dialogo de destino.", EditorTheme::TEXT_SECONDARY);
    });

    btn_tags->set_on_pressed([this]() {
        if (selected_project_path.empty()) return;
        _set_status("Editor de etiquetas disponible proximamente.", EditorTheme::DETAIL_YELLOW);
    });

    btn_remove->set_on_pressed([this]() { _open_remove_confirm_dialog(); });
    btn_remove_missing->set_on_pressed([this]() { _open_remove_missing_confirm_dialog(); });

    // Carga el registro persistente de proyectos y construye la lista inicial
    ProjectRegistry::get().load();
    _update_responsive_layout();
    _rebuild_project_list();
}

ProjectManager::~ProjectManager() {
    _close_secondary_dialogs();
}

void ProjectManager::refresh_projects() {
    // Recarga el registro desde disco y reconstruye la lista al volver desde el editor
    ProjectRegistry::get().load();
    _rebuild_project_list();
    _set_status("Lista de proyectos actualizada.", EditorTheme::TEXT_SECONDARY);
}

/*layout adaptable*/

void ProjectManager::_update_responsive_layout() {
    // Sincroniza el tamano con el contenedor padre cuando cambia el viewport
    if (Interface* parent_ui = Object::cast_to<Interface>(get_parent())) {
        Vector2 parent_sz = parent_ui->get_size();
        if (parent_sz.x > 1.0f && parent_sz.y > 1.0f && get_size() != parent_sz) {
            set_size(parent_sz);
        }
    }

    Vector2 sz = get_size();
    if (sz.x <= 1.0f || sz.y <= 1.0f || sz == last_layout_size) return;
    last_layout_size = sz;

    constexpr float MARGIN_X  = 36.0f;
    constexpr float MARGIN_Y  = 26.0f;
    constexpr float HEADER_H  = 38.0f;
    constexpr float TOOLBAR_H = 36.0f;
    constexpr float FOOTER_H  = 24.0f;
    constexpr float V_SEPS    = 36.0f;
    constexpr float SIDE_W    = 220.0f;

    float content_w = std::floor(std::max(640.0f, sz.x - MARGIN_X));
    float content_h = std::floor(std::max(360.0f, sz.y - MARGIN_Y));
    float body_h    = std::floor(std::max(220.0f, content_h - HEADER_H - TOOLBAR_H - FOOTER_H - V_SEPS));

    root_margin->set_size(sz);
    main_vbox->set_size(Vector2(content_w, content_h));

    // Barra superior: marca a la izquierda, pestanas centradas y configuracion a la derecha
    header_hbox->set_custom_minimum_size(Vector2(content_w, HEADER_H));
    header_hbox->set_size(Vector2(content_w, HEADER_H));
    float brand_w = 240.0f;
    float settings_w = 142.0f;
    float nav_w = std::floor(std::max(270.0f, content_w - brand_w - settings_w - 32.0f));
    brand_hbox->set_custom_minimum_size(Vector2(brand_w, 36.0f));
    brand_hbox->set_size(Vector2(brand_w, 36.0f));
    nav_hbox->set_custom_minimum_size(Vector2(nav_w, 36.0f));
    nav_hbox->set_size(Vector2(nav_w, 36.0f));

    // Barra de herramientas: el buscador absorbe el ancho restante disponible
    toolbar_hbox->set_custom_minimum_size(Vector2(content_w, TOOLBAR_H));
    toolbar_hbox->set_size(Vector2(content_w, TOOLBAR_H));
    float fixed_toolbar_w = 98.0f + 102.0f + 102.0f + 68.0f + 210.0f + (8.0f * 5.0f);
    float search_w = std::floor(std::max(160.0f, content_w - fixed_toolbar_w));
    search_input->set_custom_minimum_size(Vector2(search_w, 34.0f));
    search_input->set_size(Vector2(search_w, 34.0f));

    // Cuerpo central: lista expansiva a la izquierda y barra lateral fija a la derecha
    body_hbox->set_custom_minimum_size(Vector2(content_w, body_h));
    body_hbox->set_size(Vector2(content_w, body_h));
    float list_w = std::floor(std::max(360.0f, content_w - SIDE_W - 12.0f));
    list_panel->set_custom_minimum_size(Vector2(list_w, body_h));
    list_panel->set_size(Vector2(list_w, body_h));

    Vector2 inner_list_sz(std::max(200.0f, list_w - 24.0f), std::max(120.0f, body_h - 24.0f));
    list_scroll->set_custom_minimum_size(inner_list_sz);
    list_scroll->set_size(inner_list_sz);
    empty_center->set_custom_minimum_size(inner_list_sz);
    empty_center->set_size(inner_list_sz);

    // Reajusta el ancho de todas las tarjetas visibles al nuevo ancho del panel
    float card_w = std::floor(std::max(260.0f, inner_list_sz.x - 12.0f));
    for (ProjectItem* item : project_items) {
        if (item) {
            item->set_custom_minimum_size(Vector2(card_w, 76.0f));
            item->set_size(Vector2(card_w, 76.0f));
        }
    }

    side_panel->set_custom_minimum_size(Vector2(SIDE_W, body_h));
    side_panel->set_size(Vector2(SIDE_W, body_h));

    // Pie de estado y version alineada al borde derecho
    footer_hbox->set_custom_minimum_size(Vector2(content_w, FOOTER_H));
    footer_hbox->set_size(Vector2(content_w, FOOTER_H));
    float version_w = 220.0f;
    float status_w  = std::floor(std::max(200.0f, content_w - version_w - 12.0f));
    footer_status->set_custom_minimum_size(Vector2(status_w, 22.0f));
    footer_status->set_size(Vector2(status_w, 22.0f));
    footer_version->set_custom_minimum_size(Vector2(version_w, 22.0f));
    footer_version->set_size(Vector2(version_w, 22.0f));

    queue_redraw();
}

/*gestion de lista y seleccion*/

void ProjectManager::_clear_project_items() {
    project_items.clear();
    if (!list_vbox) return;

    while (list_vbox->get_child_count() > 0) {
        Node* child = list_vbox->get_child(list_vbox->get_child_count() - 1);
        list_vbox->remove_child(child);
        delete child;
    }
}

void ProjectManager::_rebuild_project_list() {
    _clear_project_items();

    String filter_text = search_input ? search_input->get_text() : "";
    std::vector<ProjectRecord> results = ProjectRegistry::get().query(filter_text, current_sort);

    bool is_empty = results.empty();
    empty_center->set_visible(is_empty);
    list_scroll->set_visible(!is_empty);

    if (is_empty) {
        if (!filter_text.empty()) {
            empty_title->set_text("Sin coincidencias para \"" + filter_text + "\"");
            empty_subtitle->set_text("Prueba con otro termino o limpia el filtro de busqueda.");
        } else {
            empty_title->set_text("No hay proyectos disponibles");
            empty_subtitle->set_text("Usa Crear, Importar o Escanear para agregar proyectos (.pzl).");
        }
        selected_project_path.clear();
        _update_action_buttons();
        return;
    }

    float card_w = std::floor(std::max(260.0f, list_scroll->get_size().x - 12.0f));
    bool selection_still_visible = false;

    for (const auto& rec : results) {
        ProjectItem* item = new ProjectItem("ProjectItem_" + rec.name);
        item->set_record(rec);
        item->set_custom_minimum_size(Vector2(card_w, 76.0f));
        item->set_size(Vector2(card_w, 76.0f));

        if (rec.path == selected_project_path) {
            item->set_selected(true);
            selection_still_visible = true;
        }

        item->set_on_selected([this](const String& p_path) {
            _select_project(p_path);
        });
        item->set_on_activated([this](const String& p_path) {
            _select_project(p_path);
            _open_selected_project();
        });
        item->set_on_favorite_toggled([this](const String& p_path, bool p_fav) {
            ProjectRegistry::get().set_favorite(p_path, p_fav);
            _rebuild_project_list();
        });

        list_vbox->add_child(item);
        project_items.push_back(item);
    }

    if (!selection_still_visible) {
        selected_project_path.clear();
    }

    if (list_vbox) {
        list_vbox->queue_sort();
    }
    if (list_scroll) {
        list_scroll->queue_sort();
    }

    _update_action_buttons();
    queue_redraw();
}

void ProjectManager::_select_project(const String& p_pzl_path) {
    selected_project_path = p_pzl_path;
    for (ProjectItem* item : project_items) {
        if (item) {
            item->set_selected(item->get_project_path() == selected_project_path);
        }
    }
    _update_action_buttons();

    if (const ProjectRecord* rec = ProjectRegistry::get().find_project(selected_project_path)) {
        _set_status("Seleccionado: " + rec->name + " (" + rec->dir + ")", EditorTheme::TEXT_SECONDARY);
    }
}

void ProjectManager::_update_action_buttons() {
    const ProjectRecord* rec = selected_project_path.empty()
        ? nullptr
        : ProjectRegistry::get().find_project(selected_project_path);

    bool has_sel = (rec != nullptr);
    bool valid_on_disk = (rec != nullptr && !rec->missing);

    btn_edit->set_disabled(!valid_on_disk);
    btn_run->set_disabled(!valid_on_disk);
    btn_rename->set_disabled(!valid_on_disk);
    btn_duplicate->set_disabled(!valid_on_disk);
    btn_tags->set_disabled(!has_sel);
    btn_remove->set_disabled(!has_sel);
}

void ProjectManager::_open_selected_project() {
    if (selected_project_path.empty()) return;

    ProjectSettings& settings = ProjectSettings::get();
    if (!settings.load_from_file(selected_project_path)) {
        _set_status("No se pudo abrir el proyecto: " + settings.get_last_error(), EditorTheme::DETAIL_RED);
        return;
    }

    // Cierra ventanas secundarias activas antes de ceder el control a EditorWorkspace
    _close_secondary_dialogs();
    ProjectRegistry::get().touch_project(selected_project_path);
    _set_status("Abriendo editor: " + settings.get_project_name(), EditorTheme::ACCENT_LIGHT);

    emit_signal("project_opened");
    if (on_project_opened_cb) {
        on_project_opened_cb(selected_project_path);
    }
}

/*dialogos de exploracion, creacion y confirmacion*/

void ProjectManager::_close_secondary_dialogs() {
    if (active_file_dialog) {
        RenderingGlobal::get().destroy_window(active_file_dialog);
        active_file_dialog.reset();
    }
    if (active_create_dialog) {
        RenderingGlobal::get().destroy_window(active_create_dialog);
        active_create_dialog.reset();
    }
    if (active_accept_dialog) {
        RenderingGlobal::get().destroy_window(active_accept_dialog);
        active_accept_dialog.reset();
    }
    if (active_settings_dialog) {
        RenderingGlobal::get().destroy_window(active_settings_dialog);
        active_settings_dialog.reset();
    }
}

void ProjectManager::_open_settings_dialog() {
    _close_secondary_dialogs();

    // abre la ventana de configuracion del editor desde el gestor de proyectos
    active_settings_dialog = std::make_shared<SettingsDialog>();
    active_settings_dialog->set_on_saved([this]() {
        _set_status("Configuracion del editor guardada.", EditorTheme::DETAIL_GREEN);
    });

    if (active_settings_dialog->popup(EditorSettings::get().build_schema(), Size2i(820, 560), Point2i(220, 120))) {
        RenderingGlobal::get().register_window(active_settings_dialog);
    } else {
        active_settings_dialog.reset();
    }
}

void ProjectManager::_open_create_dialog() {
    _close_secondary_dialogs();

    active_create_dialog = std::make_shared<CreateProjectDialog>();
    active_create_dialog->set_on_project_created([this](const String& p_pzl_path) {
        selected_project_path = p_pzl_path;
        _rebuild_project_list();
        _set_status("Proyecto creado correctamente: " + p_pzl_path, EditorTheme::DETAIL_GREEN);
    });
    active_create_dialog->set_on_canceled([this]() {
        _set_status("Creacion de proyecto cancelada.", EditorTheme::TEXT_SECONDARY);
    });

    if (active_create_dialog->popup(Size2i(620, 400), Point2i(260, 200))) {
        active_create_dialog->set_title_bar_gradient(EditorTheme::SURFACE_HOVER, EditorTheme::BG_DARKEST, true);
        active_create_dialog->set_title_bar_border_color(EditorTheme::BORDER_SUBTLE);
        active_create_dialog->set_title_bar_text_color(EditorTheme::TEXT_MAIN);
        active_create_dialog->set_title_bar_button_hover_color(EditorTheme::SURFACE_ACTIVE);
        RenderingGlobal::get().register_window(active_create_dialog);
    }
}

void ProjectManager::_open_import_dialog() {
    _close_secondary_dialogs();

    active_file_dialog = std::make_shared<FileDialog>();
    active_file_dialog->set_access(FileDialog::Access::Filesystem);
    active_file_dialog->set_file_mode(FileDialog::FileMode::OpenFile);
    active_file_dialog->clear_filters();
    active_file_dialog->add_filter("*.pzl", "Puzzle Project (*.pzl)");
    active_file_dialog->add_filter("*.*", "All Files (*.*)");
    active_file_dialog->set_on_file_selected([this](const String& p_file) {
        if (ProjectRegistry::get().register_project(p_file)) {
            selected_project_path = p_file;
            _rebuild_project_list();
            _set_status("Proyecto importado: " + p_file, EditorTheme::ACCENT_LIGHT);
        } else {
            _set_status("No se pudo importar el archivo seleccionado.", EditorTheme::DETAIL_RED);
        }
    });
    active_file_dialog->set_on_canceled([this]() {
        _set_status("Importacion cancelada.", EditorTheme::TEXT_SECONDARY);
    });

    if (active_file_dialog->popup(Size2i(900, 560), Point2i(200, 120))) {
        // Aplica el degradado de barra de titulo del editor directamente a la ventana creada
        active_file_dialog->set_title("Importar proyecto (.pzl)");
        active_file_dialog->set_title_bar_gradient(EditorTheme::SURFACE_HOVER, EditorTheme::BG_DARKEST, true);
        active_file_dialog->set_title_bar_border_color(EditorTheme::BORDER_SUBTLE);
        active_file_dialog->set_title_bar_text_color(EditorTheme::TEXT_MAIN);
        active_file_dialog->set_title_bar_button_hover_color(EditorTheme::SURFACE_ACTIVE);
        RenderingGlobal::get().register_window(active_file_dialog);
    }
}

void ProjectManager::_open_scan_dialog() {
    _close_secondary_dialogs();

    active_file_dialog = std::make_shared<FileDialog>();
    active_file_dialog->set_access(FileDialog::Access::Filesystem);
    active_file_dialog->set_file_mode(FileDialog::FileMode::OpenDir);
    active_file_dialog->set_on_dir_selected([this](const String& p_dir) {
        size_t found = ProjectRegistry::get().scan_directory(p_dir);
        _rebuild_project_list();
        if (found > 0) {
            _set_status("Escaneo completado: " + std::to_string(found) + " proyecto(s) agregado(s).", EditorTheme::DETAIL_GREEN);
        } else {
            _set_status("Escaneo completado: no se encontraron proyectos nuevos en " + p_dir, EditorTheme::DETAIL_YELLOW);
        }
    });
    active_file_dialog->set_on_canceled([this]() {
        _set_status("Escaneo cancelado.", EditorTheme::TEXT_SECONDARY);
    });

    if (active_file_dialog->popup(Size2i(900, 560), Point2i(200, 120))) {
        // Aplica el degradado de barra de titulo del editor directamente a la ventana creada
        active_file_dialog->set_title("Escanear carpeta en busca de proyectos");
        active_file_dialog->set_title_bar_gradient(EditorTheme::SURFACE_HOVER, EditorTheme::BG_DARKEST, true);
        active_file_dialog->set_title_bar_border_color(EditorTheme::BORDER_SUBTLE);
        active_file_dialog->set_title_bar_text_color(EditorTheme::TEXT_MAIN);
        active_file_dialog->set_title_bar_button_hover_color(EditorTheme::SURFACE_ACTIVE);
        RenderingGlobal::get().register_window(active_file_dialog);
    }
}

void ProjectManager::_open_remove_confirm_dialog() {
    if (selected_project_path.empty()) return;
    _close_secondary_dialogs();

    String target = selected_project_path;
    String display_name = target;
    if (const ProjectRecord* rec = ProjectRegistry::get().find_project(target)) {
        display_name = rec->name;
    }

    // Solicita confirmacion antes de quitar el proyecto del registro del editor
    active_accept_dialog = std::make_shared<AcceptDialog>();
    active_accept_dialog->set_dialog_title("Quitar proyecto de la lista");
    active_accept_dialog->set_dialog_text("Quitar \"" + display_name + "\" de la lista? Los archivos en disco se conservaran.");
    active_accept_dialog->set_ok_button_text("Quitar");
    active_accept_dialog->set_cancel_button_text("Cancelar");

    active_accept_dialog->set_on_confirmed([this, target]() {
        String err;
        if (ProjectBuilder::delete_project(target, false, err)) {
            if (selected_project_path == target) {
                selected_project_path.clear();
            }
            _rebuild_project_list();
            _set_status("Proyecto quitado de la lista (archivos conservados en disco).", EditorTheme::DETAIL_YELLOW);
        } else {
            _set_status("Error al quitar proyecto: " + err, EditorTheme::DETAIL_RED);
        }
    });

    active_accept_dialog->set_on_canceled([this]() {
        _set_status("Eliminacion cancelada.", EditorTheme::TEXT_SECONDARY);
    });

    if (active_accept_dialog->popup(Size2i(560, 170), Point2i(320, 260))) {
        active_accept_dialog->set_title_bar_gradient(EditorTheme::SURFACE_HOVER, EditorTheme::BG_DARKEST, true);
        active_accept_dialog->set_title_bar_border_color(EditorTheme::BORDER_SUBTLE);
        active_accept_dialog->set_title_bar_text_color(EditorTheme::TEXT_MAIN);
        active_accept_dialog->set_title_bar_button_hover_color(EditorTheme::SURFACE_ACTIVE);
        RenderingGlobal::get().register_window(active_accept_dialog);
    }
}

void ProjectManager::_open_remove_missing_confirm_dialog() {
    _close_secondary_dialogs();

    // Solicita confirmacion antes de limpiar todos los proyectos cuya ruta ya no existe
    active_accept_dialog = std::make_shared<AcceptDialog>();
    active_accept_dialog->set_dialog_title("Eliminar proyectos faltantes");
    active_accept_dialog->set_dialog_text("Quitar de la lista todos los proyectos cuyo archivo .pzl ya no existe en disco?");
    active_accept_dialog->set_ok_button_text("Limpiar");
    active_accept_dialog->set_cancel_button_text("Cancelar");

    active_accept_dialog->set_on_confirmed([this]() {
        size_t removed = ProjectRegistry::get().remove_missing();
        _rebuild_project_list();
        if (removed > 0) {
            _set_status("Se eliminaron " + std::to_string(removed) + " proyecto(s) faltante(s).", EditorTheme::DETAIL_YELLOW);
        } else {
            _set_status("No se encontraron proyectos faltantes.", EditorTheme::TEXT_SECONDARY);
        }
    });

    active_accept_dialog->set_on_canceled([this]() {
        _set_status("Limpieza de proyectos faltantes cancelada.", EditorTheme::TEXT_SECONDARY);
    });

    if (active_accept_dialog->popup(Size2i(580, 170), Point2i(310, 260))) {
        active_accept_dialog->set_title_bar_gradient(EditorTheme::SURFACE_HOVER, EditorTheme::BG_DARKEST, true);
        active_accept_dialog->set_title_bar_border_color(EditorTheme::BORDER_SUBTLE);
        active_accept_dialog->set_title_bar_text_color(EditorTheme::TEXT_MAIN);
        active_accept_dialog->set_title_bar_button_hover_color(EditorTheme::SURFACE_ACTIVE);
        RenderingGlobal::get().register_window(active_accept_dialog);
    }
}

/*utilidades internas*/

void ProjectManager::_apply_button_theme(Button* p_btn, bool p_accent, bool p_positive) {
    if (!p_btn) return;

    static Ref<StyleBox> pos_normal  = EditorTheme::make_flat(EditorTheme::DETAIL_GREEN_DIM, EditorTheme::DETAIL_GREEN, 1.0f, 6.0f);
    static Ref<StyleBox> pos_hover   = EditorTheme::make_flat(EditorTheme::DETAIL_GREEN_DIM.lightened(0.12f), EditorTheme::DETAIL_GREEN, 1.0f, 6.0f);
    static Ref<StyleBox> pos_pressed = EditorTheme::make_flat(EditorTheme::DETAIL_GREEN, EditorTheme::TEXT_MAIN, 1.0f, 6.0f);

    static Ref<StyleBox> acc_normal  = EditorTheme::make_flat(EditorTheme::ACCENT_DARK, EditorTheme::ACCENT_MID, 1.0f, 6.0f);
    static Ref<StyleBox> acc_hover   = EditorTheme::make_flat(EditorTheme::ACCENT_MID, EditorTheme::ACCENT_LIGHT, 1.0f, 6.0f);
    static Ref<StyleBox> acc_pressed = EditorTheme::make_flat(EditorTheme::ACCENT_LIGHT, EditorTheme::TEXT_MAIN, 1.0f, 6.0f);

    if (p_positive) {
        p_btn->set_style_normal(pos_normal);
        p_btn->set_style_hover(pos_hover);
        p_btn->set_style_pressed(pos_pressed);
    } else if (p_accent) {
        p_btn->set_style_normal(acc_normal);
        p_btn->set_style_hover(acc_hover);
        p_btn->set_style_pressed(acc_pressed);
    } else {
        p_btn->set_style_normal(EditorTheme::button_normal());
        p_btn->set_style_hover(EditorTheme::button_hover());
        p_btn->set_style_pressed(EditorTheme::button_pressed());
    }

    p_btn->set_style_disabled(EditorTheme::button_disabled());
    p_btn->set_style_focus(EditorTheme::button_focus());
}

void ProjectManager::_set_status(const String& p_msg, const Color& p_color) {
    if (!footer_status) return;
    footer_status->set_text(p_msg);
    footer_status->set_font_color(p_color);
}

/*procesamiento y render*/

/*procesamiento y render*/

void ProjectManager::_process(float p_delta) {
    Interface::_process(p_delta);
    _update_responsive_layout();

    // libera referencias locales cuando los dialogos secundarios hayan sido cerrados
    if (active_file_dialog && active_file_dialog->should_close()) {
        active_file_dialog.reset();
    }
    if (active_create_dialog && active_create_dialog->should_close()) {
        active_create_dialog.reset();
    }
    if (active_accept_dialog && active_accept_dialog->should_close()) {
        active_accept_dialog.reset();
    }
    if (active_settings_dialog && active_settings_dialog->should_close()) {
        active_settings_dialog.reset();
    }
}

void ProjectManager::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;
    p_geometry->draw_rect(get_global_rect(), EditorTheme::BG_DARK * get_global_modulate(), true);
}

/*registro de clase*/

void ProjectManager::_bind_methods() {
    ClassDB::add_signal<ProjectManager>("project_opened");
}