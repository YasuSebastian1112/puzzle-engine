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

static Ref<StyleBox> make_line_edit_style(const Color& p_bg, const Color& p_border, float p_border_w = 1.0f, bool p_draw_center = true) {
    StyleBoxFlat* sb = new StyleBoxFlat();
    sb->set_bg_color(p_bg);
    sb->set_border_color(p_border);
    sb->set_border_width(p_border_w);
    sb->set_draw_center(p_draw_center);
    return Ref<StyleBox>(sb);
}

LineEdit::LineEdit(const String& p_name) : Interface(p_name) {
    set_size(Vector2(180.0f, 32.0f));
    set_focus_mode(FocusMode::Click);
}

void LineEdit::_ensure_default_font() const {
    if (!font.is_valid()) {
        const_cast<LineEdit*>(this)->font = FontResource::get_default_font(16);
    }
}

void LineEdit::_ensure_default_styles() const {
    LineEdit* self = const_cast<LineEdit*>(this);
    if (!self->style_normal.is_valid()) {
        self->style_normal = make_line_edit_style(Color(0.10f, 0.11f, 0.14f, 1.0f), Color(0.28f, 0.31f, 0.38f, 1.0f), 1.0f);
    }
    if (!self->style_focus.is_valid()) {
        self->style_focus = make_line_edit_style(Color(0.0f, 0.0f, 0.0f, 0.0f), Color(0.20f, 0.58f, 0.92f, 1.0f), 2.0f, false);
    }
    if (!self->style_read_only.is_valid()) {
        self->style_read_only = make_line_edit_style(Color(0.08f, 0.09f, 0.11f, 0.75f), Color(0.20f, 0.22f, 0.26f, 0.65f), 1.0f);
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
        scroll_offset = std::min(scroll_offset, caret_column);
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

void LineEdit::set_texture(const Ref<Texture2D>& p_texture) {
    if (texture != p_texture) {
        texture = p_texture;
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

void LineEdit::set_style_normal(const Ref<StyleBox>& p_style)    { style_normal = p_style;    queue_redraw(); }
void LineEdit::set_style_focus(const Ref<StyleBox>& p_style)     { style_focus = p_style;     queue_redraw(); }
void LineEdit::set_style_read_only(const Ref<StyleBox>& p_style) { style_read_only = p_style; queue_redraw(); }

void LineEdit::clear() {
    set_text("");
    caret_column = 0;
    scroll_offset = 0;
}

Vector2 LineEdit::get_minimum_size() const {
    _ensure_default_font();
    float h = font.is_valid() ? (font->get_string_size("Ag").y + 12.0f) : 28.0f;
    return Vector2(std::max(60.0f, get_size().x), std::max(h, get_size().y));
}

void LineEdit::_process(float p_delta) {
    Interface::_process(p_delta);

    if (!is_visible_in_tree()) {
        release_focus();
        held_key = Key::Unknown;
        key_repeating = false;
        return;
    }

    if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
        if (is_mouse_hovered() && editable) {
            grab_focus();
            caret_column = std::string(text.c_str()).size();
            caret_blink_timer = 0.0f;
            caret_visible = true;
        } else {
            release_focus();
            held_key = Key::Unknown;
            key_repeating = false;
        }
    }

    if (!has_focus() || !editable) return;

    caret_blink_timer += p_delta;
    if (caret_blink_timer >= 0.5f) {
        caret_blink_timer = 0.0f;
        caret_visible = !caret_visible;
        queue_redraw();
    }

    std::string current = text.c_str();
    bool modified = false;

    const std::string& typed = Input::get_text_input();
    if (!typed.empty()) {
        for (char c : typed) {
            if (max_length > 0 && static_cast<int>(current.size()) >= max_length) break;
            current.insert(caret_column, 1, c);
            caret_column++;
            modified = true;
        }
        Input::clear_text_input();
    }

    auto check_repeat_key = [&](Key p_key) -> bool {
        if (Input::is_key_just_pressed(p_key)) {
            held_key = p_key;
            key_repeat_timer = 0.0f;
            key_repeating = false;
            return true;
        }
        if (held_key == p_key) {
            if (Input::is_key_pressed(p_key)) {
                key_repeat_timer += p_delta;
                float threshold = key_repeating ? KEY_REPEAT_RATE : KEY_REPEAT_DELAY;
                if (key_repeat_timer >= threshold) {
                    key_repeat_timer = 0.0f;
                    key_repeating = true;
                    return true;
                }
            } else {
                held_key = Key::Unknown;
                key_repeating = false;
            }
        }
        return false;
    };

    if (check_repeat_key(Key::Backspace) && caret_column > 0) {
        current.erase(caret_column - 1, 1);
        caret_column--;
        modified = true;
    }

    if (check_repeat_key(Key::Delete) && caret_column < current.size()) {
        current.erase(caret_column, 1);
        modified = true;
    }

    if (check_repeat_key(Key::Left) && caret_column > 0) {
        caret_column--;
        caret_blink_timer = 0.0f;
        caret_visible = true;
    }

    if (check_repeat_key(Key::Right) && caret_column < current.size()) {
        caret_column++;
        caret_blink_timer = 0.0f;
        caret_visible = true;
    }

    if (Input::is_key_just_pressed(Key::Home)) {
        caret_column = 0;
        caret_blink_timer = 0.0f;
        caret_visible = true;
    }

    if (Input::is_key_just_pressed(Key::End)) {
        caret_column = current.size();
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

    if (texture.is_valid() && texture->is_valid()) {
        Color tint = editable ? Color(1.0f, 1.0f, 1.0f, 1.0f) : Color(0.65f, 0.65f, 0.65f, 0.8f);

        Vector2 v0(rect.position.x,               rect.position.y);
        Vector2 v1(rect.position.x + rect.size.x, rect.position.y);
        Vector2 v2(rect.position.x + rect.size.x, rect.position.y + rect.size.y);
        Vector2 v3(rect.position.x,               rect.position.y + rect.size.y);

        p_geometry->push_quad(
            v0, v1, v2, v3,
            Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(1.0f, 1.0f), Vector2(0.0f, 1.0f),
            tint * mod,
            texture->get_rid()
        );
    } else {
        _ensure_default_styles();
        Ref<StyleBox> active_style = editable ? style_normal : style_read_only;
        if (active_style.is_valid()) {
            active_style->draw(p_geometry, rect, mod);
        }

        if (has_focus() && editable && style_focus.is_valid()) {
            style_focus->draw(p_geometry, rect, mod);
        }
    }

    if (!font.is_valid()) return;

    std::string display = _get_display_string();
    const float padding_x = 8.0f;
    const float available_w = std::max(0.0f, rect.size.x - padding_x * 2.0f);
    float line_h = font->get_string_size("Ag").y;
    Vector2 text_pos(
        std::floor(rect.position.x + padding_x),
        std::floor(rect.position.y + (rect.size.y - line_h) * 0.5f)
    );

    caret_column = std::min(caret_column, display.size());
    if (scroll_offset > display.size()) {
        scroll_offset = display.size();
    }

    // Si el cursor alcanza el borde izquierdo y hay texto oculto atras, jala contexto visible
    if (caret_column <= scroll_offset && scroll_offset > 0) {
        scroll_offset = (caret_column > 4) ? (caret_column - 4) : 0;
    }

    // Si sobra espacio a la derecha al borrar, recorre el texto oculto hacia la vista
    while (scroll_offset > 0) {
        std::string candidate = display.substr(scroll_offset - 1);
        if (font->get_string_size(candidate.c_str()).x <= available_w) {
            scroll_offset--;
        } else {
            break;
        }
    }

    // Asegura que el cursor nunca se salga por el borde derecho
    while (scroll_offset < caret_column) {
        std::string sub = display.substr(scroll_offset, caret_column - scroll_offset);
        if (font->get_string_size(sub.c_str()).x <= available_w) break;
        scroll_offset++;
    }

    if (!display.empty()) {
        size_t visible_len = 0;
        while (scroll_offset + visible_len < display.size()) {
            std::string candidate = display.substr(scroll_offset, visible_len + 1);
            if (font->get_string_size(candidate.c_str()).x > available_w) break;
            visible_len++;
        }

        std::string visible_text = display.substr(scroll_offset, visible_len);
        Color active_text = editable
            ? color_text
            : Color(color_text.r, color_text.g, color_text.b, color_text.a * 0.55f);

        if (!visible_text.empty()) {
            font->draw_text(p_geometry, text_pos, visible_text.c_str(), active_text * mod);
        }
    } else if (!placeholder_text.empty()) {
        std::string ph = placeholder_text.c_str();
        size_t ph_len = 0;
        while (ph_len < ph.size()) {
            if (font->get_string_size(ph.substr(0, ph_len + 1).c_str()).x > available_w) break;
            ph_len++;
        }
        if (ph_len > 0) {
            font->draw_text(p_geometry, text_pos, ph.substr(0, ph_len).c_str(), color_placeholder * mod);
        }
    }

    if (has_focus() && editable && caret_visible) {
        std::string prefix = display.substr(scroll_offset, caret_column - scroll_offset);
        float caret_x = text_pos.x + (prefix.empty() ? 0.0f : font->get_string_size(prefix.c_str()).x);
        caret_x = std::min(caret_x, rect.position.x + rect.size.x - padding_x);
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
    ClassDB::add_property("texture", &LineEdit::set_texture, &LineEdit::get_texture);

    ClassDB::add_property("style_normal", &LineEdit::set_style_normal, &LineEdit::get_style_normal);
    ClassDB::add_property("style_focus", &LineEdit::set_style_focus, &LineEdit::get_style_focus);
    ClassDB::add_property("style_read_only", &LineEdit::set_style_read_only, &LineEdit::get_style_read_only);

    ClassDB::add_signal<LineEdit>("text_changed");
    ClassDB::add_signal<LineEdit>("text_submitted");
}