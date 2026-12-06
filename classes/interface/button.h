// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include "classes/ref_counted.h"
#include "globals/rendering_global/text/rendering_text.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/texture_2d.h"
#include "classes/resources/style_box.h"
#include <functional>

class Button : public Interface {
    CLASS_TYPE(Button, Interface);

public:
    enum class DrawMode {
        Normal,
        Hover,
        Pressed,
        Disabled
    };

    void set_text(const String& p_text);
    String get_text() const { return text; }

    void set_font(const Ref<FontResource>& p_font);
    Ref<FontResource> get_font() const { return font; }

    void set_texture(const Ref<Texture2D>& p_texture);
    Ref<Texture2D> get_texture() const { return texture; }

    void set_disabled(bool p_disabled);
    bool is_disabled() const { return disabled; }

    void set_style_normal(const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_style_normal() const { return style_normal; }

    void set_style_hover(const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_style_hover() const { return style_hover; }

    void set_style_pressed(const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_style_pressed() const { return style_pressed; }

    void set_style_disabled(const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_style_disabled() const { return style_disabled; }

    void set_style_focus(const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_style_focus() const { return style_focus; }

    DrawMode get_draw_mode() const { return current_draw_mode; }

    void set_on_pressed(std::function<void()> p_callback) { on_pressed_callback = std::move(p_callback); }

    virtual Vector2 get_minimum_size() const override;
    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    Button(const String& p_name = "Button");
    virtual ~Button() override = default;

private:
    String text = "Button";
    Ref<FontResource> font;
    Ref<Texture2D> texture;

    Ref<StyleBox> style_normal;
    Ref<StyleBox> style_hover;
    Ref<StyleBox> style_pressed;
    Ref<StyleBox> style_disabled;
    Ref<StyleBox> style_focus;

    bool disabled = false;
    bool is_hovered = false;
    bool is_pressed = false;

    DrawMode current_draw_mode = DrawMode::Normal;
    std::function<void()> on_pressed_callback;

    Color color_text = Color(0.95f, 0.95f, 0.98f, 1.0f);

    void _ensure_default_font() const;
    void _ensure_default_styles() const;
};