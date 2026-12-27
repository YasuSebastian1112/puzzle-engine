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
    : Interface(p_name),
      slider_flags(FLAG_EDITABLE | FLAG_SCROLLABLE | (p_vertical ? FLAG_VERTICAL : 0u)) {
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
    if (is_rounded()) {
        v = std::round(v);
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
    if (is_vertical()) {
        float usable = std::max(1.0f, rect.size.y - grabber_radius * 2.0f);
        float rel = (rect.position.y + rect.size.y - grabber_radius - p_mouse_pos.y) / usable;
        set_ratio(static_cast<double>(rel));
    } else {
        float usable = std::max(1.0f, rect.size.x - grabber_radius * 2.0f);
        float rel = (p_mouse_pos.x - (rect.position.x + grabber_radius)) / usable;
        set_ratio(static_cast<double>(rel));
    }
}

void Slider::_draw_texture_rect(RenderingGeometry* p_geometry, const Ref<Texture>& p_tex, const Rect2& p_rect, const Color& p_tint) {
    if (!p_geometry || !p_tex.is_valid() || !p_tex->is_valid()) return;

    p_geometry->push_quad(
        Vector2(p_rect.position.x, p_rect.position.y),
        Vector2(p_rect.position.x + p_rect.size.x, p_rect.position.y),
        Vector2(p_rect.position.x + p_rect.size.x, p_rect.position.y + p_rect.size.y),
        Vector2(p_rect.position.x, p_rect.position.y + p_rect.size.y),
        Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(1.0f, 1.0f), Vector2(0.0f, 1.0f),
        p_tint,
        p_tex->get_rid()
    );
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

void Slider::set_rounded(bool p_rounded) {
    if (is_rounded() != p_rounded) {
        if (p_rounded) slider_flags |= FLAG_ROUNDED;
        else           slider_flags &= static_cast<uint8_t>(~FLAG_ROUNDED);
        set_value(value);
        queue_redraw();
    }
}

void Slider::set_editable(bool p_editable) {
    if (is_editable() != p_editable) {
        if (p_editable) {
            slider_flags |= FLAG_EDITABLE;
        } else {
            slider_flags &= static_cast<uint8_t>(~(FLAG_EDITABLE | FLAG_DRAGGING));
        }
        queue_redraw();
    }
}

void Slider::set_scrollable(bool p_scrollable) {
    if (is_scrollable() != p_scrollable) {
        if (p_scrollable) slider_flags |= FLAG_SCROLLABLE;
        else              slider_flags &= static_cast<uint8_t>(~FLAG_SCROLLABLE);
    }
}

void Slider::set_vertical(bool p_vertical) {
    if (is_vertical() != p_vertical) {
        if (p_vertical) slider_flags |= FLAG_VERTICAL;
        else            slider_flags &= static_cast<uint8_t>(~FLAG_VERTICAL);
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Slider::set_tick_count(int p_count) {
    int clamped = std::max(0, p_count);
    if (tick_count != clamped) {
        tick_count = clamped;
        queue_redraw();
    }
}

void Slider::set_ticks_on_borders(bool p_on_borders) {
    if (get_ticks_on_borders() != p_on_borders) {
        if (p_on_borders) slider_flags |= FLAG_TICKS_ON_BORDERS;
        else              slider_flags &= static_cast<uint8_t>(~FLAG_TICKS_ON_BORDERS);
        queue_redraw();
    }
}

void Slider::set_grabber_radius(float p_radius) {
    float clamped = std::max(3.0f, p_radius);
    if (grabber_radius != clamped) {
        grabber_radius = clamped;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Slider::set_track_thickness(float p_thickness) {
    float clamped = std::max(2.0f, p_thickness);
    if (track_thickness != clamped) {
        track_thickness = clamped;
        queue_redraw();
    }
}

void Slider::set_track_texture(const Ref<Texture>& p_tex) {
    if (track_texture != p_tex) {
        track_texture = p_tex;
        queue_redraw();
    }
}

/*atajos sobre theme overrides*/

void Slider::set_style_slider(const Ref<StyleBox>& p_style) {
    if (p_style.is_valid()) add_theme_stylebox_override("slider", p_style);
    else                    remove_theme_stylebox_override("slider");
}
Ref<StyleBox> Slider::get_style_slider() const { return get_theme_stylebox("slider"); }

void Slider::set_style_grabber_area(const Ref<StyleBox>& p_style) {
    if (p_style.is_valid()) add_theme_stylebox_override("grabber_area", p_style);
    else                    remove_theme_stylebox_override("grabber_area");
}
Ref<StyleBox> Slider::get_style_grabber_area() const { return get_theme_stylebox("grabber_area"); }

void Slider::set_style_grabber_area_highlight(const Ref<StyleBox>& p_style) {
    if (p_style.is_valid()) add_theme_stylebox_override("grabber_area_highlight", p_style);
    else                    remove_theme_stylebox_override("grabber_area_highlight");
}
Ref<StyleBox> Slider::get_style_grabber_area_highlight() const { return get_theme_stylebox("grabber_area_highlight"); }

void Slider::set_icon_grabber(const Ref<Texture>& p_tex) {
    if (p_tex.is_valid()) add_theme_icon_override("grabber", p_tex);
    else                  remove_theme_icon_override("grabber");
}
Ref<Texture> Slider::get_icon_grabber() const { return get_theme_icon("grabber"); }

void Slider::set_icon_grabber_highlight(const Ref<Texture>& p_tex) {
    if (p_tex.is_valid()) add_theme_icon_override("grabber_highlight", p_tex);
    else                  remove_theme_icon_override("grabber_highlight");
}
Ref<Texture> Slider::get_icon_grabber_highlight() const { return get_theme_icon("grabber_highlight"); }

void Slider::set_icon_grabber_disabled(const Ref<Texture>& p_tex) {
    if (p_tex.is_valid()) add_theme_icon_override("grabber_disabled", p_tex);
    else                  remove_theme_icon_override("grabber_disabled");
}
Ref<Texture> Slider::get_icon_grabber_disabled() const { return get_theme_icon("grabber_disabled"); }

/*procesamiento y render*/

bool Slider::_consumes_focus_navigation(Side p_side) const {
    if (!is_editable()) return false;
    return is_vertical() ? (p_side == Side::Top || p_side == Side::Bottom)
                         : (p_side == Side::Left || p_side == Side::Right);
}

void Slider::_process(float p_delta) {
    Interface::_process(p_delta);

    if (!is_editable() || !is_visible_in_tree()) {
        if (slider_flags & FLAG_DRAGGING) {
            slider_flags &= static_cast<uint8_t>(~FLAG_DRAGGING);
            emit_signal("drag_ended");
        }
        return;
    }

    Vector2 mouse_pos = Input::get_mouse_position();

    if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
        if (is_mouse_hovered()) {
            grab_focus();
            slider_flags |= FLAG_DRAGGING;
            emit_signal("drag_started");
            _update_value_from_mouse(mouse_pos);
        } else {
            release_focus();
        }
    }

    if (slider_flags & FLAG_DRAGGING) {
        if (Input::is_mouse_button_pressed(MouseButton::Left)) {
            _update_value_from_mouse(mouse_pos);
        } else {
            slider_flags &= static_cast<uint8_t>(~FLAG_DRAGGING);
            emit_signal("drag_ended");
        }
    }

    // ajuste con rueda del mouse cuando el puntero esta sobre el slider
    if (is_scrollable() && is_mouse_hovered()) {
        float wheel_y = Input::get_mouse_scroll().y;
        if (wheel_y != 0.0f) {
            double inc = (step > 0.0) ? step : (max_value - min_value) * 0.05;
            set_value(value + (wheel_y > 0.0f ? inc : -inc));
        }
    }

    // ajuste fino con teclado cuando el slider tiene el foco activo
    if (has_focus()) {
        double inc = (step > 0.0) ? step : (max_value - min_value) * 0.05;
        if (is_vertical()) {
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
    bool editable_now = is_editable();
    bool dragging_now = (slider_flags & FLAG_DRAGGING) != 0;
    bool highlighted  = editable_now && (dragging_now || is_mouse_hovered() || has_focus());
    float grabber_off = static_cast<float>(get_theme_constant("grabber_offset"));

    Rect2 track_rect;
    Rect2 fill_rect;
    Vector2 knob_center;

    if (is_vertical()) {
        float cx = rect.position.x + rect.size.x * 0.5f;
        float top_y = rect.position.y + grabber_radius;
        float usable = std::max(1.0f, rect.size.y - grabber_radius * 2.0f);
        float knob_y = top_y + usable * (1.0f - ratio);

        track_rect  = Rect2(cx - track_thickness * 0.5f, top_y, track_thickness, usable);
        fill_rect   = Rect2(cx - track_thickness * 0.5f, knob_y, track_thickness, (top_y + usable) - knob_y);
        knob_center = Vector2(cx + grabber_off, knob_y);
    } else {
        float cy = rect.position.y + rect.size.y * 0.5f;
        float left_x = rect.position.x + grabber_radius;
        float usable = std::max(1.0f, rect.size.x - grabber_radius * 2.0f);
        float knob_x = left_x + usable * ratio;

        track_rect  = Rect2(left_x, cy - track_thickness * 0.5f, usable, track_thickness);
        fill_rect   = Rect2(left_x, cy - track_thickness * 0.5f, knob_x - left_x, track_thickness);
        knob_center = Vector2(knob_x, cy + grabber_off);
    }

    // fondo de la pista usando textura, stylebox del tema o rectangulo por defecto
    Ref<StyleBox> sb_slider = get_theme_stylebox("slider");
    if (track_texture.is_valid() && track_texture->is_valid()) {
        _draw_texture_rect(p_geometry, track_texture, track_rect, Color::white() * mod);
    } else if (sb_slider.is_valid()) {
        sb_slider->draw(p_geometry, track_rect, mod);
    } else {
        p_geometry->draw_rect(track_rect, Color(0.14f, 0.16f, 0.21f, 1.0f) * mod, true);
    }

    // marcas de division (ticks) si tick_count > 1
    if (tick_count > 1) {
        Ref<Texture> tick_tex = get_theme_icon("tick");
        Color tick_col(0.55f, 0.60f, 0.70f, 0.75f);
        int start_i = get_ticks_on_borders() ? 0 : 1;
        int end_i   = get_ticks_on_borders() ? tick_count : (tick_count - 1);

        for (int i = start_i; i < end_i; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(tick_count - 1);
            Rect2 tr;
            if (is_vertical()) {
                float ty = track_rect.position.y + track_rect.size.y * (1.0f - t);
                tr = Rect2(track_rect.position.x - 3.0f, std::floor(ty), track_rect.size.x + 6.0f, 1.5f);
            } else {
                float tx = track_rect.position.x + track_rect.size.x * t;
                tr = Rect2(std::floor(tx), track_rect.position.y - 3.0f, 1.5f, track_rect.size.y + 6.0f);
            }
            if (tick_tex.is_valid() && tick_tex->is_valid()) {
                _draw_texture_rect(p_geometry, tick_tex, tr, Color::white() * mod);
            } else {
                p_geometry->draw_rect(tr, tick_col * mod, true);
            }
        }
    }

    // area rellena cuando no hay textura de pista personalizada
    if (!track_texture.is_valid() || !track_texture->is_valid()) {
        Ref<StyleBox> sb_area = highlighted ? get_theme_stylebox("grabber_area_highlight") : get_theme_stylebox("grabber_area");
        if (!sb_area.is_valid()) sb_area = get_theme_stylebox("grabber_area");

        if (sb_area.is_valid()) {
            sb_area->draw(p_geometry, fill_rect, mod);
        } else {
            Color fill_col = editable_now ? Color(0.20f, 0.56f, 0.90f, 1.0f) : Color(0.32f, 0.34f, 0.38f, 0.6f);
            p_geometry->draw_rect(fill_rect, fill_col * mod, true);
        }
    }

    // selector con icono del tema segun estado o circulo vectorial de respaldo
    Ref<Texture> active_icon;
    if (!editable_now)     active_icon = get_theme_icon("grabber_disabled");
    else if (highlighted)  active_icon = get_theme_icon("grabber_highlight");
    if (!active_icon.is_valid()) active_icon = get_theme_icon("grabber");

    if (active_icon.is_valid() && active_icon->is_valid()) {
        float d = grabber_radius * 2.0f;
        Rect2 icon_r(std::floor(knob_center.x - grabber_radius), std::floor(knob_center.y - grabber_radius), d, d);
        _draw_texture_rect(p_geometry, active_icon, icon_r, Color::white() * mod);
    } else {
        Color knob_col = dragging_now ? Color::white()
                       : highlighted  ? Color(0.88f, 0.94f, 1.0f, 1.0f)
                       : Color(0.72f, 0.76f, 0.84f, 1.0f);
        p_geometry->draw_circle(knob_center, grabber_radius, knob_col * mod, true, 18);
    }
}

Vector2 Slider::get_minimum_size() const {
    Vector2 min_sz = get_custom_minimum_size();
    if (is_vertical()) {
        return Vector2(std::max(min_sz.x, grabber_radius * 2.0f + 4.0f), std::max(min_sz.y, 48.0f));
    }
    return Vector2(std::max(min_sz.x, 48.0f), std::max(min_sz.y, grabber_radius * 2.0f + 4.0f));
}

/*registro de clase*/

void Slider::_bind_methods() {
    ClassDB::add_property_group<Slider>("Range");
    ClassDB::add_property("value",   &Slider::set_value,   &Slider::get_value);
    ClassDB::add_property("min",     &Slider::set_min,     &Slider::get_min);
    ClassDB::add_property("max",     &Slider::set_max,     &Slider::get_max);
    ClassDB::add_property("step",    &Slider::set_step,    &Slider::get_step);
    ClassDB::add_property("rounded", &Slider::set_rounded, &Slider::is_rounded);

    ClassDB::add_property_group<Slider>("Slider");
    ClassDB::add_property("editable",         &Slider::set_editable,         &Slider::is_editable);
    ClassDB::add_property("scrollable",       &Slider::set_scrollable,       &Slider::is_scrollable);
    ClassDB::add_property("vertical",         &Slider::set_vertical,         &Slider::is_vertical);
    ClassDB::add_property("tick_count",       &Slider::set_tick_count,       &Slider::get_tick_count);
    ClassDB::add_property("ticks_on_borders", &Slider::set_ticks_on_borders, &Slider::get_ticks_on_borders);
    ClassDB::add_property("grabber_radius",   &Slider::set_grabber_radius,   &Slider::get_grabber_radius);
    ClassDB::add_property("track_thickness",  &Slider::set_track_thickness,  &Slider::get_track_thickness);
    ClassDB::add_property("track_texture",    &Slider::set_track_texture,    &Slider::get_track_texture);

    // elementos de tema equivalentes a slider en godot
    ClassDB::bind_theme_constant<Slider>("center_grabber");
    ClassDB::bind_theme_constant<Slider>("grabber_offset");

    ClassDB::bind_theme_icon<Slider>("grabber");
    ClassDB::bind_theme_icon<Slider>("grabber_highlight");
    ClassDB::bind_theme_icon<Slider>("grabber_disabled");
    ClassDB::bind_theme_icon<Slider>("tick");

    ClassDB::bind_theme_stylebox<Slider>("slider");
    ClassDB::bind_theme_stylebox<Slider>("grabber_area");
    ClassDB::bind_theme_stylebox<Slider>("grabber_area_highlight");

    ClassDB::add_signal<Slider>("value_changed", {}, "Input");
    ClassDB::add_signal<Slider>("drag_started",  {}, "Input");
    ClassDB::add_signal<Slider>("drag_ended",    {}, "Input");
}

void HSlider::_bind_methods() {}
void VSlider::_bind_methods() {}