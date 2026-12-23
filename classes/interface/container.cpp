// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/container.h"
#include "core/class_db.h"
#include <algorithm>

/*ciclo de vida*/

Container::Container(const String& p_name)
    : Interface(p_name) {
}

Vector2 Container::get_minimum_size() const {
    return get_custom_minimum_size();
}

void Container::_process(float p_delta) {
    Interface::_process(p_delta);
    _check_and_sort();
}

void Container::_draw(RenderingGeometry* p_geometry) {
    (void)p_geometry;
    _check_and_sort();
}

/*ordenamiento y layout*/

void Container::_notify_parent_container() {
    if (Container* parent_container = Object::cast_to<Container>(get_parent())) {
        parent_container->queue_sort();
    }
}

void Container::queue_sort() {
    if (pending_sort) return;
    pending_sort = true;
    queue_redraw();
    _notify_parent_container();
}

void Container::sort_children() {
    _sort_children();
    pending_sort = false;
    last_layout_size = get_global_rect().size;
    last_child_count = get_child_count();
}

void Container::fit_child_in_rect(Interface* p_child, const Rect2& p_rect) {
    if (!p_child) return;

    // Bloquea la rotacion local del hijo para que herede unicamente la del contenedor
    p_child->set_rotation_locked(true);
    p_child->set_anchors_preset(LayoutPreset::TopLeft);

    // El contenedor ya calculo el rect respetando el tamano minimo; evita recalcularlo recursivamente
    p_child->set_position(p_rect.position);
    p_child->set_size(p_rect.size);
}

std::vector<Interface*> Container::get_visible_children() const {
    std::vector<Interface*> result;
    const size_t count = get_child_count();
    result.reserve(count);

    for (size_t i = 0; i < count; ++i) {
        Interface* child_ui = Object::cast_to<Interface>(get_child(i));
        if (child_ui && child_ui->is_visible() && !child_ui->is_top_level()) {
            result.push_back(child_ui);
        }
    }

    return result;
}

void Container::_sort_children() {
}

void Container::_check_and_sort() {
    Vector2 current_size = get_global_rect().size;
    size_t current_children = get_child_count();
    bool count_changed = (current_children != last_child_count);

    // Propaga invalidacion hacia contenedores ancestros solo si cambio la estructura de hijos
    if (count_changed) {
        _notify_parent_container();
    }

    // Reordena unicamente cuando se solicito explicitamente o cambio el tamano/hijos
    if (pending_sort || current_size != last_layout_size || count_changed) {
        sort_children();
    }
}

/*registro de clase*/

void Container::_bind_methods() {
    ClassDB::bind_method("queue_sort",    &Container::queue_sort,    "Layout");
    ClassDB::bind_method("sort_children", &Container::sort_children, "Layout");
}