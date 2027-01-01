// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/container.h"
#include "core/class_db.h"
#include <algorithm>
#include <cmath>

/*estado estatico*/

int Container::s_sorting_depth = 0;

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
    // detecta cambios de hijos o tamano tambien en el editor donde no corre _process()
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
    _invalidate_global_rect();
    queue_redraw();
    _notify_parent_container();
}

void Container::sort_children() {
    s_sorting_depth++;
    _sort_children();
    s_sorting_depth--;

    pending_sort = false;
    last_layout_size = get_size();
    last_min_size = get_minimum_size();
    last_child_count = get_child_count();
}

void Container::fit_child_in_rect(Interface* p_child, const Rect2& p_rect) {
    if (!p_child) return;

    s_sorting_depth++;

    // bloquea la rotacion local del hijo para que herede unicamente la del contenedor
    p_child->set_rotation_locked(true);

    Vector2 min_sz = p_child->get_minimum_size();
    uint8_t h_flags = static_cast<uint8_t>(p_child->get_h_size_flags());
    uint8_t v_flags = static_cast<uint8_t>(p_child->get_v_size_flags());

    constexpr uint8_t FLAG_FILL   = static_cast<uint8_t>(SizeFlags::Fill);
    constexpr uint8_t FLAG_CENTER = static_cast<uint8_t>(SizeFlags::ShrinkCenter);
    constexpr uint8_t FLAG_END    = static_cast<uint8_t>(SizeFlags::ShrinkEnd);

    // resuelve posicion y ancho horizontal segun size_flags_horizontal
    float x = p_rect.position.x;
    float w = p_rect.size.x;
    if (!(h_flags & FLAG_FILL)) {
        w = std::min(p_rect.size.x, min_sz.x);
        if (h_flags & FLAG_CENTER) {
            x += (p_rect.size.x - w) * 0.5f;
        } else if (h_flags & FLAG_END) {
            x += (p_rect.size.x - w);
        }
    }

    // resuelve posicion y alto vertical segun size_flags_vertical
    float y = p_rect.position.y;
    float h = p_rect.size.y;
    if (!(v_flags & FLAG_FILL)) {
        h = std::min(p_rect.size.y, min_sz.y);
        if (v_flags & FLAG_CENTER) {
            y += (p_rect.size.y - h) * 0.5f;
        } else if (v_flags & FLAG_END) {
            y += (p_rect.size.y - h);
        }
    }

    p_child->set_position(Vector2(std::floor(x), std::floor(y)));
    p_child->set_size(Vector2(std::floor(std::max(0.0f, w)), std::floor(std::max(0.0f, h))));

    s_sorting_depth--;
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
    size_t current_children = get_child_count();
    bool count_changed = (current_children != last_child_count);
    Vector2 current_size = get_size();
    bool size_changed = (current_size != last_layout_size);

    // salida rapida en O(1) cuando nada cambio (evita llamadas recursivas a get_minimum_size)
    if (!pending_sort && !count_changed && !size_changed) {
        return;
    }

    Vector2 min_sz = get_minimum_size();
    bool min_changed = (min_sz != last_min_size);

    // expande el tamano logico del contenedor si sus hijos requieren mas espacio
    if (count_changed || min_changed) {
        _invalidate_global_rect();
        _notify_parent_container();

        if (current_size.x < min_sz.x || current_size.y < min_sz.y) {
            s_sorting_depth++;
            set_size(Vector2(std::max(current_size.x, min_sz.x), std::max(current_size.y, min_sz.y)));
            s_sorting_depth--;
        }
    }

    sort_children();
}

/*registro de clase*/

void Container::_bind_methods() {
    ClassDB::bind_method("queue_sort",    &Container::queue_sort,    "Layout");
    ClassDB::bind_method("sort_children", &Container::sort_children, "Layout");
}