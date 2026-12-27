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
#include <cctype>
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
    if (is_rounded()) {
        v = std::round(v);
    }
    return v;
}

String SpinBox::_format_numeric_value() const {
    char buf[64];
    if (is_rounded() || std::floor(step) == step) {
        std::snprintf(buf, sizeof(buf), "%.0f", value);
    } else {
        std::snprintf(buf, sizeof(buf), "%.2f", value);
    }
    return String(buf);
}

String SpinBox::_format_value() const {
    return prefix + _format_numeric_value() + suffix;
}

void SpinBox::_begin_text_edit() {
    if (!is_editable() || !is_text_input_enabled()) return;

    _set_flag(FLAG_EDITING_TEXT, true);
    edit_buffer = _format_numeric_value();
    caret_column = edit_buffer.size();
    _set_flag(FLAG_ALL_SELECTED, !edit_buffer.empty());
    caret_blink_timer = 0.0f;
    _set_flag(FLAG_CARET_VISIBLE, true);
    Input::clear_text_input();
    queue_redraw();
}

void SpinBox::_commit_text_edit() {
    if (!is_editing_text()) return;

    _set_flag(FLAG_EDITING_TEXT, false);
    _set_flag(FLAG_ALL_SELECTED, false);

    if (!edit_buffer.empty() && edit_buffer != "-" && edit_buffer != ".") {
        try {
            double parsed = std::stod(edit_buffer);
            set_value(parsed);
        } catch (...) {
            // mantiene el valor previo si la entrada no es numerica valida
        }
    }

    edit_buffer.clear();
    queue_redraw();
}

void SpinBox::_cancel_text_edit() {
    if (!is_editing_text()) return;

    _set_flag(FLAG_EDITING_TEXT, false);
    _set_flag(FLAG_ALL_SELECTED, false);
    edit_buffer.clear();
    queue_redraw();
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
    if (is_rounded() != p_rounded) {
        _set_flag(FLAG_ROUNDED, p_rounded);
        set_value(value);
        queue_redraw();
    }
}

void SpinBox::set_editable(bool p_editable) {
    if (is_editable() != p_editable) {
        _set_flag(FLAG_EDITABLE, p_editable);
        if (!p_editable) {
            _set_flag(FLAG_DRAGGING, false);
            _set_flag(FLAG_MOUSE_PRESSED, false);
            _cancel_text_edit();
        }
        queue_redraw();
    }
}

