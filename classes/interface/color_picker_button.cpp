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

std::vector<Color> ColorPickerButton::s_presets;
std::vector<Color> ColorPickerButton::s_recents;
bool ColorPickerButton::s_presets_initialized = false;

static constexpr float PI_CP = 3.14159265358979323846f;

/*presets y recientes compartidos*/

const std::vector<Color>& ColorPickerButton::get_presets() {
    if (!s_presets_initialized) {
        s_presets_initialized = true;
        s_presets = {
            Color::white(), Color::black(), Color::from_hex("#E03131"),
            Color::from_hex("#F08C00"), Color::from_hex("#FAB005"), Color::from_hex("#2F9E44"),
            Color::from_hex("#1971C2"), Color::from_hex("#7048E8")
        };
    }
    return s_presets;
}

const std::vector<Color>& ColorPickerButton::get_recents() {
    return s_recents;
}

void ColorPickerButton::add_preset(const Color& p_color) {
    get_presets();
    for (const Color& c : s_presets) {
        if (c.is_equal_approx(p_color, 0.01f)) return;
    }
    if (s_presets.size() >= 16) s_presets.erase(s_presets.begin());
    s_presets.push_back(p_color);
}

void ColorPickerButton::push_recent(const Color& p_color) {
    s_recents.erase(
        std::remove_if(s_recents.begin(), s_recents.end(),
            [&p_color](const Color& p_c) { return p_c.is_equal_approx(p_color, 0.01f); }),
        s_recents.end()
    );
    s_recents.insert(s_recents.begin(), p_color);
    if (s_recents.size() > 8) s_recents.resize(8);
}

/*ciclo de vida*/

ColorPickerButton::ColorPickerButton(const String& p_name) : Button(p_name) {
    set_text("");
    set_size(Vector2(64.0f, 28.0f));
    _sync_hsv_from_color();
}

/*generacion de texturas suaves*/

void ColorPickerButton::_ensure_textures() {
    // Barra vertical de matiz (1x256 con filtrado lineal para transicion totalmente suave)
    if (!hue_tex.is_valid()) {
        std::vector<uint8_t> px(256 * 4);
        for (int y = 0; y < 256; ++y) {
            Color c = Color::from_hsv(static_cast<float>(y) / 255.0f, 1.0f, 1.0f, 1.0f);
            px[y * 4 + 0] = static_cast<uint8_t>(c.r * 255.0f);
            px[y * 4 + 1] = static_cast<uint8_t>(c.g * 255.0f);
            px[y * 4 + 2] = static_cast<uint8_t>(c.b * 255.0f);
            px[y * 4 + 3] = 255;
        }
        hue_tex = new Texture2D();
        hue_tex->create_from_rgba8(1, 256, px.data(), true);
    }

    // Patron de ajedrez para visualizar transparencias
    if (!checker_tex.is_valid()) {
        constexpr int S = 16;
        std::vector<uint8_t> px(S * S * 4);
        for (int y = 0; y < S; ++y) {
            for (int x = 0; x < S; ++x) {
                bool light = (((x / 8) + (y / 8)) % 2) == 0;
                uint8_t v = light ? 150 : 95;
                size_t i = (static_cast<size_t>(y) * S + x) * 4;
                px[i + 0] = v; px[i + 1] = v; px[i + 2] = v; px[i + 3] = 255;
            }
        }
        checker_tex = new Texture2D();
        checker_tex->create_from_rgba8(S, S, px.data(), false);
    }

    if (picker_shape == PickerShape::HSVRectangle && (!sv_tex.is_valid() || std::abs(cached_sv_hue - hue) > 0.001f)) {
        _rebuild_sv_texture();
    }
    if (picker_shape == PickerShape::HSVWheel && (!wheel_tex.is_valid() || std::abs(cached_wheel_val - val) > 0.005f)) {
        _rebuild_wheel_texture();
    }
}

