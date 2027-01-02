// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include "classes/ref_counted.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/style_box.h"
#include "globals/input/key_codes.h"
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

class TextEdit : public Interface {
    CLASS_TYPE(TextEdit, Interface);

public:
    /*ciclo de vida*/
    TextEdit(const String& p_name = "TextEdit");
    virtual ~TextEdit() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _input(const Variant& p_event) override;
    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    virtual bool _consumes_focus_navigation(Side p_side) const override {
        (void)p_side;
        return is_editable();
    }

    virtual bool _consumes_tab_navigation() const override {
        return is_editable();
    }

    /*tipos para resaltado de sintaxis, ctrl clic e intercepcion de teclas*/
    struct HighlightSpan {
        size_t start = 0;
        size_t length = 0;
        Color color = Color::white();
    };
    using HighlightCallback = std::function<std::vector<HighlightSpan>(size_t, const String&)>;
    using KeyInterceptor    = std::function<bool(Key, bool, bool, bool)>;
    using CtrlClickCallback = std::function<bool(size_t, size_t)>;

    /*propiedades de texto y visualizacion*/
    void set_text(const String& p_text);
    String get_text() const;

    void set_placeholder_text(const String& p_placeholder);
    const String& get_placeholder_text() const { return placeholder_text; }

    void set_editable(bool p_editable);
    bool is_editable() const { return (te_flags & FLAG_EDITABLE) != 0; }

    void set_draw_line_numbers(bool p_draw);
    bool is_drawing_line_numbers() const { return (te_flags & FLAG_LINE_NUMBERS) != 0; }

    void set_highlight_current_line(bool p_highlight);
    bool is_highlighting_current_line() const { return (te_flags & FLAG_HIGHLIGHT_LINE) != 0; }

    void set_draw_indent_guides(bool p_draw);
    bool is_drawing_indent_guides() const { return (te_flags & FLAG_INDENT_GUIDES) != 0; }

    void set_highlight_word_occurrences(bool p_enable);
    bool is_highlighting_word_occurrences() const { return (te_flags & FLAG_WORD_OCCURRENCES) != 0; }

    void set_auto_brace_completion(bool p_enabled) { _set_flag(FLAG_AUTO_BRACE, p_enabled); }
    bool is_auto_brace_completion_enabled() const { return (te_flags & FLAG_AUTO_BRACE) != 0; }

    void set_tab_size(int p_spaces);
    int get_tab_size() const { return tab_size; }

    /*cursor, seleccion y comandos*/
    size_t get_line_count() const { return lines.size(); }
    String get_line(size_t p_line) const;
    void set_caret_line(size_t p_line);
    size_t get_caret_line() const { return caret_line; }
    void set_caret_column(size_t p_col);
    size_t get_caret_column() const { return caret_column; }
    void center_viewport_to_caret();
    Vector2 get_caret_screen_position() const;
    void insert_text_at_caret(const String& p_text);

    bool has_selection() const {
        return ((te_flags & FLAG_SELECTION_ACTIVE) != 0) &&
               (sel_anchor_line != caret_line || sel_anchor_col != caret_column);
    }
    void select_all();
    void select_range(size_t p_from_line, size_t p_from_col, size_t p_to_line, size_t p_to_col);
    void deselect();
    String get_selected_text() const;
    void delete_selection();

    /*utilidades de codigo, busqueda visual y refactorizacion*/
    String get_word_under_caret() const;
    String get_word_at_pos(size_t p_line, size_t p_col) const;
    String get_word_prefix_at_caret() const;
    void replace_word_prefix_at_caret(const String& p_replacement);
    void replace_range_in_line(size_t p_line, size_t p_from_col, size_t p_to_col, const String& p_replacement);

    // reemplaza un identificador respetando comentarios y literales de texto
    static String replace_identifier_in_code(
        const String& p_code,
        const String& p_old_name,
        const String& p_new_name,
        size_t* r_replaced_count = nullptr
    );
    size_t replace_all_identifier(const String& p_old_name, const String& p_new_name);
    size_t replace_all_text(const String& p_needle, const String& p_replacement, bool p_case_sensitive = false, bool p_whole_word = false);

    void set_search_highlight(const String& p_needle, bool p_case_sensitive = false, bool p_whole_word = false);
    void toggle_comment(const String& p_prefix = "//");

    void set_key_interceptor(KeyInterceptor p_cb)       { key_interceptor = std::move(p_cb); }
    void set_ctrl_click_callback(CtrlClickCallback p_cb){ ctrl_click_callback = std::move(p_cb); }

    void indent_lines();
    void unindent_lines();
    void duplicate_selection_or_line();
    void move_lines_up();
    void move_lines_down();
    void delete_selected_lines();

