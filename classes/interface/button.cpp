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
#include <algorithm>
#include <cmath>

/*estilos compartidos*/

static Ref<StyleBox> make_flat_style(const Color& p_bg, const Color& p_border, float p_border_w = 1.0f, bool p_draw_center = true) {
    StyleBoxFlat* sb = new StyleBoxFlat();
    sb->set_bg_color(p_bg);
    sb->set_border_color(p_border);
    sb->set_border_width(p_border_w);
    sb->set_draw_center(p_draw_center);
    return Ref<StyleBox>(sb);
}

static const Ref<StyleBox>& get_default_btn_normal() {
    static Ref<StyleBox> s = make_flat_style(Color(0.18f, 0.20f, 0.25f, 1.0f), Color(0.32f, 0.36f, 0.44f, 1.0f), 1.0f);
    return s;
}

static const Ref<StyleBox>& get_default_btn_hover() {
    static Ref<StyleBox> s = make_flat_style(Color(0.24f, 0.28f, 0.35f, 1.0f), Color(0.45f, 0.50f, 0.60f, 1.0f), 1.0f);
    return s;
}

static const Ref<StyleBox>& get_default_btn_pressed() {
    static Ref<StyleBox> s = make_flat_style(Color(0.12f, 0.50f, 0.85f, 1.0f), Color(0.25f, 0.68f, 1.00f, 1.0f), 1.0f);
    return s;
}

static const Ref<StyleBox>& get_default_btn_disabled() {
    static Ref<StyleBox> s = make_flat_style(Color(0.12f, 0.12f, 0.15f, 0.6f), Color(0.22f, 0.24f, 0.28f, 0.5f), 1.0f);
    return s;
}

static const Ref<StyleBox>& get_default_btn_focus() {
    static Ref<StyleBox> s = make_flat_style(Color(0.0f, 0.0f, 0.0f, 0.0f), Color(0.20f, 0.58f, 0.92f, 1.0f), 2.0f, false);
    return s;
}

/*ciclo de vida*/

Button::Button(const String& p_name) : Interface(p_name) {
    set_size(Vector2(120.0f, 36.0f));
    set_focus_mode(FocusMode::All);
}

void Button::_ensure_default_font() const {
    if (!font.is_valid()) {
        const_cast<Button*>(this)->font = FontResource::get_default_font(16);
        btn_flags |= FLAG_TEXT_SIZE_DIRTY;
    }
}

void Button::_ensure_default_styles() const {
    // Reutiliza instancias compartidas de StyleBox para evitar asignaciones por cada boton
    Button* self = const_cast<Button*>(this);
    if (!self->style_normal.is_valid())   self->style_normal   = get_default_btn_normal();
    if (!self->style_hover.is_valid())    self->style_hover    = get_default_btn_hover();
    if (!self->style_pressed.is_valid())  self->style_pressed  = get_default_btn_pressed();
    if (!self->style_disabled.is_valid()) self->style_disabled = get_default_btn_disabled();
    if (!self->style_focus.is_valid())    self->style_focus    = get_default_btn_focus();
}

Vector2 Button::_get_cached_text_size() const {
    if (text.empty()) return Vector2::ZERO;
    _ensure_default_font();
    if (btn_flags & FLAG_TEXT_SIZE_DIRTY) {
        cached_text_size = font.is_valid() ? font->get_string_size(text) : Vector2::ZERO;
        btn_flags &= static_cast<uint8_t>(~FLAG_TEXT_SIZE_DIRTY);
    }
    return cached_text_size;
}

void Button::_draw_rotated_quad(RenderingGeometry* p_geometry, const Ref<Texture>& p_tex, const Rect2& p_rect, const Color& p_tint, float p_rot) const {
    if (!p_geometry || !p_tex.is_valid() || !p_tex->is_valid()) return;

    float u0 = 0.0f, v_top = 0.0f, u1 = 1.0f, v_bot = 1.0f;
    if (const AtlasTexture* atlas = Object::cast_to<AtlasTexture>(p_tex.ptr())) {
        Rect2 uv = atlas->get_uv_rect();
        u0    = uv.position.x;
        v_top = uv.position.y;
        u1    = uv.position.x + uv.size.x;
        v_bot = uv.position.y + uv.size.y;
    }

    Vector2 v0(p_rect.position.x,                 p_rect.position.y);
    Vector2 v1(p_rect.position.x + p_rect.size.x, p_rect.position.y);
    Vector2 v2(p_rect.position.x + p_rect.size.x, p_rect.position.y + p_rect.size.y);
    Vector2 v3(p_rect.position.x,                 p_rect.position.y + p_rect.size.y);

    // Rota los 4 vertices alrededor del pivote global cuando el boton o su contenedor estan rotados
    if (std::abs(p_rot) > 0.0001f) {
        v0 = rotate_point_around_pivot(v0, p_rot);
        v1 = rotate_point_around_pivot(v1, p_rot);
        v2 = rotate_point_around_pivot(v2, p_rot);
        v3 = rotate_point_around_pivot(v3, p_rot);
    }

    p_geometry->push_quad(
        v0, v1, v2, v3,
        Vector2(u0, v_top), Vector2(u1, v_top), Vector2(u1, v_bot), Vector2(u0, v_bot),
        p_tint,
        p_tex->get_rid()
    );
}

