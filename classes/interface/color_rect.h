// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"

class ColorRect : public Interface {
    CLASS_TYPE(ColorRect, Interface);

public:
    /*ciclo de vida*/
    ColorRect(const String& p_name = "ColorRect");
    virtual ~ColorRect() override = default;

    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*propiedades*/
    void set_color(const Color& p_color);
    Color get_color() const { return color; }

private:
    /*estado interno*/
    Color color = Color::white();
};