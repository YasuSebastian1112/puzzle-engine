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
#include <cctype>
#include <cmath>

/*utilidades de caracteres*/

static bool is_word_char_te(char p_c) {
    unsigned char uc = static_cast<unsigned char>(p_c);
    return std::isalnum(uc) != 0 || p_c == '_';
}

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
    set_process_input(true);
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
    if (sel_anchor_line >= lines.size()) sel_anchor_line = lines.size() - 1;
    if (sel_anchor_col > lines[sel_anchor_line].size()) sel_anchor_col = lines[sel_anchor_line].size();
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

void TextEdit::_get_pos_from_mouse(const Vector2& p_mouse_pos, size_t& r_line, size_t& r_col) const {
    _ensure_default_font();
    Rect2 rect = get_global_rect();
    float row_h = _get_row_height();
    float gutter_w = _get_gutter_width();

    float local_y = (p_mouse_pos.y - (rect.position.y + PADDING_Y)) + scroll_y;
    int target_line = static_cast<int>(std::floor(local_y / row_h));
    r_line = static_cast<size_t>(std::clamp(target_line, 0, static_cast<int>(lines.size()) - 1));

    const String& line_str = lines[r_line];
    float local_x = (p_mouse_pos.x - (rect.position.x + gutter_w + PADDING_X)) + scroll_x;

    if (local_x <= 0.0f || !font.is_valid()) {
        r_col = 0;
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
        r_col = best_col;
    }
}

void TextEdit::_get_selection_bounds(size_t& r_from_line, size_t& r_from_col, size_t& r_to_line, size_t& r_to_col) const {
    if (sel_anchor_line < caret_line || (sel_anchor_line == caret_line && sel_anchor_col <= caret_column)) {
        r_from_line = sel_anchor_line;
        r_from_col  = sel_anchor_col;
        r_to_line   = caret_line;
        r_to_col    = caret_column;
    } else {
        r_from_line = caret_line;
        r_from_col  = caret_column;
        r_to_line   = sel_anchor_line;
        r_to_col    = sel_anchor_col;
    }
}

