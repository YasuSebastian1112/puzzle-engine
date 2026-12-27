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

/*ciclo de vida*/

Button::Button(const String& p_name) : Interface(p_name) {
    set_size(Vector2(120.0f, 36.0f));
    set_focus_mode(FocusMode::All);
    set_process_input(true);
}

void Button::_on_theme_changed() {
    btn_flags |= FLAG_TEXT_SIZE_DIRTY;
    _invalidate_global_rect();
    queue_redraw();
}

Vector2 Button::_get_cached_text_size() const {
    if (text.empty()) return Vector2::ZERO;
    if (btn_flags & FLAG_TEXT_SIZE_DIRTY) {
        Ref<FontResource> active_font = get_theme_font("font");
        cached_text_size = active_font.is_valid() ? active_font->get_string_size(text) : Vector2::ZERO;
        btn_flags &= static_cast<uint8_t>(~FLAG_TEXT_SIZE_DIRTY);
    }
    return cached_text_size;
}

Ref<Texture> Button::_get_effective_icon() const {
    if (icon.is_valid() && icon->is_valid()) return icon;
    return get_theme_icon("icon");
}

void Button::_draw_textured_quad(RenderingGeometry* p_geometry, const Ref<Texture>& p_tex, const Rect2& p_rect, const Color& p_tint) {
    if (!p_geometry || !p_tex.is_valid() || !p_tex->is_valid()) return;

    float u0 = 0.0f, v_top = 0.0f, u1 = 1.0f, v_bot = 1.0f;
    if (const AtlasTexture* atlas = Object::cast_to<AtlasTexture>(p_tex.ptr())) {
        Rect2 uv = atlas->get_uv_rect();
        u0    = uv.position.x;
        v_top = uv.position.y;
        u1    = uv.position.x + uv.size.x;
        v_bot = uv.position.y + uv.size.y;
    }

    // la rotacion global es aplicada automaticamente por la pila 2d de renderinggeometry
    p_geometry->push_quad(
        Vector2(p_rect.position.x,                 p_rect.position.y),
        Vector2(p_rect.position.x + p_rect.size.x, p_rect.position.y),
        Vector2(p_rect.position.x + p_rect.size.x, p_rect.position.y + p_rect.size.y),
        Vector2(p_rect.position.x,                 p_rect.position.y + p_rect.size.y),
        Vector2(u0, v_top), Vector2(u1, v_top), Vector2(u1, v_bot), Vector2(u0, v_bot),
        p_tint,
        p_tex->get_rid()
    );
}

/*propiedades y estilos*/

Button::DrawMode Button::get_draw_mode() const {
    if (is_disabled()) return DrawMode::Disabled;
    if (btn_flags & FLAG_PRESSED) return DrawMode::Pressed;
    if (is_mouse_hovered()) return DrawMode::Hover;
    return DrawMode::Normal;
}

