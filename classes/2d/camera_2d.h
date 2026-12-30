// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "node_2d.h"
#include "core/mathematics/math_2d.h"
#include "core/mathematics/math_functions.h"
#include <cstdint>

class Viewport;

class Camera2D : public Node2D {
    CLASS_TYPE(Camera2D, Node2D);

public:
    /*tipos y enums*/

    // Punto de anclaje de la camara respecto al viewport
    enum class AnchorMode : uint8_t {
        FixedTopLeft,
        DragCenter
    };

    /*ciclo de vida*/
    Camera2D(const String& p_name = "Camera2D");
    virtual ~Camera2D() override = default;

    /*propiedades*/
    void set_enabled(bool p_enabled) {
        if (p_enabled) cam_flags |= FLAG_ENABLED;
        else           cam_flags &= static_cast<uint8_t>(~FLAG_ENABLED);
    }
    bool is_enabled() const { return (cam_flags & FLAG_ENABLED) != 0; }

    void set_offset(const Vector2& p_offset) { m_offset = p_offset; }
    Vector2 get_offset() const { return m_offset; }

    void set_zoom(const Vector2& p_zoom);
    Vector2 get_zoom() const { return m_zoom; }

    void set_anchor_mode(AnchorMode p_mode) { m_anchor_mode = p_mode; }
    AnchorMode get_anchor_mode() const { return m_anchor_mode; }

    /*suavizado y limites*/
    void set_position_smoothing_enabled(bool p_enabled) {
        if (p_enabled) cam_flags |= FLAG_SMOOTHING;
        else           cam_flags &= static_cast<uint8_t>(~FLAG_SMOOTHING);
    }
    bool is_position_smoothing_enabled() const { return (cam_flags & FLAG_SMOOTHING) != 0; }

    void set_position_smoothing_speed(float p_speed) { m_position_smoothing_speed = (p_speed > 0.0f) ? p_speed : 0.0f; }
    float get_position_smoothing_speed() const { return m_position_smoothing_speed; }

    void set_limit_left(int p_val)   { m_limit_left = p_val; }
    int get_limit_left() const       { return m_limit_left; }

    void set_limit_top(int p_val)    { m_limit_top = p_val; }
    int get_limit_top() const        { return m_limit_top; }

    void set_limit_right(int p_val)  { m_limit_right = p_val; }
    int get_limit_right() const      { return m_limit_right; }

    void set_limit_bottom(int p_val) { m_limit_bottom = p_val; }
    int get_limit_bottom() const     { return m_limit_bottom; }

    /*vista y proyeccion*/
    void update_camera(double p_delta, const Size2i& p_viewport_size);
    Vector2 get_camera_screen_center(const Size2i& p_viewport_size) const;
    void get_view_matrix(float* p_out_mat4, const Size2i& p_viewport_size) const;

    Vector2 screen_to_world(const Vector2& p_screen_pos, const Size2i& p_viewport_size) const;
    Vector2 world_to_screen(const Vector2& p_world_pos, const Size2i& p_viewport_size) const;

    void make_current(Viewport* p_viewport);

private:
    /*banderas empaquetadas (1 byte)*/
    static constexpr uint8_t FLAG_ENABLED   = 1u << 0;
    static constexpr uint8_t FLAG_SMOOTHING = 1u << 1;

    /*estado interno*/
    Vector2 m_offset = Vector2(0.0f, 0.0f);
    Vector2 m_zoom = Vector2(1.0f, 1.0f);
    Vector2 m_smoothed_position = Vector2(0.0f, 0.0f);
    float m_position_smoothing_speed = 5.0f;

    int m_limit_left   = -10000000;
    int m_limit_top    = -10000000;
    int m_limit_right  =  10000000;
    int m_limit_bottom =  10000000;

    AnchorMode m_anchor_mode = AnchorMode::DragCenter;
    uint8_t cam_flags = FLAG_ENABLED;

    void clamp_to_limits(Vector2& r_pos, const Size2i& p_viewport_size) const;
};