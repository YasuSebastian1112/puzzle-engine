// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include "globals/rendering_global/rendering_global.h"
#include <memory>

class PanelContainer;
class MarginContainer;
class CenterContainer;
class VBoxContainer;
class HBoxContainer;
class TextureRect;
class Label;
class LineEdit;
class Button;
class OptionButton;
class HSeparator;
class FileDialog;

class ProjectManager : public Interface {
    CLASS_TYPE(ProjectManager, Interface);

public:
    /*ciclo de vida*/
    ProjectManager(const String& p_name = "ProjectManager");
    virtual ~ProjectManager() override;

    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

private:
    /*layout principal*/
    MarginContainer* root_margin = nullptr;
    VBoxContainer* main_vbox = nullptr;

    /*barra superior*/
    HBoxContainer* header_hbox = nullptr;
    HBoxContainer* brand_hbox = nullptr;
    TextureRect* header_logo = nullptr;
    Label* header_brand = nullptr;
    HBoxContainer* nav_hbox = nullptr;
    Button* btn_tab_projects = nullptr;
    Button* btn_tab_assets = nullptr;
    Button* btn_settings = nullptr;

    /*barra de herramientas*/
    HBoxContainer* toolbar_hbox = nullptr;
    Button* btn_create = nullptr;
    Button* btn_import = nullptr;
    Button* btn_scan = nullptr;
    LineEdit* search_input = nullptr;
    Label* sort_label = nullptr;
    OptionButton* sort_option = nullptr;

    /*cuerpo central*/
    HBoxContainer* body_hbox = nullptr;
    PanelContainer* list_panel = nullptr;
    CenterContainer* empty_center = nullptr;
    VBoxContainer* empty_vbox = nullptr;
    Label* empty_title = nullptr;
    Label* empty_subtitle = nullptr;

    /*barra lateral de acciones*/
    PanelContainer* side_panel = nullptr;
    VBoxContainer* side_vbox = nullptr;
    Button* btn_edit = nullptr;
    Button* btn_run = nullptr;
    Button* btn_rename = nullptr;
    Button* btn_duplicate = nullptr;
    Button* btn_tags = nullptr;
    Button* btn_remove = nullptr;
    Button* btn_remove_missing = nullptr;

    /*pie de estado*/
    HBoxContainer* footer_hbox = nullptr;
    Label* footer_status = nullptr;
    Label* footer_version = nullptr;

    /*estado de layout y dialogo activo*/
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);
    std::shared_ptr<FileDialog> active_dialog;

    /*utilidades internas*/
    void _update_responsive_layout();
    void _apply_button_theme(Button* p_btn, bool p_accent = false, bool p_positive = false);
    void _set_status(const String& p_msg, const Color& p_color);
    void _open_create_dialog();
    void _open_import_dialog();
    void _open_scan_dialog();
};