// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/button.h"
#include "classes/resources/atlas_texture.h"
#include "globals/input/input.h"
#include "core/class_db.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "licenses_generated/default_font.h"
#include <cmath>

static Ref<StyleBox> make_flat_style(const Color& p_bg, const Color& p_border, float p_border_w = 1.0f, bool p_draw_center = true) {
    StyleBoxFlat* sb = new StyleBoxFlat();
    sb->set_bg_color(p_bg);
    sb->set_border_color(p_border);
    sb->set_border_width(p_border_w);
    sb->set_draw_center(p_draw_center);
    return Ref<StyleBox>(sb);
}

Button::Button(const String& p_name) : Interface(p_name) {
    set_size(Vector2(120.0f, 36.0f));
    set_focus_mode(FocusMode::All);
}

void Button::_ensure_default_font() const {
    if (!font.is_valid()) {
        const_cast<Button*>(this)->font = FontResource::get_default_font(16);
    }
}

void Button::_ensure_default_styles() const {
    Button* self = const_cast<Button*>(this);
    if (!self->style_normal.is_valid()) {
        self->style_normal = make_flat_style(Color(0.18f, 0.20f, 0.25f, 1.0f), Color(0.32f, 0.36f, 0.44f, 1.0f), 1.0f);
    }
    if (!self->style_hover.is_valid()) {
        self->style_hover = make_flat_style(Color(0.24f, 0.28f, 0.35f, 1.0f), Color(0.45f, 0.50f, 0.60f, 1.0f), 1.0f);
    }
    if (!self->style_pressed.is_valid()) {
        self->style_pressed = make_flat_style(Color(0.12f, 0.50f, 0.85f, 1.0f), Color(0.25f, 0.68f, 1.00f, 1.0f), 1.0f);
    }
    if (!self->style_disabled.is_valid()) {
        self->style_disabled = make_flat_style(Color(0.12f, 0.12f, 0.15f, 0.6f), Color(0.22f, 0.24f, 0.28f, 0.5f), 1.0f);
    }
    if (!self->style_focus.is_valid()) {
        self->style_focus = make_flat_style(Color(0.0f, 0.0f, 0.0f, 0.0f), Color(0.20f, 0.58f, 0.92f, 1.0f), 2.0f, false);
    }
}

void Button::set_text(const String& p_text) {
    if (text != p_text) {
        text = p_text;
        queue_redraw();
    }
}

void Button::set_font(const Ref<FontResource>& p_font) {
    if (font != p_font) {
        font = p_font;
        queue_redraw();
    }
}

void Button::set_texture(const Ref<Texture>& p_texture) {
    if (texture != p_texture) {
        texture = p_texture;
        queue_redraw();
    }
}

void Button::set_disabled(bool p_disabled) {
    if (disabled != p_disabled) {
        disabled = p_disabled;
        if (disabled) release_focus();
        queue_redraw();
    }
}

void Button::set_style_normal(const Ref<StyleBox>& p_style)   { style_normal = p_style;   queue_redraw(); }
void Button::set_style_hover(const Ref<StyleBox>& p_style)    { style_hover = p_style;    queue_redraw(); }
void Button::set_style_pressed(const Ref<StyleBox>& p_style)  { style_pressed = p_style;  queue_redraw(); }
void Button::set_style_disabled(const Ref<StyleBox>& p_style) { style_disabled = p_style; queue_redraw(); }
void Button::set_style_focus(const Ref<StyleBox>& p_style)    { style_focus = p_style;    queue_redraw(); }


void Button::_process(float p_delta) {
    Interface::_process(p_delta);

    if (disabled || !is_visible_in_tree()) {
        if (is_pressed) {
            is_pressed = false;
            emit_signal("button_up");
        }
        release_focus();
        current_draw_mode = DrawMode::Disabled;
        return;
    }

    is_hovered = is_mouse_hovered();

    if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
        if (is_hovered) {
            grab_focus();
        } else {
            release_focus();
        }
    }

    if (has_focus()) {
        if (Input::is_action_just_pressed("ui_accept")) {
            is_pressed = true;
            current_draw_mode = DrawMode::Pressed;
            emit_signal("button_down");
            return;
        } else if (is_pressed && Input::is_action_pressed("ui_accept")) {
            current_draw_mode = DrawMode::Pressed;
            return;
        } else if (is_pressed && Input::is_action_just_released("ui_accept")) {
            is_pressed = false;
            current_draw_mode = is_hovered ? DrawMode::Hover : DrawMode::Normal;
            emit_signal("button_up");
            emit_signal("pressed");
            if (on_pressed_callback) {
                on_pressed_callback();
            }
            return;
        }
    }

    if (is_hovered) {
        if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
            is_pressed = true;
            current_draw_mode = DrawMode::Pressed;
            emit_signal("button_down");
        } else if (is_pressed && Input::is_mouse_button_pressed(MouseButton::Left)) {
            current_draw_mode = DrawMode::Pressed;
        } else if (is_pressed && Input::is_mouse_button_just_released(MouseButton::Left)) {
            is_pressed = false;
            current_draw_mode = DrawMode::Hover;
            emit_signal("button_up");
            emit_signal("pressed");
            if (on_pressed_callback) {
                on_pressed_callback();
            }
        } else {
            is_pressed = false;
            current_draw_mode = DrawMode::Hover;
        }
    } else {
        if (is_pressed && !Input::is_mouse_button_pressed(MouseButton::Left)) {
            is_pressed = false;
            emit_signal("button_up");
        }
        current_draw_mode = DrawMode::Normal;
    }
}

