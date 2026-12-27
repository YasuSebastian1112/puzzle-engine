// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/margin_container.h"
#include "core/class_db.h"
#include <algorithm>

/*ciclo de vida*/

MarginContainer::MarginContainer(const String& p_name)
    : Container(p_name) {
}

/*margenes*/

void MarginContainer::set_margin_left(float p_val) {
    float v = std::max(0.0f, p_val);
    if (margin_left != v) { margin_left = v; queue_sort(); }
}

void MarginContainer::set_margin_top(float p_val) {
    float v = std::max(0.0f, p_val);
    if (margin_top != v) { margin_top = v; queue_sort(); }
}

void MarginContainer::set_margin_right(float p_val) {
    float v = std::max(0.0f, p_val);
    if (margin_right != v) { margin_right = v; queue_sort(); }
}

void MarginContainer::set_margin_bottom(float p_val) {
    float v = std::max(0.0f, p_val);
    if (margin_bottom != v) { margin_bottom = v; queue_sort(); }
}

void MarginContainer::set_margins(float p_all) {
    set_margins(p_all, p_all, p_all, p_all);
}

void MarginContainer::set_margins(float p_left, float p_top, float p_right, float p_bottom) {
    float l = std::max(0.0f, p_left);
    float t = std::max(0.0f, p_top);
    float r = std::max(0.0f, p_right);
    float b = std::max(0.0f, p_bottom);
    if (margin_left == l && margin_top == t && margin_right == r && margin_bottom == b) {
        return;
    }
    margin_left   = l;
    margin_top    = t;
    margin_right  = r;
    margin_bottom = b;
    queue_sort();
}

/*layout*/

Vector2 MarginContainer::get_minimum_size() const {
    Vector2 max_sz(0.0f, 0.0f);
    const size_t count = get_child_count();

    for (size_t i = 0; i < count; ++i) {
        const Interface* child = Object::cast_to<Interface>(get_child(i));
        if (!child || !child->is_visible() || child->is_top_level()) continue;

        Vector2 min_sz = child->get_minimum_size();
        max_sz.x = std::max(max_sz.x, min_sz.x);
        max_sz.y = std::max(max_sz.y, min_sz.y);
    }

    Vector2 custom = get_custom_minimum_size();
    return Vector2(
        std::max(max_sz.x + margin_left + margin_right, custom.x),
        std::max(max_sz.y + margin_top + margin_bottom, custom.y)
    );
}

void MarginContainer::_sort_children() {
    Vector2 container_size = get_global_rect().size;
    float inner_w = std::max(0.0f, container_size.x - margin_left - margin_right);
    float inner_h = std::max(0.0f, container_size.y - margin_top - margin_bottom);
    Rect2 inner_rect(margin_left, margin_top, inner_w, inner_h);

    const size_t count = get_child_count();
    for (size_t i = 0; i < count; ++i) {
        Interface* child = Object::cast_to<Interface>(get_child(i));
        if (child && child->is_visible() && !child->is_top_level()) {
            fit_child_in_rect(child, inner_rect);
        }
    }
}

/*registro de clase*/

void MarginContainer::_bind_methods() {
    ClassDB::add_property_group<MarginContainer>("Margins");
    ClassDB::add_property("margin_left",   &MarginContainer::set_margin_left,   &MarginContainer::get_margin_left);
    ClassDB::add_property("margin_top",    &MarginContainer::set_margin_top,    &MarginContainer::get_margin_top);
    ClassDB::add_property("margin_right",  &MarginContainer::set_margin_right,  &MarginContainer::get_margin_right);
    ClassDB::add_property("margin_bottom", &MarginContainer::set_margin_bottom, &MarginContainer::get_margin_bottom);
}