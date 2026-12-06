// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/project_manager.h"
#include "editor/editor_theme.h"
#include "classes/interface/panel.h"
#include "classes/interface/panel_container.h"
#include "classes/interface/margin_container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/texture_rect.h"
#include "classes/interface/label.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/button.h"
#include "classes/resources/font_resource.h"
#include "core/class_db.h"
#include <iostream>

ProjectManager::ProjectManager(const String& p_name) : Interface(p_name) {
    set_anchors_preset(LayoutPreset::FullRect);

    // Declaracion de elementos UI
    background      = new Panel("PMBackground");
    root_margin     = new MarginContainer("RootMargin");
    main_vbox       = new VBoxContainer("MainVBox");
    header_panel    = new PanelContainer("HeaderPanel");
    header_hbox     = new HBoxContainer("HeaderHBox");
    header_logo     = new TextureRect("HeaderLogo");
    header_title    = new Label("HeaderTitle");
    version_label   = new Label("VersionLabel");
    toolbar_hbox    = new HBoxContainer("ToolbarHBox");
    search_input    = new LineEdit("SearchProject");
    btn_new_project = new Button("BtnNewProject");
    btn_import      = new Button("BtnImport");
    btn_open        = new Button("BtnOpen");
    list_panel      = new PanelContainer("ProjectListPanel");
    projects_vbox   = new VBoxContainer("ProjectsVBox");
    footer_status   = new Label("FooterStatus");

    // 1. Fondo principal (#243238)
    background->set_anchors_preset(LayoutPreset::FullRect);
    background->set_panel_style(EditorTheme::make_flat(EditorTheme::BG_DARKEST));
    add_child(background);

    // 2. Margen general y columna principal
    root_margin->set_anchors_preset(LayoutPreset::FullRect);
    root_margin->set_margins(24.0f);
    add_child(root_margin);

    main_vbox->set_separation(16.0f);
    root_margin->add_child(main_vbox);

    // 3. Header superior
    header_panel->set_panel_style(
        EditorTheme::make_flat(EditorTheme::SURFACE, EditorTheme::BORDER_MUTED, 1.0f, 12.0f)
    );
    main_vbox->add_child(header_panel);

    header_hbox->set_separation(14.0f);
    header_panel->add_child(header_hbox);

    header_logo->set_texture(EditorTheme::load_engine_logo());
    header_logo->set_expand_mode(TextureRect::ExpandMode::IgnoreSize);
    header_logo->set_stretch_mode(TextureRect::StretchMode::KeepAspectCentered);
    header_logo->set_size(Vector2(36.0f, 36.0f));
    header_hbox->add_child(header_logo);

    header_title->set_text("Puzzle Engine - Proyectos");
    header_title->set_font(FontResource::get_default_font(22));
    header_title->set_font_color(EditorTheme::TEXT_MAIN);
    header_title->set_vertical_alignment(Label::VALIGN_CENTER);
    header_hbox->add_child(header_title);

    version_label->set_text("v0.1.0-dev");
    version_label->set_font(FontResource::get_default_font(13));
    version_label->set_font_color(EditorTheme::ACCENT_MID);
    version_label->set_vertical_alignment(Label::VALIGN_CENTER);
    header_hbox->add_child(version_label);

    // 4. Barra de busqueda y botones de accion
    toolbar_hbox->set_separation(10.0f);
    main_vbox->add_child(toolbar_hbox);

    search_input->set_placeholder_text("Filtrar proyectos...");
    search_input->set_size(Vector2(260.0f, 36.0f));
    search_input->set_style_normal(EditorTheme::make_flat(EditorTheme::BG_DARKEST, EditorTheme::BORDER_MUTED, 1.0f));
    search_input->set_style_focus(EditorTheme::make_flat(Color(0.0f, 0.0f, 0.0f, 0.0f), EditorTheme::ACCENT_LIGHT, 2.0f, 0.0f, false));
    toolbar_hbox->add_child(search_input);

    btn_new_project->set_text("+ Nuevo");
    _apply_button_theme(btn_new_project, true);
    toolbar_hbox->add_child(btn_new_project);

    btn_import->set_text("Importar");
    _apply_button_theme(btn_import, false);
    toolbar_hbox->add_child(btn_import);

    btn_open->set_text("Abrir");
    btn_open->set_disabled(true);
    _apply_button_theme(btn_open, true);
    toolbar_hbox->add_child(btn_open);

    // 5. Panel con lista conceptual de proyectos
    list_panel->set_panel_style(
        EditorTheme::make_flat(EditorTheme::SURFACE, EditorTheme::BORDER_MUTED, 1.0f, 14.0f)
    );
    main_vbox->add_child(list_panel);

    projects_vbox->set_separation(8.0f);
    list_panel->add_child(projects_vbox);

    _add_dummy_project("HellbunnyMark", "C:/Projects/HellbunnyMark");
    _add_dummy_project("Sandbox 2D", "C:/Projects/Sandbox2D");
    _add_dummy_project("UI Playground", "C:/Projects/UIPlayground");

    // 6. Estado inferior
    footer_status->set_text("Selecciona un proyecto para comenzar.");
    footer_status->set_font(FontResource::get_default_font(14));
    footer_status->set_font_color(EditorTheme::ACCENT_MID);
    main_vbox->add_child(footer_status);

    // Senales de botones
    btn_new_project->connect("pressed", [this](const std::vector<Variant>&) {
        footer_status->set_text("Accion conceptual: Crear nuevo proyecto...");
    });

    btn_import->connect("pressed", [this](const std::vector<Variant>&) {
        footer_status->set_text("Accion conceptual: Importar proyecto existente...");
    });

    btn_open->connect("pressed", [this](const std::vector<Variant>&) {
        if (!selected_project.empty()) {
            std::cout << "[Editor] Abriendo proyecto: " << selected_project.c_str() << "\n";
            emit_signal("project_opened");
        }
    });
}

