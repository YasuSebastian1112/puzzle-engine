// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "editor/docks/editor_dock.h"
#include "editor/editor_commands.h"
#include <functional>
#include <memory>

class HBoxContainer;
class LineEdit;
class Button;
class Tree;
class TreeItem;
class CreateNodeDialog;

class SceneTreeDock : public EditorDock {
    CLASS_TYPE(SceneTreeDock, EditorDock);

public:
    /*ciclo de vida*/
    SceneTreeDock(const String& p_title = "Escena");
    virtual ~SceneTreeDock() override;

    virtual void _process(float p_delta) override;

    /*gestion de escena y nodos*/
    void new_empty_scene();
    bool load_scene(const String& p_res_path);
    bool save_scene();

    void open_create_node_dialog();
    void add_node_of_class(const String& p_class_name);
    void delete_selected_node();
    void delete_node(Node* p_node);

    void select_node(Node* p_node);
    void refresh_tree(bool p_mark_dirty = false);

    Node* get_scene_root() const             { return scene_root; }
    Node* get_selected_node() const          { return selected_node; }
    const String& get_scene_res_path() const { return current_scene_res_path; }
    bool is_scene_dirty() const              { return scene_dirty; }

    /*callbacks*/
    void set_on_node_selected(std::function<void(Node*)> p_cb) { on_node_selected_cb = std::move(p_cb); }
    void set_on_scene_modified(std::function<void()> p_cb)     { on_scene_modified_cb = std::move(p_cb); }

private:
    /*identificadores de botones rapidos por fila*/
    static constexpr int BTN_TOGGLE_VISIBLE = 1;
    static constexpr int BTN_TOGGLE_LOCK    = 2;
    static constexpr int BTN_DELETE_NODE    = 3;

    /*nodos de interfaz*/
    HBoxContainer* toolbar_hbox = nullptr;
    Button* btn_add = nullptr;
    Button* btn_delete = nullptr;
    Button* btn_save = nullptr;
    LineEdit* filter_edit = nullptr;
    Tree* scene_tree = nullptr;

    /*estado de la escena editada*/
    Node* scene_root = nullptr;
    Node* selected_node = nullptr;
    String current_scene_res_path;
    bool scene_dirty = false;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);

    EditorCommands commands;
    std::shared_ptr<CreateNodeDialog> active_create_dialog;

    std::function<void(Node*)> on_node_selected_cb;
    std::function<void()> on_scene_modified_cb;

    /*metodos internos*/
    void _build_ui();
    void _register_commands();
    void _update_responsive_layout();
    void _update_toolbar_state();
    void _rebuild_tree();
    void _populate_tree_recursive(Node* p_node, TreeItem* p_parent_item, const String& p_filter);
    void _on_tree_button_clicked(TreeItem* p_item, int p_btn_id);
    void _close_dialog();

    static String _make_unique_child_name(Node* p_parent, const String& p_base_name);
    static void _apply_toolbar_btn(Button* p_btn);
};