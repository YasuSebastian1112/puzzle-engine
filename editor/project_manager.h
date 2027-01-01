// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include "globals/rendering_global/rendering_global.h"
#include "editor/project_registry.h"
#include <functional>
#include <memory>
#include <vector>

class PanelContainer;
class MarginContainer;
class CenterContainer;
class ScrollContainer;
class VBoxContainer;
class HBoxContainer;
class TextureRect;
class Label;
class LineEdit;
class Button;
class OptionButton;
class HSeparator;
class FileDialog;
class AcceptDialog;
class CreateProjectDialog;
class SettingsDialog;
class ProjectItem;

class ProjectManager : public Interface {
    CLASS_TYPE(ProjectManager, Interface);

public:
    /*ciclo de vida*/
    ProjectManager(const String& p_name = "ProjectManager");
    virtual ~ProjectManager() override;

    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*consultas y control*/
    const String& get_selected_project_path() const { return selected_project_path; }
    void refresh_projects();

    /*callbacks*/
    void set_on_project_opened(std::function<void(const String&)> p_cb) { on_project_opened_cb = std::move(p_cb); }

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
    ScrollContainer* list_scroll = nullptr;
    VBoxContainer* list_vbox = nullptr;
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

    /*estado de layout, seleccion y dialogos*/
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);
    ProjectRegistry::SortMode current_sort = ProjectRegistry::SortMode::LastEdited;
    String selected_project_path;
    std::vector<ProjectItem*> project_items;
    std::function<void(const String&)> on_project_opened_cb;

    std::shared_ptr<FileDialog> active_file_dialog;
    std::shared_ptr<CreateProjectDialog> active_create_dialog;
    std::shared_ptr<AcceptDialog> active_accept_dialog;
    std::shared_ptr<SettingsDialog> active_settings_dialog;

    /*utilidades internas*/
    void _update_responsive_layout();
    void _rebuild_project_list();
    void _clear_project_items();
    void _select_project(const String& p_pzl_path);
    void _update_action_buttons();
    void _open_selected_project();
    void _close_secondary_dialogs();

    void _apply_button_theme(Button* p_btn, bool p_accent = false, bool p_positive = false);
    void _set_status(const String& p_msg, const Color& p_color);

    void _open_create_dialog();
    void _open_settings_dialog();
    void _open_import_dialog();
    void _open_scan_dialog();
    void _open_remove_confirm_dialog();
    void _open_remove_missing_confirm_dialog();
};