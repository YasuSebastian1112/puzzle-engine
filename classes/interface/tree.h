// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/texture.h"
#include <cstdint>
#include <functional>
#include <vector>

class Tree;

/*boton de accion embebido en una fila del arbol*/

struct TreeItemButton {
    int id = 0;
    Ref<Texture> icon;
    String label;
    Color modulate = Color(0.75f, 0.80f, 0.88f, 1.0f);
};

/*elemento de arbol*/

class TreeItem {
public:
    TreeItem() = default;
    ~TreeItem();

    /*texto y apariencia*/
    void set_text(const String& p_text) { text = p_text; }
    const String& get_text() const { return text; }

    void set_icon(const Ref<Texture>& p_icon) { icon = p_icon; }
    const Ref<Texture>& get_icon() const { return icon; }

    void set_icon_modulate(const Color& p_color) { icon_modulate = p_color; }
    Color get_icon_modulate() const { return icon_modulate; }

    void set_custom_color(const Color& p_color) {
        custom_color = p_color;
        item_flags |= FLAG_CUSTOM_COLOR;
    }
    void clear_custom_color() { item_flags &= static_cast<uint8_t>(~FLAG_CUSTOM_COLOR); }
    bool has_color_override() const { return (item_flags & FLAG_CUSTOM_COLOR) != 0; }
    Color get_custom_color() const { return custom_color; }

    /*estado y metadatos*/
    void set_collapsed(bool p_collapsed) { _set_flag(FLAG_COLLAPSED, p_collapsed); }
    bool is_collapsed() const { return (item_flags & FLAG_COLLAPSED) != 0; }

    void set_editable(bool p_editable) { _set_flag(FLAG_EDITABLE, p_editable); }
    bool is_editable() const { return (item_flags & FLAG_EDITABLE) != 0; }

    void set_selectable(bool p_selectable) { _set_flag(FLAG_SELECTABLE, p_selectable); }
    bool is_selectable() const { return (item_flags & FLAG_SELECTABLE) != 0; }

    void set_metadata(void* p_meta) { metadata = p_meta; }
    void* get_metadata() const { return metadata; }

    /*botones de accion*/
    void add_button(int p_id, const Ref<Texture>& p_icon, const String& p_label = "", const Color& p_modulate = Color(0.75f, 0.80f, 0.88f, 1.0f));
    void clear_buttons() { buttons.clear(); }
    const std::vector<TreeItemButton>& get_buttons() const { return buttons; }

    /*jerarquia*/
    TreeItem* get_parent() const { return parent; }
    const std::vector<TreeItem*>& get_children() const { return children; }
    bool has_children() const { return !children.empty(); }
    bool is_ancestor_of(const TreeItem* p_other) const;

private:
    friend class Tree;

    static constexpr uint8_t FLAG_COLLAPSED    = 1u << 0;
    static constexpr uint8_t FLAG_CUSTOM_COLOR = 1u << 1;
    static constexpr uint8_t FLAG_EDITABLE     = 1u << 2;
    static constexpr uint8_t FLAG_SELECTABLE   = 1u << 3;

    TreeItem* parent = nullptr;
    std::vector<TreeItem*> children;
    std::vector<TreeItemButton> buttons;

    String text;
    Ref<Texture> icon;
    void* metadata = nullptr;

    Color custom_color  = Color::white();
    Color icon_modulate = Color::white();
    uint8_t item_flags  = FLAG_EDITABLE | FLAG_SELECTABLE;

    void _set_flag(uint8_t p_bit, bool p_val) {
        if (p_val) item_flags |= p_bit;
        else       item_flags &= static_cast<uint8_t>(~p_bit);
    }
};

/*widget de arbol jerarquico*/

class Tree : public Interface {
    CLASS_TYPE(Tree, Interface);

public:
    /*tipos y enums*/

    // posicion del icono respecto al texto de cada fila
    enum class IconAlignment : uint8_t {
        Left,
        Right
    };

    // modo de insercion al soltar un elemento arrastrado
    enum class DropMode : int8_t {
        Above = -1,
        Into  = 0,
        Below = 1
    };

    /*ciclo de vida*/
    Tree(const String& p_name = "Tree");
    virtual ~Tree() override;

    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;
    virtual bool _consumes_focus_navigation(Side p_side) const override;

    /*gestion de elementos y seleccion*/
    TreeItem* create_item(TreeItem* p_parent = nullptr);
    TreeItem* get_root() const { return root_item; }
    void remove_item(TreeItem* p_item);
    bool move_item(TreeItem* p_item, TreeItem* p_target, DropMode p_mode);
    void clear();

    void select_item(TreeItem* p_item, bool p_additive = false);
    void deselect_item(TreeItem* p_item);
    void select_range(TreeItem* p_from, TreeItem* p_to);
    void clear_selection();
    bool is_item_selected(const TreeItem* p_item) const;

    TreeItem* get_selected() const { return selected_item; }
    const std::vector<TreeItem*>& get_selected_items() const { return selected_items; }

    /*renombrado inline*/
    void begin_rename(TreeItem* p_item);
    void commit_rename();
    void cancel_rename();
    bool is_renaming() const { return editing_item != nullptr; }

    /*propiedades*/
    void set_hide_root(bool p_hide);
    bool is_root_hidden() const { return (tree_flags & FLAG_HIDE_ROOT) != 0; }

    void set_allow_rearrange(bool p_allow);
    bool is_rearrange_allowed() const { return (tree_flags & FLAG_ALLOW_REARRANGE) != 0; }

    void set_allow_rename(bool p_allow);
    bool is_rename_allowed() const { return (tree_flags & FLAG_ALLOW_RENAME) != 0; }

