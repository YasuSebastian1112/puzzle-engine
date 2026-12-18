// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/spin_box.h"
#include "globals/input/input.h"
#include "core/class_db.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

/*ciclo de vida*/

SpinBox::SpinBox(const String& p_name) : Interface(p_name) {
    set_size(Vector2(120.0f, 30.0f));
    set_focus_mode(FocusMode::All);
}

/*utilidades internas*/

double SpinBox::_sanitize_value(double p_val) const {
    double v = std::clamp(p_val, min_value, max_value);
    if (step > 0.0) {
        v = std::round((v - min_value) / step) * step + min_value;
        v = std::clamp(v, min_value, max_value);
    }
    if (rounded) {
        v = std::round(v);
    }
    return v;
}

String SpinBox::_format_value() const {
    char buf[64];
    if (rounded || std::floor(step) == step) {
        std::snprintf(buf, sizeof(buf), "%.0f", value);
    } else {
        std::snprintf(buf, sizeof(buf), "%.2f", value);
    }
    return prefix + String(buf) + suffix;
}

Rect2 SpinBox::_get_up_button_rect(const Rect2& p_rect) const {
    float btn_w = 22.0f;
    float half_h = p_rect.size.y * 0.5f;
    return Rect2(p_rect.position.x + p_rect.size.x - btn_w, p_rect.position.y, btn_w, half_h);
}

Rect2 SpinBox::_get_down_button_rect(const Rect2& p_rect) const {
    float btn_w = 22.0f;
    float half_h = p_rect.size.y * 0.5f;
    return Rect2(p_rect.position.x + p_rect.size.x - btn_w, p_rect.position.y + half_h, btn_w, p_rect.size.y - half_h);
}

/*propiedades*/

void SpinBox::set_value(double p_value) {
    double sanitized = _sanitize_value(p_value);
    if (value != sanitized) {
        value = sanitized;
        queue_redraw();
        emit_signal("value_changed");
        if (on_value_changed_callback) on_value_changed_callback(value);
    }
}

void SpinBox::set_min(double p_min) {
    min_value = p_min;
    if (max_value < min_value) max_value = min_value;
    set_value(value);
}

void SpinBox::set_max(double p_max) {
    max_value = p_max;
    if (min_value > max_value) min_value = max_value;
    set_value(value);
}

void SpinBox::set_step(double p_step) {
    step = std::max(0.0001, p_step);
    set_value(value);
}

void SpinBox::set_rounded(bool p_rounded) {
    if (rounded != p_rounded) {
        rounded = p_rounded;
        set_value(value);
        queue_redraw();
    }
}

void SpinBox::set_editable(bool p_editable) {
    if (editable != p_editable) {
        editable = p_editable;
        if (!editable) dragging = false;
        queue_redraw();
    }
}

void SpinBox::set_prefix(const String& p_prefix) {
    if (prefix != p_prefix) {
        prefix = p_prefix;
        queue_redraw();
    }
}

void SpinBox::set_suffix(const String& p_suffix) {
    if (suffix != p_suffix) {
        suffix = p_suffix;
        queue_redraw();
    }
}

void SpinBox::set_font(const Ref<FontResource>& p_font) {
    if (font != p_font) {
        font = p_font;
        queue_redraw();
    }
}

/*procesamiento y render*/

bool SpinBox::_consumes_focus_navigation(Side p_side) const {
    return editable && (p_side == Side::Top || p_side == Side::Bottom);
}

void SpinBox::_process(float p_delta) {
    Interface::_process(p_delta);

    if (!editable || !is_visible_in_tree()) {
        dragging = false;
        return;
    }

    Rect2 rect = get_global_rect();
    Vector2 mouse_pos = Input::get_mouse_position();

    if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
        if (is_mouse_hovered()) {
            grab_focus();
            if (_get_up_button_rect(rect).has_point(mouse_pos)) {
                set_value(value + step);
            } else if (_get_down_button_rect(rect).has_point(mouse_pos)) {
                set_value(value - step);
            } else {
                // Inicia arrastre horizontal para ajustar el valor continuamente
                dragging = true;
                drag_start_x = mouse_pos.x;
                drag_start_value = value;
            }
        } else {
            release_focus();
        }
    }

    if (dragging) {
        if (Input::is_mouse_button_pressed(MouseButton::Left)) {
            float delta_px = mouse_pos.x - drag_start_x;
            double steps = std::floor(delta_px / 4.0f);
            set_value(drag_start_value + steps * step);
        } else {
            dragging = false;
        }
    }

    // Ajuste con rueda del mouse sobre el control
    if (is_mouse_hovered()) {
        float scroll_y = Input::get_mouse_scroll().y;
        if (scroll_y > 0.0f) set_value(value + step);
        else if (scroll_y < 0.0f) set_value(value - step);
    }

    // Ajuste por teclado con flechas arriba/abajo cuando tiene foco
    if (has_focus()) {
        if (Input::is_action_just_pressed("ui_up")) {
            set_value(value + step);
        } else if (Input::is_action_just_pressed("ui_down")) {
            set_value(value - step);
        }
    }
}

