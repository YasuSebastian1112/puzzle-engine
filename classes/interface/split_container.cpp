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
    : Container(p_name), split_flags(p_vertical ? FLAG_VERTICAL : 0u) {
    set_size(Vector2(480.0f, 320.0f));
    set_process_input(true);
}

/*propiedades*/

void SplitContainer::set_split_offset(float p_offset) {
    if (split_offset != p_offset) {
        split_offset = p_offset;
        queue_sort();
        emit_signal("dragged");
    }
}

float SplitContainer::get_clamped_split_offset() const {
    return cached_clamped_offset;
}

void SplitContainer::set_vertical(bool p_vertical) {
    if (is_vertical() != p_vertical) {
        if (p_vertical) split_flags |= FLAG_VERTICAL;
        else            split_flags &= static_cast<uint8_t>(~FLAG_VERTICAL);
        queue_sort();
    }
}

void SplitContainer::set_collapsed(bool p_collapsed) {
    if (is_collapsed() != p_collapsed) {
        if (p_collapsed) {
            split_flags |= FLAG_COLLAPSED;
            split_flags &= static_cast<uint8_t>(~(FLAG_DRAGGING | FLAG_PENDING_DRAG));
        } else {
            split_flags &= static_cast<uint8_t>(~FLAG_COLLAPSED);
        }
        queue_sort();
    }
}

void SplitContainer::set_dragger_visibility(DraggerVisibility p_vis) {
    if (dragger_visibility != p_vis) {
        dragger_visibility = p_vis;
        queue_sort();
    }
}

void SplitContainer::set_dragger_thickness(float p_thickness) {
    float clamped = std::max(4.0f, p_thickness);
    if (dragger_thickness != clamped) {
        dragger_thickness = clamped;
        queue_sort();
    }
}

/*utilidades de distribucion*/

void SplitContainer::_get_split_children(Interface*& r_first, Interface*& r_second) const {
    r_first = nullptr;
    r_second = nullptr;
    for (size_t i = 0; i < get_child_count(); ++i) {
        Interface* child_ui = Object::cast_to<Interface>(get_child(i));
        if (!child_ui || !child_ui->is_visible() || child_ui->is_top_level()) continue;

        if (!r_first) {
            r_first = child_ui;
        } else {
            r_second = child_ui;
            break;
        }
    }
}

float SplitContainer::_get_clamped_offset(const Rect2& p_rect, Interface* p_first, Interface* p_second) const {
    bool vert = is_vertical();
    float sep = (dragger_visibility == DraggerVisibility::HiddenCollapsed) ? 0.0f : dragger_thickness;
    float total = vert ? p_rect.size.y : p_rect.size.x;
    float min_first = p_first ? (vert ? p_first->get_minimum_size().y : p_first->get_minimum_size().x) : 0.0f;
    float min_second = p_second ? (vert ? p_second->get_minimum_size().y : p_second->get_minimum_size().x) : 0.0f;

    float max_offset = std::max(min_first, total - sep - min_second);
    return std::clamp(split_offset, min_first, max_offset);
}

Rect2 SplitContainer::_get_dragger_rect(const Rect2& p_rect) const {
    // usa el offset ya resuelto en _sort_children() en o(1) sin recalcular get_minimum_size()
    if (is_vertical()) {
        return Rect2(p_rect.position.x, p_rect.position.y + cached_clamped_offset, p_rect.size.x, dragger_thickness);
    }
    return Rect2(p_rect.position.x + cached_clamped_offset, p_rect.position.y, dragger_thickness, p_rect.size.y);
}

