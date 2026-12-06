// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/line_edit.h"
#include "globals/input/input.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "core/class_db.h"
#include <algorithm>
#include <cmath>

LineEdit::LineEdit(const String& p_name) : Interface(p_name) {
    set_size(Vector2(180.0f, 32.0f));
    set_focus_mode(FocusMode::Click);
}

void LineEdit::_ensure_default_font() const {
    if (!font.is_valid()) {
        const_cast<LineEdit*>(this)->font = FontResource::get_default_font(16);
    }
}

std::string LineEdit::_get_display_string() const {
    std::string raw = text.c_str();
    if (secret) {
        return std::string(raw.size(), '*');
    }
    return raw;
}

void LineEdit::set_text(const String& p_text) {
    std::string next = p_text.c_str();
    if (max_length > 0 && static_cast<int>(next.size()) > max_length) {
        next.resize(static_cast<size_t>(max_length));
    }

    String final_str(next.c_str());
    if (text != final_str) {
        text = final_str;
        caret_column = std::min(caret_column, next.size());
        queue_redraw();
        emit_signal("text_changed");
    }
}

void LineEdit::set_placeholder_text(const String& p_placeholder) {
    if (placeholder_text != p_placeholder) {
        placeholder_text = p_placeholder;
        queue_redraw();
    }
}

void LineEdit::set_font(const Ref<FontResource>& p_font) {
    if (font != p_font) {
        font = p_font;
        queue_redraw();
    }
}

void LineEdit::set_editable(bool p_editable) {
    if (editable != p_editable) {
        editable = p_editable;
        if (!editable) release_focus();
        queue_redraw();
    }
}

void LineEdit::set_secret(bool p_secret) {
    if (secret != p_secret) {
        secret = p_secret;
        queue_redraw();
    }
}

void LineEdit::set_max_length(int p_max_length) {
    max_length = std::max(0, p_max_length);
    if (max_length > 0) {
        set_text(text);
    }
}

void LineEdit::set_caret_column(size_t p_col) {
    std::string raw = text.c_str();
    caret_column = std::min(p_col, raw.size());
    caret_blink_timer = 0.0f;
    caret_visible = true;
    queue_redraw();
}

void LineEdit::clear() {
    set_text("");
    caret_column = 0;
}

Vector2 LineEdit::get_minimum_size() const {
    _ensure_default_font();
    float h = font.is_valid() ? (font->get_string_size("Ag").y + 12.0f) : 28.0f;
    return Vector2(60.0f, h);
}

void LineEdit::_process(float p_delta) {
    Interface::_process(p_delta);

    if (!is_visible_in_tree()) {
        release_focus();
        return;
    }

    // Gestion de foco por click
    if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
        if (is_mouse_hovered() && editable) {
            grab_focus();
            caret_column = std::string(text.c_str()).size();
            caret_blink_timer = 0.0f;
            caret_visible = true;
        } else {
            release_focus();
        }
    }

    if (!has_focus() || !editable) return;

    // Parpadeo del cursor
    caret_blink_timer += p_delta;
    if (caret_blink_timer >= 0.5f) {
        caret_blink_timer = 0.0f;
        caret_visible = !caret_visible;
        queue_redraw();
    }

    std::string current = text.c_str();
    bool modified = false;

    // Insercion de caracteres escritos en este frame
    const std::string& typed = Input::get_text_input();
    if (!typed.empty()) {
        for (char c : typed) {
            if (max_length > 0 && static_cast<int>(current.size()) >= max_length) break;
            current.insert(caret_column, 1, c);
            caret_column++;
            modified = true;
        }
    }

    // Teclas de edicion (ajusta los nombres de Key si tu key_codes.h usa prefijo)
    if (Input::is_key_just_pressed(Key::Backspace) && caret_column > 0) {
        current.erase(caret_column - 1, 1);
        caret_column--;
        modified = true;
    }

    if (Input::is_key_just_pressed(Key::Delete) && caret_column < current.size()) {
        current.erase(caret_column, 1);
        modified = true;
    }

    if (Input::is_key_just_pressed(Key::Left) && caret_column > 0) {
        caret_column--;
        caret_blink_timer = 0.0f;
        caret_visible = true;
    }

    if (Input::is_key_just_pressed(Key::Right) && caret_column < current.size()) {
        caret_column++;
        caret_blink_timer = 0.0f;
        caret_visible = true;
    }

    if (modified) {
        text = String(current.c_str());
        caret_blink_timer = 0.0f;
        caret_visible = true;
        queue_redraw();
        emit_signal("text_changed");
    }

    if (Input::is_key_just_pressed(Key::Enter)) {
        emit_signal("text_submitted");
        release_focus();
    } else if (Input::is_key_just_pressed(Key::Escape)) {
        release_focus();
    }
}

void LineEdit::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry || !is_visible_in_tree()) return;

    _ensure_default_font();
    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();

    // 1. Fondo y borde
    p_geometry->draw_rect(rect, color_bg * mod, true);
    Color border = has_focus() ? color_border_focus : color_border;
    p_geometry->draw_rect(rect, border * mod, false, 1.0f);

    if (!font.is_valid()) return;

    std::string display = _get_display_string();
    const float padding_x = 8.0f;
    float line_h = font->get_string_size("Ag").y;
    Vector2 text_pos(
        std::floor(rect.position.x + padding_x),
        std::floor(rect.position.y + (rect.size.y - line_h) * 0.5f)
    );

    // 2. Texto o placeholder
    if (!display.empty()) {
        font->draw_text(p_geometry, text_pos, display.c_str(), color_text * mod);
    } else if (!placeholder_text.empty()) {
        font->draw_text(p_geometry, text_pos, placeholder_text, color_placeholder * mod);
    }

    // 3. Cursor (caret)
    if (has_focus() && editable && caret_visible) {
        std::string prefix = display.substr(0, std::min(caret_column, display.size()));
        float caret_x = text_pos.x + (prefix.empty() ? 0.0f : font->get_string_size(prefix.c_str()).x);
        Rect2 caret_rect(caret_x, text_pos.y, 1.5f, line_h);
        p_geometry->draw_rect(caret_rect, color_caret * mod, true);
    }
}

void LineEdit::_bind_methods() {
    ClassDB::add_property("text", &LineEdit::set_text, &LineEdit::get_text);
    ClassDB::add_property("placeholder_text", &LineEdit::set_placeholder_text, &LineEdit::get_placeholder_text);
    ClassDB::add_property("editable", &LineEdit::set_editable, &LineEdit::is_editable);
    ClassDB::add_property("secret", &LineEdit::set_secret, &LineEdit::is_secret);
    ClassDB::add_property("max_length", &LineEdit::set_max_length, &LineEdit::get_max_length);
    ClassDB::add_property("font", &LineEdit::set_font, &LineEdit::get_font);

    ClassDB::add_signal<LineEdit>("text_changed");
    ClassDB::add_signal<LineEdit>("text_submitted");
}