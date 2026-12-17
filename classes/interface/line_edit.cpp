// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/line_edit.h"
#include "classes/resources/atlas_texture.h"
#include "globals/input/input.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "core/class_db.h"
#include <algorithm>
#include <cmath>

/*estilos compartidos*/

static Ref<StyleBox> make_line_edit_style(const Color& p_bg, const Color& p_border, float p_border_w = 1.0f, bool p_draw_center = true) {
    StyleBoxFlat* sb = new StyleBoxFlat();
    sb->set_bg_color(p_bg);
    sb->set_border_color(p_border);
    sb->set_border_width(p_border_w);
    sb->set_draw_center(p_draw_center);
    return Ref<StyleBox>(sb);
}

static const Ref<StyleBox>& get_default_le_normal() {
    static Ref<StyleBox> s = make_line_edit_style(Color(0.10f, 0.11f, 0.14f, 1.0f), Color(0.28f, 0.31f, 0.38f, 1.0f), 1.0f);
    return s;
}

static const Ref<StyleBox>& get_default_le_focus() {
    static Ref<StyleBox> s = make_line_edit_style(Color(0.0f, 0.0f, 0.0f, 0.0f), Color(0.20f, 0.58f, 0.92f, 1.0f), 2.0f, false);
    return s;
}

static const Ref<StyleBox>& get_default_le_read_only() {
    static Ref<StyleBox> s = make_line_edit_style(Color(0.08f, 0.09f, 0.11f, 0.75f), Color(0.20f, 0.22f, 0.26f, 0.65f), 1.0f);
    return s;
}

/*ciclo de vida*/

LineEdit::LineEdit(const String& p_name) : Interface(p_name) {
    set_size(Vector2(180.0f, 32.0f));
    set_focus_mode(FocusMode::All);
}

void LineEdit::_ensure_default_font() const {
    if (!font.is_valid()) {
        const_cast<LineEdit*>(this)->font = FontResource::get_default_font(16);
    }
}

void LineEdit::_ensure_default_styles() const {
    // Reutiliza estilos compartidos para evitar asignaciones repetidas por instancia
    LineEdit* self = const_cast<LineEdit*>(this);
    if (!self->style_normal.is_valid())    self->style_normal    = get_default_le_normal();
    if (!self->style_focus.is_valid())     self->style_focus     = get_default_le_focus();
    if (!self->style_read_only.is_valid()) self->style_read_only = get_default_le_read_only();
}

std::string LineEdit::_get_display_string() const {
    if (secret) {
        return std::string(text.size(), '*');
    }
    return text;
}

/*propiedades y estilos*/

