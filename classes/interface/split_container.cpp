// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/split_container.h"
#include "globals/input/input.h"
#include "core/class_db.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cmath>

/*ciclo de vida*/

SplitContainer::SplitContainer(const String& p_name, bool p_vertical)
    : Container(p_name), vertical(p_vertical) {
    set_size(Vector2(480.0f, 320.0f));
}

/*propiedades*/

void SplitContainer::set_split_offset(float p_offset) {
    if (split_offset != p_offset) {
        split_offset = p_offset;
        _sort_children();
        queue_redraw();
        emit_signal("dragged");
    }
}

float SplitContainer::get_clamped_split_offset() const {
    Interface* first = nullptr;
    Interface* second = nullptr;
    _get_split_children(first, second);
    return _get_clamped_offset(get_global_rect(), first, second);
}

void SplitContainer::set_vertical(bool p_vertical) {
    if (vertical != p_vertical) {
        vertical = p_vertical;
        _sort_children();
        queue_redraw();
    }
}

void SplitContainer::set_collapsed(bool p_collapsed) {
    if (collapsed != p_collapsed) {
        collapsed = p_collapsed;
        if (collapsed) dragging = false;
        _sort_children();
        queue_redraw();
    }
}

void SplitContainer::set_dragger_visibility(DraggerVisibility p_vis) {
    if (dragger_visibility != p_vis) {
        dragger_visibility = p_vis;
        _sort_children();
        queue_redraw();
    }
}

void SplitContainer::set_dragger_thickness(float p_thickness) {
    float clamped = std::max(4.0f, p_thickness);
    if (dragger_thickness != clamped) {
        dragger_thickness = clamped;
        _sort_children();
        queue_redraw();
    }
}

/*utilidades de distribucion*/

void SplitContainer::_get_split_children(Interface*& r_first, Interface*& r_second) const {
    r_first = nullptr;
    r_second = nullptr;
    for (size_t i = 0; i < get_child_count(); ++i) {
        Interface* child_ui = Object::cast_to<Interface>(get_child(i));
        if (!child_ui || !child_ui->is_visible()) continue;

        if (!r_first) {
            r_first = child_ui;
        } else {
            r_second = child_ui;
            break;
        }
    }
}

float SplitContainer::_get_clamped_offset(const Rect2& p_rect, Interface* p_first, Interface* p_second) const {
    float sep = (dragger_visibility == DraggerVisibility::HiddenCollapsed) ? 0.0f : dragger_thickness;
    float total = vertical ? p_rect.size.y : p_rect.size.x;
    float min_first = p_first ? (vertical ? p_first->get_minimum_size().y : p_first->get_minimum_size().x) : 0.0f;
    float min_second = p_second ? (vertical ? p_second->get_minimum_size().y : p_second->get_minimum_size().x) : 0.0f;

    float max_offset = std::max(min_first, total - sep - min_second);
    return std::clamp(split_offset, min_first, max_offset);
}

Rect2 SplitContainer::_get_dragger_rect(const Rect2& p_rect) const {
    Interface* first = nullptr;
    Interface* second = nullptr;
    _get_split_children(first, second);
    float off = _get_clamped_offset(p_rect, first, second);

    if (vertical) {
        return Rect2(p_rect.position.x, p_rect.position.y + off, p_rect.size.x, dragger_thickness);
    }
    return Rect2(p_rect.position.x + off, p_rect.position.y, dragger_thickness, p_rect.size.y);
}

void SplitContainer::_sort_children() {
    Interface* first = nullptr;
    Interface* second = nullptr;
    _get_split_children(first, second);

    Rect2 rect = get_global_rect();
    if (!first) return;

    // Si solo existe un hijo visible, ocupa todo el contenedor
    if (!second) {
        first->set_position(Vector2::ZERO);
        first->set_size(rect.size);
        return;
    }

    float sep = (dragger_visibility == DraggerVisibility::HiddenCollapsed) ? 0.0f : dragger_thickness;
    float off = _get_clamped_offset(rect, first, second);

    if (vertical) {
        first->set_position(Vector2(0.0f, 0.0f));
        first->set_size(Vector2(rect.size.x, off));

        second->set_position(Vector2(0.0f, off + sep));
        second->set_size(Vector2(rect.size.x, std::max(0.0f, rect.size.y - off - sep)));
    } else {
        first->set_position(Vector2(0.0f, 0.0f));
        first->set_size(Vector2(off, rect.size.y));

        second->set_position(Vector2(off + sep, 0.0f));
        second->set_size(Vector2(std::max(0.0f, rect.size.x - off - sep), rect.size.y));
    }
}

Vector2 SplitContainer::get_minimum_size() const {
    Interface* first = nullptr;
    Interface* second = nullptr;
    _get_split_children(first, second);

    Vector2 min_sz = get_custom_minimum_size();
    Vector2 m1 = first  ? first->get_minimum_size()  : Vector2::ZERO;
    Vector2 m2 = second ? second->get_minimum_size() : Vector2::ZERO;
    float sep = (first && second && dragger_visibility != DraggerVisibility::HiddenCollapsed) ? dragger_thickness : 0.0f;

    if (vertical) {
        min_sz.x = std::max(min_sz.x, std::max(m1.x, m2.x));
        min_sz.y = std::max(min_sz.y, m1.y + m2.y + sep);
    } else {
        min_sz.x = std::max(min_sz.x, m1.x + m2.x + sep);
        min_sz.y = std::max(min_sz.y, std::max(m1.y, m2.y));
    }
    return min_sz;
}

