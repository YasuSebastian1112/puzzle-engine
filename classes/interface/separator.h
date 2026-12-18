// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"

class Separator : public Interface {
    CLASS_TYPE(Separator, Interface);

public:
    /*ciclo de vida*/
    Separator(const String& p_name = "Separator", bool p_vertical = false);
    virtual ~Separator() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*propiedades*/
    void set_vertical(bool p_vertical);
    bool is_vertical() const { return vertical; }

    void set_color(const Color& p_color);
    Color get_color() const { return color; }

    void set_thickness(float p_thickness);
    float get_thickness() const { return thickness; }

private:
    /*estado interno*/
    Color color = Color(0.28f, 0.31f, 0.38f, 1.0f);
    float thickness = 1.0f;
    bool vertical = false;
};

/*especializaciones horizontal y vertical*/

class HSeparator : public Separator {
    CLASS_TYPE(HSeparator, Separator);

public:
    HSeparator(const String& p_name = "HSeparator")
        : Separator(p_name, false) {}
};

class VSeparator : public Separator {
    CLASS_TYPE(VSeparator, Separator);

public:
    VSeparator(const String& p_name = "VSeparator")
        : Separator(p_name, true) {}
};