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
    : Interface(p_name), slider_flags(FLAG_EDITABLE | (p_vertical ? FLAG_VERTICAL : 0u)) {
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

void Slider::set_vertical(bool p_vertical) {
    if (is_vertical() != p_vertical) {
        if (p_vertical) slider_flags |= FLAG_VERTICAL;
        else            slider_flags &= static_cast<uint8_t>(~FLAG_VERTICAL);
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Slider::set_grabber_radius(float p_radius) {
    float clamped = std::max(3.0f, p_radius);
    if (grabber_radius != clamped) {
        grabber_radius = clamped;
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

void Slider::set_style_slider(const Ref<StyleBox>& p_style)                  { if (style_slider != p_style)                  { style_slider = p_style;                  queue_redraw(); } }
void Slider::set_style_grabber_area(const Ref<StyleBox>& p_style)            { if (style_grabber_area != p_style)            { style_grabber_area = p_style;            queue_redraw(); } }
void Slider::set_style_grabber_area_highlight(const Ref<StyleBox>& p_style)  { if (style_grabber_area_highlight != p_style)  { style_grabber_area_highlight = p_style;  queue_redraw(); } }
void Slider::set_track_texture(const Ref<Texture>& p_tex)                    { if (track_texture != p_tex)                   { track_texture = p_tex;                   queue_redraw(); } }
void Slider::set_icon_grabber(const Ref<Texture>& p_tex)                     { if (icon_grabber != p_tex)                    { icon_grabber = p_tex;                    queue_redraw(); } }
void Slider::set_icon_grabber_highlight(const Ref<Texture>& p_tex)           { if (icon_grabber_highlight != p_tex)          { icon_grabber_highlight = p_tex;          queue_redraw(); } }
void Slider::set_icon_grabber_disabled(const Ref<Texture>& p_tex)            { if (icon_grabber_disabled != p_tex)           { icon_grabber_disabled = p_tex;           queue_redraw(); } }

/*procesamiento y render*/

bool Slider::_consumes_focus_navigation(Side p_side) const {
    if (!is_editable()) return false;
    return is_vertical() ? (p_side == Side::Top || p_side == Side::Bottom)
                         : (p_side == Side::Left || p_side == Side::Right);
}

void Slider::_process(float p_delta) {
    Interface::_process(p_delta);

    if (!is_editable() || !is_visible_in_tree()) {
        slider_flags &= static_cast<uint8_t>(~FLAG_DRAGGING);
        return;
    }

    Vector2 mouse_pos = Input::get_mouse_position();

    if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
        if (is_mouse_hovered()) {
            grab_focus();
            slider_flags |= FLAG_DRAGGING;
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
        }
    }

    // Ajuste fino con teclado cuando el slider tiene el foco activo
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
        knob_center = Vector2(cx, knob_y);
    } else {
        float cy = rect.position.y + rect.size.y * 0.5f;
        float left_x = rect.position.x + grabber_radius;
        float usable = std::max(1.0f, rect.size.x - grabber_radius * 2.0f);
        float knob_x = left_x + usable * ratio;

        track_rect  = Rect2(left_x, cy - track_thickness * 0.5f, usable, track_thickness);
        fill_rect   = Rect2(left_x, cy - track_thickness * 0.5f, knob_x - left_x, track_thickness);
        knob_center = Vector2(knob_x, cy);
    }

    // Fondo de la pista usando textura de gradiente, StyleBox o rectangulo por defecto
    if (track_texture.is_valid() && track_texture->is_valid()) {
        _draw_texture_rect(p_geometry, track_texture, track_rect, Color::white() * mod);
    } else if (style_slider.is_valid()) {
        style_slider->draw(p_geometry, track_rect, mod);
    } else {
        p_geometry->draw_rect(track_rect, Color(0.14f, 0.16f, 0.21f, 1.0f) * mod, true);
    }

    // Area rellena cuando no hay textura de pista personalizada
    if (!track_texture.is_valid() || !track_texture->is_valid()) {
        const Ref<StyleBox>& active_area = (highlighted && style_grabber_area_highlight.is_valid())
            ? style_grabber_area_highlight
            : style_grabber_area;

        if (active_area.is_valid()) {
            active_area->draw(p_geometry, fill_rect, mod);
        } else {
            Color fill_col = editable_now ? Color(0.20f, 0.56f, 0.90f, 1.0f) : Color(0.32f, 0.34f, 0.38f, 0.6f);
            p_geometry->draw_rect(fill_rect, fill_col * mod, true);
        }
    }

    // Selector con textura segun estado o circulo vectorial de respaldo
    Ref<Texture> active_icon;
    if (!editable_now && icon_grabber_disabled.is_valid())      active_icon = icon_grabber_disabled;
    else if (highlighted && icon_grabber_highlight.is_valid())  active_icon = icon_grabber_highlight;
    else if (icon_grabber.is_valid())                           active_icon = icon_grabber;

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
    ClassDB::add_property("value", &Slider::set_value, &Slider::get_value);
    ClassDB::add_property("min",   &Slider::set_min,   &Slider::get_min);
    ClassDB::add_property("max",   &Slider::set_max,   &Slider::get_max);
    ClassDB::add_property("step",  &Slider::set_step,  &Slider::get_step);

    ClassDB::add_property_group<Slider>("Slider");
    ClassDB::add_property("editable",        &Slider::set_editable,        &Slider::is_editable);
    ClassDB::add_property("vertical",        &Slider::set_vertical,        &Slider::is_vertical);
    ClassDB::add_property("grabber_radius",  &Slider::set_grabber_radius,  &Slider::get_grabber_radius);
    ClassDB::add_property("track_thickness", &Slider::set_track_thickness, &Slider::get_track_thickness);

    ClassDB::add_property_group<Slider>("Theme Overrides");
    ClassDB::add_property_subgroup<Slider>("Styles");
    ClassDB::add_property("style_slider",                 &Slider::set_style_slider,                 &Slider::get_style_slider);
    ClassDB::add_property("style_grabber_area",           &Slider::set_style_grabber_area,           &Slider::get_style_grabber_area);
    ClassDB::add_property("style_grabber_area_highlight", &Slider::set_style_grabber_area_highlight, &Slider::get_style_grabber_area_highlight);

    ClassDB::add_property_subgroup<Slider>("Textures");
    ClassDB::add_property("track_texture",          &Slider::set_track_texture,          &Slider::get_track_texture);
    ClassDB::add_property("icon_grabber",           &Slider::set_icon_grabber,           &Slider::get_icon_grabber);
    ClassDB::add_property("icon_grabber_highlight", &Slider::set_icon_grabber_highlight, &Slider::get_icon_grabber_highlight);
    ClassDB::add_property("icon_grabber_disabled",  &Slider::set_icon_grabber_disabled,  &Slider::get_icon_grabber_disabled);

    ClassDB::add_signal<Slider>("value_changed", {}, "Input");
}

void HSlider::_bind_methods() {}
void VSlider::_bind_methods() {}