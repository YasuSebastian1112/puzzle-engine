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
    auto children = get_visible_children();
    if (children.empty()) return get_custom_minimum_size();

    Vector2 total(0.0f, 0.0f);
    for (size_t i = 0; i < children.size(); ++i) {
        Vector2 min_sz = children[i]->get_minimum_size();
        // Acumula dimensiones a lo largo del eje principal y toma el maximo en el transversal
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

    Vector2 custom = get_custom_minimum_size();
    return Vector2(std::max(total.x, custom.x), std::max(total.y, custom.y));
}

void BoxContainer::_sort_children() {
    auto children = get_visible_children();
    if (children.empty()) return;

    // Cachea los tamanos minimos en un solo pase para evitar recalcularlos dos veces
    std::vector<Vector2> min_sizes;
    min_sizes.reserve(children.size());

    float total_main = 0.0f;
    for (size_t i = 0; i < children.size(); ++i) {
        Vector2 ms = children[i]->get_minimum_size();
        min_sizes.push_back(ms);
        total_main += vertical ? ms.y : ms.x;
        if (i > 0) total_main += separation;
    }

    Vector2 container_size = get_global_rect().size;
    float extra_space = std::max(0.0f, (vertical ? container_size.y : container_size.x) - total_main);

    float offset = 0.0f;
    if (alignment == AlignmentMode::Center) {
        offset = extra_space * 0.5f;
    } else if (alignment == AlignmentMode::End) {
        offset = extra_space;
    }

    for (size_t i = 0; i < children.size(); ++i) {
        const Vector2& min_sz = min_sizes[i];
        if (vertical) {
            float child_w = std::max(container_size.x, min_sz.x);
            fit_child_in_rect(children[i], Rect2(0.0f, offset, child_w, min_sz.y));
            offset += min_sz.y + separation;
        } else {
            float child_h = std::max(container_size.y, min_sz.y);
            fit_child_in_rect(children[i], Rect2(offset, 0.0f, min_sz.x, child_h));
            offset += min_sz.x + separation;
        }
    }
}

/*registro de clase*/

void BoxContainer::_bind_methods() {
    ClassDB::add_property("vertical",   &BoxContainer::set_vertical,   &BoxContainer::is_vertical);
    ClassDB::add_property("separation", &BoxContainer::set_separation, &BoxContainer::get_separation);
    ClassDB::add_property("alignment",  &BoxContainer::set_alignment,  &BoxContainer::get_alignment);

    ClassDB::bind_enum_constant<BoxContainer>("AlignmentMode", "Begin",  AlignmentMode::Begin);
    ClassDB::bind_enum_constant<BoxContainer>("AlignmentMode", "Center", AlignmentMode::Center);
    ClassDB::bind_enum_constant<BoxContainer>("AlignmentMode", "End",    AlignmentMode::End);
}

void VBoxContainer::_bind_methods() {}
void HBoxContainer::_bind_methods() {}