// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/center_container.h"
#include <algorithm>
#include <cmath>

/*ciclo de vida*/

CenterContainer::CenterContainer(const String& p_name)
    : Container(p_name) {
}

/*layout*/

Vector2 CenterContainer::get_minimum_size() const {
    Vector2 max_sz = get_custom_minimum_size();
    const size_t count = get_child_count();

    for (size_t i = 0; i < count; ++i) {
        const Interface* child = Object::cast_to<Interface>(get_child(i));
        if (!child || !child->is_visible() || child->is_top_level()) continue;

        Vector2 min_sz = child->get_minimum_size();
        max_sz.x = std::max(max_sz.x, min_sz.x);
        max_sz.y = std::max(max_sz.y, min_sz.y);
    }

    return max_sz;
}

void CenterContainer::_sort_children() {
    Vector2 container_size = get_global_rect().size;
    const size_t count = get_child_count();

    for (size_t i = 0; i < count; ++i) {
        Interface* child = Object::cast_to<Interface>(get_child(i));
        if (!child || !child->is_visible() || child->is_top_level()) continue;

        // centra cada hijo respecto al area actual ajustando a pixel entero
        Vector2 min_sz = child->get_minimum_size();
        Vector2 pos(
            std::floor((container_size.x - min_sz.x) * 0.5f),
            std::floor((container_size.y - min_sz.y) * 0.5f)
        );
        fit_child_in_rect(child, Rect2(pos, min_sz));
    }
}

/*registro de clase*/

void CenterContainer::_bind_methods() {}