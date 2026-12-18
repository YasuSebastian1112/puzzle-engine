// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/color_picker_button.h"
#include "globals/input/input.h"
#include "core/class_db.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

/*ciclo de vida*/

ColorPickerButton::ColorPickerButton(const String& p_name) : Button(p_name) {
    set_text("");
    set_size(Vector2(64.0f, 28.0f));
    _sync_hsv_from_color();
}

/*conversiones hsv y hex*/

void ColorPickerButton::_sync_hsv_from_color() {
    float cmax = std::max({ color.r, color.g, color.b });
    float cmin = std::min({ color.r, color.g, color.b });
    float delta = cmax - cmin;

    val = cmax;
    sat = (cmax > 0.0001f) ? (delta / cmax) : 0.0f;

    if (delta > 0.0001f) {
        if (cmax == color.r) {
            hue = std::fmod((color.g - color.b) / delta, 6.0f) / 6.0f;
        } else if (cmax == color.g) {
            hue = (((color.b - color.r) / delta) + 2.0f) / 6.0f;
        } else {
            hue = (((color.r - color.g) / delta) + 4.0f) / 6.0f;
        }
        if (hue < 0.0f) hue += 1.0f;
    }
}

void ColorPickerButton::_apply_hsv_to_color() {
    Color next = Color::from_hsv(hue, sat, val, edit_alpha ? color.a : 1.0f);
    if (next != color) {
        color = next;
        queue_redraw();
        emit_signal("color_changed");
        if (on_color_changed_cb) on_color_changed_cb(color);
    }
}

String ColorPickerButton::_format_hex() const {
    uint32_t rgba = color.to_rgba32();
    char buf[16];
    if (edit_alpha) {
        std::snprintf(buf, sizeof(buf), "#%08X", rgba);
    } else {
        std::snprintf(buf, sizeof(buf), "#%06X", (rgba >> 8) & 0xFFFFFF);
    }
    return String(buf);
}

/*propiedades*/

void ColorPickerButton::set_pick_color(const Color& p_color) {
    Color next = p_color.clamped();
    if (!edit_alpha) next.a = 1.0f;

    if (color != next) {
        color = next;
        _sync_hsv_from_color();
        queue_redraw();
        emit_signal("color_changed");
        if (on_color_changed_cb) on_color_changed_cb(color);
    }
}

void ColorPickerButton::set_edit_alpha(bool p_edit) {
    if (edit_alpha != p_edit) {
        edit_alpha = p_edit;
        if (!edit_alpha && color.a != 1.0f) {
            color.a = 1.0f;
            emit_signal("color_changed");
        }
        queue_redraw();
    }
}

/*geometria del selector flotante*/

Rect2 ColorPickerButton::_get_popup_rect(const Rect2& p_btn_rect) const {
    float popup_w = 220.0f;
    float popup_h = edit_alpha ? 236.0f : 210.0f;
    return Rect2(p_btn_rect.position.x, p_btn_rect.position.y + p_btn_rect.size.y + 4.0f, popup_w, popup_h);
}

Rect2 ColorPickerButton::_get_sv_rect(const Rect2& p_popup) const {
    return Rect2(p_popup.position.x + 10.0f, p_popup.position.y + 10.0f, 168.0f, 156.0f);
}

Rect2 ColorPickerButton::_get_hue_rect(const Rect2& p_popup) const {
    return Rect2(p_popup.position.x + 188.0f, p_popup.position.y + 10.0f, 22.0f, 156.0f);
}

Rect2 ColorPickerButton::_get_alpha_rect(const Rect2& p_popup) const {
    return Rect2(p_popup.position.x + 10.0f, p_popup.position.y + 176.0f, 200.0f, 18.0f);
}

/*procesamiento y render*/

