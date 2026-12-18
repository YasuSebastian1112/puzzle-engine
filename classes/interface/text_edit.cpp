// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/text_edit.h"
#include "globals/input/input.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "core/class_db.h"
#include <algorithm>
#include <cmath>

/*estilos compartidos*/

static Ref<StyleBox> make_text_edit_style(const Color& p_bg, const Color& p_border, float p_border_w = 1.0f, bool p_draw_center = true) {
    StyleBoxFlat* sb = new StyleBoxFlat();
    sb->set_bg_color(p_bg);
    sb->set_border_color(p_border);
    sb->set_border_width(p_border_w);
    sb->set_draw_center(p_draw_center);
    return Ref<StyleBox>(sb);
}

static const Ref<StyleBox>& get_default_te_normal() {
    static Ref<StyleBox> s = make_text_edit_style(Color(0.10f, 0.11f, 0.14f, 1.0f), Color(0.28f, 0.31f, 0.38f, 1.0f), 1.0f);
    return s;
}

static const Ref<StyleBox>& get_default_te_focus() {
    static Ref<StyleBox> s = make_text_edit_style(Color(0.0f, 0.0f, 0.0f, 0.0f), Color(0.20f, 0.58f, 0.92f, 1.0f), 2.0f, false);
    return s;
}

static const Ref<StyleBox>& get_default_te_read_only() {
    static Ref<StyleBox> s = make_text_edit_style(Color(0.08f, 0.09f, 0.11f, 0.80f), Color(0.20f, 0.22f, 0.26f, 0.65f), 1.0f);
    return s;
}

/*ciclo de vida*/

TextEdit::TextEdit(const String& p_name) : Interface(p_name) {
    set_size(Vector2(360.0f, 220.0f));
    set_focus_mode(FocusMode::All);
}

void TextEdit::_ensure_default_font() const {
    if (!font.is_valid()) {
        const_cast<TextEdit*>(this)->font = FontResource::get_default_font(15);
    }
}

void TextEdit::_ensure_default_styles() const {
    TextEdit* self = const_cast<TextEdit*>(this);
    if (!self->style_normal.is_valid())    self->style_normal    = get_default_te_normal();
    if (!self->style_focus.is_valid())     self->style_focus     = get_default_te_focus();
    if (!self->style_read_only.is_valid()) self->style_read_only = get_default_te_read_only();
}

/*utilidades internas*/

float TextEdit::_get_gutter_width() const {
    if (!draw_line_numbers) return 0.0f;
    _ensure_default_font();
    String max_num = std::to_string(std::max<size_t>(99, lines.size()));
    float w = font.is_valid() ? font->get_string_size(max_num).x : 24.0f;
    return std::floor(w + 16.0f);
}

float TextEdit::_get_row_height() const {
    _ensure_default_font();
    return font.is_valid() ? std::ceil(font->get_line_height() + 4.0f) : 20.0f;
}

void TextEdit::_clamp_caret() {
    if (lines.empty()) lines.push_back("");
    if (caret_line >= lines.size()) caret_line = lines.size() - 1;
    if (caret_column > lines[caret_line].size()) caret_column = lines[caret_line].size();
}

void TextEdit::_ensure_caret_visible() {
    _ensure_default_font();
    _clamp_caret();

    Rect2 rect = get_global_rect();
    float row_h = _get_row_height();
    float gutter_w = _get_gutter_width();
    float view_h = std::max(row_h, rect.size.y - PADDING_Y * 2.0f);
    float view_w = std::max(20.0f, rect.size.x - gutter_w - PADDING_X * 2.0f);

    float total_h = static_cast<float>(lines.size()) * row_h;
    max_scroll_y = std::max(0.0f, total_h - view_h);

    float caret_top = static_cast<float>(caret_line) * row_h;
    float caret_bot = caret_top + row_h;

    if (caret_top < scroll_y) {
        scroll_y = caret_top;
    } else if (caret_bot > scroll_y + view_h) {
        scroll_y = caret_bot - view_h;
    }
    scroll_y = std::clamp(scroll_y, 0.0f, max_scroll_y);

    if (font.is_valid()) {
        float caret_px = font->get_string_size(lines[caret_line].substr(0, caret_column)).x;
        if (caret_px < scroll_x) {
            scroll_x = std::max(0.0f, caret_px - 20.0f);
        } else if (caret_px > scroll_x + view_w - 8.0f) {
            scroll_x = caret_px - view_w + 16.0f;
        }
    }
}

