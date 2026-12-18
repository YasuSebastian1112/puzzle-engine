// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/tree.h"
#include "globals/input/input.h"
#include "core/class_db.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cmath>

/*treeitem*/

TreeItem::~TreeItem() {
    for (TreeItem* child : children) {
        delete child;
    }
    children.clear();
}

/*ciclo de vida*/

Tree::Tree(const String& p_name) : Interface(p_name) {
    set_size(Vector2(260.0f, 360.0f));
    set_focus_mode(FocusMode::All);
}

Tree::~Tree() {
    clear();
}

/*gestion de elementos*/

TreeItem* Tree::create_item(TreeItem* p_parent) {
    TreeItem* item = new TreeItem();

    if (!p_parent) {
        if (root_item) {
            delete root_item;
            selected_item = nullptr;
            hovered_item = nullptr;
        }
        root_item = item;
    } else {
        item->parent = p_parent;
        p_parent->children.push_back(item);
    }

    queue_redraw();
    return item;
}

void Tree::clear() {
    delete root_item;
    root_item = nullptr;
    selected_item = nullptr;
    hovered_item = nullptr;
    scroll_y = 0.0f;
    max_scroll_y = 0.0f;
    queue_redraw();
}

void Tree::select_item(TreeItem* p_item) {
    if (selected_item != p_item) {
        selected_item = p_item;
        queue_redraw();
        emit_signal("item_selected");
        if (on_item_selected_cb) on_item_selected_cb(selected_item);
    }
}

/*propiedades*/

void Tree::set_hide_root(bool p_hide) {
    if (hide_root != p_hide) {
        hide_root = p_hide;
        queue_redraw();
    }
}

void Tree::set_row_height(float p_height) {
    float clamped = std::max(16.0f, p_height);
    if (row_height != clamped) {
        row_height = clamped;
        queue_redraw();
    }
}

void Tree::set_indent_size(float p_indent) {
    float clamped = std::max(8.0f, p_indent);
    if (indent_size != clamped) {
        indent_size = clamped;
        queue_redraw();
    }
}

void Tree::set_font(const Ref<FontResource>& p_font) {
    if (font != p_font) {
        font = p_font;
        queue_redraw();
    }
}

/*utilidades internas*/

void Tree::_collect_visible_rows(TreeItem* p_item, int p_depth, std::vector<VisibleRow>& r_rows) const {
    if (!p_item) return;

    bool skip_self = (p_item == root_item && hide_root);
    if (!skip_self) {
        r_rows.push_back({ p_item, p_depth });
    }

    if (!p_item->collapsed || skip_self) {
        int next_depth = skip_self ? p_depth : (p_depth + 1);
        for (TreeItem* child : p_item->children) {
            _collect_visible_rows(child, next_depth, r_rows);
        }
    }
}

/*procesamiento y render*/

void Tree::_process(float p_delta) {
    Interface::_process(p_delta);

    if (!is_visible_in_tree() || !root_item) {
        hovered_item = nullptr;
        return;
    }

    std::vector<VisibleRow> rows;
    _collect_visible_rows(root_item, 0, rows);

    Rect2 rect = get_global_rect();
    float total_h = static_cast<float>(rows.size()) * row_height;
    max_scroll_y = std::max(0.0f, total_h - rect.size.y);
    scroll_y = std::clamp(scroll_y, 0.0f, max_scroll_y);

    Vector2 mouse_pos = Input::get_mouse_position();
    hovered_item = nullptr;

    if (rect.has_point(mouse_pos)) {
        // Desplazamiento vertical mediante rueda del mouse
        float wheel = Input::get_mouse_scroll().y;
        if (wheel != 0.0f) {
            scroll_y = std::clamp(scroll_y - wheel * row_height * 2.0f, 0.0f, max_scroll_y);
        }

        int row_idx = static_cast<int>((mouse_pos.y - rect.position.y + scroll_y) / row_height);
        if (row_idx >= 0 && row_idx < static_cast<int>(rows.size())) {
            const VisibleRow& row = rows[static_cast<size_t>(row_idx)];
            hovered_item = row.item;

            if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
                grab_focus();

                // Detecta clic sobre el boton de colapsado a la izquierda del texto
                float arrow_x = rect.position.x + 6.0f + static_cast<float>(row.depth) * indent_size;
                if (row.item->has_children() && mouse_pos.x >= arrow_x && mouse_pos.x <= arrow_x + 16.0f) {
                    row.item->collapsed = !row.item->collapsed;
                    emit_signal("item_collapsed");
                    queue_redraw();
                } else {
                    select_item(row.item);
                }
            }
        }
    }

    if (has_focus() && selected_item && Input::is_action_just_pressed("ui_accept")) {
        emit_signal("item_activated");
        if (on_item_activated_cb) on_item_activated_cb(selected_item);
    }
}

void Tree::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();

    p_geometry->draw_rect(rect, Color(0.11f, 0.12f, 0.16f, 1.0f) * mod, true);
    p_geometry->draw_rect(rect, Color(0.22f, 0.25f, 0.32f, 1.0f) * mod, false, 1.0f);

    if (!root_item) return;

    std::vector<VisibleRow> rows;
    _collect_visible_rows(root_item, 0, rows);

    Ref<FontResource> active_font = font.is_valid() ? font : FontResource::get_default_font(14);

    p_geometry->push_clip_rect(rect);

    for (size_t i = 0; i < rows.size(); ++i) {
        float y = rect.position.y + static_cast<float>(i) * row_height - scroll_y;
        if (y + row_height < rect.position.y || y > rect.position.y + rect.size.y) continue;

        const VisibleRow& row = rows[i];
        Rect2 row_rect(rect.position.x + 1.0f, y, rect.size.x - 2.0f, row_height);

        if (row.item == selected_item) {
            p_geometry->draw_rect(row_rect, Color(0.18f, 0.42f, 0.72f, 1.0f) * mod, true);
        } else if (row.item == hovered_item) {
            p_geometry->draw_rect(row_rect, Color(0.16f, 0.19f, 0.26f, 1.0f) * mod, true);
        }

        if (active_font.is_valid()) {
            float x = rect.position.x + 6.0f + static_cast<float>(row.depth) * indent_size;
            Vector2 text_sz = active_font->get_string_size(row.item->text);
            float text_y = std::floor(y + (row_height - text_sz.y) * 0.5f);

            // Dibuja indicador de colapso si el elemento tiene hijos
            if (row.item->has_children()) {
                String marker = row.item->collapsed ? ">" : "v";
                active_font->draw_text(p_geometry, Vector2(std::floor(x), text_y), marker,
                                       Color(0.65f, 0.70f, 0.80f, 1.0f) * mod);
            }

            Color text_col = row.item->has_custom_color ? row.item->custom_color : Color(0.92f, 0.94f, 0.98f, 1.0f);
            active_font->draw_text(p_geometry, Vector2(std::floor(x + 16.0f), text_y), row.item->text, text_col * mod);
        }
    }

    p_geometry->pop_clip_rect();
}

/*registro de clase*/

void Tree::_bind_methods() {
    ClassDB::add_property("hide_root",   &Tree::set_hide_root,   &Tree::is_root_hidden);
    ClassDB::add_property("row_height",  &Tree::set_row_height,  &Tree::get_row_height);
    ClassDB::add_property("indent_size", &Tree::set_indent_size, &Tree::get_indent_size);
    ClassDB::add_property("font",        &Tree::set_font,        &Tree::get_font);

    ClassDB::add_signal<Tree>("item_selected");
    ClassDB::add_signal<Tree>("item_activated");
    ClassDB::add_signal<Tree>("item_collapsed");
}