void LineEdit::set_text(const String& p_text) {
    String next = p_text;
    if (max_length > 0 && static_cast<int>(next.size()) > max_length) {
        next.resize(static_cast<size_t>(max_length));
    }

    if (text != next) {
        text = std::move(next);
        caret_column = std::min(caret_column, text.size());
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

void LineEdit::set_texture(const Ref<Texture>& p_texture) {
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
    caret_column = std::min(p_col, text.size());
    caret_blink_timer = 0.0f;
    caret_visible = true;
    queue_redraw();
}

void LineEdit::set_style_normal(const Ref<StyleBox>& p_style)    { if (style_normal != p_style)    { style_normal = p_style;    queue_redraw(); } }
void LineEdit::set_style_focus(const Ref<StyleBox>& p_style)     { if (style_focus != p_style)     { style_focus = p_style;     queue_redraw(); } }
void LineEdit::set_style_read_only(const Ref<StyleBox>& p_style) { if (style_read_only != p_style) { style_read_only = p_style; queue_redraw(); } }

void LineEdit::clear() {
    set_text("");
    caret_column = 0;
    scroll_offset = 0;
}

/*layout, procesamiento y render*/

Vector2 LineEdit::get_minimum_size() const {
    _ensure_default_font();
    Vector2 custom = get_custom_minimum_size();
    float h = font.is_valid() ? (font->get_line_height() + 12.0f) : 28.0f;
    return Vector2(std::max(std::max(60.0f, get_size().x), custom.x), std::max(std::max(h, get_size().y), custom.y));
}

void LineEdit::_process(float p_delta) {
    Interface::_process(p_delta);

    if (!is_visible_in_tree()) {
        release_focus();
        held_key = Key::Unknown;
        key_repeating = false;
        return;
    }

    // Asigna foco al hacer clic dentro del campo editable o lo libera al hacer clic fuera
    if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
        if (is_mouse_hovered() && editable) {
            grab_focus();
            caret_column = text.size();
            caret_blink_timer = 0.0f;
            caret_visible = true;
        } else {
            release_focus();
            held_key = Key::Unknown;
            key_repeating = false;
        }
    }

    if (!has_focus() || !editable) return;

    // Controla el parpadeo periodico del cursor
    caret_blink_timer += p_delta;
    if (caret_blink_timer >= 0.5f) {
        caret_blink_timer = 0.0f;
        caret_visible = !caret_visible;
        queue_redraw();
    }

    bool modified = false;

    // Inserta caracteres recibidos del buffer de texto en la posicion actual del cursor
    const std::string& typed = Input::get_text_input();
    if (!typed.empty()) {
        for (char c : typed) {
            if (max_length > 0 && static_cast<int>(text.size()) >= max_length) break;
            text.insert(caret_column, 1, c);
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
        text.erase(caret_column - 1, 1);
        caret_column--;
        modified = true;
    }

    if (check_repeat_key(Key::Delete) && caret_column < text.size()) {
        text.erase(caret_column, 1);
        modified = true;
    }

    if (check_repeat_key(Key::Left) && caret_column > 0) {
        caret_column--;
        caret_blink_timer = 0.0f;
        caret_visible = true;
    }

    if (check_repeat_key(Key::Right) && caret_column < text.size()) {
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
        caret_column = text.size();
        caret_blink_timer = 0.0f;
        caret_visible = true;
    }

    if (modified) {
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
    if (!p_geometry) return;

    _ensure_default_font();
    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();

    // Renderiza textura directa o StyleBox segun estado de edicion
    if (texture.is_valid() && texture->is_valid()) {
        Color tint = editable ? Color::white() : Color(0.65f, 0.65f, 0.65f, 0.8f);

        float u0 = 0.0f, v_top = 0.0f, u1 = 1.0f, v_bot = 1.0f;
        if (const AtlasTexture* atlas = Object::cast_to<AtlasTexture>(texture.ptr())) {
            Rect2 uv = atlas->get_uv_rect();
            u0    = uv.position.x;
            v_top = uv.position.y;
            u1    = uv.position.x + uv.size.x;
            v_bot = uv.position.y + uv.size.y;
        }

        p_geometry->push_quad(
            Vector2(rect.position.x,               rect.position.y),
            Vector2(rect.position.x + rect.size.x, rect.position.y),
            Vector2(rect.position.x + rect.size.x, rect.position.y + rect.size.y),
            Vector2(rect.position.x,               rect.position.y + rect.size.y),
            Vector2(u0, v_top), Vector2(u1, v_top), Vector2(u1, v_bot), Vector2(u0, v_bot),
            tint * mod,
            texture->get_rid()
        );
    } else {
        _ensure_default_styles();
        const Ref<StyleBox>& active_style = editable ? style_normal : style_read_only;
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
    float line_h = font->get_line_height();
    Vector2 text_pos(
        std::floor(rect.position.x + padding_x),
        std::floor(rect.position.y + (rect.size.y - line_h) * 0.5f)
    );

    caret_column = std::min(caret_column, display.size());
    if (scroll_offset > display.size()) {
        scroll_offset = display.size();
    }

    // Desplaza el scroll a la izquierda cuando el cursor retrocede al inicio visible
    if (caret_column <= scroll_offset && scroll_offset > 0) {
        scroll_offset = (caret_column > 4) ? (caret_column - 4) : 0;
    }

    // Recupera caracteres ocultos a la izquierda si queda espacio disponible
    while (scroll_offset > 0) {
        if (font->get_string_size(display.substr(scroll_offset - 1)).x <= available_w) {
            scroll_offset--;
        } else {
            break;
        }
    }

    // Avanza el scroll para mantener el cursor dentro del borde derecho
    while (scroll_offset < caret_column) {
        if (font->get_string_size(display.substr(scroll_offset, caret_column - scroll_offset)).x <= available_w) break;
        scroll_offset++;
    }

    if (!display.empty()) {
        size_t visible_len = 0;
        while (scroll_offset + visible_len < display.size()) {
            if (font->get_string_size(display.substr(scroll_offset, visible_len + 1)).x > available_w) break;
            visible_len++;
        }

        Color active_text = editable
            ? color_text
            : Color(color_text.r, color_text.g, color_text.b, color_text.a * 0.55f);

        if (visible_len > 0) {
            font->draw_text(p_geometry, text_pos, display.substr(scroll_offset, visible_len), active_text * mod);
        }
    } else if (!placeholder_text.empty()) {
        size_t ph_len = 0;
        while (ph_len < placeholder_text.size()) {
            if (font->get_string_size(placeholder_text.substr(0, ph_len + 1)).x > available_w) break;
            ph_len++;
        }
        if (ph_len > 0) {
            font->draw_text(p_geometry, text_pos, placeholder_text.substr(0, ph_len), color_placeholder * mod);
        }
    }

    // Dibuja el cursor vertical en la columna activa
    if (has_focus() && editable && caret_visible) {
        float caret_x = text_pos.x;
        if (caret_column > scroll_offset) {
            caret_x += font->get_string_size(display.substr(scroll_offset, caret_column - scroll_offset)).x;
        }
        caret_x = std::min(caret_x, rect.position.x + rect.size.x - padding_x);
        p_geometry->draw_rect(Rect2(caret_x, text_pos.y, 1.5f, line_h), color_caret * mod, true);
    }
}

/*registro de clase*/

void LineEdit::_bind_methods() {
    ClassDB::add_property("text",             &LineEdit::set_text,             &LineEdit::get_text);
    ClassDB::add_property("placeholder_text", &LineEdit::set_placeholder_text, &LineEdit::get_placeholder_text);
    ClassDB::add_property("editable",         &LineEdit::set_editable,         &LineEdit::is_editable);
    ClassDB::add_property("secret",           &LineEdit::set_secret,           &LineEdit::is_secret);
    ClassDB::add_property("max_length",       &LineEdit::set_max_length,       &LineEdit::get_max_length);
    ClassDB::add_property("font",             &LineEdit::set_font,             &LineEdit::get_font);
    ClassDB::add_property("texture",          &LineEdit::set_texture,          &LineEdit::get_texture);
    ClassDB::add_property("style_normal",     &LineEdit::set_style_normal,     &LineEdit::get_style_normal);
    ClassDB::add_property("style_focus",      &LineEdit::set_style_focus,      &LineEdit::get_style_focus);
    ClassDB::add_property("style_read_only",  &LineEdit::set_style_read_only,  &LineEdit::get_style_read_only);

    ClassDB::add_signal<LineEdit>("text_changed");
    ClassDB::add_signal<LineEdit>("text_submitted");
}