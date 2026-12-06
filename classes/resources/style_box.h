// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/resource.h"
#include "classes/ref_counted.h"
#include "classes/resources/texture_2d.h"
#include "core/mathematics/math_2d.h"
#include "core/color.h"

class RenderingGeometry;

// -----------------------------------------------------------------------------
// StyleBox
// -----------------------------------------------------------------------------
class StyleBox : public Resource {
    CLASS_TYPE(StyleBox, Resource);

public:
    StyleBox() = default;
    virtual ~StyleBox() override = default;

    void set_content_margin_left(float p_val)   { content_margin_left = p_val; }
    float get_content_margin_left() const       { return content_margin_left; }

    void set_content_margin_top(float p_val)    { content_margin_top = p_val; }
    float get_content_margin_top() const        { return content_margin_top; }

    void set_content_margin_right(float p_val)  { content_margin_right = p_val; }
    float get_content_margin_right() const      { return content_margin_right; }

    void set_content_margin_bottom(float p_val) { content_margin_bottom = p_val; }
    float get_content_margin_bottom() const     { return content_margin_bottom; }

    void set_content_margins_all(float p_val) {
        content_margin_left = content_margin_top = content_margin_right = content_margin_bottom = p_val;
    }

    Vector2 get_minimum_size() const {
        return Vector2(content_margin_left + content_margin_right, content_margin_top + content_margin_bottom);
    }

    virtual void draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate = Color(1.0f, 1.0f, 1.0f, 1.0f)) const = 0;

protected:
    float content_margin_left   = 0.0f;
    float content_margin_top    = 0.0f;
    float content_margin_right  = 0.0f;
    float content_margin_bottom = 0.0f;
};

// -----------------------------------------------------------------------------
// StyleBoxEmpty (invisible, solo aporta margenes)
// -----------------------------------------------------------------------------
class StyleBoxEmpty : public StyleBox {
    CLASS_TYPE(StyleBoxEmpty, StyleBox);

public:
    StyleBoxEmpty() = default;
    virtual ~StyleBoxEmpty() override = default;

    virtual void draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate = Color(1.0f, 1.0f, 1.0f, 1.0f)) const override {
        (void)p_geometry; (void)p_rect; (void)p_modulate;
    }
};

// -----------------------------------------------------------------------------
// StyleBoxFlat (panel solido con borde y color de fondo)
// -----------------------------------------------------------------------------
class StyleBoxFlat : public StyleBox {
    CLASS_TYPE(StyleBoxFlat, StyleBox);

public:
    StyleBoxFlat() = default;
    virtual ~StyleBoxFlat() override = default;

    void set_bg_color(const Color& p_color) { bg_color = p_color; }
    Color get_bg_color() const { return bg_color; }

    void set_border_color(const Color& p_color) { border_color = p_color; }
    Color get_border_color() const { return border_color; }

    void set_border_width(float p_width) { border_width = p_width; }
    float get_border_width() const { return border_width; }

    void set_draw_center(bool p_draw) { draw_center = p_draw; }
    bool is_draw_center_enabled() const { return draw_center; }

    virtual void draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate = Color(1.0f, 1.0f, 1.0f, 1.0f)) const override;

private:
    Color bg_color     = Color(0.18f, 0.20f, 0.25f, 1.0f);
    Color border_color = Color(0.35f, 0.38f, 0.46f, 1.0f);
    float border_width = 1.0f;
    bool draw_center   = true;
};

// -----------------------------------------------------------------------------
// StyleBoxLine (linea divisoria horizontal o vertical)
// -----------------------------------------------------------------------------
class StyleBoxLine : public StyleBox {
    CLASS_TYPE(StyleBoxLine, StyleBox);

public:
    StyleBoxLine() = default;
    virtual ~StyleBoxLine() override = default;

    void set_color(const Color& p_color) { color = p_color; }
    Color get_color() const { return color; }

    void set_thickness(float p_thickness) { thickness = p_thickness; }
    float get_thickness() const { return thickness; }

    void set_vertical(bool p_vertical) { vertical = p_vertical; }
    bool is_vertical() const { return vertical; }

    virtual void draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate = Color(1.0f, 1.0f, 1.0f, 1.0f)) const override;

private:
    Color color     = Color(0.45f, 0.48f, 0.56f, 1.0f);
    float thickness = 1.0f;
    bool vertical   = false;
};

// -----------------------------------------------------------------------------
//  StyleBoxTexture (dibuja una Texture2D sobre el rectangulo del control)
// -----------------------------------------------------------------------------
class StyleBoxTexture : public StyleBox {
    CLASS_TYPE(StyleBoxTexture, StyleBox);

public:
    StyleBoxTexture() = default;
    virtual ~StyleBoxTexture() override = default;

    void set_texture(const Ref<Texture2D>& p_texture) { texture = p_texture; }
    Ref<Texture2D> get_texture() const { return texture; }

    void set_modulate(const Color& p_color) { modulate_color = p_color; }
    Color get_modulate() const { return modulate_color; }

    void set_region_rect(const Rect2& p_rect) { region_rect = p_rect; }
    Rect2 get_region_rect() const { return region_rect; }

    virtual void draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate = Color(1.0f, 1.0f, 1.0f, 1.0f)) const override;

private:
    Ref<Texture2D> texture;
    Color modulate_color = Color(1.0f, 1.0f, 1.0f, 1.0f);
    Rect2 region_rect = Rect2(0.0f, 0.0f, 0.0f, 0.0f);
};