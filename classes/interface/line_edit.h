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
#include <string>
#include <vector>

class LineEdit : public Interface {
    CLASS_TYPE(LineEdit, Interface);

public:
    /*ciclo de vida*/
    LineEdit(const String& p_name = "LineEdit");
    virtual ~LineEdit() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*propiedades*/
    void set_text(const String& p_text);
    const String& get_text() const { return text; }

    void set_placeholder_text(const String& p_placeholder);
    const String& get_placeholder_text() const { return placeholder_text; }

    void set_font(const Ref<FontResource>& p_font);
    const Ref<FontResource>& get_font() const { return font; }

    void set_texture(const Ref<Texture>& p_texture);
    const Ref<Texture>& get_texture() const { return texture; }

    void set_editable(bool p_editable);
    bool is_editable() const { return (le_flags & FLAG_EDITABLE) != 0; }

    void set_secret(bool p_secret);
    bool is_secret() const { return (le_flags & FLAG_SECRET) != 0; }

    void set_max_length(int p_max_length);
    int get_max_length() const { return max_length; }

    void set_caret_column(size_t p_col);
    size_t get_caret_column() const { return caret_column; }

    /*seleccion e historial*/
    bool has_selection() const { return ((le_flags & FLAG_SELECTION_ACTIVE) != 0) && selection_anchor != caret_column; }
    void select_all();
    void deselect();
    String get_selected_text() const;
    void delete_selection();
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

    virtual bool _consumes_focus_navigation(Side p_side) const override {
        return is_editable() && (p_side == Side::Left || p_side == Side::Right);
    }

private:
    /*banderas empaquetadas (1 byte)*/
    static constexpr uint8_t FLAG_EDITABLE         = 1u << 0;
    static constexpr uint8_t FLAG_SECRET           = 1u << 1;
    static constexpr uint8_t FLAG_CARET_VISIBLE    = 1u << 2;
    static constexpr uint8_t FLAG_KEY_REPEATING    = 1u << 3;
    static constexpr uint8_t FLAG_SELECTION_ACTIVE = 1u << 4;
    static constexpr uint8_t FLAG_MOUSE_SELECTING  = 1u << 5;

    /*estructuras internas*/
    struct UndoState {
        String text;
        size_t caret = 0;
    };

    /*estado interno*/
    String text = "";
    String placeholder_text = "";
    Ref<FontResource> font;
    Ref<Texture> texture;

    Ref<StyleBox> style_normal;
    Ref<StyleBox> style_focus;
    Ref<StyleBox> style_read_only;

    size_t caret_column = 0;
    size_t selection_anchor = 0;
    size_t scroll_offset = 0;

    std::vector<UndoState> undo_stack;
    std::vector<UndoState> redo_stack;

    Color color_text        = Color(0.95f, 0.96f, 0.98f, 1.0f);
    Color color_placeholder = Color(0.50f, 0.53f, 0.60f, 0.85f);
    Color color_caret       = Color(0.95f, 0.96f, 0.98f, 1.0f);
    Color color_selection   = Color(0.20f, 0.52f, 0.86f, 0.45f);

    int max_length = 0;
    float caret_blink_timer = 0.0f;
    float key_repeat_timer = 0.0f;
    float click_timer = 0.0f;
    int click_count = 0;
    Key held_key = Key::Unknown;
    uint8_t le_flags = FLAG_EDITABLE | FLAG_CARET_VISIBLE;

    static constexpr float KEY_REPEAT_DELAY = 0.4f;
    static constexpr float KEY_REPEAT_RATE  = 0.04f;
    static constexpr size_t MAX_UNDO_STEPS  = 128;

    void _set_flag(uint8_t p_bit, bool p_val) {
        if (p_val) le_flags |= p_bit;
        else       le_flags &= static_cast<uint8_t>(~p_bit);
    }

    void _ensure_default_font() const;
    void _ensure_default_styles() const;
    std::string _get_display_string() const;
    size_t _get_column_from_mouse(const Vector2& p_mouse_pos) const;
    void _get_selection_bounds(size_t& r_start, size_t& r_end) const;
    size_t _find_word_start(size_t p_from) const;
    size_t _find_word_end(size_t p_from) const;
    void _push_undo_state();
};