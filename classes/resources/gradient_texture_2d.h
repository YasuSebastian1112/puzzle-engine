// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/resources/texture_2d.h"
#include "core/color.h"
#include <cstdint>
#include <vector>

class GradientTexture2D : public Texture2D {
    CLASS_TYPE(GradientTexture2D, Texture2D);

public:
    /*tipos y estructuras*/

    // Patron geometrico de interpolacion del gradiente
    enum class Fill : uint8_t {
        Linear,
        Radial
    };

    // Parada de color normalizada en el intervalo [0.0, 1.0]
    struct ColorStop {
        float offset = 0.0f;
        Color color  = Color(1.0f, 1.0f, 1.0f, 1.0f);
    };

    /*ciclo de vida*/
    GradientTexture2D();
    virtual ~GradientTexture2D() override = default;

    /*configuracion*/
    void set_width(int p_width);
    void set_height(int p_height);

    void set_fill(Fill p_fill);
    Fill get_fill() const { return fill; }

    void set_fill_from(const Vector2& p_from);
    Vector2 get_fill_from() const { return fill_from; }

    void set_fill_to(const Vector2& p_to);
    Vector2 get_fill_to() const { return fill_to; }

    /*paradas y muestreo*/
    void clear_points();
    void add_point(float p_offset, const Color& p_color);
    Color sample(float p_offset) const;

    /*generacion y consultas*/
    void update();
    virtual int get_width() const override { return tex_width; }
    virtual int get_height() const override { return tex_height; }
    virtual uint32_t get_rid() const override;
    virtual bool is_valid() const override;

private:
    /*estado interno*/
    std::vector<ColorStop> stops;
    Vector2 fill_from = Vector2(0.0f, 0.0f);
    Vector2 fill_to   = Vector2(1.0f, 0.0f);
    int tex_width  = 64;
    int tex_height = 64;
    Fill fill = Fill::Linear;
    mutable bool dirty = true;

    void _ensure_updated() const;
};