void Button::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry || !is_visible_in_tree()) return;

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();

    if (texture.is_valid() && texture->is_valid()) {
        Color tint(1.0f, 1.0f, 1.0f, 1.0f);
        switch (current_draw_mode) {
            case DrawMode::Hover:    tint = Color(1.10f, 1.10f, 1.10f, 1.0f); break;
            case DrawMode::Pressed:  tint = Color(0.80f, 0.85f, 0.95f, 1.0f); break;
            case DrawMode::Disabled: tint = Color(0.55f, 0.55f, 0.55f, 0.6f); break;
            default: break;
        }

        float u0 = 0.0f, v_top = 0.0f, u1 = 1.0f, v_bot = 1.0f;
        if (const AtlasTexture* atlas = Object::cast_to<AtlasTexture>(texture.ptr())) {
            Rect2 uv = atlas->get_uv_rect();
            u0    = uv.position.x;
            v_top = uv.position.y;
            u1    = uv.position.x + uv.size.x;
            v_bot = uv.position.y + uv.size.y;
        }

        Vector2 v0(rect.position.x,               rect.position.y);
        Vector2 v1(rect.position.x + rect.size.x, rect.position.y);
        Vector2 v2(rect.position.x + rect.size.x, rect.position.y + rect.size.y);
        Vector2 v3(rect.position.x,               rect.position.y + rect.size.y);

        p_geometry->push_quad(
            v0, v1, v2, v3,
            Vector2(u0, v_top), Vector2(u1, v_top), Vector2(u1, v_bot), Vector2(u0, v_bot),
            tint * mod,
            texture->get_rid()
        );

        if (has_focus() && !disabled && style_focus.is_valid()) {
            style_focus->draw(p_geometry, rect, mod);
        }
    } else {
        _ensure_default_styles();
        Ref<StyleBox> active_style = style_normal;
        switch (current_draw_mode) {
            case DrawMode::Hover:    active_style = style_hover; break;
            case DrawMode::Pressed:  active_style = style_pressed; break;
            case DrawMode::Disabled: active_style = style_disabled; break;
            default: break;
        }

        if (active_style.is_valid()) {
            active_style->draw(p_geometry, rect, mod);
        }

        if (has_focus() && !disabled && style_focus.is_valid()) {
            style_focus->draw(p_geometry, rect, mod);
        }
    }

    if (!text.empty()) {
        _ensure_default_font();
        if (font.is_valid()) {
            Vector2 text_sz = font->get_string_size(text);
            float press_offset = (current_draw_mode == DrawMode::Pressed) ? 1.0f : 0.0f;

            Vector2 text_pos(
                std::floor(rect.position.x + (rect.size.x - text_sz.x) * 0.5f),
                std::floor(rect.position.y + (rect.size.y - text_sz.y) * 0.5f + press_offset)
            );

            Color active_text = (current_draw_mode == DrawMode::Disabled)
                ? Color(color_text.r, color_text.g, color_text.b, color_text.a * 0.45f)
                : color_text;

            font->draw_text(p_geometry, text_pos, text, active_text * mod);
        }
    }
}

Vector2 Button::get_minimum_size() const {
    _ensure_default_font();
    Vector2 min_sz = get_custom_minimum_size();
    if (font.is_valid() && !text.empty()) {
        Vector2 text_sz = font->get_string_size(text);
        min_sz.x = std::max(min_sz.x, text_sz.x + 24.0f);
        min_sz.y = std::max(min_sz.y, text_sz.y + 12.0f);
    }
    return Vector2(std::max(min_sz.x, 40.0f), std::max(min_sz.y, 28.0f));
}

void Button::_bind_methods() {
    ClassDB::add_property("text", &Button::set_text, &Button::get_text);
    ClassDB::add_property("disabled", &Button::set_disabled, &Button::is_disabled);
    ClassDB::add_property("font", &Button::set_font, &Button::get_font);
    ClassDB::add_property("texture", &Button::set_texture, &Button::get_texture);

    ClassDB::add_property("style_normal", &Button::set_style_normal, &Button::get_style_normal);
    ClassDB::add_property("style_hover", &Button::set_style_hover, &Button::get_style_hover);
    ClassDB::add_property("style_pressed", &Button::set_style_pressed, &Button::get_style_pressed);
    ClassDB::add_property("style_disabled", &Button::set_style_disabled, &Button::get_style_disabled);
    ClassDB::add_property("style_focus", &Button::set_style_focus, &Button::get_style_focus);

    ClassDB::add_signal<Button>("pressed");
    ClassDB::add_signal<Button>("button_down");
    ClassDB::add_signal<Button>("button_up");
}