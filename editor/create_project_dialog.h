// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "globals/rendering_global/window.h"
#include <functional>
#include <memory>

class Interface;
class MarginContainer;
class VBoxContainer;
class HBoxContainer;
class Label;
class LineEdit;
class Button;
class FileDialog;

class CreateProjectDialog : public Window {
    CLASS_TYPE(CreateProjectDialog, Window);

public:
    /*ciclo de vida*/
    CreateProjectDialog();
    virtual ~CreateProjectDialog() override;

    bool popup(const Size2i& p_size = Size2i(620, 380), const Point2i& p_pos = Point2i(260, 160));

    /*callbacks*/
    void set_on_project_created(std::function<void(const String&)> p_cb) { on_created_cb = std::move(p_cb); }
    void set_on_canceled(std::function<void()> p_cb)                     { on_canceled_cb = std::move(p_cb); }

private:
    /*estado interno*/
    bool ui_built = false;
    bool create_subfolder = true;
    bool input_valid = false;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);

    std::shared_ptr<FileDialog> folder_dialog;
    std::function<void(const String&)> on_created_cb;
    std::function<void()> on_canceled_cb;

    /*nodos de interfaz*/
    Interface* ui_root = nullptr;
    MarginContainer* root_margin = nullptr;
    VBoxContainer* main_vbox = nullptr;

    Label* lbl_name = nullptr;
    LineEdit* name_edit = nullptr;

    Label* lbl_author = nullptr;
    LineEdit* author_edit = nullptr;

    Label* lbl_path = nullptr;
    HBoxContainer* path_hbox = nullptr;
    LineEdit* path_edit = nullptr;
    Button* btn_browse = nullptr;

    HBoxContainer* options_hbox = nullptr;
    Button* btn_toggle_subfolder = nullptr;

    Label* lbl_preview = nullptr;
    Label* lbl_validation = nullptr;

    HBoxContainer* actions_hbox = nullptr;
    Button* btn_create = nullptr;
    Button* btn_cancel = nullptr;

    /*metodos internos*/
    void _build_ui();
    bool _update_responsive_layout();
    void _validate_inputs();
    void _open_folder_picker();
    void _try_create_project();
    void _cancel();
    String _compute_target_dir() const;
    static void _apply_btn_style(Button* p_btn, bool p_positive = false);
};