void TextEdit::_set_caret_from_mouse(const Vector2& p_mouse_pos) {
    _ensure_default_font();
    Rect2 rect = get_global_rect();
    float row_h = _get_row_height();
    float gutter_w = _get_gutter_width();

    float local_y = (p_mouse_pos.y - (rect.position.y + PADDING_Y)) + scroll_y;
    int target_line = static_cast<int>(std::floor(local_y / row_h));
    caret_line = static_cast<size_t>(std::clamp(target_line, 0, static_cast<int>(lines.size()) - 1));

    const String& line_str = lines[caret_line];
    float local_x = (p_mouse_pos.x - (rect.position.x + gutter_w + PADDING_X)) + scroll_x;

    if (local_x <= 0.0f || !font.is_valid()) {
        caret_column = 0;
    } else {
        size_t best_col = line_str.size();
        float prev_w = 0.0f;
        for (size_t i = 1; i <= line_str.size(); ++i) {
            float cur_w = font->get_string_size(line_str.substr(0, i)).x;
            if (local_x < (prev_w + cur_w) * 0.5f) {
                best_col = i - 1;
                break;
            }
            prev_w = cur_w;
        }
        caret_column = best_col;
    }

    caret_blink_timer = 0.0f;
    caret_visible = true;
    emit_signal("caret_changed");
}

/*propiedades de texto*/

void TextEdit::set_text(const String& p_text) {
    lines.clear();
    size_t start = 0;
    for (size_t i = 0; i < p_text.size(); ++i) {
        if (p_text[i] == '\r') continue;
        if (p_text[i] == '\n') {
            lines.push_back(p_text.substr(start, i - start));
            start = i + 1;
        }
    }
    String tail = p_text.substr(start);
    tail.erase(std::remove(tail.begin(), tail.end(), '\r'), tail.end());
    lines.push_back(std::move(tail));

    if (lines.empty()) lines.push_back("");
    caret_line = 0;
    caret_column = 0;
    scroll_x = 0.0f;
    scroll_y = 0.0f;
    queue_redraw();
    emit_signal("text_changed");
}

String TextEdit::get_text() const {
    String out;
    for (size_t i = 0; i < lines.size(); ++i) {
        if (i > 0) out.push_back('\n');
        out += lines[i];
    }
    return out;
}

void TextEdit::set_placeholder_text(const String& p_placeholder) {
    if (placeholder_text != p_placeholder) {
        placeholder_text = p_placeholder;
        queue_redraw();
    }
}

void TextEdit::set_editable(bool p_editable) {
    if (editable != p_editable) {
        editable = p_editable;
        if (!editable) release_focus();
        queue_redraw();
    }
}

void TextEdit::set_draw_line_numbers(bool p_draw) {
    if (draw_line_numbers != p_draw) {
        draw_line_numbers = p_draw;
        queue_redraw();
    }
}

void TextEdit::set_highlight_current_line(bool p_highlight) {
    if (highlight_current_line != p_highlight) {
        highlight_current_line = p_highlight;
        queue_redraw();
    }
}

void TextEdit::set_tab_size(int p_spaces) {
    tab_size = std::clamp(p_spaces, 1, 16);
}

void TextEdit::set_font(const Ref<FontResource>& p_font) {
    if (font != p_font) {
        font = p_font;
        queue_redraw();
    }
}

/*cursor y lineas*/

String TextEdit::get_line(size_t p_line) const {
    return (p_line < lines.size()) ? lines[p_line] : "";
}

void TextEdit::set_caret_line(size_t p_line) {
    caret_line = p_line;
    _clamp_caret();
    _ensure_caret_visible();
    caret_blink_timer = 0.0f;
    caret_visible = true;
    queue_redraw();
    emit_signal("caret_changed");
}

void TextEdit::set_caret_column(size_t p_col) {
    caret_column = p_col;
    _clamp_caret();
    _ensure_caret_visible();
    caret_blink_timer = 0.0f;
    caret_visible = true;
    queue_redraw();
    emit_signal("caret_changed");
}

