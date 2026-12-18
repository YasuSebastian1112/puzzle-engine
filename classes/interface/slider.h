// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include <functional>

class Slider : public Interface {
    CLASS_TYPE(Slider, Interface);

public:
    /*ciclo de vida*/
    Slider(const String& p_name = "Slider", bool p_vertical = false);
    virtual ~Slider() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;
    virtual bool _consumes_focus_navigation(Side p_side) const override;

    /*propiedades*/
    void set_value(double p_value);
    double get_value() const { return value; }

    void set_min(double p_min);
    double get_min() const { return min_value; }

    void set_max(double p_max);
    double get_max() const { return max_value; }

    void set_step(double p_step);
    double get_step() const { return step; }

    void set_editable(bool p_editable);
    bool is_editable() const { return editable; }

    void set_vertical(bool p_vertical);
    bool is_vertical() const { return vertical; }

    double get_ratio() const;
    void set_ratio(double p_ratio);

    void set_on_value_changed(std::function<void(double)> p_callback) { on_value_changed_callback = std::move(p_callback); }

private:
    /*estado interno*/
    std::function<void(double)> on_value_changed_callback;

    double value = 0.0;
    double min_value = 0.0;
    double max_value = 100.0;
    double step = 1.0;

    float grabber_radius = 7.0f;
    float track_thickness = 4.0f;

    bool vertical = false;
    bool editable = true;
    bool dragging = false;

    double _sanitize_value(double p_val) const;
    void _update_value_from_mouse(const Vector2& p_mouse_pos);
};

/*especializaciones horizontal y vertical*/

class HSlider : public Slider {
    CLASS_TYPE(HSlider, Slider);

public:
    HSlider(const String& p_name = "HSlider")
        : Slider(p_name, false) {}
};

class VSlider : public Slider {
    CLASS_TYPE(VSlider, Slider);

public:
    VSlider(const String& p_name = "VSlider")
        : Slider(p_name, true) {}
};