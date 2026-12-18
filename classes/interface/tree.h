// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include "classes/resources/font_resource.h"
#include <vector>
#include <functional>

class Tree;

/*elemento de arbol*/

class TreeItem {
public:
    TreeItem() = default;
    ~TreeItem();

    void set_text(const String& p_text) { text = p_text; }
    const String& get_text() const { return text; }

    void set_collapsed(bool p_collapsed) { collapsed = p_collapsed; }
    bool is_collapsed() const { return collapsed; }

    void set_metadata(void* p_meta) { metadata = p_meta; }
    void* get_metadata() const { return metadata; }

    void set_custom_color(const Color& p_color) { custom_color = p_color; has_custom_color = true; }
    bool has_color_override() const { return has_custom_color; }
    Color get_custom_color() const { return custom_color; }

    TreeItem* get_parent() const { return parent; }
    const std::vector<TreeItem*>& get_children() const { return children; }
    bool has_children() const { return !children.empty(); }

private:
    friend class Tree;

    TreeItem* parent = nullptr;
    std::vector<TreeItem*> children;
    String text;
    void* metadata = nullptr;
    Color custom_color = Color::white();
    bool has_custom_color = false;
    bool collapsed = false;
};

/*widget de arbol jerarquico*/

class Tree : public Interface {
    CLASS_TYPE(Tree, Interface);

public:
    /*ciclo de vida*/
    Tree(const String& p_name = "Tree");
    virtual ~Tree() override;

    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*gestion de elementos*/
    TreeItem* create_item(TreeItem* p_parent = nullptr);
    TreeItem* get_root() const { return root_item; }
    void clear();

    void select_item(TreeItem* p_item);
    TreeItem* get_selected() const { return selected_item; }

    /*propiedades*/
    void set_hide_root(bool p_hide);
    bool is_root_hidden() const { return hide_root; }

    void set_row_height(float p_height);
    float get_row_height() const { return row_height; }

    void set_indent_size(float p_indent);
    float get_indent_size() const { return indent_size; }

    void set_font(const Ref<FontResource>& p_font);
    const Ref<FontResource>& get_font() const { return font; }

    void set_on_item_selected(std::function<void(TreeItem*)> p_cb) { on_item_selected_cb = std::move(p_cb); }
    void set_on_item_activated(std::function<void(TreeItem*)> p_cb) { on_item_activated_cb = std::move(p_cb); }

private:
    /*estado interno*/
    struct VisibleRow {
        TreeItem* item = nullptr;
        int depth = 0;
    };

    TreeItem* root_item = nullptr;
    TreeItem* selected_item = nullptr;
    TreeItem* hovered_item = nullptr;
    Ref<FontResource> font;

    std::function<void(TreeItem*)> on_item_selected_cb;
    std::function<void(TreeItem*)> on_item_activated_cb;

    float row_height = 24.0f;
    float indent_size = 18.0f;
    float scroll_y = 0.0f;
    float max_scroll_y = 0.0f;
    bool hide_root = false;

    void _collect_visible_rows(TreeItem* p_item, int p_depth, std::vector<VisibleRow>& r_rows) const;
};