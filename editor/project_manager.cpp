// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/project_manager.h"
#include "editor/editor_theme.h"
#include "classes/extra/file_dialog.h"
#include "classes/interface/panel_container.h"
#include "classes/interface/margin_container.h"
#include "classes/interface/center_container.h"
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

    // Pestanas conceptuales centradas en la barra superior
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

    /*cuerpo central: lista conceptual + barra lateral derecha*/

    body_hbox = new HBoxContainer("PMBodyHBox");
    body_hbox->set_separation(12.0f);
    main_vbox->add_child(body_hbox);

    // Area izquierda reservada para la lista de proyectos .pzl
    list_panel = new PanelContainer("ProjectListPanel");
    list_panel->set_panel_style(EditorTheme::make_flat(EditorTheme::BG_DARKEST, EditorTheme::BORDER_MUTED, 1.0f, 16.0f));
    body_hbox->add_child(list_panel);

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

    // Barra lateral derecha de acciones conceptuales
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
    footer_status->set_text("Listo. Sin proyectos cargados en el espacio de trabajo.");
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
        _set_status("Accion conceptual: Configuracion del editor.", EditorTheme::TEXT_SECONDARY);
    });

    btn_create->set_on_pressed([this]() { _open_create_dialog(); });
    btn_import->set_on_pressed([this]() { _open_import_dialog(); });
    btn_scan->set_on_pressed([this]()   { _open_scan_dialog(); });

    btn_edit->set_on_pressed([this]() {
        _set_status("Accion conceptual: Editar proyecto seleccionado.", EditorTheme::ACCENT_LIGHT);
    });
    btn_run->set_on_pressed([this]() {
        _set_status("Accion conceptual: Ejecutar proyecto seleccionado.", EditorTheme::DETAIL_GREEN);
    });
    btn_rename->set_on_pressed([this]() {
        _set_status("Accion conceptual: Renombrar proyecto.", EditorTheme::TEXT_SECONDARY);
    });
    btn_duplicate->set_on_pressed([this]() {
        _set_status("Accion conceptual: Duplicar proyecto.", EditorTheme::TEXT_SECONDARY);
    });
    btn_tags->set_on_pressed([this]() {
        _set_status("Accion conceptual: Administrar etiquetas.", EditorTheme::DETAIL_YELLOW);
    });
    btn_remove->set_on_pressed([this]() {
        _set_status("Accion conceptual: Eliminar proyecto de la lista.", EditorTheme::DETAIL_RED);
    });
    btn_remove_missing->set_on_pressed([this]() {
        _set_status("Accion conceptual: Limpiar proyectos faltantes.", EditorTheme::DETAIL_YELLOW);
    });

    _update_responsive_layout();
}

ProjectManager::~ProjectManager() {
    if (active_dialog) {
        RenderingGlobal::get().destroy_window(active_dialog);
        active_dialog.reset();
    }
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

    float content_w = std::max(640.0f, sz.x - MARGIN_X);
    float content_h = std::max(360.0f, sz.y - MARGIN_Y);
    float body_h    = std::max(220.0f, content_h - HEADER_H - TOOLBAR_H - FOOTER_H - V_SEPS);

    root_margin->set_size(sz);
    main_vbox->set_size(Vector2(content_w, content_h));

    // Barra superior: marca a la izquierda, pestanas centradas y configuracion a la derecha
    header_hbox->set_custom_minimum_size(Vector2(content_w, HEADER_H));
    header_hbox->set_size(Vector2(content_w, HEADER_H));
    float brand_w = 240.0f;
    float settings_w = 142.0f;
    float nav_w = std::max(270.0f, content_w - brand_w - settings_w - 32.0f);
    brand_hbox->set_custom_minimum_size(Vector2(brand_w, 36.0f));
    brand_hbox->set_size(Vector2(brand_w, 36.0f));
    nav_hbox->set_custom_minimum_size(Vector2(nav_w, 36.0f));
    nav_hbox->set_size(Vector2(nav_w, 36.0f));

    // Barra de herramientas: el buscador absorbe el ancho restante disponible
    toolbar_hbox->set_custom_minimum_size(Vector2(content_w, TOOLBAR_H));
    toolbar_hbox->set_size(Vector2(content_w, TOOLBAR_H));
    float fixed_toolbar_w = 98.0f + 102.0f + 102.0f + 68.0f + 210.0f + (8.0f * 5.0f);
    float search_w = std::max(160.0f, content_w - fixed_toolbar_w);
    search_input->set_custom_minimum_size(Vector2(search_w, 34.0f));
    search_input->set_size(Vector2(search_w, 34.0f));

    // Cuerpo central: lista expansiva a la izquierda y barra lateral fija a la derecha
    body_hbox->set_custom_minimum_size(Vector2(content_w, body_h));
    body_hbox->set_size(Vector2(content_w, body_h));
    float list_w = std::max(360.0f, content_w - SIDE_W - 12.0f);
    list_panel->set_custom_minimum_size(Vector2(list_w, body_h));
    list_panel->set_size(Vector2(list_w, body_h));
    Vector2 empty_sz(std::max(200.0f, list_w - 32.0f), std::max(120.0f, body_h - 32.0f));
    empty_center->set_custom_minimum_size(empty_sz);
    empty_center->set_size(empty_sz);
    side_panel->set_custom_minimum_size(Vector2(SIDE_W, body_h));
    side_panel->set_size(Vector2(SIDE_W, body_h));

    // Pie de estado y version alineada al borde derecho
    footer_hbox->set_custom_minimum_size(Vector2(content_w, FOOTER_H));
    footer_hbox->set_size(Vector2(content_w, FOOTER_H));
    float version_w = 220.0f;
    float status_w  = std::max(200.0f, content_w - version_w - 12.0f);
    footer_status->set_custom_minimum_size(Vector2(status_w, 22.0f));
    footer_status->set_size(Vector2(status_w, 22.0f));
    footer_version->set_custom_minimum_size(Vector2(version_w, 22.0f));
    footer_version->set_size(Vector2(version_w, 22.0f));

    queue_redraw();
}

