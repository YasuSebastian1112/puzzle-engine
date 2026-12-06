// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/center_container.h"
#include <algorithm>
#include <cmath>

CenterContainer::CenterContainer(const String& p_name)
    : Container(p_name) {
}

Vector2 CenterContainer::get_minimum_size() const {
    auto children = get_visible_children();
    Vector2 max_sz(0.0f, 0.0f);
    for (Interface* child : children) {
        Vector2 min_sz = child->get_minimum_size();
        max_sz.x = std::max(max_sz.x, min_sz.x);
        max_sz.y = std::max(max_sz.y, min_sz.y);
    }
    return max_sz;
}

void CenterContainer::_sort_children() {
    auto children = get_visible_children();
    Vector2 container_size = get_global_rect().size;

    for (Interface* child : children) {
        Vector2 min_sz = child->get_minimum_size();
        Vector2 pos(
            std::floor((container_size.x - min_sz.x) * 0.5f),
            std::floor((container_size.y - min_sz.y) * 0.5f)
        );
        fit_child_in_rect(child, Rect2(pos, min_sz));
    }
}

void CenterContainer::_bind_methods() {}