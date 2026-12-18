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

    /*cursor y lineas*/
    size_t get_line_count() const { return lines.size(); }
    String get_line(size_t p_line) const;
    void set_caret_line(size_t p_line);
    size_t get_caret_line() const { return caret_line; }
    void set_caret_column(size_t p_col);
    size_t get_caret_column() const { return caret_column; }
    void insert_text_at_caret(const String& p_text);
    void clear();

    /*estilos*/
    void set_style_normal(const Ref<StyleBox>& p_style);
    const Ref<StyleBox>& get_style_normal() const { return style_normal; }

    void set_style_focus(const Ref<StyleBox>& p_style);
    const Ref<StyleBox>& get_style_focus() const { return style_focus; }

    void set_style_read_only(const Ref<StyleBox>& p_style);
    const Ref<StyleBox>& get_style_read_only() const { return style_read_only; }

private:
    /*estado interno*/
    std::vector<String> lines = { "" };
    String placeholder_text = "";
    Ref<FontResource> font;

    Ref<StyleBox> style_normal;
    Ref<StyleBox> style_focus;
    Ref<StyleBox> style_read_only;

    size_t caret_line = 0;
    size_t caret_column = 0;

    float scroll_x = 0.0f;
    float scroll_y = 0.0f;
    float max_scroll_y = 0.0f;

    Color color_text         = Color(0.94f, 0.95f, 0.98f, 1.0f);
    Color color_placeholder  = Color(0.50f, 0.53f, 0.60f, 0.85f);
    Color color_caret        = Color(0.95f, 0.96f, 0.98f, 1.0f);
    Color color_gutter_bg    = Color(0.08f, 0.09f, 0.12f, 1.0f);
    Color color_line_number  = Color(0.46f, 0.50f, 0.58f, 1.0f);
    Color color_current_line = Color(0.16f, 0.19f, 0.25f, 0.70f);

    int tab_size = 4;
    float caret_blink_timer = 0.0f;
    float key_repeat_timer = 0.0f;
    Key held_key = Key::Unknown;

    bool editable = true;
    bool draw_line_numbers = true;
    bool highlight_current_line = true;
    bool caret_visible = true;
    bool key_repeating = false;

    static constexpr float KEY_REPEAT_DELAY = 0.4f;
    static constexpr float KEY_REPEAT_RATE  = 0.04f;
    static constexpr float PADDING_X = 8.0f;
    static constexpr float PADDING_Y = 6.0f;

    void _ensure_default_font() const;
    void _ensure_default_styles() const;
    float _get_gutter_width() const;
    float _get_row_height() const;
    void _clamp_caret();
    void _ensure_caret_visible();
    void _set_caret_from_mouse(const Vector2& p_mouse_pos);
};