void ColorPickerButton::_process(float p_delta) {
    bool was_pressed = (get_draw_mode() == DrawMode::Pressed);
    Button::_process(p_delta);

    if (is_disabled() || !is_visible_in_tree()) {
        popup_open = false;
        drag_target = DragTarget::None;
        return;
    }

    Rect2 btn_rect = get_global_rect();
    Vector2 mouse_pos = Input::get_mouse_position();

    if (popup_open) {
        Rect2 popup_r = _get_popup_rect(btn_rect);
        Rect2 sv_r    = _get_sv_rect(popup_r);
        Rect2 hue_r   = _get_hue_rect(popup_r);
        Rect2 alpha_r = _get_alpha_rect(popup_r);

        if (Input::is_key_just_pressed(Key::Escape)) {
            popup_open = false;
            drag_target = DragTarget::None;
            return;
        }

        if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
            if (sv_r.has_point(mouse_pos)) {
                drag_target = DragTarget::SV;
            } else if (hue_r.has_point(mouse_pos)) {
                drag_target = DragTarget::Hue;
            } else if (edit_alpha && alpha_r.has_point(mouse_pos)) {
                drag_target = DragTarget::Alpha;
            } else if (!popup_r.has_point(mouse_pos) && !btn_rect.has_point(mouse_pos)) {
                popup_open = false;
                drag_target = DragTarget::None;
                return;
            }
        }

        if (drag_target != DragTarget::None) {
            if (Input::is_mouse_button_pressed(MouseButton::Left)) {
                if (drag_target == DragTarget::SV) {
                    sat = std::clamp((mouse_pos.x - sv_r.position.x) / sv_r.size.x, 0.0f, 1.0f);
                    val = 1.0f - std::clamp((mouse_pos.y - sv_r.position.y) / sv_r.size.y, 0.0f, 1.0f);
                    _apply_hsv_to_color();
                } else if (drag_target == DragTarget::Hue) {
                    hue = std::clamp((mouse_pos.y - hue_r.position.y) / hue_r.size.y, 0.0f, 0.9999f);
                    _apply_hsv_to_color();
                } else if (drag_target == DragTarget::Alpha) {
                    color.a = std::clamp((mouse_pos.x - alpha_r.position.x) / alpha_r.size.x, 0.0f, 1.0f);
                    queue_redraw();
                    emit_signal("color_changed");
                    if (on_color_changed_cb) on_color_changed_cb(color);
                }
            } else {
                drag_target = DragTarget::None;
            }
        }
        return;
    }

    // Abre el selector al completar el clic sobre el boton
    bool clicked = was_pressed && is_mouse_hovered() && Input::is_mouse_button_just_released(MouseButton::Left);
    if (clicked) {
        popup_open = true;
        _sync_hsv_from_color();
    }
}