void Button::set_text(const String& p_text) {
    if (text != p_text) {
        text = p_text;
        btn_flags |= FLAG_TEXT_SIZE_DIRTY;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Button::set_flat(bool p_flat) {
    if (is_flat() != p_flat) {
        if (p_flat) btn_flags |= FLAG_FLAT;
        else        btn_flags &= static_cast<uint8_t>(~FLAG_FLAT);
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
    Vector2 clamped(std::max(0.0f, p_size.x), std::max(0.0f, p_size.y));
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
            if (btn_flags & FLAG_PRESSED) {
                btn_flags &= static_cast<uint8_t>(~FLAG_PRESSED);
                emit_signal("button_up");
            }
            release_focus();
        } else {
            btn_flags &= static_cast<uint8_t>(~FLAG_DISABLED);
        }
        queue_redraw();
    }
}

/*atajos sobre theme overrides*/

void Button::set_font(const Ref<FontResource>& p_font) {
    if (p_font.is_valid()) add_theme_font_override("font", p_font);
    else                   remove_theme_font_override("font");
}

Ref<FontResource> Button::get_font() const {
    return get_theme_font("font");
}

void Button::set_style_normal(const Ref<StyleBox>& p_style) {
    if (p_style.is_valid()) add_theme_stylebox_override("normal", p_style);
    else                    remove_theme_stylebox_override("normal");
}

Ref<StyleBox> Button::get_style_normal() const {
    return get_theme_stylebox("normal");
}

void Button::set_style_hover(const Ref<StyleBox>& p_style) {
    if (p_style.is_valid()) add_theme_stylebox_override("hover", p_style);
    else                    remove_theme_stylebox_override("hover");
}

Ref<StyleBox> Button::get_style_hover() const {
    return get_theme_stylebox("hover");
}

void Button::set_style_pressed(const Ref<StyleBox>& p_style) {
    if (p_style.is_valid()) add_theme_stylebox_override("pressed", p_style);
    else                    remove_theme_stylebox_override("pressed");
}

Ref<StyleBox> Button::get_style_pressed() const {
    return get_theme_stylebox("pressed");
}

void Button::set_style_disabled(const Ref<StyleBox>& p_style) {
    if (p_style.is_valid()) add_theme_stylebox_override("disabled", p_style);
    else                    remove_theme_stylebox_override("disabled");
}

Ref<StyleBox> Button::get_style_disabled() const {
    return get_theme_stylebox("disabled");
}

void Button::set_style_focus(const Ref<StyleBox>& p_style) {
    if (p_style.is_valid()) add_theme_stylebox_override("focus", p_style);
    else                    remove_theme_stylebox_override("focus");
}

Ref<StyleBox> Button::get_style_focus() const {
    return get_theme_stylebox("focus");
}

/*entrada dirigida por eventos*/

void Button::_on_pressed() {
    emit_signal("pressed");
    if (on_pressed_callback) {
        on_pressed_callback();
    }
}

void Button::_input(const Variant& p_event) {
    (void)p_event;

    bool pressed_now = (btn_flags & FLAG_PRESSED) != 0;

    // cancela estado presionado si el boton esta deshabilitado u oculto
    if (is_disabled() || !is_visible_in_tree()) {
        if (pressed_now) {
            btn_flags &= static_cast<uint8_t>(~FLAG_PRESSED);
            queue_redraw();
            emit_signal("button_up");
        }
        return;
    }

    const Input::Event& ev = Input::get_current_event();

    // interaccion por clic izquierdo de mouse
    if (ev.type == Input::EventType::MouseButton && ev.mouse_button == MouseButton::Left) {
        bool hovered_now = is_mouse_hovered();

        if (ev.pressed) {
            if (!Input::is_input_handled() && hovered_now) {
                grab_focus();
                btn_flags |= FLAG_PRESSED;
                queue_redraw();
                emit_signal("button_down");
                Input::set_input_as_handled();
            } else if (has_focus()) {
                release_focus();
            }
        } else if (pressed_now) {
            btn_flags &= static_cast<uint8_t>(~FLAG_PRESSED);
            queue_redraw();
            emit_signal("button_up");

            if (hovered_now && !Input::is_input_handled()) {
                _on_pressed();
                Input::set_input_as_handled();
            }
        }
        return;
    }

    // activacion por teclado (enter / space) cuando el boton posee foco
    if (ev.type == Input::EventType::Key && has_focus() && !ev.echo) {
        bool is_accept = (ev.key == Key::Enter || ev.key == Key::Space) && !ev.ctrl && !ev.alt;
        if (!is_accept) return;

        if (ev.pressed && !Input::is_input_handled()) {
            btn_flags |= FLAG_PRESSED;
            queue_redraw();
            emit_signal("button_down");
            Input::set_input_as_handled();
        } else if (!ev.pressed && pressed_now) {
            btn_flags &= static_cast<uint8_t>(~FLAG_PRESSED);
            queue_redraw();
            emit_signal("button_up");
            _on_pressed();
            Input::set_input_as_handled();
        }
    }
}

/*renderizado*/

void Button::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod  = get_global_modulate();
    DrawMode draw_mode = get_draw_mode();

    // renderiza textura directa o stylebox resuelto desde el tema
    if (texture.is_valid() && texture->is_valid()) {
        Color tint = Color::white();
        switch (draw_mode) {
            case DrawMode::Hover:    tint = Color(1.10f, 1.10f, 1.10f, 1.0f); break;
            case DrawMode::Pressed:  tint = Color(0.80f, 0.85f, 0.95f, 1.0f); break;
            case DrawMode::Disabled: tint = Color(0.55f, 0.55f, 0.55f, 0.6f); break;
            default: break;
        }
        _draw_textured_quad(p_geometry, texture, rect, tint * mod);
    } else if (!is_flat() || draw_mode != DrawMode::Normal) {
        Ref<StyleBox> active_style;
        switch (draw_mode) {
            case DrawMode::Hover:    active_style = get_theme_stylebox("hover");    break;
            case DrawMode::Pressed:  active_style = get_theme_stylebox("pressed");  break;
            case DrawMode::Disabled: active_style = get_theme_stylebox("disabled"); break;
            default:                 active_style = get_theme_stylebox("normal");   break;
        }

        if (active_style.is_valid()) {
            active_style->draw(p_geometry, rect, mod);
        }
    }

    // dibuja el contorno de foco sobre el boton activo
    if (has_focus() && !is_disabled()) {
        Ref<StyleBox> focus_sb = get_theme_stylebox("focus");
        if (focus_sb.is_valid()) {
            focus_sb->draw(p_geometry, rect, mod);
        }
    }

    float press_offset = (draw_mode == DrawMode::Pressed) ? 1.0f : 0.0f;
    Ref<Texture> eff_icon = _get_effective_icon();
    bool has_icon  = eff_icon.is_valid() && eff_icon->is_valid();
    bool show_text = !text.empty() && (icon_layout != IconLayout::IconOnly);

    // resuelve colores de texto e icono segun estado desde el tema
    Color active_text;
    switch (draw_mode) {
        case DrawMode::Hover:    active_text = get_theme_color("font_hover_color");    break;
        case DrawMode::Pressed:  active_text = get_theme_color("font_pressed_color");  break;
        case DrawMode::Disabled: active_text = get_theme_color("font_disabled_color"); break;
        default:                 active_text = get_theme_color("font_color");          break;
    }

    Color theme_icon_col = (draw_mode == DrawMode::Disabled)
        ? get_theme_color("icon_disabled_color")
        : get_theme_color("icon_normal_color");
    Color active_icon_col = theme_icon_col * icon_modulate;

    Ref<FontResource> active_font = get_theme_font("font");
    Vector2 text_sz = show_text ? _get_cached_text_size() : Vector2::ZERO;
    float icon_gap = static_cast<float>(std::max(0, get_theme_constant("h_separation")));

    // distribuye icono y texto segun iconlayout (arriba, izquierda o solo icono)
    if (has_icon) {
        if (icon_layout == IconLayout::IconOnly || !show_text) {
            Rect2 icon_r(
                std::floor(rect.position.x + (rect.size.x - icon_size.x) * 0.5f),
                std::floor(rect.position.y + (rect.size.y - icon_size.y) * 0.5f + press_offset),
                icon_size.x,
                icon_size.y
            );
            _draw_textured_quad(p_geometry, eff_icon, icon_r, active_icon_col * mod);
            return;
        }

        if (icon_layout == IconLayout::Top) {
            float total_h = icon_size.y + icon_gap + text_sz.y;
            float start_y = std::floor(rect.position.y + (rect.size.y - total_h) * 0.5f + press_offset);

            Rect2 icon_r(
                std::floor(rect.position.x + (rect.size.x - icon_size.x) * 0.5f),
                start_y,
                icon_size.x,
                icon_size.y
            );
            _draw_textured_quad(p_geometry, eff_icon, icon_r, active_icon_col * mod);

            if (active_font.is_valid()) {
                Vector2 text_pos(
                    std::floor(rect.position.x + (rect.size.x - text_sz.x) * 0.5f),
                    std::floor(start_y + icon_size.y + icon_gap)
                );
                active_font->draw_text(p_geometry, text_pos, text, active_text * mod);
            }
            return;
        }

        // iconlayout::left alinea el icono a la izquierda con la etiqueta a su derecha
        float pad_x = 10.0f;
        Rect2 icon_r(
            std::floor(rect.position.x + pad_x),
            std::floor(rect.position.y + (rect.size.y - icon_size.y) * 0.5f + press_offset),
            icon_size.x,
            icon_size.y
        );
        _draw_textured_quad(p_geometry, eff_icon, icon_r, active_icon_col * mod);

        if (active_font.is_valid()) {
            Vector2 text_pos(
                std::floor(icon_r.position.x + icon_r.size.x + icon_gap),
                std::floor(rect.position.y + (rect.size.y - text_sz.y) * 0.5f + press_offset)
            );
            active_font->draw_text(p_geometry, text_pos, text, active_text * mod);
        }
        return;
    }

    // dibuja la etiqueta centrada cuando el boton no tiene icono
    if (show_text && active_font.is_valid()) {
        Vector2 text_pos(
            std::floor(rect.position.x + (rect.size.x - text_sz.x) * 0.5f),
            std::floor(rect.position.y + (rect.size.y - text_sz.y) * 0.5f + press_offset)
        );
        active_font->draw_text(p_geometry, text_pos, text, active_text * mod);
    }
}