void SpinBox::set_text_input_enabled(bool p_enabled) {
    if (is_text_input_enabled() != p_enabled) {
        _set_flag(FLAG_TEXT_INPUT, p_enabled);
        if (!p_enabled) _cancel_text_edit();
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

/*atajos sobre theme overrides*/

void SpinBox::set_font(const Ref<FontResource>& p_font) {
    if (p_font.is_valid()) add_theme_font_override("font", p_font);
    else                   remove_theme_font_override("font");
}

Ref<FontResource> SpinBox::get_font() const {
    return get_theme_font("font");
}

/*procesamiento y render*/

bool SpinBox::_consumes_focus_navigation(Side p_side) const {
    if (!is_editable()) return false;
    if (is_editing_text()) {
        return p_side == Side::Left || p_side == Side::Right || p_side == Side::Top || p_side == Side::Bottom;
    }
    return p_side == Side::Top || p_side == Side::Bottom;
}

void SpinBox::_process(float p_delta) {
    Interface::_process(p_delta);

    if (!is_editable() || !is_visible_in_tree()) {
        _set_flag(FLAG_DRAGGING, false);
        _set_flag(FLAG_MOUSE_PRESSED, false);
        _cancel_text_edit();
        return;
    }

    Rect2 rect = get_global_rect();
    Vector2 mouse_pos = Input::get_mouse_position();

    if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
        if (is_mouse_hovered()) {
            grab_focus();
            if (_get_up_button_rect(rect).has_point(mouse_pos)) {
                _commit_text_edit();
                set_value(value + step);
            } else if (_get_down_button_rect(rect).has_point(mouse_pos)) {
                _commit_text_edit();
                set_value(value - step);
            } else if (!is_editing_text()) {
                _set_flag(FLAG_MOUSE_PRESSED, true);
                _set_flag(FLAG_DRAGGING, false);
                drag_start_x = mouse_pos.x;
                drag_start_value = value;
            }
        } else {
            _commit_text_edit();
            release_focus();
        }
    }

    // distingue entre arrastre horizontal y clic simple para activar escritura
    if (sb_flags & FLAG_MOUSE_PRESSED) {
        if (Input::is_mouse_button_pressed(MouseButton::Left)) {
            float delta_px = mouse_pos.x - drag_start_x;
            if (!(sb_flags & FLAG_DRAGGING) && std::abs(delta_px) >= 4.0f) {
                _set_flag(FLAG_DRAGGING, true);
            }
            if (sb_flags & FLAG_DRAGGING) {
                double steps = std::floor(delta_px / 4.0f);
                set_value(drag_start_value + steps * step);
            }
        } else {
            if (!(sb_flags & FLAG_DRAGGING) && is_text_input_enabled()) {
                _begin_text_edit();
            }
            _set_flag(FLAG_MOUSE_PRESSED, false);
            _set_flag(FLAG_DRAGGING, false);
        }
    }

    // procesamiento de entrada de texto cuando la edicion directa esta activa
    if (is_editing_text()) {
        if (!has_focus()) {
            _commit_text_edit();
            return;
        }

        caret_blink_timer += p_delta;
        if (caret_blink_timer >= 0.5f) {
            caret_blink_timer = 0.0f;
            _set_flag(FLAG_CARET_VISIBLE, !(sb_flags & FLAG_CARET_VISIBLE));
            queue_redraw();
        }

        const std::string& typed = Input::get_text_input();
        if (!typed.empty()) {
            bool modified = false;
            bool all_sel = (sb_flags & FLAG_ALL_SELECTED) != 0;
            for (char c : typed) {
                bool is_digit = std::isdigit(static_cast<unsigned char>(c)) != 0;
                bool is_minus = (c == '-' && (all_sel || (caret_column == 0 && edit_buffer.find('-') == String::npos)));
                bool is_dot   = (c == '.' && !is_rounded() && (all_sel || edit_buffer.find('.') == String::npos));

                if (is_digit || is_minus || is_dot) {
                    if (all_sel) {
                        edit_buffer.clear();
                        caret_column = 0;
                        all_sel = false;
                        _set_flag(FLAG_ALL_SELECTED, false);
                    }
                    edit_buffer.insert(caret_column, 1, c);
                    caret_column++;
                    modified = true;
                }
            }
            Input::clear_text_input();
            if (modified) {
                caret_blink_timer = 0.0f;
                _set_flag(FLAG_CARET_VISIBLE, true);
                queue_redraw();
            }
        }

        if (Input::is_key_just_pressed(Key::Backspace)) {
            if (sb_flags & FLAG_ALL_SELECTED) {
                edit_buffer.clear();
                caret_column = 0;
                _set_flag(FLAG_ALL_SELECTED, false);
            } else if (caret_column > 0) {
                edit_buffer.erase(caret_column - 1, 1);
                caret_column--;
            }
            caret_blink_timer = 0.0f;
            _set_flag(FLAG_CARET_VISIBLE, true);
            queue_redraw();
        } else if (Input::is_key_just_pressed(Key::Delete)) {
            if (sb_flags & FLAG_ALL_SELECTED) {
                edit_buffer.clear();
                caret_column = 0;
                _set_flag(FLAG_ALL_SELECTED, false);
            } else if (caret_column < edit_buffer.size()) {
                edit_buffer.erase(caret_column, 1);
            }
            queue_redraw();
        } else if (Input::is_key_just_pressed(Key::Left)) {
            _set_flag(FLAG_ALL_SELECTED, false);
            if (caret_column > 0) caret_column--;
            caret_blink_timer = 0.0f;
            _set_flag(FLAG_CARET_VISIBLE, true);
            queue_redraw();
        } else if (Input::is_key_just_pressed(Key::Right)) {
            _set_flag(FLAG_ALL_SELECTED, false);
            if (caret_column < edit_buffer.size()) caret_column++;
            caret_blink_timer = 0.0f;
            _set_flag(FLAG_CARET_VISIBLE, true);
            queue_redraw();
        } else if (Input::is_key_just_pressed(Key::Home)) {
            _set_flag(FLAG_ALL_SELECTED, false);
            caret_column = 0;
            queue_redraw();
        } else if (Input::is_key_just_pressed(Key::End)) {
            _set_flag(FLAG_ALL_SELECTED, false);
            caret_column = edit_buffer.size();
            queue_redraw();
        } else if (Input::is_key_just_pressed(Key::Enter)) {
            _commit_text_edit();
        } else if (Input::is_key_just_pressed(Key::Escape)) {
            _cancel_text_edit();
        }
        return;
    }

    if (is_mouse_hovered()) {
        float scroll_y = Input::get_mouse_scroll().y;
        if (scroll_y > 0.0f) set_value(value + step);
        else if (scroll_y < 0.0f) set_value(value - step);
    }

    if (has_focus()) {
        if (Input::is_action_just_pressed("ui_up"))        set_value(value + step);
        else if (Input::is_action_just_pressed("ui_down")) set_value(value - step);
    }
}

void SpinBox::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();
    bool editable_now = is_editable();
    bool editing_now  = is_editing_text();

    // dibuja fondo usando stylebox del tema si existe o rectangulo por defecto
    Ref<StyleBox> bg_sb = get_theme_stylebox("normal");
    Color border_col = has_focus() ? Color(0.24f, 0.62f, 0.96f, 1.0f) : Color(0.30f, 0.34f, 0.42f, 1.0f);

    if (bg_sb.is_valid()) {
        bg_sb->draw(p_geometry, rect, mod);
    } else {
        Color bg_col = editable_now ? Color(0.11f, 0.13f, 0.17f, 1.0f) : Color(0.09f, 0.09f, 0.11f, 0.7f);
        p_geometry->draw_rect(rect, bg_col * mod, true);
        p_geometry->draw_rect(rect, border_col * mod, false, has_focus() ? 2.0f : 1.0f);
    }

    if (has_focus()) {
        Ref<StyleBox> focus_sb = get_theme_stylebox("focus");
        if (focus_sb.is_valid()) {
            focus_sb->draw(p_geometry, rect, mod);
        }
    }

    Rect2 up_r = _get_up_button_rect(rect);
    Rect2 down_r = _get_down_button_rect(rect);
    Color btn_bg(0.18f, 0.21f, 0.27f, 1.0f);

    p_geometry->draw_rect(up_r, btn_bg * mod, true);
    p_geometry->draw_rect(up_r, border_col * mod, false, 1.0f);
    p_geometry->draw_rect(down_r, btn_bg * mod, true);
    p_geometry->draw_rect(down_r, border_col * mod, false, 1.0f);

    Ref<FontResource> active_font = get_theme_font("font");
    if (active_font.is_valid()) {
        String display = editing_now ? edit_buffer : _format_value();
        float line_h = active_font->get_line_height();
        Vector2 text_pos(
            std::floor(rect.position.x + 8.0f),
            std::floor(rect.position.y + (rect.size.y - line_h) * 0.5f)
        );

        if (editing_now && (sb_flags & FLAG_ALL_SELECTED) && !display.empty()) {
            float sel_w = std::min(active_font->get_string_size(display).x, std::max(0.0f, rect.size.x - 32.0f));
            p_geometry->draw_rect(Rect2(text_pos.x, text_pos.y - 1.0f, sel_w, line_h + 2.0f),
                                  Color(0.20f, 0.52f, 0.86f, 0.45f) * mod, true);
        }

        Color col_normal = has_theme_color_override("font_color")
            ? get_theme_color("font_color")
            : Color(0.95f, 0.95f, 0.98f, 1.0f);
        Color col_disabled = has_theme_color_override("font_uneditable_color")
            ? get_theme_color("font_uneditable_color")
            : Color(0.65f, 0.65f, 0.70f, 0.7f);
        Color text_col = editable_now ? col_normal : col_disabled;

        if (!display.empty()) {
            active_font->draw_text(p_geometry, text_pos, display, text_col * mod);
        }

        if (editing_now && (sb_flags & FLAG_CARET_VISIBLE)) {
            size_t clamped_col = std::min(caret_column, edit_buffer.size());
            float caret_x = text_pos.x + active_font->get_string_size(edit_buffer.substr(0, clamped_col)).x;
            caret_x = std::min(caret_x, up_r.position.x - 4.0f);
            p_geometry->draw_rect(Rect2(caret_x, text_pos.y, 1.5f, line_h), col_normal * mod, true);
        }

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
    ClassDB::add_property_group<SpinBox>("Range");
    ClassDB::add_property("value",   &SpinBox::set_value,   &SpinBox::get_value);
    ClassDB::add_property("min",     &SpinBox::set_min,     &SpinBox::get_min);
    ClassDB::add_property("max",     &SpinBox::set_max,     &SpinBox::get_max);
    ClassDB::add_property("step",    &SpinBox::set_step,    &SpinBox::get_step);
    ClassDB::add_property("rounded", &SpinBox::set_rounded, &SpinBox::is_rounded);

    ClassDB::add_property_group<SpinBox>("SpinBox");
    ClassDB::add_property("editable",           &SpinBox::set_editable,           &SpinBox::is_editable);
    ClassDB::add_property("text_input_enabled", &SpinBox::set_text_input_enabled, &SpinBox::is_text_input_enabled);
    ClassDB::add_property("prefix",             &SpinBox::set_prefix,             &SpinBox::get_prefix);
    ClassDB::add_property("suffix",             &SpinBox::set_suffix,             &SpinBox::get_suffix);

    // elementos de tema equivalentes a spinbox
    ClassDB::bind_theme_color<SpinBox>("font_color");
    ClassDB::bind_theme_color<SpinBox>("font_uneditable_color");
    ClassDB::bind_theme_font<SpinBox>("font");
    ClassDB::bind_theme_font_size<SpinBox>("font_size");
    ClassDB::bind_theme_icon<SpinBox>("updown");
    ClassDB::bind_theme_stylebox<SpinBox>("normal");
    ClassDB::bind_theme_stylebox<SpinBox>("focus");

    ClassDB::add_signal<SpinBox>("value_changed", {}, "Input");
}