void ColorPickerButton::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();

    // Fondo base del boton y muestra de color interior
    p_geometry->draw_rect(rect, Color(0.14f, 0.16f, 0.20f, 1.0f) * mod, true);
    Rect2 swatch(rect.position.x + 3.0f, rect.position.y + 3.0f,
                 std::max(0.0f, rect.size.x - 6.0f), std::max(0.0f, rect.size.y - 6.0f));
    p_geometry->draw_rect(swatch, color * mod, true);

    Color border_col = has_focus() ? Color(0.24f, 0.62f, 0.96f, 1.0f) : Color(0.36f, 0.40f, 0.48f, 1.0f);
    p_geometry->draw_rect(rect, border_col * mod, false, has_focus() ? 2.0f : 1.0f);

    if (!popup_open) return;

    Rect2 popup_r = _get_popup_rect(rect);
    Rect2 sv_r    = _get_sv_rect(popup_r);
    Rect2 hue_r   = _get_hue_rect(popup_r);

    p_geometry->draw_rect(popup_r, Color(0.11f, 0.12f, 0.16f, 0.98f) * mod, true);
    p_geometry->draw_rect(popup_r, Color(0.30f, 0.34f, 0.42f, 1.0f) * mod, false, 1.0f);

    // Dibuja el plano de Saturacion/Valor mediante cuadricula discreta HSV
    constexpr int SV_STEPS = 14;
    float cell_w = sv_r.size.x / static_cast<float>(SV_STEPS);
    float cell_h = sv_r.size.y / static_cast<float>(SV_STEPS);
    for (int y = 0; y < SV_STEPS; ++y) {
        float v = 1.0f - (static_cast<float>(y) + 0.5f) / static_cast<float>(SV_STEPS);
        for (int x = 0; x < SV_STEPS; ++x) {
            float s = (static_cast<float>(x) + 0.5f) / static_cast<float>(SV_STEPS);
            Color cell_c = Color::from_hsv(hue, s, v, 1.0f);
            p_geometry->draw_rect(
                Rect2(sv_r.position.x + x * cell_w, sv_r.position.y + y * cell_h, cell_w + 0.5f, cell_h + 0.5f),
                cell_c * mod, true
            );
        }
    }
    p_geometry->draw_rect(sv_r, Color(0.32f, 0.36f, 0.44f, 1.0f) * mod, false, 1.0f);

    // Indicador circular de seleccion actual en el plano SV
    Vector2 sv_cursor(sv_r.position.x + sat * sv_r.size.x, sv_r.position.y + (1.0f - val) * sv_r.size.y);
    p_geometry->draw_circle(sv_cursor, 5.0f, Color::white() * mod, false, 16);

    // Dibuja la barra vertical de matiz (Hue)
    constexpr int HUE_STEPS = 24;
    float strip_h = hue_r.size.y / static_cast<float>(HUE_STEPS);
    for (int i = 0; i < HUE_STEPS; ++i) {
        float h = static_cast<float>(i) / static_cast<float>(HUE_STEPS);
        p_geometry->draw_rect(
            Rect2(hue_r.position.x, hue_r.position.y + i * strip_h, hue_r.size.x, strip_h + 0.5f),
            Color::from_hsv(h, 1.0f, 1.0f, 1.0f) * mod, true
        );
    }
    p_geometry->draw_rect(hue_r, Color(0.32f, 0.36f, 0.44f, 1.0f) * mod, false, 1.0f);

    float hue_y = hue_r.position.y + hue * hue_r.size.y;
    p_geometry->draw_line(
        Vector2(hue_r.position.x - 2.0f, hue_y),
        Vector2(hue_r.position.x + hue_r.size.x + 2.0f, hue_y),
        Color::white() * mod, 2.0f
    );

    // Barra horizontal de opacidad cuando edit_alpha esta activo
    if (edit_alpha) {
        Rect2 alpha_r = _get_alpha_rect(popup_r);
        p_geometry->draw_rect(alpha_r, Color(0.18f, 0.19f, 0.22f, 1.0f) * mod, true);
        p_geometry->draw_rect(Rect2(alpha_r.position.x, alpha_r.position.y, alpha_r.size.x * color.a, alpha_r.size.y),
                              Color(color.r, color.g, color.b, 1.0f) * mod, true);
        p_geometry->draw_rect(alpha_r, Color(0.32f, 0.36f, 0.44f, 1.0f) * mod, false, 1.0f);
    }

    // Muestra codigo hexadecimal en la parte inferior del selector
    Ref<FontResource> active_font = get_font().is_valid() ? get_font() : FontResource::get_default_font(13);
    if (active_font.is_valid()) {
        String hex = _format_hex();
        float hex_y = edit_alpha ? (popup_r.position.y + 204.0f) : (popup_r.position.y + 178.0f);
        active_font->draw_text(p_geometry, Vector2(std::floor(popup_r.position.x + 10.0f), std::floor(hex_y)),
                               hex, Color(0.88f, 0.90f, 0.95f, 1.0f) * mod);
    }
}

/*registro de clase*/

void ColorPickerButton::_bind_methods() {
    ClassDB::add_property("color",      &ColorPickerButton::set_pick_color, &ColorPickerButton::get_pick_color);
    ClassDB::add_property("edit_alpha", &ColorPickerButton::set_edit_alpha, &ColorPickerButton::is_editing_alpha);

    ClassDB::add_signal<ColorPickerButton>("color_changed");
}