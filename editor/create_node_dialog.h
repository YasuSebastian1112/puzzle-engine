// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "globals/rendering_global/window.h"
#include <functional>
#include <vector>

class MarginContainer;
class VBoxContainer;
class HBoxContainer;
class HSplitContainer;
class VSplitContainer;
class ScrollContainer;
class LineEdit;
class Button;
class Label;
class Tree;
class TreeItem;

class CreateNodeDialog : public Window {
    CLASS_TYPE(CreateNodeDialog, Window);

public:
    /*ciclo de vida*/
    CreateNodeDialog();
    virtual ~CreateNodeDialog() override;

    bool popup(const Size2i& p_size = Size2i(760, 520), const Point2i& p_pos = Point2i(220, 140));

    /*callbacks*/
    void set_on_node_selected(std::function<void(const String&)> p_cb) { on_node_selected_cb = std::move(p_cb); }
    void set_on_canceled(std::function<void()> p_cb)                   { on_canceled_cb = std::move(p_cb); }

    /*favoritos y recientes compartidos durante la sesion*/
    static void toggle_favorite(const String& p_class_name);
    static bool is_favorite(const String& p_class_name);
    static void push_recent(const String& p_class_name);

private:
    /*layout principal (raiz UI propiedad de la ventana)*/
    MarginContainer* root_margin = nullptr;
    VBoxContainer* root_vbox = nullptr;
    HSplitContainer* main_hsplit = nullptr;

    /*columna izquierda: favoritos y recientes*/
    VSplitContainer* left_vsplit = nullptr;
    VBoxContainer* fav_vbox = nullptr;
    ScrollContainer* fav_scroll = nullptr;
    VBoxContainer* fav_list_vbox = nullptr;

    VBoxContainer* recent_vbox = nullptr;
    ScrollContainer* recent_scroll = nullptr;
    VBoxContainer* recent_list_vbox = nullptr;

    /*columna derecha: buscador, arbol y cadena de herencia*/
    VBoxContainer* right_vbox = nullptr;
    HBoxContainer* search_hbox = nullptr;
    LineEdit* search_edit = nullptr;
    Button* btn_fav_toggle = nullptr;
    Tree* class_tree = nullptr;
    Label* lbl_inheritance = nullptr;

    /*barra inferior*/
    HBoxContainer* footer_hbox = nullptr;
    Button* btn_create = nullptr;
    Button* btn_cancel = nullptr;

    /*estado interno*/
    String selected_class;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);
    std::vector<String> owned_class_names; // Strings estables para TreeItem::set_metadata

    std::function<void(const String&)> on_node_selected_cb;
    std::function<void()> on_canceled_cb;

    static std::vector<String> s_favorites;
    static std::vector<String> s_recents;

    /*metodos internos*/
    void _build_ui();
    void _update_responsive_layout();
    void _rebuild_class_tree();
    void _rebuild_side_lists();
    void _select_class(const String& p_class_name);
    void _update_fav_button_state();
    void _confirm_selection();
    void _cancel_and_close();

    bool _inherits_from_node(const String& p_class_name) const;
    String _build_inheritance_chain(const String& p_class_name) const;
    static void _clear_box(VBoxContainer* p_box);
    static void _apply_flat_btn(Button* p_btn, bool p_accent = false);
};