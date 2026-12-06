// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/box_container.h"
#include "core/class_db.h"
#include <algorithm>

BoxContainer::BoxContainer(const String& p_name, bool p_vertical)
    : Container(p_name), vertical(p_vertical) {
}

void BoxContainer::set_vertical(bool p_vertical) {
    if (vertical != p_vertical) {
        vertical = p_vertical;
        queue_sort();
    }
}

void BoxContainer::set_separation(float p_separation) {
    if (separation != p_separation) {
        separation = p_separation;
        queue_sort();
    }
}

void BoxContainer::set_alignment(AlignmentMode p_alignment) {
    if (alignment != p_alignment) {
        alignment = p_alignment;
        queue_sort();
    }
}

Vector2 BoxContainer::get_minimum_size() const {
    auto children = get_visible_children();
    if (children.empty()) return Vector2(0.0f, 0.0f);

    Vector2 total(0.0f, 0.0f);
    for (size_t i = 0; i < children.size(); ++i) {
        Vector2 min_sz = children[i]->get_minimum_size();
        if (vertical) {
            total.x = std::max(total.x, min_sz.x);
            total.y += min_sz.y;
            if (i > 0) total.y += separation;
        } else {
            total.x += min_sz.x;
            total.y = std::max(total.y, min_sz.y);
            if (i > 0) total.x += separation;
        }
    }
    return total;
}

void BoxContainer::_sort_children() {
    auto children = get_visible_children();
    if (children.empty()) return;

    Vector2 container_size = get_global_rect().size;
    Vector2 content_min = get_minimum_size();

    float offset = 0.0f;
    float extra_space = vertical
        ? std::max(0.0f, container_size.y - content_min.y)
        : std::max(0.0f, container_size.x - content_min.x);

    if (alignment == AlignmentMode::Center) {
        offset = extra_space * 0.5f;
    } else if (alignment == AlignmentMode::End) {
        offset = extra_space;
    }

    for (Interface* child : children) {
        Vector2 min_sz = child->get_minimum_size();
        if (vertical) {
            float child_w = std::max(container_size.x, min_sz.x);
            fit_child_in_rect(child, Rect2(0.0f, offset, child_w, min_sz.y));
            offset += min_sz.y + separation;
        } else {
            float child_h = std::max(container_size.y, min_sz.y);
            fit_child_in_rect(child, Rect2(offset, 0.0f, min_sz.x, child_h));
            offset += min_sz.x + separation;
        }
    }
}

void BoxContainer::_bind_methods() {
    ClassDB::add_property("vertical", &BoxContainer::set_vertical, &BoxContainer::is_vertical);
    ClassDB::add_property("separation", &BoxContainer::set_separation, &BoxContainer::get_separation);
}

void VBoxContainer::_bind_methods() {}
void HBoxContainer::_bind_methods() {}