// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/resources/texture_2d.h"
#include "core/color.h"
#include <vector>

class GradientTexture2D : public Texture2D {
    CLASS_TYPE(GradientTexture2D, Texture2D);

public:
    enum class Fill {
        Linear,
        Radial
    };

    struct ColorStop {
        float offset = 0.0f; // 0.0 a 1.0
        Color color  = Color(1.0f, 1.0f, 1.0f, 1.0f);
    };

    GradientTexture2D();
    virtual ~GradientTexture2D() override = default;

    void set_width(int p_width);
    void set_height(int p_height);
    void set_fill(Fill p_fill);
    Fill get_fill() const { return fill; }

    void set_fill_from(const Vector2& p_from);
    Vector2 get_fill_from() const { return fill_from; }

    void set_fill_to(const Vector2& p_to);
    Vector2 get_fill_to() const { return fill_to; }

    void clear_points();
    void add_point(float p_offset, const Color& p_color);
    Color sample(float p_offset) const;

    // Regenera el buffer RGBA8 y lo sube a OpenGL
    void update();

private:
    int tex_width  = 64;
    int tex_height = 64;
    Fill fill = Fill::Linear;
    Vector2 fill_from = Vector2(0.0f, 0.0f);
    Vector2 fill_to   = Vector2(1.0f, 0.0f);
    std::vector<ColorStop> stops;
};