// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "editor/docks/editor_dock.h"
#include <functional>
#include <vector>

class HBoxContainer;
class VBoxContainer;
class ScrollContainer;
class LineEdit;
class Button;
class Label;

class FileSystemDock : public EditorDock {
    CLASS_TYPE(FileSystemDock, EditorDock);

public:
    /*ciclo de vida*/
    FileSystemDock(const String& p_title = "Sistema de Archivos");
    virtual ~FileSystemDock() override = default;

    virtual void _process(float p_delta) override;

    /*navegacion y control*/
    void set_root_dir(const String& p_abs_dir);
    void refresh();
    void navigate_to(const String& p_abs_dir);
    void navigate_up();

    const String& get_current_dir() const   { return current_dir; }
    const String& get_selected_path() const { return selected_path; }

    /*callbacks*/
    void set_on_file_selected(std::function<void(const String&)> p_cb)  { on_file_selected_cb = std::move(p_cb); }
    void set_on_file_activated(std::function<void(const String&)> p_cb) { on_file_activated_cb = std::move(p_cb); }

private:
    /*estructuras internas*/
    struct Entry {
        String name;
        String full_path;
        String res_path;
        String extension;
        bool is_dir = false;
    };

    // Vincula cada boton visible con su ruta virtual para seleccion y drag & drop
    struct VisibleRow {
        Button* button = nullptr;
        String res_path;
        bool is_dir = false;
    };

    /*nodos de interfaz*/
    HBoxContainer* nav_hbox = nullptr;
    Button* btn_up = nullptr;
    Button* btn_refresh = nullptr;
    Label* lbl_path = nullptr;

    LineEdit* filter_edit = nullptr;
    ScrollContainer* list_scroll = nullptr;
    VBoxContainer* list_vbox = nullptr;

    /*estado interno*/
    String root_dir;
    String current_dir;
    String selected_path;
    std::vector<Entry> entries;
    std::vector<VisibleRow> visible_rows;

    String last_clicked_path;
    float double_click_timer = 0.0f;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);

    // Estado de arrastre de archivos hacia ResourcePicker
    String pending_drag_path;
    Vector2 drag_start_pos = Vector2::ZERO;
    Vector2 last_drag_mouse_pos = Vector2::ZERO;
    bool tracking_drag = false;
    bool drag_started_this_press = false;

    std::function<void(const String&)> on_file_selected_cb;
    std::function<void(const String&)> on_file_activated_cb;

    /*metodos internos*/
    void _build_ui();
    void _update_responsive_layout();
    void _update_file_drag();
    void _scan_current_dir();
    void _rebuild_list();
    void _update_selection_visuals();
    void _clear_list();
    void _on_entry_clicked(const Entry& p_entry);

    String _to_res_path(const String& p_abs_path) const;
    bool _is_within_root(const String& p_abs_path) const;
    static Color _get_file_tint(const String& p_ext);
};