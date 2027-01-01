// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "globals/rendering_global/window.h"
#include "core/config_schema.h"
#include <functional>
#include <memory>
#include <vector>

class Node;
class Interface;
class MarginContainer;
class VBoxContainer;
class HBoxContainer;
class HSplitContainer;
class ScrollContainer;
class Label;
class LineEdit;
class Button;
class FileDialog;

class SettingsDialog : public Window {
    CLASS_TYPE(SettingsDialog, Window);

public:
    /*ciclo de vida*/
    SettingsDialog();
    virtual ~SettingsDialog() override;

    // abre la ventana generando secciones y controles a partir del esquema indicado
    bool popup(
        ConfigSchema p_schema,
        const Size2i& p_size = Size2i(820, 560),
        const Point2i& p_pos = Point2i(220, 120)
    );

    void set_on_saved(std::function<void()> p_cb) { on_saved_cb = std::move(p_cb); }

private:
    /*estado interno*/
    ConfigSchema schema;
    String active_section;
    String search_query;
    bool ui_built = false;
    bool dirty = false;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);
    float last_split_offset = -1.0f;

    std::shared_ptr<FileDialog> path_dialog;
    std::function<void()> on_saved_cb;

    /*nodos de interfaz*/
    Interface* ui_root = nullptr;
    MarginContainer* root_margin = nullptr;
    VBoxContainer* main_vbox = nullptr;

    LineEdit* search_edit = nullptr;
    HSplitContainer* body_split = nullptr;

    ScrollContainer* sections_scroll = nullptr;
    VBoxContainer* sections_vbox = nullptr;

    ScrollContainer* fields_scroll = nullptr;
    VBoxContainer* fields_vbox = nullptr;

    HBoxContainer* footer_hbox = nullptr;
    Label* status_label = nullptr;
    Button* btn_save = nullptr;
    Button* btn_close = nullptr;

    /*metodos internos*/
    void _build_ui();
    bool _update_responsive_layout();
    void _rebuild_sections();
    void _rebuild_fields();
    void _open_path_picker(const SettingDef& p_def, LineEdit* p_target_edit);
    void _mark_dirty();
    void _save_and_notify();

    static void _clear_children(Node* p_parent);
    static void _apply_btn_style(Button* p_btn, bool p_accent = false);
    static Color _parse_color(const String& p_str);
    static String _format_color(const Color& p_col);
    static Vector2 _parse_vector2(const String& p_str);
};