/*procesamiento y render*/

void SplitContainer::_process(float p_delta) {
    Container::_process(p_delta);
    _sort_children();

    if (collapsed || dragger_visibility == DraggerVisibility::HiddenCollapsed || !is_visible_in_tree()) {
        dragging = false;
        hovering_dragger = false;
        return;
    }

    Interface* first = nullptr;
    Interface* second = nullptr;
    _get_split_children(first, second);
    if (!first || !second) {
        dragging = false;
        hovering_dragger = false;
        return;
    }

    Rect2 rect = get_global_rect();
    Rect2 dragger_r = _get_dragger_rect(rect);
    Vector2 mouse_pos = Input::get_mouse_position();

    hovering_dragger = dragger_r.has_point(mouse_pos);

    if (hovering_dragger && Input::is_mouse_button_just_pressed(MouseButton::Left)) {
        dragging = true;
        drag_start_coord = vertical ? mouse_pos.y : mouse_pos.x;
        drag_start_offset = _get_clamped_offset(rect, first, second);
    }

    if (dragging) {
        if (Input::is_mouse_button_pressed(MouseButton::Left)) {
            float curr_coord = vertical ? mouse_pos.y : mouse_pos.x;
            float raw_offset = drag_start_offset + (curr_coord - drag_start_coord);

            // Acota el desplazamiento dentro de los limites validos para evitar desbordes
            float sep = dragger_thickness;
            float total = vertical ? rect.size.y : rect.size.x;
            float min_first = vertical ? first->get_minimum_size().y : first->get_minimum_size().x;
            float min_second = vertical ? second->get_minimum_size().y : second->get_minimum_size().x;
            float max_offset = std::max(min_first, total - sep - min_second);

            set_split_offset(std::clamp(raw_offset, min_first, max_offset));
        } else {
            dragging = false;
        }
    }
}

void SplitContainer::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry || dragger_visibility != DraggerVisibility::Visible) return;

    Interface* first = nullptr;
    Interface* second = nullptr;
    _get_split_children(first, second);
    if (!first || !second) return;

    Rect2 dragger_r = _get_dragger_rect(get_global_rect());
    Color mod = get_global_modulate();

    // Dibuja una linea sutil centrada dentro del margen de agarre para no pegarse a los paneles
    constexpr float END_INSET = 4.0f;
    float line_thickness = (dragging || hovering_dragger) ? 2.0f : 1.0f;

    Color bar_col(0.18f, 0.24f, 0.32f, 1.0f);
    if (dragging) {
        bar_col = Color(0.27f, 0.51f, 0.72f, 1.0f);
    } else if (hovering_dragger) {
        bar_col = Color(0.28f, 0.38f, 0.50f, 1.0f);
    }

    Rect2 visual_bar;
    if (vertical) {
        float cy = std::floor(dragger_r.position.y + (dragger_r.size.y - line_thickness) * 0.5f);
        float w  = std::max(0.0f, dragger_r.size.x - END_INSET * 2.0f);
        visual_bar = Rect2(dragger_r.position.x + END_INSET, cy, w, line_thickness);
    } else {
        float cx = std::floor(dragger_r.position.x + (dragger_r.size.x - line_thickness) * 0.5f);
        float h  = std::max(0.0f, dragger_r.size.y - END_INSET * 2.0f);
        visual_bar = Rect2(cx, dragger_r.position.y + END_INSET, line_thickness, h);
    }

    p_geometry->draw_rect(visual_bar, bar_col * mod, true);
}

/*registro de clase*/

void SplitContainer::_bind_methods() {
    ClassDB::add_property("split_offset",       &SplitContainer::set_split_offset,       &SplitContainer::get_split_offset);
    ClassDB::add_property("vertical",           &SplitContainer::set_vertical,           &SplitContainer::is_vertical);
    ClassDB::add_property("collapsed",          &SplitContainer::set_collapsed,          &SplitContainer::is_collapsed);
    ClassDB::add_property("dragger_visibility", &SplitContainer::set_dragger_visibility, &SplitContainer::get_dragger_visibility);
    ClassDB::add_property("dragger_thickness",  &SplitContainer::set_dragger_thickness,  &SplitContainer::get_dragger_thickness);

    ClassDB::bind_enum_constant<SplitContainer>("DraggerVisibility", "Visible",         DraggerVisibility::Visible);
    ClassDB::bind_enum_constant<SplitContainer>("DraggerVisibility", "Hidden",          DraggerVisibility::Hidden);
    ClassDB::bind_enum_constant<SplitContainer>("DraggerVisibility", "HiddenCollapsed", DraggerVisibility::HiddenCollapsed);

    ClassDB::add_signal<SplitContainer>("dragged");
}

void HSplitContainer::_bind_methods() {}
void VSplitContainer::_bind_methods() {}