    void set_allow_delete(bool p_allow);
    bool is_delete_allowed() const { return (tree_flags & FLAG_ALLOW_DELETE) != 0; }

    void set_allow_multi_select(bool p_allow);
    bool is_multi_select_allowed() const { return (tree_flags & FLAG_MULTI_SELECT) != 0; }

    void set_icon_alignment(IconAlignment p_align);
    IconAlignment get_icon_alignment() const { return icon_alignment; }

    void set_icon_size(float p_size);
    float get_icon_size() const { return icon_size; }

    void set_row_height(float p_height);
    float get_row_height() const { return row_height; }

    void set_indent_size(float p_indent);
    float get_indent_size() const { return indent_size; }

    /*atajos sobre theme overrides*/
    void set_font(const Ref<FontResource>& p_font);
    Ref<FontResource> get_font() const;

    /*callbacks*/
    void set_on_item_selected(std::function<void(TreeItem*)> p_cb)                        { on_item_selected_cb = std::move(p_cb); }
    void set_on_multi_selected(std::function<void(const std::vector<TreeItem*>&)> p_cb)   { on_multi_selected_cb = std::move(p_cb); }
    void set_on_item_rmb_selected(std::function<void(TreeItem*, const Vector2&)> p_cb)    { on_item_rmb_selected_cb = std::move(p_cb); }
    void set_on_item_activated(std::function<void(TreeItem*)> p_cb)                       { on_item_activated_cb = std::move(p_cb); }
    void set_on_item_renamed(std::function<void(TreeItem*, const String&)> p_cb)          { on_item_renamed_cb = std::move(p_cb); }
    void set_on_item_moved(std::function<void(TreeItem*, TreeItem*, DropMode)> p_cb)      { on_item_moved_cb = std::move(p_cb); }
    void set_on_item_delete_requested(std::function<void(TreeItem*)> p_cb)                { on_item_delete_requested_cb = std::move(p_cb); }
    void set_on_button_clicked(std::function<void(TreeItem*, int)> p_cb)                  { on_button_clicked_cb = std::move(p_cb); }

private:
    /*banderas empaquetadas (1 byte)*/
    static constexpr uint8_t FLAG_HIDE_ROOT       = 1u << 0;
    static constexpr uint8_t FLAG_ALLOW_REARRANGE = 1u << 1;
    static constexpr uint8_t FLAG_ALLOW_RENAME    = 1u << 2;
    static constexpr uint8_t FLAG_ALLOW_DELETE    = 1u << 3;
    static constexpr uint8_t FLAG_DRAGGING        = 1u << 4;
    static constexpr uint8_t FLAG_CARET_VISIBLE   = 1u << 5;
    static constexpr uint8_t FLAG_ALL_SELECTED    = 1u << 6;
    static constexpr uint8_t FLAG_MULTI_SELECT    = 1u << 7;

    struct VisibleRow {
        TreeItem* item = nullptr;
        int depth = 0;
    };

    /*estado interno*/
    TreeItem* root_item        = nullptr;
    TreeItem* selected_item    = nullptr;
    TreeItem* selection_anchor = nullptr;
    TreeItem* hovered_item     = nullptr;
    TreeItem* editing_item     = nullptr;
    TreeItem* drag_item        = nullptr;
    TreeItem* drop_target      = nullptr;
    TreeItem* last_click_item  = nullptr;
    bool rename_just_started = false;

    std::vector<TreeItem*> selected_items;
    mutable std::vector<VisibleRow> visible_rows;

    // estado de edicion inline de texto
    String edit_buffer;
    size_t caret_column = 0;
    float caret_blink_timer = 0.0f;
    float double_click_timer = 0.0f;
    Vector2 drag_start_pos = Vector2::ZERO;

    std::function<void(TreeItem*)> on_item_selected_cb;
    std::function<void(const std::vector<TreeItem*>&)> on_multi_selected_cb;
    std::function<void(TreeItem*, const Vector2&)> on_item_rmb_selected_cb;
    std::function<void(TreeItem*)> on_item_activated_cb;
    std::function<void(TreeItem*, const String&)> on_item_renamed_cb;
    std::function<void(TreeItem*, TreeItem*, DropMode)> on_item_moved_cb;
    std::function<void(TreeItem*)> on_item_delete_requested_cb;
    std::function<void(TreeItem*, int)> on_button_clicked_cb;

    float row_height   = 24.0f;
    float indent_size  = 18.0f;
    float icon_size    = 15.0f;
    float scroll_y     = 0.0f;
    float max_scroll_y = 0.0f;

    int hovered_button_id = -1;
    IconAlignment icon_alignment = IconAlignment::Left;
    DropMode drop_mode = DropMode::Into;
    uint8_t tree_flags = FLAG_ALLOW_RENAME | FLAG_ALLOW_DELETE | FLAG_CARET_VISIBLE;

    void _set_flag(uint8_t p_bit, bool p_val) {
        if (p_val) tree_flags |= p_bit;
        else       tree_flags &= static_cast<uint8_t>(~p_bit);
    }

    void _notify_selection_changed();
    void _rebuild_visible_rows() const;
    void _collect_visible_rows(TreeItem* p_item, int p_depth) const;
    void _process_rename_input(float p_delta);
    int _hit_test_row_button(const TreeItem* p_item, const Rect2& p_row_rect, const Vector2& p_mouse_pos) const;
    float _get_buttons_total_width(const TreeItem* p_item) const;
    static void _draw_icon_quad(RenderingGeometry* p_geom, const Ref<Texture>& p_tex, const Rect2& p_rect, const Color& p_tint);
};