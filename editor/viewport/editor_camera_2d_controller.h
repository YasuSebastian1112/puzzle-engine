// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/2d/camera_2d.h"
#include "core/mathematics/math_2d.h"
#include <memory>

class EditorCamera2DController {
public:
    /*estado serializable por escena*/
    struct CameraState {
        Vector2 position = Vector2(640.0f, 360.0f);
        float zoom = 1.0f;
    };

    /*ciclo de vida*/
    EditorCamera2DController();
    ~EditorCamera2DController() = default;

    /*entrada y actualizacion*/
    // Procesa paneo y zoom sobre el rectangulo global del lienzo; devuelve true si hubo cambios
    bool process_input(const Rect2& p_canvas_rect, bool p_pan_tool_active, float p_delta);

    /*control directo*/
    void set_zoom_scalar(float p_zoom);
    float get_zoom_scalar() const { return current_zoom; }

    void zoom_by(float p_factor, const Vector2& p_screen_anchor, const Rect2& p_canvas_rect);
    void zoom_in(const Rect2& p_canvas_rect);
    void zoom_out(const Rect2& p_canvas_rect);
    void reset_view(const Size2i& p_game_window_size = Size2i(1280, 720));

    CameraState save_state() const;
    void restore_state(const CameraState& p_state);

    /*conversion de coordenadas (espacio global de pantalla <-> mundo 2D)*/
    Vector2 screen_to_world(const Vector2& p_screen_pos, const Rect2& p_canvas_rect) const;
    Vector2 world_to_screen(const Vector2& p_world_pos, const Rect2& p_canvas_rect) const;

    bool is_panning() const { return panning; }
    Camera2D* get_camera() const { return camera.get(); }

private:
    std::unique_ptr<Camera2D> camera;
    float current_zoom = 1.0f;
    float min_zoom = 0.08f;
    float max_zoom = 32.0f;

    bool panning = false;
    Vector2 last_mouse_pos = Vector2::ZERO;

    static Size2i _rect_to_size2i(const Rect2& p_rect);
};