void TextEdit::insert_text_at_caret(const String& p_text) {
    _clamp_caret();
    for (char c : p_text) {
        if (c == '\r') continue;
        if (c == '\n') {
            String remainder = lines[caret_line].substr(caret_column);
            lines[caret_line].erase(caret_column);
            lines.insert(lines.begin() + static_cast<ptrdiff_t>(caret_line + 1), std::move(remainder));
            caret_line++;
            caret_column = 0;
        } else {
            lines[caret_line].insert(caret_column, 1, c);
            caret_column++;
        }
    }
    _ensure_caret_visible();
    queue_redraw();
    emit_signal("text_changed");
}

void TextEdit::clear() {
    set_text("");
}

/*estilos*/

void TextEdit::set_style_normal(const Ref<StyleBox>& p_style)    { if (style_normal != p_style)    { style_normal = p_style;    queue_redraw(); } }
void TextEdit::set_style_focus(const Ref<StyleBox>& p_style)     { if (style_focus != p_style)     { style_focus = p_style;     queue_redraw(); } }
void TextEdit::set_style_read_only(const Ref<StyleBox>& p_style) { if (style_read_only != p_style) { style_read_only = p_style; queue_redraw(); } }

/*layout, procesamiento y render*/

Vector2 TextEdit::get_minimum_size() const {
    Vector2 custom = get_custom_minimum_size();
    return Vector2(std::max(120.0f, custom.x), std::max(80.0f, custom.y));
}