void ColorPickerButton::_rebuild_sv_texture() {
    constexpr int S = 128;
    std::vector<uint8_t> px(S * S * 4);
    for (int y = 0; y < S; ++y) {
        float v = 1.0f - static_cast<float>(y) / static_cast<float>(S - 1);
        for (int x = 0; x < S; ++x) {
            float s = static_cast<float>(x) / static_cast<float>(S - 1);
            Color c = Color::from_hsv(hue, s, v, 1.0f);
            size_t i = (static_cast<size_t>(y) * S + x) * 4;
            px[i + 0] = static_cast<uint8_t>(c.r * 255.0f);
            px[i + 1] = static_cast<uint8_t>(c.g * 255.0f);
            px[i + 2] = static_cast<uint8_t>(c.b * 255.0f);
            px[i + 3] = 255;
        }
    }
    if (!sv_tex.is_valid()) sv_tex = new Texture2D();
    sv_tex->create_from_rgba8(S, S, px.data(), true);
    cached_sv_hue = hue;
}

void ColorPickerButton::_rebuild_wheel_texture() {
    constexpr int S = 128;
    constexpr float HALF = static_cast<float>(S - 1) * 0.5f;
    std::vector<uint8_t> px(S * S * 4, 0);

    for (int y = 0; y < S; ++y) {
        for (int x = 0; x < S; ++x) {
            float dx = (static_cast<float>(x) - HALF) / HALF;
            float dy = (static_cast<float>(y) - HALF) / HALF;
            float r  = std::sqrt(dx * dx + dy * dy);
            if (r > 1.0f) continue;

            float angle = std::atan2(dy, dx);
            float h = angle / (2.0f * PI_CP);
            if (h < 0.0f) h += 1.0f;

            // Suavizado de borde en el perimetro circular
            float edge_a = std::clamp((1.0f - r) * HALF, 0.0f, 1.0f);
            Color c = Color::from_hsv(h, r, val, edge_a);
            size_t i = (static_cast<size_t>(y) * S + x) * 4;
            px[i + 0] = static_cast<uint8_t>(c.r * 255.0f);
            px[i + 1] = static_cast<uint8_t>(c.g * 255.0f);
            px[i + 2] = static_cast<uint8_t>(c.b * 255.0f);
            px[i + 3] = static_cast<uint8_t>(c.a * 255.0f);
        }
    }
    if (!wheel_tex.is_valid()) wheel_tex = new Texture2D();
    wheel_tex->create_from_rgba8(S, S, px.data(), true);
    cached_wheel_val = val;
}

/*conversiones hsv y hex*/

void ColorPickerButton::_sync_hsv_from_color() {
    float cmax = std::max({ color.r, color.g, color.b });
    float cmin = std::min({ color.r, color.g, color.b });
    float delta = cmax - cmin;

    val = cmax;
    sat = (cmax > 0.0001f) ? (delta / cmax) : 0.0f;

    if (delta > 0.0001f) {
        if (cmax == color.r)      hue = std::fmod((color.g - color.b) / delta, 6.0f) / 6.0f;
        else if (cmax == color.g) hue = (((color.b - color.r) / delta) + 2.0f) / 6.0f;
        else                      hue = (((color.r - color.g) / delta) + 4.0f) / 6.0f;
        if (hue < 0.0f) hue += 1.0f;
    }
}

void ColorPickerButton::_notify_color_changed() {
    queue_redraw();
    emit_signal("color_changed");
    if (on_color_changed_cb) on_color_changed_cb(color);
}

void ColorPickerButton::_apply_hsv_to_color() {
    Color next = Color::from_hsv(hue, sat, val, edit_alpha ? color.a : 1.0f);
    if (next != color) {
        color = next;
        _notify_color_changed();
    }
}

String ColorPickerButton::_format_hex() const {
    uint32_t rgba = color.to_rgba32();
    char buf[16];
    if (edit_alpha) std::snprintf(buf, sizeof(buf), "#%08X", rgba);
    else            std::snprintf(buf, sizeof(buf), "#%06X", (rgba >> 8) & 0xFFFFFF);
    return String(buf);
}

/*propiedades*/

void ColorPickerButton::set_pick_color(const Color& p_color) {
    Color next = p_color.clamped();
    if (!edit_alpha) next.a = 1.0f;

    if (color != next) {
        color = next;
        _sync_hsv_from_color();
        _notify_color_changed();
    }
}

