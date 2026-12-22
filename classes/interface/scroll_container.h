// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/container.h"
#include <cstdint>

class ScrollContainer : public Container {
    CLASS_TYPE(ScrollContainer, Container);

public:
    /*tipos y enums*/

    // Politica de desplazamiento y visibilidad de barra por eje
    enum class ScrollMode : uint8_t {
        Disabled,
        Auto,
        ShowAlways,
        ShowNever
    };

    /*ciclo de vida*/
    ScrollContainer(const String& p_name = "ScrollContainer");
    virtual ~ScrollContainer() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _process(float p_delta) override;
    virtual bool clips_children() const override { return true; }

    /*propiedades*/
    void set_scroll_horizontal(float p_val);
    float get_scroll_horizontal() const { return scroll_horizontal; }

    void set_scroll_vertical(float p_val);
    float get_scroll_vertical() const { return scroll_vertical; }

    void set_horizontal_scroll_mode(ScrollMode p_mode);
    ScrollMode get_horizontal_scroll_mode() const { return horizontal_scroll_mode; }

    void set_vertical_scroll_mode(ScrollMode p_mode);
    ScrollMode get_vertical_scroll_mode() const { return vertical_scroll_mode; }

    void set_scroll_speed(float p_speed);
    float get_scroll_speed() const { return scroll_speed; }

protected:
    /*layout y recorte*/
    virtual void _sort_children() override;
    virtual void _propagate_draw_internal(
        RenderingGeometry* p_geometry,
        std::vector<Interface*>& r_overlays,
        bool p_bypass_top_level
    ) override;

private:
    /*estado interno*/
    Vector2 content_size = Vector2::ZERO;

    float scroll_horizontal = 0.0f;
    float scroll_vertical   = 0.0f;
    float max_scroll_x      = 0.0f;
    float max_scroll_y      = 0.0f;
    float scroll_speed      = 32.0f;
    float scrollbar_width   = 8.0f;

    ScrollMode horizontal_scroll_mode = ScrollMode::Auto;
    ScrollMode vertical_scroll_mode   = ScrollMode::Auto;

    bool _has_scroll_consumer_under_mouse(const Node* p_node, const Vector2& p_mouse_pos) const;
    void _draw_scrollbars(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_mod) const;
};