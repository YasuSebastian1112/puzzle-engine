// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "editor/docks/editor_dock.h"
#include "editor/editor_commands.h"
#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

class HBoxContainer;
class VBoxContainer;
class LineEdit;
class Button;
class Label;
class Tree;
class TreeItem;
class PopupMenu;
class CreateNodeDialog;
class FileDialog;
class AcceptDialog;
class EditorUndoRedo;
class Scene;

class SceneTreeDock : public EditorDock {
    CLASS_TYPE(SceneTreeDock, EditorDock);

public:
    /*ciclo de vida*/
    SceneTreeDock(const String& p_title = "Escena");
    virtual ~SceneTreeDock() override;

    virtual void _process(float p_delta) override;

    /*gestion de escena y nodos*/
    void set_undo_redo(EditorUndoRedo* p_undo_redo) { undo_redo = p_undo_redo; }
    void set_shortcuts_enabled(bool p_enabled)      { shortcuts_enabled = p_enabled; }
    void set_scene_context(Node* p_root, Node* p_selected, const String& p_res_path, bool p_dirty);
    void new_empty_scene();
    bool load_scene(const String& p_res_path);
    bool save_scene();
    void open_save_scene_dialog();

    void open_create_node_dialog();
    void open_attach_script_dialog(Node* p_node = nullptr);
    void open_node_script(Node* p_node = nullptr);
    void detach_node_script(Node* p_node = nullptr);

    void add_node_of_class(const String& p_class_name);
    void duplicate_selected_node();
    void copy_selected_node();
    void paste_node();
    void delete_selected_node();
    void delete_node(Node* p_node);

    /*seleccion simple y multiple*/
    void set_multi_select_enabled(bool p_enabled);
    bool is_multi_select_enabled() const;
    void select_node(Node* p_node);
    void select_nodes(const std::vector<Node*>& p_nodes);
    void clear_selection();
    void refresh_tree(bool p_mark_dirty = false);

    Node* get_scene_root() const                         { return scene_root; }
    Node* get_selected_node() const                      { return selected_node; }
    const std::vector<Node*>& get_selected_nodes() const { return selected_nodes; }
    const String& get_scene_res_path() const             { return current_scene_res_path; }
    bool is_scene_dirty() const                          { return scene_dirty; }

    /*callbacks*/
    void set_on_node_selected(std::function<void(Node*)> p_cb)                      { on_node_selected_cb = std::move(p_cb); }
    void set_on_nodes_selected(std::function<void(const std::vector<Node*>&)> p_cb) { on_nodes_selected_cb = std::move(p_cb); }
    void set_on_scene_modified(std::function<void()> p_cb)                          { on_scene_modified_cb = std::move(p_cb); }
    void set_on_script_open_requested(std::function<void(const String&)> p_cb)      { on_script_open_requested_cb = std::move(p_cb); }

private:
    /*identificadores de botones rapidos por fila*/
    static constexpr int BTN_OPEN_SCRIPT    = 1;
    static constexpr int BTN_TOGGLE_VISIBLE = 2;
    static constexpr int BTN_TOGGLE_LOCK    = 3;
    static constexpr int BTN_DELETE_NODE    = 4;

    /*identificadores del menu contextual*/
    enum ContextAction : int64_t {
        CTX_ADD_CHILD = 1,
        CTX_ATTACH_SCRIPT,
        CTX_OPEN_SCRIPT,
        CTX_DETACH_SCRIPT,
        CTX_RENAME,
        CTX_DUPLICATE,
        CTX_COPY,
        CTX_PASTE,
        CTX_DELETE
    };

    /*nodos de interfaz*/
    HBoxContainer* toolbar_hbox = nullptr;
    Button* btn_add = nullptr;
    Button* btn_delete = nullptr;
    Button* btn_script = nullptr;
    Button* btn_save = nullptr;
    LineEdit* filter_edit = nullptr;
    Tree* scene_tree = nullptr;
    PopupMenu* context_menu = nullptr;

    // panel rapido visible cuando la escena esta vacia
    VBoxContainer* empty_root_box = nullptr;
    Label* lbl_empty_root = nullptr;
    Button* btn_root_2d = nullptr;
    Button* btn_root_ui = nullptr;
    Button* btn_root_other = nullptr;

    /*estado de la escena editada*/
    Node* scene_root = nullptr;
    Node* selected_node = nullptr;
    std::vector<Node*> selected_nodes;
    TreeItem* context_target_item = nullptr;
    String current_scene_res_path;
    bool scene_dirty = false;
    bool shortcuts_enabled = true;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);

    EditorCommands commands;
    EditorUndoRedo* undo_redo = nullptr;
    std::shared_ptr<CreateNodeDialog> active_create_dialog;
    std::shared_ptr<FileDialog> active_save_dialog;
    std::shared_ptr<FileDialog> active_script_dialog;
    std::shared_ptr<AcceptDialog> active_confirm_dialog;

    // portapapeles compartido de ramas de nodos entre pestanas
    static std::shared_ptr<Scene> s_node_clipboard;

    std::function<void(Node*)> on_node_selected_cb;
    std::function<void(const std::vector<Node*>&)> on_nodes_selected_cb;
    std::function<void()> on_scene_modified_cb;
    std::function<void(const String&)> on_script_open_requested_cb;

    /*metodos internos*/
    void _build_ui();
    void _build_context_menu();
    void _open_context_menu(TreeItem* p_item, const Vector2& p_mouse_pos);
    void _on_context_action(int64_t p_id);
    void _register_commands();
    void _update_responsive_layout();
    void _update_toolbar_state();
    void _update_empty_root_visibility();
    void _rebuild_tree();
    void _populate_tree_recursive(Node* p_node, TreeItem* p_parent_item, const String& p_filter);
    void _on_tree_button_clicked(TreeItem* p_item, int p_btn_id);

    bool _save_scene_to_res_path(const String& p_res_path);
    void _attach_script_file_to_node(Node* p_node, const String& p_res_path);
    void _delete_node_immediate(Node* p_node);
    void _show_info_dialog(const String& p_title, const String& p_message);
    void _close_dialogs();

    static String _extract_class_name_from_header(const String& p_abs_path, const String& p_fallback_stem);
    static String _to_snake_filename(const String& p_name);
    static bool _is_node_in_subtree(Node* p_root, Node* p_target);
    static size_t _count_descendants(Node* p_node);
    static String _make_unique_child_name(Node* p_parent, const String& p_base_name);
    static void _apply_toolbar_btn(Button* p_btn);
};