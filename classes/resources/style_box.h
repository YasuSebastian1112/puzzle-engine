// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/resource.h"
#include "classes/ref_counted.h"
#include "classes/resources/texture.h"
#include "core/mathematics/math_2d.h"
#include "core/color.h"

#include <cstdint>

class RenderingGeometry;

/*stylebox base*/

class StyleBox : public Resource {
    CLASS_TYPE(StyleBox, Resource);

public:
    /*ciclo de vida*/
    StyleBox() = default;
    virtual ~StyleBox() override = default;

    /*margenes de contenido*/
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

    /*dibujo*/
    virtual void draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate = Color(1.0f, 1.0f, 1.0f, 1.0f)) const = 0;

protected:
    /*estado interno*/
    float content_margin_left   = 0.0f;
    float content_margin_top    = 0.0f;
    float content_margin_right  = 0.0f;
    float content_margin_bottom = 0.0f;
};

/*stylebox vacio*/

class StyleBoxEmpty : public StyleBox {
    CLASS_TYPE(StyleBoxEmpty, StyleBox);

public:
    /*ciclo de vida*/
    StyleBoxEmpty() = default;
    virtual ~StyleBoxEmpty() override = default;

    /*dibujo*/
    virtual void draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate = Color(1.0f, 1.0f, 1.0f, 1.0f)) const override {
        (void)p_geometry; (void)p_rect; (void)p_modulate;
    }
};

/*stylebox plano*/

class StyleBoxFlat : public StyleBox {
    CLASS_TYPE(StyleBoxFlat, StyleBox);

public:
    /*ciclo de vida*/
    StyleBoxFlat() = default;
    virtual ~StyleBoxFlat() override = default;

    /*propiedades*/
    void set_bg_color(const Color& p_color) { bg_color = p_color; }
    Color get_bg_color() const { return bg_color; }

    void set_border_color(const Color& p_color) { border_color = p_color; }
    Color get_border_color() const { return border_color; }

    void set_border_width(float p_width) { border_width = p_width; }
    float get_border_width() const { return border_width; }

    void set_draw_center(bool p_draw) { draw_center = p_draw; }
    bool is_draw_center_enabled() const { return draw_center; }

    /*dibujo*/
    virtual void draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate = Color(1.0f, 1.0f, 1.0f, 1.0f)) const override;

private:
    /*estado interno*/
    Color bg_color     = Color(0.18f, 0.20f, 0.25f, 1.0f);
    Color border_color = Color(0.35f, 0.38f, 0.46f, 1.0f);
    float border_width = 1.0f;
    bool draw_center   = true;
};

/*stylebox linea*/

class StyleBoxLine : public StyleBox {
    CLASS_TYPE(StyleBoxLine, StyleBox);

public:
    /*ciclo de vida*/
    StyleBoxLine() = default;
    virtual ~StyleBoxLine() override = default;

    /*propiedades*/
    void set_color(const Color& p_color) { color = p_color; }
    Color get_color() const { return color; }

    void set_thickness(float p_thickness) { thickness = p_thickness; }
    float get_thickness() const { return thickness; }

    void set_vertical(bool p_vertical) { vertical = p_vertical; }
    bool is_vertical() const { return vertical; }

    /*dibujo*/
    virtual void draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate = Color(1.0f, 1.0f, 1.0f, 1.0f)) const override;

private:
    /*estado interno*/
    Color color     = Color(0.45f, 0.48f, 0.56f, 1.0f);
    float thickness = 1.0f;
    bool vertical   = false;
};

/*stylebox textura*/

class StyleBoxTexture : public StyleBox {
    CLASS_TYPE(StyleBoxTexture, StyleBox);

public:
    /*tipos y enums*/

    // Estrategia de escalado o repeticion para bordes y centro en 9-Slice
    enum class AxisStretchMode : uint8_t {
        Stretch,
        Tile,
        TileFit
    };

    /*ciclo de vida*/
    StyleBoxTexture() = default;
    virtual ~StyleBoxTexture() override = default;

    /*propiedades*/
    void set_texture(const Ref<Texture>& p_texture) { texture = p_texture; }
    const Ref<Texture>& get_texture() const { return texture; }

    void set_modulate(const Color& p_color) { modulate_color = p_color; }
    Color get_modulate() const { return modulate_color; }

    void set_region_rect(const Rect2& p_rect) { region_rect = p_rect; }
    Rect2 get_region_rect() const { return region_rect; }

    /*margenes 9-slice*/
    void set_texture_margin_left(float p_val)   { texture_margin_left = p_val; }
    float get_texture_margin_left() const       { return texture_margin_left; }

    void set_texture_margin_top(float p_val)    { texture_margin_top = p_val; }
    float get_texture_margin_top() const        { return texture_margin_top; }

    void set_texture_margin_right(float p_val)  { texture_margin_right = p_val; }
    float get_texture_margin_right() const      { return texture_margin_right; }

    void set_texture_margin_bottom(float p_val) { texture_margin_bottom = p_val; }
    float get_texture_margin_bottom() const     { return texture_margin_bottom; }

    void set_texture_margins_all(float p_val) {
        texture_margin_left = texture_margin_top = texture_margin_right = texture_margin_bottom = p_val;
    }

    void set_axis_stretch_horizontal(AxisStretchMode p_mode) { axis_stretch_horizontal = p_mode; }
    AxisStretchMode get_axis_stretch_horizontal() const { return axis_stretch_horizontal; }

    void set_axis_stretch_vertical(AxisStretchMode p_mode) { axis_stretch_vertical = p_mode; }
    AxisStretchMode get_axis_stretch_vertical() const { return axis_stretch_vertical; }

    void set_draw_center(bool p_draw) { draw_center = p_draw; }
    bool is_draw_center_enabled() const { return draw_center; }

    /*dibujo*/
    virtual void draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate = Color(1.0f, 1.0f, 1.0f, 1.0f)) const override;

private:
    /*estado interno*/
    Ref<Texture> texture;
    Color modulate_color = Color(1.0f, 1.0f, 1.0f, 1.0f);
    Rect2 region_rect = Rect2(0.0f, 0.0f, 0.0f, 0.0f);

    float texture_margin_left   = 0.0f;
    float texture_margin_top    = 0.0f;
    float texture_margin_right  = 0.0f;
    float texture_margin_bottom = 0.0f;

    AxisStretchMode axis_stretch_horizontal = AxisStretchMode::Stretch;
    AxisStretchMode axis_stretch_vertical   = AxisStretchMode::Stretch;
    bool draw_center = true;
};