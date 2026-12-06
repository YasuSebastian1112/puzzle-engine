// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/container.h"
#include "core/class_db.h"
#include <algorithm>

Container::Container(const String& p_name)
    : Interface(p_name) {
}

void Container::queue_sort() {
    pending_sort = true;
    queue_redraw();
}

void Container::sort_children() {
    _sort_children();
    pending_sort = false;
    last_layout_size = get_global_rect().size;
    last_child_count = get_child_count();
}

void Container::fit_child_in_rect(Interface* p_child, const Rect2& p_rect) {
    if (!p_child) return;

    // El contenedor toma control absoluto del layout del hijo (anclas en TopLeft)
    p_child->set_anchors_preset(LayoutPreset::TopLeft);

    Vector2 min_sz = p_child->get_minimum_size();
    Vector2 final_size(
        std::max(p_rect.size.x, min_sz.x),
        std::max(p_rect.size.y, min_sz.y)
    );

    p_child->set_position(p_rect.position);
    p_child->set_size(final_size);
}

std::vector<Interface*> Container::get_visible_children() const {
    std::vector<Interface*> result;
    const size_t count = get_child_count();
    result.reserve(count);

    for (size_t i = 0; i < count; ++i) {
        Interface* child_ui = Object::cast_to<Interface>(get_child(i));
        if (child_ui && child_ui->is_visible()) {
            result.push_back(child_ui);
        }
    }

    return result;
}

Vector2 Container::get_minimum_size() const {
    return Vector2(0.0f, 0.0f);
}

void Container::_sort_children() {
    // La clase base Container no impone un orden específico;
    // las subclases (VBox, HBox, Grid, etc.) implementan su distribución aquí.
}

void Container::_check_and_sort() {
    Vector2 current_size = get_global_rect().size;
    size_t current_children = get_child_count();

    if (pending_sort || current_size != last_layout_size || current_children != last_child_count) {
        sort_children();
    }
}

void Container::_process(float p_delta) {
    (void)p_delta;
    _check_and_sort();
}

void Container::_draw(RenderingGeometry* p_geometry) {
    (void)p_geometry;
    _check_and_sort();
}

void Container::_bind_methods() {
    // Container hereda todas sus propiedades base de Interface
}