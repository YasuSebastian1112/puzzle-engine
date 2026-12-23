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
#include <cctype>
#include <cmath>

/*utilidades de caracteres*/

static bool is_word_char_le(char p_c) {
    unsigned char uc = static_cast<unsigned char>(p_c);
    return std::isalnum(uc) != 0 || p_c == '_';
}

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
    set_process_input(true);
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
    if (is_secret()) {
        return std::string(text.size(), '*');
    }
    return text;
}

/*utilidades de seleccion y palabras*/

size_t LineEdit::_get_column_from_mouse(const Vector2& p_mouse_pos) const {
    _ensure_default_font();
    std::string display = _get_display_string();
    Rect2 rect = get_global_rect();
    float local_x = p_mouse_pos.x - (rect.position.x + 8.0f);

    if (local_x <= 0.0f || !font.is_valid() || display.empty()) {
        return std::min(scroll_offset, display.size());
    }

    size_t best_col = display.size();
    float prev_w = 0.0f;
    for (size_t i = scroll_offset + 1; i <= display.size(); ++i) {
        float cur_w = font->get_string_size(display.substr(scroll_offset, i - scroll_offset)).x;
        if (local_x < (prev_w + cur_w) * 0.5f) {
            best_col = i - 1;
            break;
        }
        prev_w = cur_w;
    }
    return best_col;
}

void LineEdit::_get_selection_bounds(size_t& r_start, size_t& r_end) const {
    r_start = std::min(selection_anchor, caret_column);
    r_end   = std::max(selection_anchor, caret_column);
}

size_t LineEdit::_find_word_start(size_t p_from) const {
    size_t pos = std::min(p_from, text.size());
    while (pos > 0 && !is_word_char_le(text[pos - 1])) pos--;
    while (pos > 0 && is_word_char_le(text[pos - 1]))  pos--;
    return pos;
}

size_t LineEdit::_find_word_end(size_t p_from) const {
    size_t pos = std::min(p_from, text.size());
    while (pos < text.size() && !is_word_char_le(text[pos])) pos++;
    while (pos < text.size() && is_word_char_le(text[pos]))  pos++;
    return pos;
}

void LineEdit::_push_undo_state() {
    if (!undo_stack.empty() && undo_stack.back().text == text && undo_stack.back().caret == caret_column) {
        return;
    }
    undo_stack.push_back({ text, caret_column });
    if (undo_stack.size() > MAX_UNDO_STEPS) {
        undo_stack.erase(undo_stack.begin());
    }
    redo_stack.clear();
}

/*seleccion e historial*/

void LineEdit::select_all() {
    selection_anchor = 0;
    caret_column = text.size();
    _set_flag(FLAG_SELECTION_ACTIVE, !text.empty());
    queue_redraw();
}

void LineEdit::deselect() {
    _set_flag(FLAG_SELECTION_ACTIVE, false);
    selection_anchor = caret_column;
    queue_redraw();
}

String LineEdit::get_selected_text() const {
    if (!has_selection()) return "";
    size_t s = 0, e = 0;
    _get_selection_bounds(s, e);
    return text.substr(s, e - s);
}

void LineEdit::delete_selection() {
    if (!has_selection()) return;
    size_t s = 0, e = 0;
    _get_selection_bounds(s, e);
    text.erase(s, e - s);
    caret_column = s;
    deselect();
}

void LineEdit::undo() {
    if (undo_stack.empty()) return;
    redo_stack.push_back({ text, caret_column });
    UndoState st = undo_stack.back();
    undo_stack.pop_back();
    text = std::move(st.text);
    caret_column = std::min(st.caret, text.size());
    deselect();
    queue_redraw();
    emit_signal("text_changed");
}

void LineEdit::redo() {
    if (redo_stack.empty()) return;
    undo_stack.push_back({ text, caret_column });
    UndoState st = redo_stack.back();
    redo_stack.pop_back();
    text = std::move(st.text);
    caret_column = std::min(st.caret, text.size());
    deselect();
    queue_redraw();
    emit_signal("text_changed");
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
        deselect();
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
    if (is_editable() != p_editable) {
        _set_flag(FLAG_EDITABLE, p_editable);
        if (!p_editable) release_focus();
        queue_redraw();
    }
}