Vector2 Button::get_minimum_size() const {
    Vector2 min_sz = get_custom_minimum_size();
    Ref<Texture> eff_icon = _get_effective_icon();
    bool has_icon  = eff_icon.is_valid() && eff_icon->is_valid();
    bool show_text = !text.empty() && (icon_layout != IconLayout::IconOnly);
    Vector2 text_sz = show_text ? _get_cached_text_size() : Vector2::ZERO;
    float icon_gap  = static_cast<float>(std::max(0, get_theme_constant("h_separation")));

    if (has_icon) {
        if (icon_layout == IconLayout::Top) {
            min_sz.x = std::max(min_sz.x, std::max(icon_size.x, text_sz.x) + 16.0f);
            min_sz.y = std::max(min_sz.y, icon_size.y + (show_text ? (text_sz.y + icon_gap) : 0.0f) + 14.0f);
        } else if (icon_layout == IconLayout::IconOnly) {
            min_sz.x = std::max(min_sz.x, icon_size.x + 12.0f);
            min_sz.y = std::max(min_sz.y, icon_size.y + 12.0f);
        } else {
            min_sz.x = std::max(min_sz.x, icon_size.x + text_sz.x + icon_gap + 20.0f);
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
    ClassDB::add_property_group<Button>("Button");
    ClassDB::add_property("text",          &Button::set_text,          &Button::get_text);
    ClassDB::add_property("flat",          &Button::set_flat,          &Button::is_flat);
    ClassDB::add_property("disabled",      &Button::set_disabled,      &Button::is_disabled);
    ClassDB::add_property("texture",       &Button::set_texture,       &Button::get_texture);
    ClassDB::add_property("icon",          &Button::set_icon,          &Button::get_icon);
    ClassDB::add_property("icon_modulate", &Button::set_icon_modulate, &Button::get_icon_modulate);
    ClassDB::add_property("icon_size",     &Button::set_icon_size,     &Button::get_icon_size);
    ClassDB::add_property("icon_layout",   &Button::set_icon_layout,   &Button::get_icon_layout, PropertyHint::Enum, "IconLayout");

    // elementos de tema declarados para el inspector y el recurso theme
    ClassDB::bind_theme_color<Button>("font_color");
    ClassDB::bind_theme_color<Button>("font_hover_color");
    ClassDB::bind_theme_color<Button>("font_pressed_color");
    ClassDB::bind_theme_color<Button>("font_disabled_color");
    ClassDB::bind_theme_color<Button>("icon_normal_color");
    ClassDB::bind_theme_color<Button>("icon_disabled_color");

    ClassDB::bind_theme_constant<Button>("h_separation");
    ClassDB::bind_theme_font<Button>("font");
    ClassDB::bind_theme_font_size<Button>("font_size");
    ClassDB::bind_theme_icon<Button>("icon");

    ClassDB::bind_theme_stylebox<Button>("normal");
    ClassDB::bind_theme_stylebox<Button>("hover");
    ClassDB::bind_theme_stylebox<Button>("pressed");
    ClassDB::bind_theme_stylebox<Button>("disabled");
    ClassDB::bind_theme_stylebox<Button>("focus");

    ClassDB::bind_enum_constant<Button>("IconLayout", "Left",     IconLayout::Left);
    ClassDB::bind_enum_constant<Button>("IconLayout", "Top",      IconLayout::Top);
    ClassDB::bind_enum_constant<Button>("IconLayout", "IconOnly", IconLayout::IconOnly);

    ClassDB::add_signal<Button>("pressed",     {}, "Input");
    ClassDB::add_signal<Button>("button_down", {}, "Input");
    ClassDB::add_signal<Button>("button_up",   {}, "Input");
}