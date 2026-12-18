// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/slider.h"
#include "globals/input/input.h"
#include "core/class_db.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cmath>

/*ciclo de vida*/

Slider::Slider(const String& p_name, bool p_vertical)
    : Interface(p_name), vertical(p_vertical) {
    set_size(p_vertical ? Vector2(22.0f, 160.0f) : Vector2(160.0f, 22.0f));
    set_focus_mode(FocusMode::All);
}

/*utilidades internas*/

double Slider::_sanitize_value(double p_val) const {
    double v = std::clamp(p_val, min_value, max_value);
    if (step > 0.0) {
        v = std::round((v - min_value) / step) * step + min_value;
        v = std::clamp(v, min_value, max_value);
    }
    return v;
}

double Slider::get_ratio() const {
    double span = max_value - min_value;
    if (span <= 0.00001) return 0.0;
    return std::clamp((value - min_value) / span, 0.0, 1.0);
}

void Slider::set_ratio(double p_ratio) {
    double r = std::clamp(p_ratio, 0.0, 1.0);
    set_value(min_value + r * (max_value - min_value));
}

void Slider::_update_value_from_mouse(const Vector2& p_mouse_pos) {
    Rect2 rect = get_global_rect();
    if (vertical) {
        float usable = std::max(1.0f, rect.size.y - grabber_radius * 2.0f);
        float rel = (rect.position.y + rect.size.y - grabber_radius - p_mouse_pos.y) / usable;
        set_ratio(static_cast<double>(rel));
    } else {
        float usable = std::max(1.0f, rect.size.x - grabber_radius * 2.0f);
        float rel = (p_mouse_pos.x - (rect.position.x + grabber_radius)) / usable;
        set_ratio(static_cast<double>(rel));
    }
}

/*propiedades*/

void Slider::set_value(double p_value) {
    double sanitized = _sanitize_value(p_value);
    if (value != sanitized) {
        value = sanitized;
        queue_redraw();
        emit_signal("value_changed");
        if (on_value_changed_callback) on_value_changed_callback(value);
    }
}

void Slider::set_min(double p_min) {
    min_value = p_min;
    if (max_value < min_value) max_value = min_value;
    set_value(value);
}

void Slider::set_max(double p_max) {
    max_value = p_max;
    if (min_value > max_value) min_value = max_value;
    set_value(value);
}

void Slider::set_step(double p_step) {
    step = std::max(0.0, p_step);
    set_value(value);
}

void Slider::set_editable(bool p_editable) {
    if (editable != p_editable) {
        editable = p_editable;
        if (!editable) dragging = false;
        queue_redraw();
    }
}

void Slider::set_vertical(bool p_vertical) {
    if (vertical != p_vertical) {
        vertical = p_vertical;
        _invalidate_global_rect();
        queue_redraw();
    }
}

/*procesamiento y render*/

bool Slider::_consumes_focus_navigation(Side p_side) const {
    if (!editable) return false;
    return vertical ? (p_side == Side::Top || p_side == Side::Bottom)
                    : (p_side == Side::Left || p_side == Side::Right);
}

void Slider::_process(float p_delta) {
    Interface::_process(p_delta);

    if (!editable || !is_visible_in_tree()) {
        dragging = false;
        return;
    }

    Vector2 mouse_pos = Input::get_mouse_position();

    if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
        if (is_mouse_hovered()) {
            grab_focus();
            dragging = true;
            _update_value_from_mouse(mouse_pos);
        } else {
            release_focus();
        }
    }

    if (dragging) {
        if (Input::is_mouse_button_pressed(MouseButton::Left)) {
            _update_value_from_mouse(mouse_pos);
        } else {
            dragging = false;
        }
    }

    // Ajuste fino con teclado cuando el slider tiene el foco activo
    if (has_focus()) {
        double inc = (step > 0.0) ? step : (max_value - min_value) * 0.05;
        if (vertical) {
            if (Input::is_action_just_pressed("ui_up"))   set_value(value + inc);
            if (Input::is_action_just_pressed("ui_down")) set_value(value - inc);
        } else {
            if (Input::is_action_just_pressed("ui_right")) set_value(value + inc);
            if (Input::is_action_just_pressed("ui_left"))  set_value(value - inc);
        }
    }
}

void Slider::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();
    float ratio = static_cast<float>(get_ratio());

    Color track_bg(0.14f, 0.16f, 0.21f, 1.0f);
    Color fill_col = editable ? Color(0.20f, 0.56f, 0.90f, 1.0f) : Color(0.32f, 0.34f, 0.38f, 0.6f);
    Color knob_col = dragging ? Color::white()
                   : (is_mouse_hovered() || has_focus()) ? Color(0.85f, 0.92f, 1.0f, 1.0f)
                   : Color(0.72f, 0.76f, 0.84f, 1.0f);

    if (vertical) {
        float cx = rect.position.x + rect.size.x * 0.5f;
        float top_y = rect.position.y + grabber_radius;
        float usable = std::max(1.0f, rect.size.y - grabber_radius * 2.0f);
        float knob_y = top_y + usable * (1.0f - ratio);

        p_geometry->draw_rect(Rect2(cx - track_thickness * 0.5f, top_y, track_thickness, usable), track_bg * mod, true);
        p_geometry->draw_rect(Rect2(cx - track_thickness * 0.5f, knob_y, track_thickness, (top_y + usable) - knob_y), fill_col * mod, true);
        p_geometry->draw_circle(Vector2(cx, knob_y), grabber_radius, knob_col * mod, true, 18);
    } else {
        float cy = rect.position.y + rect.size.y * 0.5f;
        float left_x = rect.position.x + grabber_radius;
        float usable = std::max(1.0f, rect.size.x - grabber_radius * 2.0f);
        float knob_x = left_x + usable * ratio;

        p_geometry->draw_rect(Rect2(left_x, cy - track_thickness * 0.5f, usable, track_thickness), track_bg * mod, true);
        p_geometry->draw_rect(Rect2(left_x, cy - track_thickness * 0.5f, knob_x - left_x, track_thickness), fill_col * mod, true);
        p_geometry->draw_circle(Vector2(knob_x, cy), grabber_radius, knob_col * mod, true, 18);
    }
}

Vector2 Slider::get_minimum_size() const {
    Vector2 min_sz = get_custom_minimum_size();
    if (vertical) {
        return Vector2(std::max(min_sz.x, grabber_radius * 2.0f + 4.0f), std::max(min_sz.y, 48.0f));
    }
    return Vector2(std::max(min_sz.x, 48.0f), std::max(min_sz.y, grabber_radius * 2.0f + 4.0f));
}

/*registro de clase*/

void Slider::_bind_methods() {
    ClassDB::add_property("value",    &Slider::set_value,    &Slider::get_value);
    ClassDB::add_property("min",      &Slider::set_min,      &Slider::get_min);
    ClassDB::add_property("max",      &Slider::set_max,      &Slider::get_max);
    ClassDB::add_property("step",     &Slider::set_step,     &Slider::get_step);
    ClassDB::add_property("editable", &Slider::set_editable, &Slider::is_editable);
    ClassDB::add_property("vertical", &Slider::set_vertical, &Slider::is_vertical);

    ClassDB::add_signal<Slider>("value_changed");
}

void HSlider::_bind_methods() {}
void VSlider::_bind_methods() {}