void ProjectManager::_apply_button_theme(Button* p_btn, bool p_primary) {
    Color normal_bg = p_primary ? EditorTheme::BORDER_MUTED : EditorTheme::SURFACE;
    Color hover_bg  = p_primary ? EditorTheme::ACCENT_MID   : EditorTheme::BORDER_MUTED;
    Color press_bg  = EditorTheme::ACCENT_LIGHT;

    p_btn->set_style_normal(EditorTheme::make_flat(normal_bg, EditorTheme::BORDER_MUTED, 1.0f));
    p_btn->set_style_hover(EditorTheme::make_flat(hover_bg, EditorTheme::ACCENT_LIGHT, 1.0f));
    p_btn->set_style_pressed(EditorTheme::make_flat(press_bg, EditorTheme::TEXT_MAIN, 1.0f));
    p_btn->set_style_focus(EditorTheme::make_flat(Color(0.0f, 0.0f, 0.0f, 0.0f), EditorTheme::ACCENT_LIGHT, 2.0f, 0.0f, false));
    p_btn->set_style_focus(EditorTheme::make_flat(Color(0.0f, 0.0f, 0.0f, 0.0f), EditorTheme::ACCENT_LIGHT, 2.0f, 0.0f, false));
}

void ProjectManager::_add_dummy_project(const String& p_name, const String& p_path) {
    Button* item = new Button("ProjectItem");
    item->set_text(p_name + "   (" + p_path + ")");
    item->set_size(Vector2(520.0f, 46.0f));
    _apply_button_theme(item, false);

    item->connect("pressed", [this, p_name, p_path](const std::vector<Variant>&) {
        selected_project = p_name;
        btn_open->set_disabled(false);
        footer_status->set_text("Seleccionado: " + p_name + "  [" + p_path + "]");
    });

    projects_vbox->add_child(item);
    project_buttons.push_back(item);
}

void ProjectManager::_bind_methods() {
    ClassDB::add_signal<ProjectManager>("project_opened");
}