void SplitContainer::_sort_children() {
    Interface* first = nullptr;
    Interface* second = nullptr;
    _get_split_children(first, second);

    Rect2 rect = get_global_rect();
    if (!first) return;

    first->set_rotation_locked(true);

    if (!second) {
        first->set_position(Vector2::ZERO);
        first->set_size(rect.size);
        return;
    }

    second->set_rotation_locked(true);

    float sep = (dragger_visibility == DraggerVisibility::HiddenCollapsed) ? 0.0f : dragger_thickness;
    float off = _get_clamped_offset(rect, first, second);
    cached_clamped_offset = off;

    if (is_vertical()) {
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

    if (is_vertical()) {
        min_sz.x = std::max(min_sz.x, std::max(m1.x, m2.x));
        min_sz.y = std::max(min_sz.y, m1.y + m2.y + sep);
    } else {
        min_sz.x = std::max(min_sz.x, m1.x + m2.x + sep);
        min_sz.y = std::max(min_sz.y, std::max(m1.y, m2.y));
    }
    return min_sz;
}

/*entrada dirigida por eventos, sincronizacion por frame y render*/

void SplitContainer::_process(float p_delta) {
    // aplica el ultimo offset arrastrado una sola vez por frame (evita reflows a 500-1000 hz del mouse)
    if (split_flags & FLAG_PENDING_DRAG) {
        split_flags &= static_cast<uint8_t>(~FLAG_PENDING_DRAG);
        set_split_offset(pending_drag_offset);
    }

    Container::_process(p_delta);
}

void SplitContainer::_input(const Variant& p_event) {
    (void)p_event;

    if (is_collapsed() || dragger_visibility == DraggerVisibility::HiddenCollapsed || !is_visible_in_tree()) {
        if (split_flags & (FLAG_DRAGGING | FLAG_HOVERING | FLAG_PENDING_DRAG)) {
            split_flags &= static_cast<uint8_t>(~(FLAG_DRAGGING | FLAG_HOVERING | FLAG_PENDING_DRAG));
            queue_redraw();
        }
        return;
    }

    const Input::Event& ev = Input::get_current_event();
    if (ev.type != Input::EventType::MouseMotion &&
        !(ev.type == Input::EventType::MouseButton && ev.mouse_button == MouseButton::Left)) {
        return;
    }

    Rect2 rect = get_global_rect();
    Vector2 mouse_pos = Input::get_mouse_position();
    bool dragging = (split_flags & FLAG_DRAGGING) != 0;

    if (ev.type == Input::EventType::MouseMotion) {
        if (dragging) {
            // calculo en o(1) usando los minimos cacheados al iniciar el arrastre
            bool vert = is_vertical();
            float curr_coord = vert ? mouse_pos.y : mouse_pos.x;
            float raw_offset = std::round(drag_start_offset + (curr_coord - drag_start_coord));
            float total = vert ? rect.size.y : rect.size.x;
            float max_offset = std::max(drag_min_first, total - dragger_thickness - drag_min_second);

            pending_drag_offset = std::clamp(raw_offset, drag_min_first, max_offset);
            split_flags |= FLAG_PENDING_DRAG;
            return;
        }

        // hit-test en o(1) usando cached_clamped_offset
        bool was_hovering = (split_flags & FLAG_HOVERING) != 0;
        bool hovering = rect.has_point(mouse_pos) && _get_dragger_rect(rect).has_point(mouse_pos);
        if (hovering != was_hovering) {
            if (hovering) split_flags |= FLAG_HOVERING;
            else          split_flags &= static_cast<uint8_t>(~FLAG_HOVERING);
            queue_redraw();
        }
        return;
    }

    // clic izquierdo: inicia o finaliza el arrastre del divisor
    if (ev.pressed) {
        if (!Input::is_input_handled() && rect.has_point(mouse_pos) && _get_dragger_rect(rect).has_point(mouse_pos)) {
            Interface* first = nullptr;
            Interface* second = nullptr;
            _get_split_children(first, second);
            if (first && second) {
                bool vert = is_vertical();
                split_flags |= FLAG_DRAGGING;
                drag_start_coord = vert ? mouse_pos.y : mouse_pos.x;
                drag_start_offset = cached_clamped_offset;
                drag_min_first  = vert ? first->get_minimum_size().y  : first->get_minimum_size().x;
                drag_min_second = vert ? second->get_minimum_size().y : second->get_minimum_size().x;
                queue_redraw();
                Input::set_input_as_handled();
            }
        }
    } else if (dragging) {
        if (split_flags & FLAG_PENDING_DRAG) {
            split_flags &= static_cast<uint8_t>(~FLAG_PENDING_DRAG);
            set_split_offset(pending_drag_offset);
        }
        split_flags &= static_cast<uint8_t>(~FLAG_DRAGGING);
        queue_redraw();
        Input::set_input_as_handled();
    }
}

void SplitContainer::_draw(RenderingGeometry* p_geometry) {
    Container::_draw(p_geometry);
    if (!p_geometry || dragger_visibility != DraggerVisibility::Visible) return;

    Interface* first = nullptr;
    Interface* second = nullptr;
    _get_split_children(first, second);
    if (!first || !second) return;

    Rect2 dragger_r = _get_dragger_rect(get_global_rect());
    Color mod = get_global_modulate();

    constexpr float END_INSET = 4.0f;
    bool dragging = (split_flags & FLAG_DRAGGING) != 0;
    bool hovering = (split_flags & FLAG_HOVERING) != 0;
    float line_thickness = (dragging || hovering) ? 2.0f : 1.0f;

    Color bar_col = dragging ? Color(0.27f, 0.51f, 0.72f, 1.0f)
                  : hovering ? Color(0.28f, 0.38f, 0.50f, 1.0f)
                  : Color(0.18f, 0.24f, 0.32f, 1.0f);

    Rect2 visual_bar;
    if (is_vertical()) {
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
    ClassDB::add_property_group<SplitContainer>("SplitContainer");
    ClassDB::add_property("split_offset",       &SplitContainer::set_split_offset,       &SplitContainer::get_split_offset);
    ClassDB::add_property("vertical",           &SplitContainer::set_vertical,           &SplitContainer::is_vertical);
    ClassDB::add_property("collapsed",          &SplitContainer::set_collapsed,          &SplitContainer::is_collapsed);
    ClassDB::add_property("dragger_visibility", &SplitContainer::set_dragger_visibility, &SplitContainer::get_dragger_visibility, PropertyHint::Enum, "DraggerVisibility");
    ClassDB::add_property("dragger_thickness",  &SplitContainer::set_dragger_thickness,  &SplitContainer::get_dragger_thickness);

    ClassDB::bind_enum_constant<SplitContainer>("DraggerVisibility", "Visible",         DraggerVisibility::Visible);
    ClassDB::bind_enum_constant<SplitContainer>("DraggerVisibility", "Hidden",          DraggerVisibility::Hidden);
    ClassDB::bind_enum_constant<SplitContainer>("DraggerVisibility", "HiddenCollapsed", DraggerVisibility::HiddenCollapsed);

    ClassDB::add_signal<SplitContainer>("dragged", {}, "Input");
}

void HSplitContainer::_bind_methods() {}
void VSplitContainer::_bind_methods() {}