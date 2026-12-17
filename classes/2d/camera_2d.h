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

class Viewport;

class Camera2D : public Node2D {
    CLASS_TYPE(Camera2D, Node2D);

public:
    /*tipos y enums*/

    // Punto de anclaje de la camara respecto al viewport
    enum class AnchorMode {
        FixedTopLeft,
        DragCenter
    };

    /*ciclo de vida*/
    Camera2D();
    virtual ~Camera2D() override = default;

    /*propiedades*/
    void set_enabled(bool p_enabled) { m_enabled = p_enabled; }
    bool is_enabled() const { return m_enabled; }

    void set_offset(const Vector2& p_offset) { m_offset = p_offset; }
    Vector2 get_offset() const { return m_offset; }

    void set_zoom(const Vector2& p_zoom);
    Vector2 get_zoom() const { return m_zoom; }

    void set_anchor_mode(AnchorMode p_mode) { m_anchor_mode = p_mode; }
    AnchorMode get_anchor_mode() const { return m_anchor_mode; }

    /*suavizado y limites*/
    void set_position_smoothing_enabled(bool p_enabled) { m_position_smoothing_enabled = p_enabled; }
    bool is_position_smoothing_enabled() const { return m_position_smoothing_enabled; }

    void set_position_smoothing_speed(float p_speed) { m_position_smoothing_speed = (p_speed > 0.0f) ? p_speed : 0.0f; }
    float get_position_smoothing_speed() const { return m_position_smoothing_speed; }

    void set_limit_left(int p_val) { m_limit_left = p_val; }
    int get_limit_left() const { return m_limit_left; }

    void set_limit_top(int p_val) { m_limit_top = p_val; }
    int get_limit_top() const { return m_limit_top; }

    void set_limit_right(int p_val) { m_limit_right = p_val; }
    int get_limit_right() const { return m_limit_right; }

    void set_limit_bottom(int p_val) { m_limit_bottom = p_val; }
    int get_limit_bottom() const { return m_limit_bottom; }

    /*vista y proyeccion*/
    void update_camera(double p_delta, const Size2i& p_viewport_size);
    Vector2 get_camera_screen_center(const Size2i& p_viewport_size) const;
    void get_view_matrix(float* p_out_mat4, const Size2i& p_viewport_size) const;

    Vector2 screen_to_world(const Vector2& p_screen_pos, const Size2i& p_viewport_size) const;
    Vector2 world_to_screen(const Vector2& p_world_pos, const Size2i& p_viewport_size) const;

    void make_current(Viewport* p_viewport);

private:
    /*estado interno*/
    Vector2 m_offset = Vector2(0.0f, 0.0f);
    Vector2 m_zoom = Vector2(1.0f, 1.0f);
    Vector2 m_smoothed_position = Vector2(0.0f, 0.0f);
    float m_position_smoothing_speed = 5.0f;

    int m_limit_left = -10000000;
    int m_limit_top = -10000000;
    int m_limit_right = 10000000;
    int m_limit_bottom = 10000000;

    AnchorMode m_anchor_mode = AnchorMode::DragCenter;
    bool m_enabled = true;
    bool m_position_smoothing_enabled = false;

    void clamp_to_limits(Vector2& r_pos, const Size2i& p_viewport_size) const;
};