void TextEdit::_push_undo_state() {
    undo_stack.push_back({ lines, caret_line, caret_column });
    if (undo_stack.size() > MAX_UNDO_STEPS) {
        undo_stack.erase(undo_stack.begin());
    }
    redo_stack.clear();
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
    deselect();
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

void TextEdit::set_font_size(int p_size) {
    int clamped = std::clamp(p_size, min_font_size, max_font_size);
    if (font_size != clamped) {
        font_size = clamped;
        font = FontResource::get_default_font(font_size);
        _ensure_caret_visible();
        queue_redraw();
    }
}

void TextEdit::zoom_in()    { set_font_size(font_size + 1); }
void TextEdit::zoom_out()   { set_font_size(font_size - 1); }
void TextEdit::reset_zoom() { set_font_size(15); }

void TextEdit::set_syntax_highlighter(HighlightCallback p_cb) {
    syntax_highlighter = std::move(p_cb);
    queue_redraw();
}

void TextEdit::clear_syntax_highlighter() {
    syntax_highlighter = nullptr;
    queue_redraw();
}

/*cursor, seleccion y comandos*/

String TextEdit::get_line(size_t p_line) const {
    return (p_line < lines.size()) ? lines[p_line] : "";
}

void TextEdit::set_caret_line(size_t p_line) {
    caret_line = p_line;
    _clamp_caret();
    deselect();
    _ensure_caret_visible();
    caret_blink_timer = 0.0f;
    caret_visible = true;
    queue_redraw();
    emit_signal("caret_changed");
}

void TextEdit::set_caret_column(size_t p_col) {
    caret_column = p_col;
    _clamp_caret();
    deselect();
    _ensure_caret_visible();
    caret_blink_timer = 0.0f;
    caret_visible = true;
    queue_redraw();
    emit_signal("caret_changed");
}

void TextEdit::insert_text_at_caret(const String& p_text) {
    _clamp_caret();
    if (has_selection()) {
        delete_selection();
    }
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

void TextEdit::select_all() {
    _clamp_caret();
    sel_anchor_line = 0;
    sel_anchor_col  = 0;
    caret_line      = lines.size() - 1;
    caret_column    = lines[caret_line].size();
    selection_active = (caret_line > 0 || caret_column > 0);
    queue_redraw();
}

void TextEdit::deselect() {
    selection_active = false;
    sel_anchor_line = caret_line;
    sel_anchor_col  = caret_column;
    queue_redraw();
}

String TextEdit::get_selected_text() const {
    if (!has_selection()) return "";
    size_t fl = 0, fc = 0, tl = 0, tc = 0;
    _get_selection_bounds(fl, fc, tl, tc);

    if (fl == tl) {
        return lines[fl].substr(fc, tc - fc);
    }

    String out = lines[fl].substr(fc);
    for (size_t i = fl + 1; i < tl; ++i) {
        out.push_back('\n');
        out += lines[i];
    }
    out.push_back('\n');
    out += lines[tl].substr(0, tc);
    return out;
}

void TextEdit::delete_selection() {
    if (!has_selection()) return;
    size_t fl = 0, fc = 0, tl = 0, tc = 0;
    _get_selection_bounds(fl, fc, tl, tc);

    if (fl == tl) {
        lines[fl].erase(fc, tc - fc);
    } else {
        String tail = lines[tl].substr(tc);
        lines[fl].erase(fc);
        lines[fl] += tail;
        lines.erase(lines.begin() + static_cast<ptrdiff_t>(fl + 1), lines.begin() + static_cast<ptrdiff_t>(tl + 1));
    }

    caret_line = fl;
    caret_column = fc;
    deselect();
}

void TextEdit::indent_lines() {
    _push_undo_state();
    String indent(static_cast<size_t>(tab_size), ' ');

    if (!has_selection()) {
        lines[caret_line].insert(caret_column, indent);
        caret_column += indent.size();
    } else {
        size_t fl = 0, fc = 0, tl = 0, tc = 0;
        _get_selection_bounds(fl, fc, tl, tc);
        for (size_t i = fl; i <= tl; ++i) {
            lines[i].insert(0, indent);
        }
        sel_anchor_col += indent.size();
        caret_column   += indent.size();
    }
    _ensure_caret_visible();
    queue_redraw();
    emit_signal("text_changed");
}

void TextEdit::unindent_lines() {
    _push_undo_state();
    size_t fl = caret_line, tl = caret_line;
    size_t fc = 0, tc = 0;
    if (has_selection()) {
        _get_selection_bounds(fl, fc, tl, tc);
    }

    bool changed = false;
    for (size_t i = fl; i <= tl; ++i) {
        size_t remove_n = 0;
        while (remove_n < static_cast<size_t>(tab_size) && remove_n < lines[i].size() && lines[i][remove_n] == ' ') {
            remove_n++;
        }
        if (remove_n == 0 && !lines[i].empty() && lines[i][0] == '\t') {
            remove_n = 1;
        }
        if (remove_n > 0) {
            lines[i].erase(0, remove_n);
            if (i == caret_line)      caret_column   = (caret_column > remove_n)   ? (caret_column - remove_n)   : 0;
            if (i == sel_anchor_line) sel_anchor_col = (sel_anchor_col > remove_n) ? (sel_anchor_col - remove_n) : 0;
            changed = true;
        }
    }

    if (changed) {
        _ensure_caret_visible();
        queue_redraw();
        emit_signal("text_changed");
    }
}

void TextEdit::duplicate_selection_or_line() {
    _push_undo_state();
    if (has_selection()) {
        String sel = get_selected_text();
        size_t fl = 0, fc = 0, tl = 0, tc = 0;
        _get_selection_bounds(fl, fc, tl, tc);
        caret_line = tl;
        caret_column = tc;
        deselect();
        insert_text_at_caret(sel);
        return;
    }

    String copy = lines[caret_line];
    lines.insert(lines.begin() + static_cast<ptrdiff_t>(caret_line + 1), std::move(copy));
    caret_line++;
    _ensure_caret_visible();
    queue_redraw();
    emit_signal("text_changed");
}

void TextEdit::move_lines_up() {
    size_t fl = caret_line, tl = caret_line;
    size_t fc = 0, tc = 0;
    if (has_selection()) _get_selection_bounds(fl, fc, tl, tc);
    if (fl == 0) return;

    _push_undo_state();
    String above = std::move(lines[fl - 1]);
    lines.erase(lines.begin() + static_cast<ptrdiff_t>(fl - 1));
    lines.insert(lines.begin() + static_cast<ptrdiff_t>(tl), std::move(above));

    caret_line--;
    if (selection_active) sel_anchor_line--;
    _ensure_caret_visible();
    queue_redraw();
    emit_signal("text_changed");
}

void TextEdit::move_lines_down() {
    size_t fl = caret_line, tl = caret_line;
    size_t fc = 0, tc = 0;
    if (has_selection()) _get_selection_bounds(fl, fc, tl, tc);
    if (tl + 1 >= lines.size()) return;

    _push_undo_state();
    String below = std::move(lines[tl + 1]);
    lines.erase(lines.begin() + static_cast<ptrdiff_t>(tl + 1));
    lines.insert(lines.begin() + static_cast<ptrdiff_t>(fl), std::move(below));

    caret_line++;
    if (selection_active) sel_anchor_line++;
    _ensure_caret_visible();
    queue_redraw();
    emit_signal("text_changed");
}

void TextEdit::delete_selected_lines() {
    _push_undo_state();
    size_t fl = caret_line, tl = caret_line;
    size_t fc = 0, tc = 0;
    if (has_selection()) _get_selection_bounds(fl, fc, tl, tc);

    lines.erase(lines.begin() + static_cast<ptrdiff_t>(fl), lines.begin() + static_cast<ptrdiff_t>(tl + 1));
    if (lines.empty()) lines.push_back("");
    caret_line = std::min(fl, lines.size() - 1);
    caret_column = std::min(caret_column, lines[caret_line].size());
    deselect();
    _ensure_caret_visible();
    queue_redraw();
    emit_signal("text_changed");
}

void TextEdit::undo() {
    if (undo_stack.empty()) return;
    redo_stack.push_back({ lines, caret_line, caret_column });
    UndoState st = std::move(undo_stack.back());
    undo_stack.pop_back();
    lines = std::move(st.lines);
    caret_line = st.caret_line;
    caret_column = st.caret_column;
    _clamp_caret();
    deselect();
    _ensure_caret_visible();
    queue_redraw();
    emit_signal("text_changed");
}

void TextEdit::redo() {
    if (redo_stack.empty()) return;
    undo_stack.push_back({ lines, caret_line, caret_column });
    UndoState st = std::move(redo_stack.back());
    redo_stack.pop_back();
    lines = std::move(st.lines);
    caret_line = st.caret_line;
    caret_column = st.caret_column;
    _clamp_caret();
    deselect();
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

/*layout, entrada por eventos, procesamiento y render*/

Vector2 TextEdit::get_minimum_size() const {
    Vector2 custom = get_custom_minimum_size();
    return Vector2(std::max(120.0f, custom.x), std::max(80.0f, custom.y));
}

void TextEdit::_input(const Variant& p_event) {
    (void)p_event;

    if (!is_visible_in_tree()) {
        if (has_focus()) release_focus();
        mouse_selecting = false;
        return;
    }

    const Input::Event& ev = Input::get_current_event();
    Vector2 mouse_pos = Input::get_mouse_position();

    // Arrastre de seleccion con el mouse
    if (ev.type == Input::EventType::MouseMotion) {
        if (mouse_selecting) {
            size_t line = 0, col = 0;
            _get_pos_from_mouse(mouse_pos, line, col);
            if (line != caret_line || col != caret_column) {
                caret_line = line;
                caret_column = col;
                selection_active = (sel_anchor_line != caret_line || sel_anchor_col != caret_column);
                _ensure_caret_visible();
                queue_redraw();
            }
        }
        return;
    }

    // Foco y seleccion por clic izquierdo
    if (ev.type == Input::EventType::MouseButton && ev.mouse_button == MouseButton::Left) {
        if (ev.pressed) {
            if (!Input::is_input_handled() && is_mouse_hovered() && editable) {
                grab_focus();
                size_t line = 0, col = 0;
                _get_pos_from_mouse(mouse_pos, line, col);

                click_count = (click_timer > 0.0f) ? (click_count + 1) : 1;
                click_timer = 0.35f;

                if (click_count >= 3) {
                    sel_anchor_line = line;
                    sel_anchor_col  = 0;
                    caret_line      = line;
                    caret_column    = lines[line].size();
                    selection_active = true;
                    mouse_selecting = false;
                } else if (click_count == 2) {
                    const String& s = lines[line];
                    size_t ws = col, we = col;
                    while (ws > 0 && is_word_char_te(s[ws - 1])) ws--;
                    while (we < s.size() && is_word_char_te(s[we])) we++;
                    sel_anchor_line = line;
                    sel_anchor_col  = ws;
                    caret_line      = line;
                    caret_column    = we;
                    selection_active = (ws != we);
                    mouse_selecting = false;
                } else {
                    if (Input::is_shift_pressed()) {
                        if (!selection_active) {
                            sel_anchor_line = caret_line;
                            sel_anchor_col  = caret_column;
                        }
                        caret_line = line;
                        caret_column = col;
                        selection_active = (sel_anchor_line != caret_line || sel_anchor_col != caret_column);
                    } else {
                        caret_line = line;
                        caret_column = col;
                        deselect();
                    }
                    mouse_selecting = true;
                }

                caret_blink_timer = 0.0f;
                caret_visible = true;
                _ensure_caret_visible();
                queue_redraw();
                emit_signal("caret_changed");
                Input::set_input_as_handled();
            } else if (has_focus()) {
                release_focus();
                mouse_selecting = false;
            }
        } else if (mouse_selecting) {
            mouse_selecting = false;
        }
        return;
    }

    // Navegacion, atajos y edicion por teclado (repeticion nativa de GLFW via ev.pressed)
    if (ev.type == Input::EventType::Key && ev.pressed && has_focus() && editable && !Input::is_input_handled()) {
        bool ctrl  = ev.ctrl || Input::is_ctrl_pressed();
        bool shift = Input::is_shift_pressed();
        bool alt   = ev.alt || Input::is_alt_pressed();

        // Atajos de portapapeles, seleccion, historial y edicion de codigo
        if (ctrl && !alt) {
            if (ev.key == Key::A && !ev.echo) {
                select_all();
                Input::set_input_as_handled();
                return;
            } else if (ev.key == Key::C && !ev.echo) {
                if (has_selection()) Input::set_clipboard_text(get_selected_text());
                else                 Input::set_clipboard_text(lines[caret_line] + "\n");
                Input::set_input_as_handled();
                return;
            } else if (ev.key == Key::X && !ev.echo) {
                if (has_selection()) {
                    Input::set_clipboard_text(get_selected_text());
                    _push_undo_state();
                    delete_selection();
                    _ensure_caret_visible();
                    queue_redraw();
                    emit_signal("text_changed");
                } else {
                    Input::set_clipboard_text(lines[caret_line] + "\n");
                    delete_selected_lines();
                }
                Input::set_input_as_handled();
                return;
            } else if (ev.key == Key::V) {
                std::string clip = Input::get_clipboard_text();
                if (!clip.empty()) {
                    _push_undo_state();
                    insert_text_at_caret(clip);
                }
                Input::set_input_as_handled();
                return;
            } else if (ev.key == Key::Z) {
                if (shift) redo();
                else       undo();
                Input::set_input_as_handled();
                return;
            } else if (ev.key == Key::Y) {
                redo();
                Input::set_input_as_handled();
                return;
            } else if (ev.key == Key::D && !ev.echo) {
                duplicate_selection_or_line();
                Input::set_input_as_handled();
                return;
            } else if (shift && ev.key == Key::K && !ev.echo) {
                delete_selected_lines();
                Input::set_input_as_handled();
                return;
            }
        } else if (alt && !ctrl) {
            if (ev.key == Key::Up) {
                move_lines_up();
                Input::set_input_as_handled();
                return;
            } else if (ev.key == Key::Down) {
                move_lines_down();
                Input::set_input_as_handled();
                return;
            }
        }

        bool modified = false;
        bool caret_moved = false;
        bool handled = false;

        auto move_caret_to = [&](size_t p_line, size_t p_col) {
            if (shift) {
                if (!selection_active) {
                    sel_anchor_line = caret_line;
                    sel_anchor_col  = caret_column;
                }
                caret_line = p_line;
                caret_column = p_col;
                selection_active = (sel_anchor_line != caret_line || sel_anchor_col != caret_column);
            } else {
                caret_line = p_line;
                caret_column = p_col;
                deselect();
            }
            caret_moved = true;
        };

        if (ev.key == Key::Enter) {
            _push_undo_state();
            if (has_selection()) delete_selection();
            _clamp_caret();

            // Conserva la indentacion inicial de la linea actual al crear una nueva
            String auto_indent;
            for (char c : lines[caret_line]) {
                if (c == ' ' || c == '\t') auto_indent.push_back(c);
                else break;
            }

            String remainder = lines[caret_line].substr(caret_column);
            lines[caret_line].erase(caret_column);
            lines.insert(lines.begin() + static_cast<ptrdiff_t>(caret_line + 1), auto_indent + remainder);
            caret_line++;
            caret_column = auto_indent.size();
            modified = true;
            caret_moved = true;
            handled = true;
        } else if (ev.key == Key::Tab) {
            if (shift) unindent_lines();
            else       indent_lines();
            Input::set_input_as_handled();
            return;
        } else if (ev.key == Key::Backspace) {
            _clamp_caret();
            if (has_selection()) {
                _push_undo_state();
                delete_selection();
                modified = true;
                caret_moved = true;
            } else if (caret_column > 0) {
                _push_undo_state();
                size_t target = caret_column - 1;
                if (ctrl) {
                    const String& s = lines[caret_line];
                    size_t p = caret_column;
                    while (p > 0 && !is_word_char_te(s[p - 1])) p--;
                    while (p > 0 && is_word_char_te(s[p - 1]))  p--;
                    target = p;
                }
                lines[caret_line].erase(target, caret_column - target);
                caret_column = target;
                modified = true;
                caret_moved = true;
            } else if (caret_line > 0) {
                _push_undo_state();
                size_t prev_len = lines[caret_line - 1].size();
                lines[caret_line - 1] += lines[caret_line];
                lines.erase(lines.begin() + static_cast<ptrdiff_t>(caret_line));
                caret_line--;
                caret_column = prev_len;
                modified = true;
                caret_moved = true;
            }
            handled = true;
        } else if (ev.key == Key::Delete) {
            _clamp_caret();
            if (has_selection()) {
                _push_undo_state();
                delete_selection();
                modified = true;
                caret_moved = true;
            } else if (caret_column < lines[caret_line].size()) {
                _push_undo_state();
                size_t target = caret_column + 1;
                if (ctrl) {
                    const String& s = lines[caret_line];
                    size_t p = caret_column;
                    while (p < s.size() && !is_word_char_te(s[p])) p++;
                    while (p < s.size() && is_word_char_te(s[p]))  p++;
                    target = p;
                }
                lines[caret_line].erase(caret_column, target - caret_column);
                modified = true;
            } else if (caret_line + 1 < lines.size()) {
                _push_undo_state();
                lines[caret_line] += lines[caret_line + 1];
                lines.erase(lines.begin() + static_cast<ptrdiff_t>(caret_line + 1));
                modified = true;
            }
            handled = true;
        } else if (ev.key == Key::Left) {
            if (!shift && has_selection()) {
                size_t fl = 0, fc = 0, tl = 0, tc = 0;
                _get_selection_bounds(fl, fc, tl, tc);
                move_caret_to(fl, fc);
            } else if (caret_column > 0) {
                size_t target = caret_column - 1;
                if (ctrl) {
                    const String& s = lines[caret_line];
                    size_t p = caret_column;
                    while (p > 0 && !is_word_char_te(s[p - 1])) p--;
                    while (p > 0 && is_word_char_te(s[p - 1]))  p--;
                    target = p;
                }
                move_caret_to(caret_line, target);
            } else if (caret_line > 0) {
                move_caret_to(caret_line - 1, lines[caret_line - 1].size());
            }
            handled = true;
        } else if (ev.key == Key::Right) {
            if (!shift && has_selection()) {
                size_t fl = 0, fc = 0, tl = 0, tc = 0;
                _get_selection_bounds(fl, fc, tl, tc);
                move_caret_to(tl, tc);
            } else if (caret_column < lines[caret_line].size()) {
                size_t target = caret_column + 1;
                if (ctrl) {
                    const String& s = lines[caret_line];
                    size_t p = caret_column;
                    while (p < s.size() && !is_word_char_te(s[p])) p++;
                    while (p < s.size() && is_word_char_te(s[p]))  p++;
                    target = p;
                }
                move_caret_to(caret_line, target);
            } else if (caret_line + 1 < lines.size()) {
                move_caret_to(caret_line + 1, 0);
            }
            handled = true;
        } else if (ev.key == Key::Up) {
            if (caret_line > 0) {
                size_t next_line = caret_line - 1;
                move_caret_to(next_line, std::min(caret_column, lines[next_line].size()));
            }
            handled = true;
        } else if (ev.key == Key::Down) {
            if (caret_line + 1 < lines.size()) {
                size_t next_line = caret_line + 1;
                move_caret_to(next_line, std::min(caret_column, lines[next_line].size()));
            }
            handled = true;
        } else if (ev.key == Key::Home) {
            move_caret_to(ctrl ? 0 : caret_line, 0);
            handled = true;
        } else if (ev.key == Key::End) {
            size_t target_line = ctrl ? (lines.size() - 1) : caret_line;
            move_caret_to(target_line, lines[target_line].size());
            handled = true;
        } else if (ev.key == Key::PageUp) {
            Rect2 rect = get_global_rect();
            size_t page = static_cast<size_t>(std::max(1.0f, std::floor(rect.size.y / _get_row_height())));
            size_t next_line = (caret_line > page) ? (caret_line - page) : 0;
            move_caret_to(next_line, std::min(caret_column, lines[next_line].size()));
            handled = true;
        } else if (ev.key == Key::PageDown) {
            Rect2 rect = get_global_rect();
            size_t page = static_cast<size_t>(std::max(1.0f, std::floor(rect.size.y / _get_row_height())));
            size_t next_line = std::min(lines.size() - 1, caret_line + page);
            move_caret_to(next_line, std::min(caret_column, lines[next_line].size()));
            handled = true;
        } else if (ev.key == Key::Escape && !ev.echo) {
            if (has_selection()) deselect();
            else                 release_focus();
            Input::set_input_as_handled();
            return;
        }

        if (modified || caret_moved) {
            caret_blink_timer = 0.0f;
            caret_visible = true;
            _ensure_caret_visible();
            queue_redraw();
            if (modified) emit_signal("text_changed");
            if (caret_moved) emit_signal("caret_changed");
        }

        if (handled) {
            Input::set_input_as_handled();
        }
    }
}

void TextEdit::_process(float p_delta) {
    Interface::_process(p_delta);

    if (!is_visible_in_tree()) return;

    if (click_timer > 0.0f) {
        click_timer = std::max(0.0f, click_timer - p_delta);
        if (click_timer == 0.0f) click_count = 0;
    }

    // Zoom con Ctrl + rueda o desplazamiento vertical/horizontal normal
    Vector2 wheel = Input::get_mouse_scroll();
    if (wheel.x != 0.0f || wheel.y != 0.0f) {
        Rect2 rect = get_global_rect();
        if (rect.has_point(Input::get_mouse_position())) {
            if (wheel.y != 0.0f) {
                if (zoom_enabled && Input::is_ctrl_pressed()) {
                    set_font_size(font_size + (wheel.y > 0.0f ? 1 : -1));
                } else {
                    float row_h = _get_row_height();
                    float view_h = std::max(row_h, rect.size.y - PADDING_Y * 2.0f);
                    max_scroll_y = std::max(0.0f, static_cast<float>(lines.size()) * row_h - view_h);
                    scroll_y = std::clamp(scroll_y - wheel.y * row_h * 3.0f, 0.0f, max_scroll_y);
                    queue_redraw();
                }
            }
            if (wheel.x != 0.0f) {
                scroll_x = std::max(0.0f, scroll_x - wheel.x * 24.0f);
                queue_redraw();
            }
        }
    }

    if (!has_focus() || !editable) return;

    // Inserta caracteres tecleados
    const std::string& typed = Input::get_text_input();
    if (!typed.empty()) {
        if (!Input::is_ctrl_pressed() && !Input::is_alt_pressed()) {
            _push_undo_state();
            bool modified = false;
            if (has_selection()) {
                delete_selection();
                modified = true;
            }
            _clamp_caret();
            for (char c : typed) {
                lines[caret_line].insert(caret_column, 1, c);
                caret_column++;
                modified = true;
            }
            if (modified) {
                caret_blink_timer = 0.0f;
                caret_visible = true;
                _ensure_caret_visible();
                queue_redraw();
                emit_signal("text_changed");
                emit_signal("caret_changed");
            }
        }
        Input::clear_text_input();
    }

    // Parpadeo periodico del cursor mientras posee foco
    caret_blink_timer += p_delta;
    if (caret_blink_timer >= 0.5f) {
        caret_blink_timer = 0.0f;
        caret_visible = !caret_visible;
        queue_redraw();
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

    // Primer bucle: resaltado de la linea activa y numeros de linea en el gutter
    for (size_t i = first_visible; i < last_visible; ++i) {
        float row_y = rect.position.y + PADDING_Y + static_cast<float>(i) * row_h - scroll_y;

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

    // Dibuja los rectangulos de seleccion multilinea detras del texto
    if (has_focus() && has_selection()) {
        size_t fl = 0, fc = 0, tl = 0, tc = 0;
        _get_selection_bounds(fl, fc, tl, tc);

        size_t draw_from = std::max(first_visible, fl);
        size_t draw_to   = std::min(last_visible, tl + 1);
        float base_x = rect.position.x + gutter_w + PADDING_X - scroll_x;

        for (size_t i = draw_from; i < draw_to; ++i) {
            float row_y = rect.position.y + PADDING_Y + static_cast<float>(i) * row_h - scroll_y;
            size_t c0 = (i == fl) ? fc : 0;
            size_t c1 = (i == tl) ? tc : lines[i].size();

            float x0 = base_x + font->get_string_size(lines[i].substr(0, c0)).x;
            float x1 = base_x + font->get_string_size(lines[i].substr(0, c1)).x;
            if (i < tl) x1 += 8.0f;

            if (x1 > x0) {
                p_geometry->draw_rect(Rect2(std::floor(x0), std::floor(row_y), std::ceil(x1 - x0), row_h), color_selection * mod, true);
            }
        }
    }

    // Segundo bucle: texto principal con resaltado de sintaxis (o placeholder si esta vacio)
    if (is_empty && !placeholder_text.empty()) {
        font->draw_text(
            p_geometry,
            Vector2(std::floor(rect.position.x + gutter_w + PADDING_X), std::floor(rect.position.y + PADDING_Y + text_y_offset)),
            placeholder_text,
            color_placeholder * mod
        );
    } else {
        for (size_t i = first_visible; i < last_visible; ++i) {
            if (lines[i].empty()) continue;

            float row_y = rect.position.y + PADDING_Y + static_cast<float>(i) * row_h - scroll_y;
            float base_x = std::floor(rect.position.x + gutter_w + PADDING_X - scroll_x);
            float draw_y = std::floor(row_y + text_y_offset);

            if (syntax_highlighter) {
                std::vector<HighlightSpan> spans = syntax_highlighter(i, lines[i]);
                float cur_x = base_x;
                size_t cursor = 0;

                for (const auto& sp : spans) {
                    if (sp.start > cursor && cursor < lines[i].size()) {
                        String gap = lines[i].substr(cursor, sp.start - cursor);
                        font->draw_text(p_geometry, Vector2(std::floor(cur_x), draw_y), gap, active_text_col * mod);
                        cur_x += font->get_string_size(gap).x;
                    }
                    if (sp.start < lines[i].size() && sp.length > 0) {
                        size_t len = std::min(sp.length, lines[i].size() - sp.start);
                        String seg = lines[i].substr(sp.start, len);
                        Color col = editable ? sp.color : Color(sp.color.r, sp.color.g, sp.color.b, sp.color.a * 0.55f);
                        font->draw_text(p_geometry, Vector2(std::floor(cur_x), draw_y), seg, col * mod);
                        cur_x += font->get_string_size(seg).x;
                        cursor = sp.start + len;
                    }
                }
                if (cursor < lines[i].size()) {
                    String tail = lines[i].substr(cursor);
                    font->draw_text(p_geometry, Vector2(std::floor(cur_x), draw_y), tail, active_text_col * mod);
                }
            } else {
                font->draw_text(p_geometry, Vector2(base_x, draw_y), lines[i], active_text_col * mod);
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
    ClassDB::add_property_group<TextEdit>("TextEdit");
    ClassDB::add_property("text",             &TextEdit::set_text,             &TextEdit::get_text, PropertyHint::MultilineText);
    ClassDB::add_property("placeholder_text", &TextEdit::set_placeholder_text, &TextEdit::get_placeholder_text);
    ClassDB::add_property("editable",         &TextEdit::set_editable,         &TextEdit::is_editable);

    ClassDB::add_property_group<TextEdit>("Display");
    ClassDB::add_property("draw_line_numbers",      &TextEdit::set_draw_line_numbers,      &TextEdit::is_drawing_line_numbers);
    ClassDB::add_property("highlight_current_line", &TextEdit::set_highlight_current_line, &TextEdit::is_highlighting_current_line);
    ClassDB::add_property("tab_size",               &TextEdit::set_tab_size,               &TextEdit::get_tab_size);

    ClassDB::add_property_group<TextEdit>("Zoom");
    ClassDB::add_property("zoom_enabled", &TextEdit::set_zoom_enabled, &TextEdit::is_zoom_enabled);
    ClassDB::add_property("font_size",    &TextEdit::set_font_size,    &TextEdit::get_font_size);

    ClassDB::add_property_group<TextEdit>("Theme Overrides");
    ClassDB::add_property_subgroup<TextEdit>("Fonts");
    ClassDB::add_property("font", &TextEdit::set_font, &TextEdit::get_font);

    ClassDB::add_property_subgroup<TextEdit>("Styles");
    ClassDB::add_property("style_normal",    &TextEdit::set_style_normal,    &TextEdit::get_style_normal);
    ClassDB::add_property("style_focus",     &TextEdit::set_style_focus,     &TextEdit::get_style_focus);
    ClassDB::add_property("style_read_only", &TextEdit::set_style_read_only, &TextEdit::get_style_read_only);

    ClassDB::bind_method("clear",      &TextEdit::clear,      "Editing");
    ClassDB::bind_method("select_all", &TextEdit::select_all, "Editing");
    ClassDB::bind_method("undo",       &TextEdit::undo,       "Editing");
    ClassDB::bind_method("redo",       &TextEdit::redo,       "Editing");
    ClassDB::bind_method("zoom_in",    &TextEdit::zoom_in,    "Zoom");
    ClassDB::bind_method("zoom_out",   &TextEdit::zoom_out,   "Zoom");
    ClassDB::bind_method("reset_zoom", &TextEdit::reset_zoom, "Zoom");

    ClassDB::add_signal<TextEdit>("text_changed",  {}, "Input");
    ClassDB::add_signal<TextEdit>("caret_changed", {}, "Input");
}