/*dialogos de exploracion*/

void ProjectManager::_open_create_dialog() {
    if (active_dialog) {
        RenderingGlobal::get().destroy_window(active_dialog);
        active_dialog.reset();
    }

    active_dialog = std::make_shared<FileDialog>();
    active_dialog->set_access(FileDialog::Access::Filesystem);
    active_dialog->set_file_mode(FileDialog::FileMode::OpenDir);
    active_dialog->set_on_dir_selected([this](const String& p_dir) {
        _set_status("Carpeta seleccionada para nuevo proyecto: " + p_dir, EditorTheme::DETAIL_GREEN);
    });
    active_dialog->set_on_canceled([this]() {
        _set_status("Creacion de proyecto cancelada.", EditorTheme::TEXT_SECONDARY);
    });
    if (active_dialog->popup(Size2i(900, 560), Point2i(200, 120))) {
        active_dialog->set_title("Seleccionar carpeta para nuevo proyecto");
        RenderingGlobal::get().register_window(active_dialog);
    }
}

void ProjectManager::_open_import_dialog() {
    if (active_dialog) {
        RenderingGlobal::get().destroy_window(active_dialog);
        active_dialog.reset();
    }

    active_dialog = std::make_shared<FileDialog>();
    active_dialog->set_access(FileDialog::Access::Filesystem);
    active_dialog->set_file_mode(FileDialog::FileMode::OpenFile);
    active_dialog->clear_filters();
    active_dialog->add_filter("*.pzl", "Puzzle Project (*.pzl)");
    active_dialog->add_filter("*.*", "All Files (*.*)");
    active_dialog->set_on_file_selected([this](const String& p_file) {
        _set_status("Proyecto seleccionado para importar: " + p_file, EditorTheme::ACCENT_LIGHT);
    });
    active_dialog->set_on_canceled([this]() {
        _set_status("Importacion cancelada.", EditorTheme::TEXT_SECONDARY);
    });
    if (active_dialog->popup(Size2i(900, 560), Point2i(200, 120))) {
        active_dialog->set_title("Importar proyecto (.pzl)");
        RenderingGlobal::get().register_window(active_dialog);
    }
}

void ProjectManager::_open_scan_dialog() {
    if (active_dialog) {
        RenderingGlobal::get().destroy_window(active_dialog);
        active_dialog.reset();
    }

    active_dialog = std::make_shared<FileDialog>();
    active_dialog->set_access(FileDialog::Access::Filesystem);
    active_dialog->set_file_mode(FileDialog::FileMode::OpenDir);
    active_dialog->set_on_dir_selected([this](const String& p_dir) {
        _set_status("Carpeta seleccionada para escanear: " + p_dir, EditorTheme::DETAIL_YELLOW);
    });
    active_dialog->set_on_canceled([this]() {
        _set_status("Escaneo cancelado.", EditorTheme::TEXT_SECONDARY);
    });
    if (active_dialog->popup(Size2i(900, 560), Point2i(200, 120))) {
        active_dialog->set_title("Escanear carpeta en busca de proyectos");
        RenderingGlobal::get().register_window(active_dialog);
    }
}

/*utilidades internas*/

void ProjectManager::_apply_button_theme(Button* p_btn, bool p_accent, bool p_positive) {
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

void ProjectManager::_set_status(const String& p_msg, const Color& p_color) {
    if (!footer_status) return;
    footer_status->set_text(p_msg);
    footer_status->set_font_color(p_color);
}

/*procesamiento y render*/

void ProjectManager::_process(float p_delta) {
    Interface::_process(p_delta);
    _update_responsive_layout();

    // Libera la referencia local cuando el dialogo secundario haya sido cerrado
    if (active_dialog && active_dialog->should_close()) {
        active_dialog.reset();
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