/*propiedades y estilos*/

void Button::set_text(const String& p_text) {
    if (text != p_text) {
        text = p_text;
        btn_flags |= FLAG_TEXT_SIZE_DIRTY;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Button::set_font(const Ref<FontResource>& p_font) {
    if (font != p_font) {
        font = p_font;
        btn_flags |= FLAG_TEXT_SIZE_DIRTY;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Button::set_texture(const Ref<Texture>& p_texture) {
    if (texture != p_texture) {
        texture = p_texture;
        queue_redraw();
    }
}

void Button::set_icon(const Ref<Texture>& p_icon) {
    if (icon != p_icon) {
        icon = p_icon;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Button::set_icon_modulate(const Color& p_color) {
    if (icon_modulate != p_color) {
        icon_modulate = p_color;
        queue_redraw();
    }
}

void Button::set_icon_size(const Vector2& p_size) {
    Vector2 clamped(std::max(8.0f, p_size.x), std::max(8.0f, p_size.y));
    if (icon_size != clamped) {
        icon_size = clamped;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Button::set_icon_layout(IconLayout p_layout) {
    if (icon_layout != p_layout) {
        icon_layout = p_layout;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Button::set_disabled(bool p_disabled) {
    if (is_disabled() != p_disabled) {
        if (p_disabled) {
            btn_flags |= FLAG_DISABLED;
            release_focus();
        } else {
            btn_flags &= static_cast<uint8_t>(~FLAG_DISABLED);
        }
        queue_redraw();
    }
}

void Button::set_style_normal(const Ref<StyleBox>& p_style)   { if (style_normal != p_style)   { style_normal = p_style;   queue_redraw(); } }
void Button::set_style_hover(const Ref<StyleBox>& p_style)    { if (style_hover != p_style)    { style_hover = p_style;    queue_redraw(); } }
void Button::set_style_pressed(const Ref<StyleBox>& p_style)  { if (style_pressed != p_style)  { style_pressed = p_style;  queue_redraw(); } }
void Button::set_style_disabled(const Ref<StyleBox>& p_style) { if (style_disabled != p_style) { style_disabled = p_style; queue_redraw(); } }
void Button::set_style_focus(const Ref<StyleBox>& p_style)    { if (style_focus != p_style)    { style_focus = p_style;    queue_redraw(); } }

/*procesamiento y render*/

void Button::_process(float p_delta) {
    Interface::_process(p_delta);

    bool pressed_now = (btn_flags & FLAG_PRESSED) != 0;

    // Cancela interaccion y foco si el boton esta deshabilitado u oculto
    if (is_disabled() || !is_visible_in_tree()) {
        if (pressed_now) {
            btn_flags &= static_cast<uint8_t>(~FLAG_PRESSED);
            emit_signal("button_up");
        }
        release_focus();
        current_draw_mode = DrawMode::Disabled;
        return;
    }

    bool hovered_now = is_mouse_hovered();
    if (hovered_now) btn_flags |= FLAG_HOVERED;
    else             btn_flags &= static_cast<uint8_t>(~FLAG_HOVERED);

    if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
        if (hovered_now) grab_focus();
        else             release_focus();
    }

    // Activacion por teclado mediante ui_accept cuando el boton tiene foco
    if (has_focus()) {
        if (Input::is_action_just_pressed("ui_accept")) {
            btn_flags |= FLAG_PRESSED;
            current_draw_mode = DrawMode::Pressed;
            emit_signal("button_down");
            return;
        } else if (pressed_now && Input::is_action_pressed("ui_accept")) {
            current_draw_mode = DrawMode::Pressed;
            return;
        } else if (pressed_now && Input::is_action_just_released("ui_accept")) {
            btn_flags &= static_cast<uint8_t>(~FLAG_PRESSED);
            current_draw_mode = hovered_now ? DrawMode::Hover : DrawMode::Normal;
            emit_signal("button_up");
            emit_signal("pressed");
            if (on_pressed_callback) on_pressed_callback();
            return;
        }
    }

    // Activacion por puntero cuando el cursor se encuentra sobre el boton
    if (hovered_now) {
        if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
            btn_flags |= FLAG_PRESSED;
            current_draw_mode = DrawMode::Pressed;
            emit_signal("button_down");
        } else if (pressed_now && Input::is_mouse_button_pressed(MouseButton::Left)) {
            current_draw_mode = DrawMode::Pressed;
        } else if (pressed_now && Input::is_mouse_button_just_released(MouseButton::Left)) {
            btn_flags &= static_cast<uint8_t>(~FLAG_PRESSED);
            current_draw_mode = DrawMode::Hover;
            emit_signal("button_up");
            emit_signal("pressed");
            if (on_pressed_callback) on_pressed_callback();
        } else {
            btn_flags &= static_cast<uint8_t>(~FLAG_PRESSED);
            current_draw_mode = DrawMode::Hover;
        }
    } else {
        if (pressed_now && !Input::is_mouse_button_pressed(MouseButton::Left)) {
            btn_flags &= static_cast<uint8_t>(~FLAG_PRESSED);
            emit_signal("button_up");
        }
        current_draw_mode = DrawMode::Normal;
    }
}

void Button::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod  = get_global_modulate();
    float rot  = get_global_rotation();

    // Renderiza textura directa rotada o StyleBox por estado
    if (texture.is_valid() && texture->is_valid()) {
        Color tint = Color::white();
        switch (current_draw_mode) {
            case DrawMode::Hover:    tint = Color(1.10f, 1.10f, 1.10f, 1.0f); break;
            case DrawMode::Pressed:  tint = Color(0.80f, 0.85f, 0.95f, 1.0f); break;
            case DrawMode::Disabled: tint = Color(0.55f, 0.55f, 0.55f, 0.6f); break;
            default: break;
        }
        _draw_rotated_quad(p_geometry, texture, rect, tint * mod, rot);
    } else {
        _ensure_default_styles();
        const Ref<StyleBox>* active_style = &style_normal;
        switch (current_draw_mode) {
            case DrawMode::Hover:    active_style = &style_hover; break;
            case DrawMode::Pressed:  active_style = &style_pressed; break;
            case DrawMode::Disabled: active_style = &style_disabled; break;
            default: break;
        }

        if (active_style->is_valid()) {
            (*active_style)->draw(p_geometry, rect, mod);
        }
    }

    // Dibuja el contorno de foco sobre el boton activo
    if (has_focus() && !is_disabled()) {
        const Ref<StyleBox>& focus_sb = style_focus.is_valid() ? style_focus : get_default_btn_focus();
        if (focus_sb.is_valid()) {
            focus_sb->draw(p_geometry, rect, mod);
        }
    }

    float press_offset = (current_draw_mode == DrawMode::Pressed) ? 1.0f : 0.0f;
    bool has_icon  = icon.is_valid() && icon->is_valid();
    bool show_text = !text.empty() && (icon_layout != IconLayout::IconOnly);

    Color active_text = (current_draw_mode == DrawMode::Disabled)
        ? Color(color_text.r, color_text.g, color_text.b, color_text.a * 0.45f)
        : color_text;

    Color active_icon_col = (current_draw_mode == DrawMode::Disabled)
        ? Color(icon_modulate.r, icon_modulate.g, icon_modulate.b, icon_modulate.a * 0.45f)
        : icon_modulate;

    Vector2 text_sz = show_text ? _get_cached_text_size() : Vector2::ZERO;

    // Distribuye icono y texto segun IconLayout (arriba, izquierda o solo icono)
    if (has_icon) {
        constexpr float ICON_GAP = 6.0f;

        if (icon_layout == IconLayout::IconOnly || !show_text) {
            Rect2 icon_r(
                std::floor(rect.position.x + (rect.size.x - icon_size.x) * 0.5f),
                std::floor(rect.position.y + (rect.size.y - icon_size.y) * 0.5f + press_offset),
                icon_size.x,
                icon_size.y
            );
            _draw_rotated_quad(p_geometry, icon, icon_r, active_icon_col * mod, rot);
            return;
        }

        if (icon_layout == IconLayout::Top) {
            float total_h = icon_size.y + ICON_GAP + text_sz.y;
            float start_y = std::floor(rect.position.y + (rect.size.y - total_h) * 0.5f + press_offset);

            Rect2 icon_r(
                std::floor(rect.position.x + (rect.size.x - icon_size.x) * 0.5f),
                start_y,
                icon_size.x,
                icon_size.y
            );
            _draw_rotated_quad(p_geometry, icon, icon_r, active_icon_col * mod, rot);

            if (font.is_valid()) {
                Vector2 text_pos(
                    std::floor(rect.position.x + (rect.size.x - text_sz.x) * 0.5f),
                    std::floor(start_y + icon_size.y + ICON_GAP)
                );
                font->draw_text(p_geometry, text_pos, text, active_text * mod);
            }
            return;
        }

        // IconLayout::Left alinea el icono a la izquierda con la etiqueta a su derecha
        float pad_x = 10.0f;
        Rect2 icon_r(
            std::floor(rect.position.x + pad_x),
            std::floor(rect.position.y + (rect.size.y - icon_size.y) * 0.5f + press_offset),
            icon_size.x,
            icon_size.y
        );
        _draw_rotated_quad(p_geometry, icon, icon_r, active_icon_col * mod, rot);

        if (font.is_valid()) {
            Vector2 text_pos(
                std::floor(icon_r.position.x + icon_r.size.x + ICON_GAP),
                std::floor(rect.position.y + (rect.size.y - text_sz.y) * 0.5f + press_offset)
            );
            font->draw_text(p_geometry, text_pos, text, active_text * mod);
        }
        return;
    }

    // Dibuja la etiqueta centrada cuando el boton no tiene icono
    if (show_text && font.is_valid()) {
        Vector2 text_pos(
            std::floor(rect.position.x + (rect.size.x - text_sz.x) * 0.5f),
            std::floor(rect.position.y + (rect.size.y - text_sz.y) * 0.5f + press_offset)
        );
        font->draw_text(p_geometry, text_pos, text, active_text * mod);
    }
}

Vector2 Button::get_minimum_size() const {
    Vector2 min_sz = get_custom_minimum_size();
    bool has_icon  = icon.is_valid() && icon->is_valid();
    bool show_text = !text.empty() && (icon_layout != IconLayout::IconOnly);
    Vector2 text_sz = show_text ? _get_cached_text_size() : Vector2::ZERO;

    if (has_icon) {
        if (icon_layout == IconLayout::Top) {
            min_sz.x = std::max(min_sz.x, std::max(icon_size.x, text_sz.x) + 16.0f);
            min_sz.y = std::max(min_sz.y, icon_size.y + (show_text ? (text_sz.y + 6.0f) : 0.0f) + 14.0f);
        } else if (icon_layout == IconLayout::IconOnly) {
            min_sz.x = std::max(min_sz.x, icon_size.x + 12.0f);
            min_sz.y = std::max(min_sz.y, icon_size.y + 12.0f);
        } else {
            min_sz.x = std::max(min_sz.x, icon_size.x + text_sz.x + 26.0f);
            min_sz.y = std::max(min_sz.y, std::max(icon_size.y, text_sz.y) + 10.0f);
        }
    } else if (show_text) {
        min_sz.x = std::max(min_sz.x, text_sz.x + 24.0f);
        min_sz.y = std::max(min_sz.y, text_sz.y + 12.0f);
    }

    return Vector2(std::max(min_sz.x, 32.0f), std::max(min_sz.y, 26.0f));
}

/*registro de clase*/

void Button::_bind_methods() {
    ClassDB::add_property("text",           &Button::set_text,           &Button::get_text);
    ClassDB::add_property("disabled",       &Button::set_disabled,       &Button::is_disabled);
    ClassDB::add_property("font",           &Button::set_font,           &Button::get_font);
    ClassDB::add_property("texture",        &Button::set_texture,        &Button::get_texture);
    ClassDB::add_property("icon",           &Button::set_icon,           &Button::get_icon);
    ClassDB::add_property("icon_modulate",  &Button::set_icon_modulate,  &Button::get_icon_modulate);
    ClassDB::add_property("icon_size",      &Button::set_icon_size,      &Button::get_icon_size);
    ClassDB::add_property("icon_layout",    &Button::set_icon_layout,    &Button::get_icon_layout, PropertyHint::Enum, "IconLayout");
    ClassDB::add_property("style_normal",   &Button::set_style_normal,   &Button::get_style_normal);
    ClassDB::add_property("style_hover",    &Button::set_style_hover,    &Button::get_style_hover);
    ClassDB::add_property("style_pressed",  &Button::set_style_pressed,  &Button::get_style_pressed);
    ClassDB::add_property("style_disabled", &Button::set_style_disabled, &Button::get_style_disabled);
    ClassDB::add_property("style_focus",    &Button::set_style_focus,    &Button::get_style_focus);

    ClassDB::bind_enum_constant<Button>("IconLayout", "Left",     IconLayout::Left);
    ClassDB::bind_enum_constant<Button>("IconLayout", "Top",      IconLayout::Top);
    ClassDB::bind_enum_constant<Button>("IconLayout", "IconOnly", IconLayout::IconOnly);

    ClassDB::add_signal<Button>("pressed");
    ClassDB::add_signal<Button>("button_down");
    ClassDB::add_signal<Button>("button_up");
}