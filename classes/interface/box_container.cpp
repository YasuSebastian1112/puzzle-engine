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
    // recorre hijos directamente sin reservar std::vector en heap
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

    // usa el tamano logico del contenedor (sin escalar) garantizando al menos su tamano minimo
    Vector2 min_total = get_minimum_size();
    Vector2 cur_sz    = get_size();
    Vector2 container_size(
        std::max(cur_sz.x, min_total.x),
        std::max(cur_sz.y, min_total.y)
    );

    constexpr uint8_t FLAG_EXPAND = static_cast<uint8_t>(SizeFlags::Expand);

    // primera pasada: calcula tamano minimo total y suma de stretch_ratio para hijos expandibles
    float total_min_main = 0.0f;
    float total_stretch  = 0.0f;
    size_t visible_count = 0;

    for (size_t i = 0; i < count; ++i) {
        const Interface* child = Object::cast_to<Interface>(get_child(i));
        if (!child || !child->is_visible() || child->is_top_level()) continue;

        Vector2 min_sz = child->get_minimum_size();
        total_min_main += vertical ? min_sz.y : min_sz.x;
        if (visible_count > 0) total_min_main += separation;

        uint8_t main_flags = static_cast<uint8_t>(vertical ? child->get_v_size_flags() : child->get_h_size_flags());
        if (main_flags & FLAG_EXPAND) {
            total_stretch += std::max(0.0f, child->get_stretch_ratio());
        }
        visible_count++;
    }

    if (visible_count == 0) return;

    float available_main = vertical ? container_size.y : container_size.x;
    float extra_space    = std::max(0.0f, available_main - total_min_main);

    // si ningun hijo se expande, aplica alignment (begin, center o end)
    float offset = 0.0f;
    if (total_stretch <= 0.0f) {
        if (alignment == AlignmentMode::Center) {
            offset = extra_space * 0.5f;
        } else if (alignment == AlignmentMode::End) {
            offset = extra_space;
        }
    }

    // segunda pasada: asigna cada celda respetando expand, stretch_ratio y size_flags
    for (size_t i = 0; i < count; ++i) {
        Interface* child = Object::cast_to<Interface>(get_child(i));
        if (!child || !child->is_visible() || child->is_top_level()) continue;

        Vector2 min_sz = child->get_minimum_size();
        uint8_t main_flags = static_cast<uint8_t>(vertical ? child->get_v_size_flags() : child->get_h_size_flags());

        float cell_main = vertical ? min_sz.y : min_sz.x;
        if ((main_flags & FLAG_EXPAND) && total_stretch > 0.0f) {
            cell_main += extra_space * (std::max(0.0f, child->get_stretch_ratio()) / total_stretch);
        }

        if (vertical) {
            float cell_w = std::max(container_size.x, min_sz.x);
            fit_child_in_rect(child, Rect2(0.0f, offset, cell_w, cell_main));
        } else {
            float cell_h = std::max(container_size.y, min_sz.y);
            fit_child_in_rect(child, Rect2(offset, 0.0f, cell_main, cell_h));
        }

        offset += cell_main + separation;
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