void LineEdit::set_secret(bool p_secret) {
    if (is_secret() != p_secret) {
        _set_flag(FLAG_SECRET, p_secret);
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
    deselect();
    caret_blink_timer = 0.0f;
    _set_flag(FLAG_CARET_VISIBLE, true);
    queue_redraw();
}

void LineEdit::set_style_normal(const Ref<StyleBox>& p_style)    { if (style_normal != p_style)    { style_normal = p_style;    queue_redraw(); } }
void LineEdit::set_style_focus(const Ref<StyleBox>& p_style)     { if (style_focus != p_style)     { style_focus = p_style;     queue_redraw(); } }
void LineEdit::set_style_read_only(const Ref<StyleBox>& p_style) { if (style_read_only != p_style) { style_read_only = p_style; queue_redraw(); } }

void LineEdit::clear() {
    set_text("");
    caret_column = 0;
    scroll_offset = 0;
    deselect();
}

/*layout, entrada por eventos, procesamiento y render*/

Vector2 LineEdit::get_minimum_size() const {
    _ensure_default_font();
    Vector2 custom = get_custom_minimum_size();
    float h = font.is_valid() ? (font->get_line_height() + 12.0f) : 28.0f;
    return Vector2(std::max(60.0f, custom.x), std::max(h, custom.y));
}

void LineEdit::_input(const Variant& p_event) {
    (void)p_event;

    if (!is_visible_in_tree()) {
        if (has_focus()) release_focus();
        _set_flag(FLAG_MOUSE_SELECTING, false);
        return;
    }

    const Input::Event& ev = Input::get_current_event();
    Vector2 mouse_pos = Input::get_mouse_position();

    // Arrastre de seleccion con el mouse
    if (ev.type == Input::EventType::MouseMotion) {
        if (le_flags & FLAG_MOUSE_SELECTING) {
            size_t col = _get_column_from_mouse(mouse_pos);
            if (col != caret_column) {
                caret_column = col;
                _set_flag(FLAG_SELECTION_ACTIVE, selection_anchor != caret_column);
                queue_redraw();
            }
        }
        return;
    }

    // Foco y seleccion por clic izquierdo
    if (ev.type == Input::EventType::MouseButton && ev.mouse_button == MouseButton::Left) {
        if (ev.pressed) {
            if (!Input::is_input_handled() && is_mouse_hovered() && is_editable()) {
                grab_focus();
                size_t col = _get_column_from_mouse(mouse_pos);

                click_count = (click_timer > 0.0f) ? (click_count + 1) : 1;
                click_timer = 0.35f;

                if (click_count >= 3) {
                    select_all();
                    _set_flag(FLAG_MOUSE_SELECTING, false);
                } else if (click_count == 2 && !is_secret()) {
                    size_t ws = col;
                    while (ws > 0 && is_word_char_le(text[ws - 1])) ws--;
                    size_t we = col;
                    while (we < text.size() && is_word_char_le(text[we])) we++;
                    selection_anchor = ws;
                    caret_column = we;
                    _set_flag(FLAG_SELECTION_ACTIVE, ws != we);
                    _set_flag(FLAG_MOUSE_SELECTING, false);
                } else {
                    if (Input::is_shift_pressed()) {
                        if (!(le_flags & FLAG_SELECTION_ACTIVE)) selection_anchor = caret_column;
                        caret_column = col;
                        _set_flag(FLAG_SELECTION_ACTIVE, selection_anchor != caret_column);
                    } else {
                        caret_column = col;
                        selection_anchor = col;
                        _set_flag(FLAG_SELECTION_ACTIVE, false);
                    }
                    _set_flag(FLAG_MOUSE_SELECTING, true);
                }

                caret_blink_timer = 0.0f;
                _set_flag(FLAG_CARET_VISIBLE, true);
                queue_redraw();
                Input::set_input_as_handled();
            } else if (has_focus()) {
                release_focus();
                deselect();
                _set_flag(FLAG_MOUSE_SELECTING, false);
            }
        } else if (le_flags & FLAG_MOUSE_SELECTING) {
            _set_flag(FLAG_MOUSE_SELECTING, false);
        }
        return;
    }

    // Navegacion, atajos y borrado por teclado (aprovecha repeticion nativa de GLFW via ev.pressed)
    if (ev.type == Input::EventType::Key && ev.pressed && has_focus() && is_editable() && !Input::is_input_handled()) {
        bool ctrl  = ev.ctrl || Input::is_ctrl_pressed();
        bool shift = Input::is_shift_pressed();
        bool alt   = ev.alt || Input::is_alt_pressed();
        bool modified = false;
        bool handled  = false;

        // Atajos de edicion estandar
        if (ctrl && !alt) {
            if (ev.key == Key::A && !ev.echo) {
                select_all();
                Input::set_input_as_handled();
                return;
            } else if (ev.key == Key::C && !ev.echo) {
                if (!is_secret() && has_selection()) Input::set_clipboard_text(get_selected_text());
                Input::set_input_as_handled();
                return;
            } else if (ev.key == Key::X && !ev.echo) {
                if (!is_secret() && has_selection()) {
                    Input::set_clipboard_text(get_selected_text());
                    _push_undo_state();
                    delete_selection();
                    modified = true;
                }
                handled = true;
            } else if (ev.key == Key::V) {
                std::string clip = Input::get_clipboard_text();
                if (!clip.empty()) {
                    _push_undo_state();
                    if (has_selection()) delete_selection();
                    for (char c : clip) {
                        if (c == '\r' || c == '\n') continue;
                        if (max_length > 0 && static_cast<int>(text.size()) >= max_length) break;
                        text.insert(caret_column, 1, c);
                        caret_column++;
                        modified = true;
                    }
                }
                handled = true;
            } else if (ev.key == Key::Z) {
                if (shift) redo();
                else       undo();
                Input::set_input_as_handled();
                return;
            } else if (ev.key == Key::Y) {
                redo();
                Input::set_input_as_handled();
                return;
            }
        }

        auto move_caret = [&](size_t p_new_col) {
            if (shift) {
                if (!(le_flags & FLAG_SELECTION_ACTIVE)) selection_anchor = caret_column;
                caret_column = p_new_col;
                _set_flag(FLAG_SELECTION_ACTIVE, selection_anchor != caret_column);
            } else {
                caret_column = p_new_col;
                deselect();
            }
            caret_blink_timer = 0.0f;
            _set_flag(FLAG_CARET_VISIBLE, true);
            queue_redraw();
        };

        if (!handled) {
            if (ev.key == Key::Backspace) {
                if (has_selection()) {
                    _push_undo_state();
                    delete_selection();
                    modified = true;
                } else if (caret_column > 0) {
                    _push_undo_state();
                    size_t target = ctrl ? _find_word_start(caret_column) : (caret_column - 1);
                    text.erase(target, caret_column - target);
                    caret_column = target;
                    modified = true;
                }
                handled = true;
            } else if (ev.key == Key::Delete) {
                if (has_selection()) {
                    _push_undo_state();
                    delete_selection();
                    modified = true;
                } else if (caret_column < text.size()) {
                    _push_undo_state();
                    size_t target = ctrl ? _find_word_end(caret_column) : (caret_column + 1);
                    text.erase(caret_column, target - caret_column);
                    modified = true;
                }
                handled = true;
            } else if (ev.key == Key::Left) {
                if (!shift && has_selection()) {
                    size_t s = 0, e = 0;
                    _get_selection_bounds(s, e);
                    move_caret(s);
                } else if (caret_column > 0) {
                    move_caret(ctrl ? _find_word_start(caret_column) : (caret_column - 1));
                }
                handled = true;
            } else if (ev.key == Key::Right) {
                if (!shift && has_selection()) {
                    size_t s = 0, e = 0;
                    _get_selection_bounds(s, e);
                    move_caret(e);
                } else if (caret_column < text.size()) {
                    move_caret(ctrl ? _find_word_end(caret_column) : (caret_column + 1));
                }
                handled = true;
            } else if (ev.key == Key::Home) {
                move_caret(0);
                handled = true;
            } else if (ev.key == Key::End) {
                move_caret(text.size());
                handled = true;
            } else if (ev.key == Key::Enter && !ev.echo) {
                emit_signal("text_submitted");
                release_focus();
                Input::set_input_as_handled();
                return;
            } else if (ev.key == Key::Escape && !ev.echo) {
                release_focus();
                Input::set_input_as_handled();
                return;
            }
        }

        if (modified) {
            caret_blink_timer = 0.0f;
            _set_flag(FLAG_CARET_VISIBLE, true);
            queue_redraw();
            emit_signal("text_changed");
        }

        if (handled) {
            Input::set_input_as_handled();
        }
    }
}

void LineEdit::_process(float p_delta) {
    Interface::_process(p_delta);

    if (click_timer > 0.0f) {
        click_timer = std::max(0.0f, click_timer - p_delta);
        if (click_timer == 0.0f) click_count = 0;
    }

    if (!has_focus() || !is_editable() || !is_visible_in_tree()) return;

    // Inserta caracteres Unicode/ASCII tecleados
    const std::string& typed = Input::get_text_input();
    if (!typed.empty()) {
        if (!Input::is_ctrl_pressed()) {
            _push_undo_state();
            bool modified = false;
            if (has_selection()) {
                delete_selection();
                modified = true;
            }
            for (char c : typed) {
                if (max_length > 0 && static_cast<int>(text.size()) >= max_length) break;
                text.insert(caret_column, 1, c);
                caret_column++;
                modified = true;
            }
            if (modified) {
                caret_blink_timer = 0.0f;
                _set_flag(FLAG_CARET_VISIBLE, true);
                queue_redraw();
                emit_signal("text_changed");
            }
        }
        Input::clear_text_input();
    }

    // Parpadeo periodico del cursor mientras posee foco
    caret_blink_timer += p_delta;
    if (caret_blink_timer >= 0.5f) {
        caret_blink_timer = 0.0f;
        _set_flag(FLAG_CARET_VISIBLE, !(le_flags & FLAG_CARET_VISIBLE));
        queue_redraw();
    }
}

void LineEdit::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    _ensure_default_font();
    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();
    bool editable_now = is_editable();

    // Renderiza textura directa o StyleBox segun estado de edicion
    if (texture.is_valid() && texture->is_valid()) {
        Color tint = editable_now ? Color::white() : Color(0.65f, 0.65f, 0.65f, 0.8f);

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
        const Ref<StyleBox>& active_style = editable_now ? style_normal : style_read_only;
        if (active_style.is_valid()) {
            active_style->draw(p_geometry, rect, mod);
        }

        if (has_focus() && editable_now && style_focus.is_valid()) {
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

    if (caret_column <= scroll_offset && scroll_offset > 0) {
        scroll_offset = (caret_column > 4) ? (caret_column - 4) : 0;
    }

    while (scroll_offset > 0) {
        if (font->get_string_size(display.substr(scroll_offset - 1)).x <= available_w) {
            scroll_offset--;
        } else {
            break;
        }
    }

    while (scroll_offset < caret_column) {
        if (font->get_string_size(display.substr(scroll_offset, caret_column - scroll_offset)).x <= available_w) break;
        scroll_offset++;
    }

    // Resalta el rango de texto seleccionado dentro del area visible
    if (has_focus() && has_selection() && !display.empty()) {
        size_t s = 0, e = 0;
        _get_selection_bounds(s, e);
        size_t vis_s = std::max(s, scroll_offset);
        size_t vis_e = std::min(e, display.size());
        if (vis_e > vis_s) {
            float x0 = text_pos.x + font->get_string_size(display.substr(scroll_offset, vis_s - scroll_offset)).x;
            float x1 = text_pos.x + font->get_string_size(display.substr(scroll_offset, vis_e - scroll_offset)).x;
            float max_x = rect.position.x + rect.size.x - padding_x;
            x0 = std::min(x0, max_x);
            x1 = std::min(x1, max_x);
            if (x1 > x0) {
                p_geometry->draw_rect(Rect2(x0, text_pos.y - 1.0f, x1 - x0, line_h + 2.0f), color_selection * mod, true);
            }
        }
    }

    if (!display.empty()) {
        size_t visible_len = 0;
        while (scroll_offset + visible_len < display.size()) {
            if (font->get_string_size(display.substr(scroll_offset, visible_len + 1)).x > available_w) break;
            visible_len++;
        }

        Color active_text = editable_now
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
    if (has_focus() && editable_now && (le_flags & FLAG_CARET_VISIBLE)) {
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
    ClassDB::add_property_group<LineEdit>("LineEdit");
    ClassDB::add_property("text",             &LineEdit::set_text,             &LineEdit::get_text);
    ClassDB::add_property("placeholder_text", &LineEdit::set_placeholder_text, &LineEdit::get_placeholder_text);
    ClassDB::add_property("editable",         &LineEdit::set_editable,         &LineEdit::is_editable);
    ClassDB::add_property("secret",           &LineEdit::set_secret,           &LineEdit::is_secret);
    ClassDB::add_property("max_length",       &LineEdit::set_max_length,       &LineEdit::get_max_length);

    ClassDB::add_property_group<LineEdit>("Theme Overrides");
    ClassDB::add_property_subgroup<LineEdit>("Fonts");
    ClassDB::add_property("font",             &LineEdit::set_font,             &LineEdit::get_font);

    ClassDB::add_property_subgroup<LineEdit>("Textures");
    ClassDB::add_property("texture",          &LineEdit::set_texture,          &LineEdit::get_texture);

    ClassDB::add_property_subgroup<LineEdit>("Styles");
    ClassDB::add_property("style_normal",     &LineEdit::set_style_normal,     &LineEdit::get_style_normal);
    ClassDB::add_property("style_focus",      &LineEdit::set_style_focus,      &LineEdit::get_style_focus);
    ClassDB::add_property("style_read_only",  &LineEdit::set_style_read_only,  &LineEdit::get_style_read_only);

    ClassDB::bind_method("clear",      &LineEdit::clear,      "Editing");
    ClassDB::bind_method("select_all", &LineEdit::select_all, "Editing");
    ClassDB::bind_method("undo",       &LineEdit::undo,       "Editing");
    ClassDB::bind_method("redo",       &LineEdit::redo,       "Editing");

    ClassDB::add_signal<LineEdit>("text_changed",   {}, "Input");
    ClassDB::add_signal<LineEdit>("text_submitted", {}, "Input");
}