void TextEdit::_process(float p_delta) {
    Interface::_process(p_delta);

    if (!is_visible_in_tree()) {
        release_focus();
        held_key = Key::Unknown;
        key_repeating = false;
        return;
    }

    Rect2 rect = get_global_rect();
    Vector2 mouse_pos = Input::get_mouse_position();

    // Desplazamiento vertical y horizontal con rueda del mouse
    if (rect.has_point(mouse_pos)) {
        Vector2 wheel = Input::get_mouse_scroll();
        if (wheel.y != 0.0f) {
            float row_h = _get_row_height();
            float view_h = std::max(row_h, rect.size.y - PADDING_Y * 2.0f);
            max_scroll_y = std::max(0.0f, static_cast<float>(lines.size()) * row_h - view_h);
            scroll_y = std::clamp(scroll_y - wheel.y * row_h * 3.0f, 0.0f, max_scroll_y);
            queue_redraw();
        }
        if (wheel.x != 0.0f) {
            scroll_x = std::max(0.0f, scroll_x - wheel.x * 24.0f);
            queue_redraw();
        }
    }

    if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
        if (is_mouse_hovered() && editable) {
            grab_focus();
            _set_caret_from_mouse(mouse_pos);
            _ensure_caret_visible();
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

    bool modified = false;
    bool caret_moved = false;

    const std::string& typed = Input::get_text_input();
    if (!typed.empty()) {
        _clamp_caret();
        for (char c : typed) {
            lines[caret_line].insert(caret_column, 1, c);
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

    if (check_repeat_key(Key::Enter)) {
        _clamp_caret();
        String remainder = lines[caret_line].substr(caret_column);
        lines[caret_line].erase(caret_column);
        lines.insert(lines.begin() + static_cast<ptrdiff_t>(caret_line + 1), std::move(remainder));
        caret_line++;
        caret_column = 0;
        modified = true;
        caret_moved = true;
    }

    if (check_repeat_key(Key::Tab)) {
        _clamp_caret();
        lines[caret_line].insert(caret_column, static_cast<size_t>(tab_size), ' ');
        caret_column += static_cast<size_t>(tab_size);
        modified = true;
        caret_moved = true;
    }

    if (check_repeat_key(Key::Backspace)) {
        _clamp_caret();
        if (caret_column > 0) {
            lines[caret_line].erase(caret_column - 1, 1);
            caret_column--;
            modified = true;
            caret_moved = true;
        } else if (caret_line > 0) {
            // Une la linea actual con el final de la linea anterior
            size_t prev_len = lines[caret_line - 1].size();
            lines[caret_line - 1] += lines[caret_line];
            lines.erase(lines.begin() + static_cast<ptrdiff_t>(caret_line));
            caret_line--;
            caret_column = prev_len;
            modified = true;
            caret_moved = true;
        }
    }

    if (check_repeat_key(Key::Delete)) {
        _clamp_caret();
        if (caret_column < lines[caret_line].size()) {
            lines[caret_line].erase(caret_column, 1);
            modified = true;
        } else if (caret_line + 1 < lines.size()) {
            lines[caret_line] += lines[caret_line + 1];
            lines.erase(lines.begin() + static_cast<ptrdiff_t>(caret_line + 1));
            modified = true;
        }
    }

    if (check_repeat_key(Key::Left)) {
        if (caret_column > 0) {
            caret_column--;
            caret_moved = true;
        } else if (caret_line > 0) {
            caret_line--;
            caret_column = lines[caret_line].size();
            caret_moved = true;
        }
    }

    if (check_repeat_key(Key::Right)) {
        if (caret_column < lines[caret_line].size()) {
            caret_column++;
            caret_moved = true;
        } else if (caret_line + 1 < lines.size()) {
            caret_line++;
            caret_column = 0;
            caret_moved = true;
        }
    }

    if (check_repeat_key(Key::Up) && caret_line > 0) {
        caret_line--;
        caret_column = std::min(caret_column, lines[caret_line].size());
        caret_moved = true;
    }

    if (check_repeat_key(Key::Down) && caret_line + 1 < lines.size()) {
        caret_line++;
        caret_column = std::min(caret_column, lines[caret_line].size());
        caret_moved = true;
    }

    if (Input::is_key_just_pressed(Key::Home)) {
        caret_column = 0;
        caret_moved = true;
    }

    if (Input::is_key_just_pressed(Key::End)) {
        caret_column = lines[caret_line].size();
        caret_moved = true;
    }

    if (Input::is_key_just_pressed(Key::PageUp)) {
        size_t page = static_cast<size_t>(std::max(1.0f, std::floor(rect.size.y / _get_row_height())));
        caret_line = (caret_line > page) ? (caret_line - page) : 0;
        caret_column = std::min(caret_column, lines[caret_line].size());
        caret_moved = true;
    }

    if (Input::is_key_just_pressed(Key::PageDown)) {
        size_t page = static_cast<size_t>(std::max(1.0f, std::floor(rect.size.y / _get_row_height())));
        caret_line = std::min(lines.size() - 1, caret_line + page);
        caret_column = std::min(caret_column, lines[caret_line].size());
        caret_moved = true;
    }

    if (modified || caret_moved) {
        caret_blink_timer = 0.0f;
        caret_visible = true;
        _ensure_caret_visible();
        queue_redraw();
        if (modified) emit_signal("text_changed");
        if (caret_moved) emit_signal("caret_changed");
    }

    if (Input::is_key_just_pressed(Key::Escape)) {
        release_focus();
    }
}

void TextEdit::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    _ensure_default_font();
    _ensure_default_styles();

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();

    const Ref<StyleBox>& active_style = editable ? style_normal : style_read_only;
    if (active_style.is_valid()) {
        active_style->draw(p_geometry, rect, mod);
    }

    if (!font.is_valid()) return;

    float gutter_w = _get_gutter_width();
    float row_h = _get_row_height();
    float line_h = font->get_line_height();
    float text_y_offset = std::floor((row_h - line_h) * 0.5f);

    // Recorta el contenido interior al rectangulo del control
    p_geometry->push_clip_rect(Rect2(rect.position.x + 1.0f, rect.position.y + 1.0f,
                                     std::max(0.0f, rect.size.x - 2.0f), std::max(0.0f, rect.size.y - 2.0f)));

    if (draw_line_numbers && gutter_w > 0.0f) {
        p_geometry->draw_rect(Rect2(rect.position.x, rect.position.y, gutter_w, rect.size.y), color_gutter_bg * mod, true);
        p_geometry->draw_line(
            Vector2(rect.position.x + gutter_w, rect.position.y),
            Vector2(rect.position.x + gutter_w, rect.position.y + rect.size.y),
            Color(0.22f, 0.25f, 0.32f, 1.0f) * mod, 1.0f
        );
    }

    bool is_empty = (lines.size() == 1 && lines[0].empty());
    Color active_text_col = editable
        ? color_text
        : Color(color_text.r, color_text.g, color_text.b, color_text.a * 0.55f);

    size_t first_visible = static_cast<size_t>(std::max(0.0f, std::floor(scroll_y / row_h)));
    size_t visible_count = static_cast<size_t>(std::ceil(rect.size.y / row_h)) + 2;
    size_t last_visible  = std::min(lines.size(), first_visible + visible_count);

    for (size_t i = first_visible; i < last_visible; ++i) {
        float row_y = rect.position.y + PADDING_Y + static_cast<float>(i) * row_h - scroll_y;

        // Resalta la fila donde se encuentra el cursor activo
        if (highlight_current_line && has_focus() && i == caret_line) {
            p_geometry->draw_rect(
                Rect2(rect.position.x + gutter_w, row_y, std::max(0.0f, rect.size.x - gutter_w), row_h),
                color_current_line * mod, true
            );
        }

        if (draw_line_numbers && gutter_w > 0.0f) {
            String num_str = std::to_string(i + 1);
            Vector2 num_sz = font->get_string_size(num_str);
            Color num_col = (has_focus() && i == caret_line) ? Color(0.82f, 0.86f, 0.94f, 1.0f) : color_line_number;
            font->draw_text(
                p_geometry,
                Vector2(std::floor(rect.position.x + gutter_w - num_sz.x - 8.0f), std::floor(row_y + text_y_offset)),
                num_str,
                num_col * mod
            );
        }
    }

    // Recorta el area de texto a la derecha del gutter para evitar solapamiento al hacer scroll horizontal
    Rect2 text_area(
        rect.position.x + gutter_w + 1.0f,
        rect.position.y + 1.0f,
        std::max(0.0f, rect.size.x - gutter_w - 2.0f),
        std::max(0.0f, rect.size.y - 2.0f)
    );
    p_geometry->push_clip_rect(text_area);

    if (is_empty && !placeholder_text.empty()) {
        font->draw_text(
            p_geometry,
            Vector2(std::floor(rect.position.x + gutter_w + PADDING_X), std::floor(rect.position.y + PADDING_Y + text_y_offset)),
            placeholder_text,
            color_placeholder * mod
        );
    } else {
        for (size_t i = first_visible; i < last_visible; ++i) {
            float row_y = rect.position.y + PADDING_Y + static_cast<float>(i) * row_h - scroll_y;
            if (!lines[i].empty()) {
                font->draw_text(
                    p_geometry,
                    Vector2(std::floor(rect.position.x + gutter_w + PADDING_X - scroll_x), std::floor(row_y + text_y_offset)),
                    lines[i],
                    active_text_col * mod
                );
            }
        }
    }

    // Dibuja el cursor vertical en la linea y columna activas
    if (has_focus() && editable && caret_visible) {
        _clamp_caret();
        float caret_x = rect.position.x + gutter_w + PADDING_X - scroll_x;
        if (caret_column > 0) {
            caret_x += font->get_string_size(lines[caret_line].substr(0, caret_column)).x;
        }
        float caret_y = rect.position.y + PADDING_Y + static_cast<float>(caret_line) * row_h - scroll_y + text_y_offset;
        p_geometry->draw_rect(Rect2(std::floor(caret_x), std::floor(caret_y), 1.5f, line_h), color_caret * mod, true);
    }

    p_geometry->pop_clip_rect();
    p_geometry->pop_clip_rect();

    if (has_focus() && editable && style_focus.is_valid()) {
        style_focus->draw(p_geometry, rect, mod);
    }
}

/*registro de clase*/

void TextEdit::_bind_methods() {
    ClassDB::add_property("text",                   &TextEdit::set_text,                   &TextEdit::get_text);
    ClassDB::add_property("placeholder_text",       &TextEdit::set_placeholder_text,       &TextEdit::get_placeholder_text);
    ClassDB::add_property("editable",               &TextEdit::set_editable,               &TextEdit::is_editable);
    ClassDB::add_property("draw_line_numbers",      &TextEdit::set_draw_line_numbers,      &TextEdit::is_drawing_line_numbers);
    ClassDB::add_property("highlight_current_line", &TextEdit::set_highlight_current_line, &TextEdit::is_highlighting_current_line);
    ClassDB::add_property("tab_size",               &TextEdit::set_tab_size,               &TextEdit::get_tab_size);
    ClassDB::add_property("font",                   &TextEdit::set_font,                   &TextEdit::get_font);
    ClassDB::add_property("style_normal",           &TextEdit::set_style_normal,           &TextEdit::get_style_normal);
    ClassDB::add_property("style_focus",            &TextEdit::set_style_focus,            &TextEdit::get_style_focus);
    ClassDB::add_property("style_read_only",        &TextEdit::set_style_read_only,        &TextEdit::get_style_read_only);

    ClassDB::add_signal<TextEdit>("text_changed");
    ClassDB::add_signal<TextEdit>("caret_changed");
}