void SpinBox::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();

    Color bg_col = editable ? Color(0.11f, 0.13f, 0.17f, 1.0f) : Color(0.09f, 0.09f, 0.11f, 0.7f);
    Color border_col = has_focus() ? Color(0.24f, 0.62f, 0.96f, 1.0f) : Color(0.30f, 0.34f, 0.42f, 1.0f);

    p_geometry->draw_rect(rect, bg_col * mod, true);
    p_geometry->draw_rect(rect, border_col * mod, false, has_focus() ? 2.0f : 1.0f);

    // Dibuja los botones laterales de incremento y decremento
    Rect2 up_r = _get_up_button_rect(rect);
    Rect2 down_r = _get_down_button_rect(rect);
    Color btn_bg(0.18f, 0.21f, 0.27f, 1.0f);

    p_geometry->draw_rect(up_r, btn_bg * mod, true);
    p_geometry->draw_rect(up_r, border_col * mod, false, 1.0f);
    p_geometry->draw_rect(down_r, btn_bg * mod, true);
    p_geometry->draw_rect(down_r, border_col * mod, false, 1.0f);

    Ref<FontResource> active_font = font.is_valid() ? font : FontResource::get_default_font(15);
    if (active_font.is_valid()) {
        String formatted = _format_value();
        Vector2 text_sz = active_font->get_string_size(formatted);
        Vector2 text_pos(
            std::floor(rect.position.x + 8.0f),
            std::floor(rect.position.y + (rect.size.y - text_sz.y) * 0.5f)
        );
        Color text_col = editable ? Color(0.95f, 0.95f, 0.98f, 1.0f) : Color(0.65f, 0.65f, 0.70f, 0.7f);
        active_font->draw_text(p_geometry, text_pos, formatted, text_col * mod);

        // Simbolos de incremento y decremento centrados en sus botones
        Vector2 plus_sz = active_font->get_string_size("+");
        active_font->draw_text(
            p_geometry,
            Vector2(std::floor(up_r.position.x + (up_r.size.x - plus_sz.x) * 0.5f),
                    std::floor(up_r.position.y + (up_r.size.y - plus_sz.y) * 0.5f)),
            "+", text_col * mod
        );

        Vector2 minus_sz = active_font->get_string_size("-");
        active_font->draw_text(
            p_geometry,
            Vector2(std::floor(down_r.position.x + (down_r.size.x - minus_sz.x) * 0.5f),
                    std::floor(down_r.position.y + (down_r.size.y - minus_sz.y) * 0.5f)),
            "-", text_col * mod
        );
    }
}

Vector2 SpinBox::get_minimum_size() const {
    Vector2 min_sz = get_custom_minimum_size();
    return Vector2(std::max(min_sz.x, 80.0f), std::max(min_sz.y, 28.0f));
}

/*registro de clase*/

void SpinBox::_bind_methods() {
    ClassDB::add_property("value",    &SpinBox::set_value,    &SpinBox::get_value);
    ClassDB::add_property("min",      &SpinBox::set_min,      &SpinBox::get_min);
    ClassDB::add_property("max",      &SpinBox::set_max,      &SpinBox::get_max);
    ClassDB::add_property("step",     &SpinBox::set_step,     &SpinBox::get_step);
    ClassDB::add_property("rounded",  &SpinBox::set_rounded,  &SpinBox::is_rounded);
    ClassDB::add_property("editable", &SpinBox::set_editable, &SpinBox::is_editable);
    ClassDB::add_property("prefix",   &SpinBox::set_prefix,   &SpinBox::get_prefix);
    ClassDB::add_property("suffix",   &SpinBox::set_suffix,   &SpinBox::get_suffix);
    ClassDB::add_property("font",     &SpinBox::set_font,     &SpinBox::get_font);

    ClassDB::add_signal<SpinBox>("value_changed");
}