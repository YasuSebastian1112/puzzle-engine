// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "editor/docks/editor_dock.h"
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <unordered_set>
#include <vector>

class HBoxContainer;
class LineEdit;
class Button;
class Label;
class PopupMenu;
class AcceptDialog;
class Tree;
class TreeItem;

class FileSystemDock : public EditorDock {
    CLASS_TYPE(FileSystemDock, EditorDock);

public:
    /*ciclo de vida*/
    FileSystemDock(const String& p_title = "Sistema de Archivos");
    virtual ~FileSystemDock() override;

    virtual void _process(float p_delta) override;

    /*navegacion y control*/
    void set_root_dir(const String& p_abs_dir);
    void refresh();
    void navigate_to(const String& p_abs_dir);
    void navigate_up();
    void create_new_folder(const String& p_parent_dir = "");
    void begin_rename_selected();

    /*seleccion simple y multiple*/
    void set_multi_select_enabled(bool p_enabled);
    bool is_multi_select_enabled() const { return multi_select_enabled; }
    void clear_selection();

    const String& get_current_dir() const                  { return current_dir; }
    const String& get_selected_path() const                { return selected_path; }
    const std::vector<String>& get_selected_paths() const  { return selected_paths; }

    /*callbacks*/
    void set_on_file_selected(std::function<void(const String&)> p_cb)                       { on_file_selected_cb = std::move(p_cb); }
    void set_on_files_selected(std::function<void(const std::vector<String>&)> p_cb)         { on_files_selected_cb = std::move(p_cb); }
    void set_on_file_activated(std::function<void(const String&)> p_cb)                      { on_file_activated_cb = std::move(p_cb); }
    void set_on_new_script_requested(std::function<void(const String&)> p_cb) { on_new_script_requested_cb = std::move(p_cb); }

private:
    /*identificadores del menu contextual*/
    enum ContextAction : int64_t {
        CTX_OPEN = 1,
        CTX_SHOW_IN_EXPLORER,
        CTX_NEW_FOLDER,
        CTX_NEW_SCENE,
        CTX_NEW_SCRIPT,
        CTX_RENAME,
        CTX_DUPLICATE,
        CTX_DELETE,
        CTX_REFRESH
    };

    /*estructuras internas*/
    struct Entry {
        String name;
        String full_path;
        String res_path;
        String extension;
        bool is_dir = false;
    };

    /*nodos de interfaz*/
    HBoxContainer* nav_hbox = nullptr;
    Button* btn_up = nullptr;
    Button* btn_refresh = nullptr;
    Label* lbl_path = nullptr;

    LineEdit* filter_edit = nullptr;
    Tree* file_tree = nullptr;
    PopupMenu* context_menu = nullptr;
    std::shared_ptr<AcceptDialog> active_confirm_dialog;

    /*estado interno*/
    String root_dir;
    String current_dir;
    String selected_path;
    std::vector<String> selected_paths;
    bool multi_select_enabled = false;

    // almacena las entradas con punteros estables para TreeItem::set_metadata
    std::deque<Entry> owned_entries;
    std::unordered_set<String> expanded_dirs;

    String context_target_full_path;
    String context_target_res_path;
    bool context_target_is_dir = false;
    TreeItem* context_target_item = nullptr;

    String pending_rename_path;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);

    // estado de arrastre de archivos hacia ResourcePicker
    String pending_drag_path;
    Vector2 drag_start_pos = Vector2::ZERO;
    Vector2 last_drag_mouse_pos = Vector2::ZERO;
    bool tracking_drag = false;

    std::function<void(const String&)> on_file_selected_cb;
    std::function<void(const std::vector<String>&)> on_files_selected_cb;
    std::function<void(const String&)> on_file_activated_cb;
    std::function<void(const String&)> on_new_script_requested_cb;

    /*metodos internos*/
    void _build_ui();
    void _build_context_menu();
    void _open_context_menu(const Vector2& p_mouse_pos, TreeItem* p_item);
    void _on_context_action(int64_t p_id);

    void _rebuild_tree();
    void _populate_dir_recursive(const String& p_abs_dir, TreeItem* p_parent_item, const String& p_query);
    void _collect_expanded_state(TreeItem* p_item);
    TreeItem* _find_item_by_abs_path(TreeItem* p_item, const String& p_abs_path) const;

    void _start_inline_rename(TreeItem* p_item);
    void _commit_disk_rename(TreeItem* p_item, const String& p_new_name);
    void _duplicate_entry(const String& p_abs_path);
    void _request_delete_entry(const String& p_abs_path, const String& p_display_name);

    void _sync_selection_from_tree();
    void _update_responsive_layout();
    void _update_file_drag();

    String _get_target_dir_for_creation() const;
    String _to_res_path(const String& p_abs_path) const;
    bool _is_within_root(const String& p_abs_path) const;
    static bool _is_valid_filename(const String& p_name);
    static Color _get_file_tint(const String& p_ext);
};