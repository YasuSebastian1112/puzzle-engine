// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include <vector>

class Panel;
class PanelContainer;
class MarginContainer;
class VBoxContainer;
class HBoxContainer;
class TextureRect;
class Label;
class LineEdit;
class Button;

class ProjectManager : public Interface {
    CLASS_TYPE(ProjectManager, Interface);

public:
    ProjectManager(const String& p_name = "ProjectManager");
    virtual ~ProjectManager() override = default;

private:
    Panel* background = nullptr;
    MarginContainer* root_margin = nullptr;
    VBoxContainer* main_vbox = nullptr;

    // Barra superior
    PanelContainer* header_panel = nullptr;
    HBoxContainer* header_hbox = nullptr;
    TextureRect* header_logo = nullptr;
    Label* header_title = nullptr;
    Label* version_label = nullptr;

    // Barra de herramientas (busqueda + acciones)
    HBoxContainer* toolbar_hbox = nullptr;
    LineEdit* search_input = nullptr;
    Button* btn_new_project = nullptr;
    Button* btn_import = nullptr;
    Button* btn_open = nullptr;

    // Area central de proyectos
    PanelContainer* list_panel = nullptr;
    VBoxContainer* projects_vbox = nullptr;
    Label* footer_status = nullptr;

    std::vector<Button*> project_buttons;
    String selected_project = "";

    void _apply_button_theme(Button* p_btn, bool p_primary = false);
    void _add_dummy_project(const String& p_name, const String& p_path);
};