    void undo();
    void redo();
    void clear_undo_history();
    void clear();

    /*atajos sobre theme overrides*/
    void set_font(const Ref<FontResource>& p_font);
    Ref<FontResource> get_font() const;

    void set_style_normal(const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_style_normal() const;

    void set_style_focus(const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_style_focus() const;

    void set_style_read_only(const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_style_read_only() const;

    /*zoom y resaltado*/
    void set_zoom_enabled(bool p_enabled) { _set_flag(FLAG_ZOOM_ENABLED, p_enabled); }
    bool is_zoom_enabled() const { return (te_flags & FLAG_ZOOM_ENABLED) != 0; }

    void set_font_size(int p_size);
    int get_font_size() const { return font_size; }
    void zoom_in();
    void zoom_out();
    void reset_zoom();

    void set_syntax_highlighter(HighlightCallback p_cb);
    void clear_syntax_highlighter();

private:
    /*banderas empaquetadas*/
    static constexpr uint16_t FLAG_EDITABLE         = 1u << 0;
    static constexpr uint16_t FLAG_LINE_NUMBERS     = 1u << 1;
    static constexpr uint16_t FLAG_HIGHLIGHT_LINE   = 1u << 2;
    static constexpr uint16_t FLAG_INDENT_GUIDES    = 1u << 3;
    static constexpr uint16_t FLAG_WORD_OCCURRENCES = 1u << 4;
    static constexpr uint16_t FLAG_AUTO_BRACE       = 1u << 5;
    static constexpr uint16_t FLAG_ZOOM_ENABLED     = 1u << 6;
    static constexpr uint16_t FLAG_CARET_VISIBLE    = 1u << 7;
    static constexpr uint16_t FLAG_SELECTION_ACTIVE = 1u << 8;
    static constexpr uint16_t FLAG_MOUSE_SELECTING  = 1u << 9;
    static constexpr uint16_t FLAG_CTRL_HOVER       = 1u << 10;

    /*estructuras internas*/
    struct UndoState {
        std::vector<String> lines;
        size_t caret_line = 0;
        size_t caret_column = 0;
    };

    /*estado interno*/
    std::vector<String> lines = { "" };
    String placeholder_text = "";

    size_t caret_line = 0;
    size_t caret_column = 0;
    size_t sel_anchor_line = 0;
    size_t sel_anchor_col = 0;

    std::vector<UndoState> undo_stack;
    std::vector<UndoState> redo_stack;

    float scroll_x = 0.0f;
    float scroll_y = 0.0f;
    float max_scroll_y = 0.0f;

    HighlightCallback syntax_highlighter;
    KeyInterceptor key_interceptor;
    CtrlClickCallback ctrl_click_callback;

    String search_highlight_needle;
    bool search_case_sensitive = false;
    bool search_whole_word = false;

    size_t ctrl_hover_line = 0;
    size_t ctrl_hover_from = 0;
    size_t ctrl_hover_to   = 0;

    int font_size = 15;
    int min_font_size = 9;
    int max_font_size = 36;
    int tab_size = 4;

    float caret_blink_timer = 0.0f;
    float click_timer = 0.0f;
    int click_count = 0;

    uint16_t te_flags = FLAG_EDITABLE | FLAG_LINE_NUMBERS | FLAG_HIGHLIGHT_LINE |
                        FLAG_INDENT_GUIDES | FLAG_WORD_OCCURRENCES | FLAG_AUTO_BRACE |
                        FLAG_CARET_VISIBLE;

    static constexpr float PADDING_X = 8.0f;
    static constexpr float PADDING_Y = 6.0f;
    static constexpr size_t MAX_UNDO_STEPS = 128;

    void _set_flag(uint16_t p_bit, bool p_val) {
        if (p_val) te_flags |= p_bit;
        else       te_flags &= static_cast<uint16_t>(~p_bit);
    }

    float _get_gutter_width() const;
    float _get_row_height() const;
    void _clamp_caret();
    void _ensure_caret_visible();
    void _reset_caret_blink();
    void _get_pos_from_mouse(const Vector2& p_mouse_pos, size_t& r_line, size_t& r_col) const;
    void _get_selection_bounds(size_t& r_from_line, size_t& r_from_col, size_t& r_to_line, size_t& r_to_col) const;
    bool _find_matching_bracket(size_t p_line, size_t p_col, size_t& r_match_line, size_t& r_match_col) const;
    bool _compute_ctrl_hover_span(size_t p_line, size_t p_col, size_t& r_from, size_t& r_to) const;
    void _push_undo_state();
};