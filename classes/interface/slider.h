// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include "classes/resources/style_box.h"
#include "classes/resources/texture.h"
#include <cstdint>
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

    /*propiedades de rango*/
    void set_value(double p_value);
    double get_value() const { return value; }

    void set_min(double p_min);
    double get_min() const { return min_value; }

    void set_max(double p_max);
    double get_max() const { return max_value; }

    void set_step(double p_step);
    double get_step() const { return step; }

    void set_rounded(bool p_rounded);
    bool is_rounded() const { return (slider_flags & FLAG_ROUNDED) != 0; }

    double get_ratio() const;
    void set_ratio(double p_ratio);

    /*propiedades de slider*/
    void set_editable(bool p_editable);
    bool is_editable() const { return (slider_flags & FLAG_EDITABLE) != 0; }

    void set_scrollable(bool p_scrollable);
    bool is_scrollable() const { return (slider_flags & FLAG_SCROLLABLE) != 0; }

    void set_vertical(bool p_vertical);
    bool is_vertical() const { return (slider_flags & FLAG_VERTICAL) != 0; }

    void set_tick_count(int p_count);
    int get_tick_count() const { return tick_count; }

    void set_ticks_on_borders(bool p_on_borders);
    bool get_ticks_on_borders() const { return (slider_flags & FLAG_TICKS_ON_BORDERS) != 0; }

    void set_grabber_radius(float p_radius);
    float get_grabber_radius() const { return grabber_radius; }

    void set_track_thickness(float p_thickness);
    float get_track_thickness() const { return track_thickness; }

    void set_track_texture(const Ref<Texture>& p_tex);
    const Ref<Texture>& get_track_texture() const { return track_texture; }

    /*atajos sobre theme overrides*/
    void set_style_slider(const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_style_slider() const;

    void set_style_grabber_area(const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_style_grabber_area() const;

    void set_style_grabber_area_highlight(const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_style_grabber_area_highlight() const;

    void set_icon_grabber(const Ref<Texture>& p_tex);
    Ref<Texture> get_icon_grabber() const;

    void set_icon_grabber_highlight(const Ref<Texture>& p_tex);
    Ref<Texture> get_icon_grabber_highlight() const;

    void set_icon_grabber_disabled(const Ref<Texture>& p_tex);
    Ref<Texture> get_icon_grabber_disabled() const;

    void set_on_value_changed(std::function<void(double)> p_callback) { on_value_changed_callback = std::move(p_callback); }

private:
    /*banderas empaquetadas (1 byte)*/
    static constexpr uint8_t FLAG_VERTICAL         = 1u << 0;
    static constexpr uint8_t FLAG_EDITABLE         = 1u << 1;
    static constexpr uint8_t FLAG_DRAGGING         = 1u << 2;
    static constexpr uint8_t FLAG_SCROLLABLE       = 1u << 3;
    static constexpr uint8_t FLAG_ROUNDED          = 1u << 4;
    static constexpr uint8_t FLAG_TICKS_ON_BORDERS = 1u << 5;

    /*estado interno*/
    std::function<void(double)> on_value_changed_callback;
    Ref<Texture> track_texture;

    double value = 0.0;
    double min_value = 0.0;
    double max_value = 100.0;
    double step = 1.0;

    float grabber_radius = 7.0f;
    float track_thickness = 6.0f;
    int tick_count = 0;
    uint8_t slider_flags = FLAG_EDITABLE | FLAG_SCROLLABLE;

    double _sanitize_value(double p_val) const;
    void _update_value_from_mouse(const Vector2& p_mouse_pos);
    static void _draw_texture_rect(RenderingGeometry* p_geometry, const Ref<Texture>& p_tex, const Rect2& p_rect, const Color& p_tint);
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