void ColorPickerButton::set_edit_alpha(bool p_edit) {
    if (edit_alpha != p_edit) {
        edit_alpha = p_edit;
        if (!edit_alpha && color.a != 1.0f) {
            color.a = 1.0f;
            _notify_color_changed();
        }
        queue_redraw();
    }
}

void ColorPickerButton::set_picker_shape(PickerShape p_shape) {
    if (picker_shape != p_shape) {
        picker_shape = p_shape;
        queue_redraw();
    }
}

void ColorPickerButton::set_color_mode(ColorMode p_mode) {
    if (color_mode != p_mode) {
        color_mode = p_mode;
        queue_redraw();
    }
}

/*geometria del selector flotante*/

Rect2 ColorPickerButton::_get_popup_rect(const Rect2& p_btn_rect) const {
    constexpr float POPUP_W = 248.0f;
    float h = 10.0f + 160.0f + 8.0f + 22.0f + 6.0f; // Area principal + fila de modo/forma
    if (sliders_visible) h += (edit_alpha ? 4.0f : 3.0f) * 22.0f + 6.0f;
    if (hex_visible)     h += 24.0f;
    if (presets_visible) h += 46.0f;
    if (recents_visible) h += 36.0f;
    h += 8.0f;

    // Alinea a la derecha del boton si abrir hacia la derecha se saldria del borde de pantalla
    float px = p_btn_rect.position.x;
    if (px + POPUP_W > 1100.0f && p_btn_rect.position.x + p_btn_rect.size.x > POPUP_W) {
        px = p_btn_rect.position.x + p_btn_rect.size.x - POPUP_W;
    }

    return Rect2(std::floor(px), std::floor(p_btn_rect.position.y + p_btn_rect.size.y + 4.0f), POPUP_W, h);
}

Rect2 ColorPickerButton::_get_main_area_rect(const Rect2& p_popup) const {
    return Rect2(p_popup.position.x + 10.0f, p_popup.position.y + 10.0f, 196.0f, 160.0f);
}

Rect2 ColorPickerButton::_get_side_bar_rect(const Rect2& p_popup) const {
    return Rect2(p_popup.position.x + 214.0f, p_popup.position.y + 10.0f, 24.0f, 160.0f);
}

Rect2 ColorPickerButton::_get_mode_tab_rect(const Rect2& p_popup, int p_idx) const {
    float y = p_popup.position.y + 178.0f;
    return Rect2(p_popup.position.x + 10.0f + static_cast<float>(p_idx) * 56.0f, y, 52.0f, 22.0f);
}

Rect2 ColorPickerButton::_get_shape_btn_rect(const Rect2& p_popup) const {
    float y = p_popup.position.y + 178.0f;
    return Rect2(p_popup.position.x + 182.0f, y, 56.0f, 22.0f);
}

Rect2 ColorPickerButton::_get_channel_bar_rect(const Rect2& p_popup, int p_row) const {
    float y = p_popup.position.y + 208.0f + static_cast<float>(p_row) * 22.0f;
    return Rect2(p_popup.position.x + 28.0f, y, 164.0f, 16.0f);
}

bool ColorPickerButton::has_overlay_point(const Vector2& p_point) const {
    if (!popup_open) return false;
    return _get_popup_rect(get_global_rect()).has_point(p_point);
}

