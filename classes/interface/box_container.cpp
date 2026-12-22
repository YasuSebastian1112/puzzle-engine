// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/box_container.h"
#include "core/class_db.h"
#include <algorithm>
#include <vector>

/*ciclo de vida*/

BoxContainer::BoxContainer(const String& p_name, bool p_vertical)
    : Container(p_name), vertical(p_vertical) {
}

/*propiedades*/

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

/*layout*/

Vector2 BoxContainer::get_minimum_size() const {
    // Recorre hijos directamente sin reservar std::vector en heap
    Vector2 total(0.0f, 0.0f);
    size_t visible_count = 0;
    const size_t count = get_child_count();

    for (size_t i = 0; i < count; ++i) {
        const Interface* child = Object::cast_to<Interface>(get_child(i));
        if (!child || !child->is_visible() || child->is_top_level()) continue;

        Vector2 min_sz = child->get_minimum_size();
        if (vertical) {
            total.x = std::max(total.x, min_sz.x);
            total.y += min_sz.y;
            if (visible_count > 0) total.y += separation;
        } else {
            total.x += min_sz.x;
            total.y = std::max(total.y, min_sz.y);
            if (visible_count > 0) total.x += separation;
        }
        visible_count++;
    }

    Vector2 custom = get_custom_minimum_size();
    return Vector2(std::max(total.x, custom.x), std::max(total.y, custom.y));
}

void BoxContainer::_sort_children() {
    const size_t count = get_child_count();
    if (count == 0) return;

    Vector2 container_size = get_global_rect().size;

    // Fast-path sin asignaciones en heap cuando la alineacion es Begin
    if (alignment == AlignmentMode::Begin) {
        float offset = 0.0f;
        for (size_t i = 0; i < count; ++i) {
            Interface* child = Object::cast_to<Interface>(get_child(i));
            if (!child || !child->is_visible() || child->is_top_level()) continue;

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
        return;
    }

    // Para Center/End calcula el tamano total antes de posicionar los hijos
    float total_main = 0.0f;
    size_t visible_count = 0;
    for (size_t i = 0; i < count; ++i) {
        const Interface* child = Object::cast_to<Interface>(get_child(i));
        if (!child || !child->is_visible() || child->is_top_level()) continue;

        Vector2 min_sz = child->get_minimum_size();
        total_main += vertical ? min_sz.y : min_sz.x;
        if (visible_count > 0) total_main += separation;
        visible_count++;
    }

    if (visible_count == 0) return;

    float extra_space = std::max(0.0f, (vertical ? container_size.y : container_size.x) - total_main);
    float offset = (alignment == AlignmentMode::Center) ? (extra_space * 0.5f) : extra_space;

    for (size_t i = 0; i < count; ++i) {
        Interface* child = Object::cast_to<Interface>(get_child(i));
        if (!child || !child->is_visible() || child->is_top_level()) continue;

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

/*registro de clase*/

void BoxContainer::_bind_methods() {
    ClassDB::add_property_group<BoxContainer>("BoxContainer");
    ClassDB::add_property("vertical",   &BoxContainer::set_vertical,   &BoxContainer::is_vertical);
    ClassDB::add_property("separation", &BoxContainer::set_separation, &BoxContainer::get_separation);
    ClassDB::add_property("alignment",  &BoxContainer::set_alignment,  &BoxContainer::get_alignment, PropertyHint::Enum, "AlignmentMode");

    ClassDB::bind_enum_constant<BoxContainer>("AlignmentMode", "Begin",  AlignmentMode::Begin);
    ClassDB::bind_enum_constant<BoxContainer>("AlignmentMode", "Center", AlignmentMode::Center);
    ClassDB::bind_enum_constant<BoxContainer>("AlignmentMode", "End",    AlignmentMode::End);
}

void VBoxContainer::_bind_methods() {}
void HBoxContainer::_bind_methods() {}