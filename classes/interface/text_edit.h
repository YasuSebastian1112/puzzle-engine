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
#include <string>
#include <vector>

class TextEdit : public Interface {
    CLASS_TYPE(TextEdit, Interface);

public:
    /*ciclo de vida*/
    TextEdit(const String& p_name = "TextEdit");
    virtual ~TextEdit() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    virtual bool _consumes_focus_navigation(Side p_side) const override {
        (void)p_side;
        return editable;
    }

    /*tipos para resaltado de sintaxis*/
    struct HighlightSpan {
        size_t start = 0;
        size_t length = 0;
        Color color = Color::white();
    };
    using HighlightCallback = std::function<std::vector<HighlightSpan>(size_t, const String&)>;

    /*propiedades de texto*/
    void set_text(const String& p_text);
    String get_text() const;

    void set_placeholder_text(const String& p_placeholder);
    const String& get_placeholder_text() const { return placeholder_text; }

    void set_editable(bool p_editable);
    bool is_editable() const { return editable; }

    void set_draw_line_numbers(bool p_draw);
    bool is_drawing_line_numbers() const { return draw_line_numbers; }

    void set_highlight_current_line(bool p_highlight);
    bool is_highlighting_current_line() const { return highlight_current_line; }

    void set_tab_size(int p_spaces);
    int get_tab_size() const { return tab_size; }

    void set_font(const Ref<FontResource>& p_font);
    const Ref<FontResource>& get_font() const { return font; }

    /*cursor, seleccion y comandos*/
    size_t get_line_count() const { return lines.size(); }
    String get_line(size_t p_line) const;
    void set_caret_line(size_t p_line);
    size_t get_caret_line() const { return caret_line; }
    void set_caret_column(size_t p_col);
    size_t get_caret_column() const { return caret_column; }
    void insert_text_at_caret(const String& p_text);

    bool has_selection() const {
        return selection_active && (sel_anchor_line != caret_line || sel_anchor_col != caret_column);
    }
    void select_all();
    void deselect();
    String get_selected_text() const;
    void delete_selection();

    void indent_lines();
    void unindent_lines();
    void duplicate_selection_or_line();
    void move_lines_up();
    void move_lines_down();
    void delete_selected_lines();

    void undo();
    void redo();
    void clear();

    /*estilos*/
    void set_style_normal(const Ref<StyleBox>& p_style);
    const Ref<StyleBox>& get_style_normal() const { return style_normal; }

    void set_style_focus(const Ref<StyleBox>& p_style);
    const Ref<StyleBox>& get_style_focus() const { return style_focus; }

    void set_style_read_only(const Ref<StyleBox>& p_style);
    const Ref<StyleBox>& get_style_read_only() const { return style_read_only; }

    /*zoom y resaltado*/
    void set_zoom_enabled(bool p_enabled) { zoom_enabled = p_enabled; }
    bool is_zoom_enabled() const { return zoom_enabled; }

    void set_font_size(int p_size);
    int get_font_size() const { return font_size; }
    void zoom_in();
    void zoom_out();
    void reset_zoom();

    void set_syntax_highlighter(HighlightCallback p_cb);
    void clear_syntax_highlighter();

private:
    /*estructuras internas*/
    struct UndoState {
        std::vector<String> lines;
        size_t caret_line = 0;
        size_t caret_column = 0;
    };

    /*estado interno*/
    std::vector<String> lines = { "" };
    String placeholder_text = "";
    Ref<FontResource> font;

    Ref<StyleBox> style_normal;
    Ref<StyleBox> style_focus;
    Ref<StyleBox> style_read_only;

    size_t caret_line = 0;
    size_t caret_column = 0;
    size_t sel_anchor_line = 0;
    size_t sel_anchor_col = 0;

    std::vector<UndoState> undo_stack;
    std::vector<UndoState> redo_stack;

    float scroll_x = 0.0f;
    float scroll_y = 0.0f;
    float max_scroll_y = 0.0f;

    Color color_text         = Color(0.94f, 0.95f, 0.98f, 1.0f);
    Color color_placeholder  = Color(0.50f, 0.53f, 0.60f, 0.85f);
    Color color_caret        = Color(0.95f, 0.96f, 0.98f, 1.0f);
    Color color_gutter_bg    = Color(0.08f, 0.09f, 0.12f, 1.0f);
    Color color_line_number  = Color(0.46f, 0.50f, 0.58f, 1.0f);
    Color color_current_line = Color(0.16f, 0.19f, 0.25f, 0.70f);
    Color color_selection    = Color(0.20f, 0.52f, 0.86f, 0.42f);

    HighlightCallback syntax_highlighter;
    int font_size = 15;
    int min_font_size = 9;
    int max_font_size = 36;
    bool zoom_enabled = false;

    int tab_size = 4;
    float caret_blink_timer = 0.0f;
    float key_repeat_timer = 0.0f;
    float click_timer = 0.0f;
    int click_count = 0;
    Key held_key = Key::Unknown;

    bool editable = true;
    bool draw_line_numbers = true;
    bool highlight_current_line = true;
    bool caret_visible = true;
    bool key_repeating = false;
    bool selection_active = false;
    bool mouse_selecting = false;

    static constexpr float KEY_REPEAT_DELAY = 0.4f;
    static constexpr float KEY_REPEAT_RATE  = 0.04f;
    static constexpr float PADDING_X = 8.0f;
    static constexpr float PADDING_Y = 6.0f;
    static constexpr size_t MAX_UNDO_STEPS = 128;

    void _ensure_default_font() const;
    void _ensure_default_styles() const;
    float _get_gutter_width() const;
    float _get_row_height() const;
    void _clamp_caret();
    void _ensure_caret_visible();
    void _get_pos_from_mouse(const Vector2& p_mouse_pos, size_t& r_line, size_t& r_col) const;
    void _get_selection_bounds(size_t& r_from_line, size_t& r_from_col, size_t& r_to_line, size_t& r_to_col) const;
    void _push_undo_state();
};