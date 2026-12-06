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
#include <string>

class LineEdit : public Interface {
    CLASS_TYPE(LineEdit, Interface);

public:
    LineEdit(const String& p_name = "LineEdit");
    virtual ~LineEdit() override = default;

    void set_text(const String& p_text);
    String get_text() const { return text; }

    void set_placeholder_text(const String& p_placeholder);
    String get_placeholder_text() const { return placeholder_text; }

    void set_font(const Ref<FontResource>& p_font);
    Ref<FontResource> get_font() const { return font; }

    void set_editable(bool p_editable);
    bool is_editable() const { return editable; }

    void set_secret(bool p_secret);
    bool is_secret() const { return secret; }

    void set_max_length(int p_max_length);
    int get_max_length() const { return max_length; }

    void set_caret_column(size_t p_col);
    size_t get_caret_column() const { return caret_column; }

    void clear();

    virtual Vector2 get_minimum_size() const override;
    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

private:
    String text = "";
    String placeholder_text = "";
    Ref<FontResource> font;

    bool editable = true;
    bool secret = false;
    int max_length = 0; // 0 = sin limite
    size_t caret_column = 0;

    float caret_blink_timer = 0.0f;
    bool caret_visible = true;

    Color color_bg            = Color(0.10f, 0.11f, 0.14f, 1.0f);
    Color color_border        = Color(0.28f, 0.31f, 0.38f, 1.0f);
    Color color_border_focus  = Color(0.20f, 0.58f, 0.92f, 1.0f);
    Color color_text          = Color(0.95f, 0.96f, 0.98f, 1.0f);
    Color color_placeholder   = Color(0.50f, 0.53f, 0.60f, 0.85f);
    Color color_caret         = Color(0.95f, 0.96f, 0.98f, 1.0f);

    void _ensure_default_font() const;
    std::string _get_display_string() const;
};