/*procesamiento*/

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
        Rect2 main_r  = _get_main_area_rect(popup_r);
        Rect2 side_r  = _get_side_bar_rect(popup_r);

        if (Input::is_key_just_pressed(Key::Escape)) {
            push_recent(color);
            popup_open = false;
            drag_target = DragTarget::None;
            return;
        }

        if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
            // 1. Pestanas de modo (RGB / HSV / Linear) y boton de forma (Cuadro / Rueda)
            for (int m = 0; m < 3; ++m) {
                if (_get_mode_tab_rect(popup_r, m).has_point(mouse_pos)) {
                    set_color_mode(static_cast<ColorMode>(m));
                    return;
                }
            }
            if (_get_shape_btn_rect(popup_r).has_point(mouse_pos)) {
                set_picker_shape(picker_shape == PickerShape::HSVRectangle ? PickerShape::HSVWheel : PickerShape::HSVRectangle);
                return;
            }

            // 2. Area principal y barra lateral
            if (main_r.has_point(mouse_pos)) {
                drag_target = DragTarget::MainArea;
            } else if (side_r.has_point(mouse_pos)) {
                drag_target = DragTarget::SideBar;
            } else if (sliders_visible) {
                if (_get_channel_bar_rect(popup_r, 0).has_point(mouse_pos)) drag_target = DragTarget::Channel0;
                else if (_get_channel_bar_rect(popup_r, 1).has_point(mouse_pos)) drag_target = DragTarget::Channel1;
                else if (_get_channel_bar_rect(popup_r, 2).has_point(mouse_pos)) drag_target = DragTarget::Channel2;
                else if (edit_alpha && _get_channel_bar_rect(popup_r, 3).has_point(mouse_pos)) drag_target = DragTarget::Alpha;
            }

            // 3. Presets / Favoritos y Recientes
            if (drag_target == DragTarget::None) {
                float cur_y = popup_r.position.y + 206.0f;
                if (sliders_visible) cur_y += (edit_alpha ? 4.0f : 3.0f) * 22.0f + 6.0f;
                if (hex_visible)     cur_y += 24.0f;

                if (presets_visible) {
                    Rect2 add_r(popup_r.position.x + popup_r.size.x - 30.0f, cur_y, 20.0f, 16.0f);
                    if (add_r.has_point(mouse_pos)) {
                        add_preset(color);
                        queue_redraw();
                        return;
                    }
                    const auto& presets = get_presets();
                    for (size_t i = 0; i < presets.size(); ++i) {
                        float sx = popup_r.position.x + 10.0f + static_cast<float>(i % 8) * 28.0f;
                        float sy = cur_y + 20.0f + static_cast<float>(i / 8) * 22.0f;
                        if (Rect2(sx, sy, 22.0f, 18.0f).has_point(mouse_pos)) {
                            set_pick_color(presets[i]);
                            return;
                        }
                    }
                    cur_y += 46.0f;
                }

                if (recents_visible) {
                    const auto& recents = get_recents();
                    for (size_t i = 0; i < recents.size(); ++i) {
                        float sx = popup_r.position.x + 10.0f + static_cast<float>(i) * 28.0f;
                        float sy = cur_y + 16.0f;
                        if (Rect2(sx, sy, 22.0f, 16.0f).has_point(mouse_pos)) {
                            set_pick_color(recents[i]);
                            return;
                        }
                    }
                }
            }

            // Cierra al hacer clic fuera del popup y del boton
            if (drag_target == DragTarget::None && !popup_r.has_point(mouse_pos) && !btn_rect.has_point(mouse_pos)) {
                push_recent(color);
                popup_open = false;
                return;
            }
        }

        // Actualizacion continua durante el arrastre
        if (drag_target != DragTarget::None) {
            if (Input::is_mouse_button_pressed(MouseButton::Left)) {
                if (drag_target == DragTarget::MainArea) {
                    if (picker_shape == PickerShape::HSVRectangle) {
                        sat = std::clamp((mouse_pos.x - main_r.position.x) / main_r.size.x, 0.0f, 1.0f);
                        val = 1.0f - std::clamp((mouse_pos.y - main_r.position.y) / main_r.size.y, 0.0f, 1.0f);
                    } else {
                        Vector2 c = main_r.position + main_r.size * 0.5f;
                        float radius = std::min(main_r.size.x, main_r.size.y) * 0.5f;
                        Vector2 d = (mouse_pos - c) / std::max(1.0f, radius);
                        sat = std::clamp(d.length(), 0.0f, 1.0f);
                        float ang = std::atan2(d.y, d.x) / (2.0f * PI_CP);
                        hue = (ang < 0.0f) ? (ang + 1.0f) : ang;
                    }
                    _apply_hsv_to_color();
                } else if (drag_target == DragTarget::SideBar) {
                    float t = std::clamp((mouse_pos.y - side_r.position.y) / side_r.size.y, 0.0f, 0.9999f);
                    if (picker_shape == PickerShape::HSVRectangle) hue = t;
                    else                                           val = 1.0f - t;
                    _apply_hsv_to_color();
                } else {
                    int row = (drag_target == DragTarget::Channel0) ? 0
                            : (drag_target == DragTarget::Channel1) ? 1
                            : (drag_target == DragTarget::Channel2) ? 2 : 3;
                    Rect2 bar = _get_channel_bar_rect(popup_r, row);
                    float t = std::clamp((mouse_pos.x - bar.position.x) / bar.size.x, 0.0f, 1.0f);

                    if (row == 3) {
                        color.a = t;
                        _notify_color_changed();
                    } else if (color_mode == ColorMode::HSV) {
                        if (row == 0)      hue = t * 0.9999f;
                        else if (row == 1) sat = t;
                        else               val = t;
                        _apply_hsv_to_color();
                    } else {
                        if (row == 0)      color.r = t;
                        else if (row == 1) color.g = t;
                        else               color.b = t;
                        _sync_hsv_from_color();
                        _notify_color_changed();
                    }
                }
            } else {
                drag_target = DragTarget::None;
                push_recent(color);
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

/*renderizado del boton y del overlay flotante*/

void ColorPickerButton::_draw_tex(RenderingGeometry* p_geom, const Ref<Texture2D>& p_tex, const Rect2& p_r, const Color& p_tint) {
    if (!p_geom || !p_tex.is_valid() || !p_tex->is_valid()) return;
    p_geom->push_quad(
        Vector2(p_r.position.x, p_r.position.y),
        Vector2(p_r.position.x + p_r.size.x, p_r.position.y),
        Vector2(p_r.position.x + p_r.size.x, p_r.position.y + p_r.size.y),
        Vector2(p_r.position.x, p_r.position.y + p_r.size.y),
        Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(1.0f, 1.0f), Vector2(0.0f, 1.0f),
        p_tint,
        p_tex->get_rid()
    );
}

void ColorPickerButton::_draw_h_gradient(RenderingGeometry* p_geom, const Rect2& p_r, const Color& p_left, const Color& p_right, const Color& p_mod) {
    constexpr int STEPS = 32;
    float sw = p_r.size.x / static_cast<float>(STEPS);
    for (int i = 0; i < STEPS; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(STEPS - 1);
        p_geom->draw_rect(Rect2(p_r.position.x + i * sw, p_r.position.y, sw + 0.6f, p_r.size.y),
                          p_left.lerp(p_right, t) * p_mod, true);
    }
}

void ColorPickerButton::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;
    _ensure_textures();

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();

    p_geometry->draw_rect(rect, Color(0.14f, 0.16f, 0.20f, 1.0f) * mod, true);
    Rect2 swatch(rect.position.x + 3.0f, rect.position.y + 3.0f,
                 std::max(0.0f, rect.size.x - 6.0f), std::max(0.0f, rect.size.y - 6.0f));
    _draw_tex(p_geometry, checker_tex, swatch, Color::white() * mod);
    p_geometry->draw_rect(swatch, color * mod, true);

    Color border_col = has_focus() ? Color(0.24f, 0.62f, 0.96f, 1.0f) : Color(0.36f, 0.40f, 0.48f, 1.0f);
    p_geometry->draw_rect(rect, border_col * mod, false, has_focus() ? 2.0f : 1.0f);
}

void ColorPickerButton::_draw_overlay(RenderingGeometry* p_geometry) {
    if (!p_geometry || !popup_open) return;
    _ensure_textures();

    Rect2 rect    = get_global_rect();
    Color mod     = get_global_modulate();
    Rect2 popup_r = _get_popup_rect(rect);
    Rect2 main_r  = _get_main_area_rect(popup_r);
    Rect2 side_r  = _get_side_bar_rect(popup_r);

    Ref<FontResource> fnt = get_font().is_valid() ? get_font() : FontResource::get_default_font(12);

    // Panel flotante encima de todos los demas controles
    p_geometry->draw_rect(popup_r, Color(0.11f, 0.12f, 0.16f, 0.98f) * mod, true);
    p_geometry->draw_rect(popup_r, Color(0.32f, 0.50f, 0.80f, 1.0f) * mod, false, 1.0f);

    // 1. Area principal suave (Cuadro SV o Rueda HSV) y barra lateral (Hue o Value)
    if (picker_shape == PickerShape::HSVRectangle) {
        _draw_tex(p_geometry, sv_tex, main_r, Color::white() * mod);
        p_geometry->draw_rect(main_r, Color(0.32f, 0.36f, 0.44f, 1.0f) * mod, false, 1.0f);

        Vector2 cur(main_r.position.x + sat * main_r.size.x, main_r.position.y + (1.0f - val) * main_r.size.y);
        p_geometry->draw_circle(cur, 5.5f, Color::black() * mod, false, 16);
        p_geometry->draw_circle(cur, 4.5f, Color::white() * mod, false, 16);

        _draw_tex(p_geometry, hue_tex, side_r, Color::white() * mod);
        float hy = side_r.position.y + hue * side_r.size.y;
        p_geometry->draw_line(Vector2(side_r.position.x - 2.0f, hy), Vector2(side_r.position.x + side_r.size.x + 2.0f, hy), Color::white() * mod, 2.0f);
    } else {
        float d = std::min(main_r.size.x, main_r.size.y);
        Rect2 wheel_r(main_r.position.x + (main_r.size.x - d) * 0.5f, main_r.position.y + (main_r.size.y - d) * 0.5f, d, d);
        _draw_tex(p_geometry, wheel_tex, wheel_r, Color::white() * mod);

        Vector2 center = wheel_r.position + wheel_r.size * 0.5f;
        float ang = hue * 2.0f * PI_CP;
        Vector2 cur(center.x + std::cos(ang) * sat * (d * 0.5f), center.y + std::sin(ang) * sat * (d * 0.5f));
        p_geometry->draw_circle(cur, 5.5f, Color::black() * mod, false, 16);
        p_geometry->draw_circle(cur, 4.5f, Color::white() * mod, false, 16);

        // Barra lateral de brillo (Value) cuando esta en modo Rueda
        Color top_c = Color::from_hsv(hue, sat, 1.0f, 1.0f);
        constexpr int V_STEPS = 24;
        float sh = side_r.size.y / static_cast<float>(V_STEPS);
        for (int i = 0; i < V_STEPS; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(V_STEPS - 1);
            p_geometry->draw_rect(Rect2(side_r.position.x, side_r.position.y + i * sh, side_r.size.x, sh + 0.6f),
                                  top_c.lerp(Color::black(), t) * mod, true);
        }
        float vy = side_r.position.y + (1.0f - val) * side_r.size.y;
        p_geometry->draw_line(Vector2(side_r.position.x - 2.0f, vy), Vector2(side_r.position.x + side_r.size.x + 2.0f, vy), Color::white() * mod, 2.0f);
    }
    p_geometry->draw_rect(side_r, Color(0.32f, 0.36f, 0.44f, 1.0f) * mod, false, 1.0f);

    // 2. Pestanas de formato (RGB / HSV / Linear) y boton de forma (Cuadro / Rueda)
    const char* mode_names[3] = { "RGB", "HSV", "Lin" };
    for (int m = 0; m < 3; ++m) {
        Rect2 mr = _get_mode_tab_rect(popup_r, m);
        bool active = (static_cast<int>(color_mode) == m);
        p_geometry->draw_rect(mr, (active ? Color(0.20f, 0.42f, 0.72f, 1.0f) : Color(0.16f, 0.18f, 0.23f, 1.0f)) * mod, true);
        p_geometry->draw_rect(mr, Color(0.30f, 0.34f, 0.42f, 1.0f) * mod, false, 1.0f);
        if (fnt.is_valid()) {
            Vector2 ts = fnt->get_string_size(mode_names[m]);
            fnt->draw_text(p_geometry, Vector2(std::floor(mr.position.x + (mr.size.x - ts.x) * 0.5f), std::floor(mr.position.y + (mr.size.y - ts.y) * 0.5f)),
                           mode_names[m], Color::white() * mod);
        }
    }

    Rect2 sr = _get_shape_btn_rect(popup_r);
    String shape_lbl = (picker_shape == PickerShape::HSVRectangle) ? "Rueda" : "Cuadro";
    p_geometry->draw_rect(sr, Color(0.18f, 0.21f, 0.28f, 1.0f) * mod, true);
    p_geometry->draw_rect(sr, Color(0.36f, 0.42f, 0.52f, 1.0f) * mod, false, 1.0f);
    if (fnt.is_valid()) {
        Vector2 ts = fnt->get_string_size(shape_lbl);
        fnt->draw_text(p_geometry, Vector2(std::floor(sr.position.x + (sr.size.x - ts.x) * 0.5f), std::floor(sr.position.y + (sr.size.y - ts.y) * 0.5f)),
                       shape_lbl, Color(0.88f, 0.92f, 0.98f, 1.0f) * mod);
    }

    // 3. Sliders de canales con gradientes suaves
    float cur_y = popup_r.position.y + 206.0f;
    if (sliders_visible) {
        int rows = edit_alpha ? 4 : 3;
        const char* labels_rgb[4] = { "R", "G", "B", "A" };
        const char* labels_hsv[4] = { "H", "S", "V", "A" };
        const char** lbls = (color_mode == ColorMode::HSV) ? labels_hsv : labels_rgb;

        for (int r = 0; r < rows; ++r) {
            Rect2 bar = _get_channel_bar_rect(popup_r, r);
            float t = 0.0f;
            String val_txt;

            if (r == 3) {
                t = color.a;
                _draw_tex(p_geometry, checker_tex, bar, Color::white() * mod);
                _draw_h_gradient(p_geometry, bar, Color(color.r, color.g, color.b, 0.0f), Color(color.r, color.g, color.b, 1.0f), mod);
                val_txt = (color_mode == ColorMode::Linear) ? std::to_string(color.a).substr(0, 4) : std::to_string(static_cast<int>(std::round(color.a * 255.0f)));
            } else if (color_mode == ColorMode::HSV) {
                if (r == 0) {
                    t = hue;
                    _draw_h_gradient(p_geometry, bar, Color::red(), Color::from_hsv(0.5f, 1.0f, 1.0f), mod);
                    val_txt = std::to_string(static_cast<int>(std::round(hue * 360.0f)));
                } else if (r == 1) {
                    t = sat;
                    _draw_h_gradient(p_geometry, bar, Color::from_hsv(hue, 0.0f, val), Color::from_hsv(hue, 1.0f, val), mod);
                    val_txt = std::to_string(static_cast<int>(std::round(sat * 100.0f)));
                } else {
                    t = val;
                    _draw_h_gradient(p_geometry, bar, Color::black(), Color::from_hsv(hue, sat, 1.0f), mod);
                    val_txt = std::to_string(static_cast<int>(std::round(val * 100.0f)));
                }
            } else {
                Color left_c = color, right_c = color;
                left_c.a = 1.0f; right_c.a = 1.0f;
                if (r == 0)      { t = color.r; left_c.r = 0.0f; right_c.r = 1.0f; }
                else if (r == 1) { t = color.g; left_c.g = 0.0f; right_c.g = 1.0f; }
                else             { t = color.b; left_c.b = 0.0f; right_c.b = 1.0f; }
                _draw_h_gradient(p_geometry, bar, left_c, right_c, mod);
                val_txt = (color_mode == ColorMode::Linear) ? std::to_string(t).substr(0, 4) : std::to_string(static_cast<int>(std::round(t * 255.0f)));
            }

            p_geometry->draw_rect(bar, Color(0.32f, 0.36f, 0.44f, 1.0f) * mod, false, 1.0f);
            float kx = bar.position.x + t * bar.size.x;
            p_geometry->draw_rect(Rect2(kx - 2.0f, bar.position.y - 1.0f, 4.0f, bar.size.y + 2.0f), Color::white() * mod, true);

            if (fnt.is_valid()) {
                fnt->draw_text(p_geometry, Vector2(popup_r.position.x + 12.0f, bar.position.y + 1.0f), lbls[r], Color(0.80f, 0.84f, 0.90f, 1.0f) * mod);
                fnt->draw_text(p_geometry, Vector2(bar.position.x + bar.size.x + 6.0f, bar.position.y + 1.0f), val_txt, Color(0.88f, 0.90f, 0.96f, 1.0f) * mod);
            }
        }
        cur_y += static_cast<float>(rows) * 22.0f + 6.0f;
    }

    // 4. Codigo Hexadecimal
    if (hex_visible && fnt.is_valid()) {
        fnt->draw_text(p_geometry, Vector2(popup_r.position.x + 10.0f, cur_y + 2.0f), "Hex: " + _format_hex(), Color(0.88f, 0.92f, 0.98f, 1.0f) * mod);
        cur_y += 24.0f;
    }

    // 5. Presets / Favoritos
    if (presets_visible) {
        if (fnt.is_valid()) {
            fnt->draw_text(p_geometry, Vector2(popup_r.position.x + 10.0f, cur_y), "Presets", Color(0.68f, 0.72f, 0.80f, 1.0f) * mod);
        }
        Rect2 add_r(popup_r.position.x + popup_r.size.x - 30.0f, cur_y, 20.0f, 16.0f);
        p_geometry->draw_rect(add_r, Color(0.20f, 0.42f, 0.72f, 1.0f) * mod, true);
        if (fnt.is_valid()) fnt->draw_text(p_geometry, Vector2(add_r.position.x + 6.0f, add_r.position.y), "+", Color::white() * mod);

        const auto& presets = get_presets();
        for (size_t i = 0; i < presets.size(); ++i) {
            Rect2 pr(popup_r.position.x + 10.0f + static_cast<float>(i % 8) * 28.0f, cur_y + 20.0f + static_cast<float>(i / 8) * 22.0f, 22.0f, 18.0f);
            p_geometry->draw_rect(pr, presets[i] * mod, true);
            p_geometry->draw_rect(pr, Color(0.32f, 0.36f, 0.44f, 1.0f) * mod, false, 1.0f);
        }
        cur_y += 46.0f;
    }

    // 6. Colores recientes
    if (recents_visible) {
        if (fnt.is_valid()) {
            fnt->draw_text(p_geometry, Vector2(popup_r.position.x + 10.0f, cur_y), "Recientes", Color(0.68f, 0.72f, 0.80f, 1.0f) * mod);
        }
        const auto& recents = get_recents();
        for (size_t i = 0; i < recents.size(); ++i) {
            Rect2 rr(popup_r.position.x + 10.0f + static_cast<float>(i) * 28.0f, cur_y + 16.0f, 22.0f, 16.0f);
            p_geometry->draw_rect(rr, recents[i] * mod, true);
            p_geometry->draw_rect(rr, Color(0.32f, 0.36f, 0.44f, 1.0f) * mod, false, 1.0f);
        }
    }
}

/*registro de clase*/

void ColorPickerButton::_bind_methods() {
    ClassDB::add_property("color",           &ColorPickerButton::set_pick_color,      &ColorPickerButton::get_pick_color);
    ClassDB::add_property("edit_alpha",      &ColorPickerButton::set_edit_alpha,      &ColorPickerButton::is_editing_alpha);
    ClassDB::add_property("picker_shape",    &ColorPickerButton::set_picker_shape,    &ColorPickerButton::get_picker_shape, PropertyHint::Enum, "PickerShape");
    ClassDB::add_property("color_mode",      &ColorPickerButton::set_color_mode,      &ColorPickerButton::get_color_mode,   PropertyHint::Enum, "ColorMode");
    ClassDB::add_property("sliders_visible", &ColorPickerButton::set_sliders_visible, &ColorPickerButton::are_sliders_visible);
    ClassDB::add_property("hex_visible",     &ColorPickerButton::set_hex_visible,     &ColorPickerButton::is_hex_visible);
    ClassDB::add_property("presets_visible", &ColorPickerButton::set_presets_visible, &ColorPickerButton::are_presets_visible);
    ClassDB::add_property("recents_visible", &ColorPickerButton::set_recents_visible, &ColorPickerButton::are_recents_visible);

    ClassDB::bind_enum_constant<ColorPickerButton>("PickerShape", "HSVRectangle", PickerShape::HSVRectangle);
    ClassDB::bind_enum_constant<ColorPickerButton>("PickerShape", "HSVWheel",     PickerShape::HSVWheel);
    ClassDB::bind_enum_constant<ColorPickerButton>("ColorMode",   "RGB",          ColorMode::RGB);
    ClassDB::bind_enum_constant<ColorPickerButton>("ColorMode",   "HSV",          ColorMode::HSV);
    ClassDB::bind_enum_constant<ColorPickerButton>("ColorMode",   "Linear",       ColorMode::Linear);

    ClassDB::add_signal<ColorPickerButton>("color_changed");
}