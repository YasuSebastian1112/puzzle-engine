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
#include "classes/resources/texture.h"
#include "classes/resources/style_box.h"
#include "globals/input/key_codes.h"
#include <string>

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
    bool is_editable() const { return editable; }

    void set_secret(bool p_secret);
    bool is_secret() const { return secret; }

    void set_max_length(int p_max_length);
    int get_max_length() const { return max_length; }

    void set_caret_column(size_t p_col);
    size_t get_caret_column() const { return caret_column; }

    void clear();

    /*estilos*/
    void set_style_normal(const Ref<StyleBox>& p_style);
    const Ref<StyleBox>& get_style_normal() const { return style_normal; }

    void set_style_focus(const Ref<StyleBox>& p_style);
    const Ref<StyleBox>& get_style_focus() const { return style_focus; }

    void set_style_read_only(const Ref<StyleBox>& p_style);
    const Ref<StyleBox>& get_style_read_only() const { return style_read_only; }

    virtual bool _consumes_focus_navigation(Side p_side) const override {
        return editable && (p_side == Side::Left || p_side == Side::Right);
    }

private:
    /*estado interno*/
    String text = "";
    String placeholder_text = "";
    Ref<FontResource> font;
    Ref<Texture> texture;

    Ref<StyleBox> style_normal;
    Ref<StyleBox> style_focus;
    Ref<StyleBox> style_read_only;

    size_t caret_column = 0;
    size_t scroll_offset = 0;

    Color color_text        = Color(0.95f, 0.96f, 0.98f, 1.0f);
    Color color_placeholder = Color(0.50f, 0.53f, 0.60f, 0.85f);
    Color color_caret       = Color(0.95f, 0.96f, 0.98f, 1.0f);

    int max_length = 0;
    float caret_blink_timer = 0.0f;
    float key_repeat_timer = 0.0f;
    Key held_key = Key::Unknown;

    bool editable = true;
    bool secret = false;
    bool caret_visible = true;
    bool key_repeating = false;

    static constexpr float KEY_REPEAT_DELAY = 0.4f;
    static constexpr float KEY_REPEAT_RATE  = 0.04f;

    void _ensure_default_font() const;
    void _ensure_default_styles() const;
    std::string _get_display_string() const;
};