// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include "classes/resources/font_resource.h"
#include <functional>

class SpinBox : public Interface {
    CLASS_TYPE(SpinBox, Interface);

public:
    /*ciclo de vida*/
    SpinBox(const String& p_name = "SpinBox");
    virtual ~SpinBox() override = default;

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

    void set_rounded(bool p_rounded);
    bool is_rounded() const { return rounded; }

    void set_editable(bool p_editable);
    bool is_editable() const { return editable; }

    void set_prefix(const String& p_prefix);
    const String& get_prefix() const { return prefix; }

    void set_suffix(const String& p_suffix);
    const String& get_suffix() const { return suffix; }

    void set_font(const Ref<FontResource>& p_font);
    const Ref<FontResource>& get_font() const { return font; }

    void set_on_value_changed(std::function<void(double)> p_callback) { on_value_changed_callback = std::move(p_callback); }

private:
    /*estado interno*/
    Ref<FontResource> font;
    String prefix;
    String suffix;
    std::function<void(double)> on_value_changed_callback;

    double value = 0.0;
    double min_value = -100000.0;
    double max_value = 100000.0;
    double step = 1.0;

    float drag_start_x = 0.0f;
    double drag_start_value = 0.0;

    bool rounded = false;
    bool editable = true;
    bool dragging = false;

    double _sanitize_value(double p_val) const;
    String _format_value() const;
    Rect2 _get_up_button_rect(const Rect2& p_rect) const;
    Rect2 _get_down_button_rect(const Rect2& p_rect) const;
};