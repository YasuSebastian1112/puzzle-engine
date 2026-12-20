// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/viewport/editor_camera_2d_controller.h"
#include "globals/input/input.h"
#include <algorithm>
#include <cmath>

/*ciclo de vida*/

EditorCamera2DController::EditorCamera2DController() {
    camera = std::make_unique<Camera2D>();
    camera->set_anchor_mode(Camera2D::AnchorMode::DragCenter);
    camera->set_position_smoothing_enabled(false);
    reset_view(Size2i(1280, 720));
}

Size2i EditorCamera2DController::_rect_to_size2i(const Rect2& p_rect) {
    return Size2i(
        std::max(1, static_cast<int>(std::round(p_rect.size.x))),
        std::max(1, static_cast<int>(std::round(p_rect.size.y)))
    );
}

/*entrada y actualizacion*/

bool EditorCamera2DController::process_input(const Rect2& p_canvas_rect, bool p_pan_tool_active, float p_delta) {
    if (!camera || p_canvas_rect.size.x <= 1.0f || p_canvas_rect.size.y <= 1.0f) return false;

    bool changed = false;
    Vector2 mouse_pos = Input::get_mouse_position();
    bool hovered = p_canvas_rect.has_point(mouse_pos);

    // Zoom centrado en el cursor con rueda del mouse
    if (hovered) {
        Vector2 wheel = Input::get_mouse_scroll();
        if (wheel.y != 0.0f) {
            float factor = (wheel.y > 0.0f) ? 1.12f : (1.0f / 1.12f);
            zoom_by(factor, mouse_pos, p_canvas_rect);
            changed = true;
        }
    }

    // Inicia paneo con boton medio, boton derecho, Espacio + clic izquierdo o herramienta Mover
    bool start_pan = false;
    if (hovered) {
        bool left_pan_mode = p_pan_tool_active || Input::is_key_pressed(Key::Space);
        if (Input::is_mouse_button_just_pressed(MouseButton::Middle) ||
            Input::is_mouse_button_just_pressed(MouseButton::Right)  ||
            (left_pan_mode && Input::is_mouse_button_just_pressed(MouseButton::Left))) {
            start_pan = true;
        }
    }

    if (start_pan) {
        panning = true;
        last_mouse_pos = mouse_pos;
    }

    if (panning) {
        bool still_held = Input::is_mouse_button_pressed(MouseButton::Middle) ||
                          Input::is_mouse_button_pressed(MouseButton::Right)  ||
                          Input::is_mouse_button_pressed(MouseButton::Left);

        if (still_held) {
            Vector2 delta_screen = mouse_pos - last_mouse_pos;
            if (delta_screen.x != 0.0f || delta_screen.y != 0.0f) {
                Vector2 delta_world(delta_screen.x / current_zoom, delta_screen.y / current_zoom);
                camera->set_position(camera->get_position() - delta_world);
                last_mouse_pos = mouse_pos;
                changed = true;
            }
        } else {
            panning = false;
        }
    }

    camera->update_camera(static_cast<double>(p_delta), _rect_to_size2i(p_canvas_rect));
    return changed;
}

/*control directo*/

void EditorCamera2DController::set_zoom_scalar(float p_zoom) {
    current_zoom = std::clamp(p_zoom, min_zoom, max_zoom);
    if (camera) {
        camera->set_zoom(Vector2(current_zoom, current_zoom));
    }
}

void EditorCamera2DController::zoom_by(float p_factor, const Vector2& p_screen_anchor, const Rect2& p_canvas_rect) {
    if (!camera) return;

    // Conserva el punto del mundo bajo el cursor fijo durante el escalado
    Vector2 world_before = screen_to_world(p_screen_anchor, p_canvas_rect);
    set_zoom_scalar(current_zoom * p_factor);
    Vector2 world_after  = screen_to_world(p_screen_anchor, p_canvas_rect);

    camera->set_position(camera->get_position() + (world_before - world_after));
}

void EditorCamera2DController::zoom_in(const Rect2& p_canvas_rect) {
    Vector2 center = p_canvas_rect.position + p_canvas_rect.size * 0.5f;
    zoom_by(1.25f, center, p_canvas_rect);
}

void EditorCamera2DController::zoom_out(const Rect2& p_canvas_rect) {
    Vector2 center = p_canvas_rect.position + p_canvas_rect.size * 0.5f;
    zoom_by(0.80f, center, p_canvas_rect);
}

void EditorCamera2DController::reset_view(const Size2i& p_game_window_size) {
    set_zoom_scalar(1.0f);
    if (camera) {
        camera->set_position(Vector2(
            static_cast<float>(p_game_window_size.width) * 0.5f,
            static_cast<float>(p_game_window_size.height) * 0.5f
        ));
    }
}

EditorCamera2DController::CameraState EditorCamera2DController::save_state() const {
    CameraState st;
    if (camera) st.position = camera->get_position();
    st.zoom = current_zoom;
    return st;
}

void EditorCamera2DController::restore_state(const CameraState& p_state) {
    set_zoom_scalar(p_state.zoom);
    if (camera) {
        camera->set_position(p_state.position);
    }
}

/*conversion de coordenadas*/

Vector2 EditorCamera2DController::screen_to_world(const Vector2& p_screen_pos, const Rect2& p_canvas_rect) const {
    if (!camera) return p_screen_pos - p_canvas_rect.position;
    Vector2 local_pos = p_screen_pos - p_canvas_rect.position;
    return camera->screen_to_world(local_pos, _rect_to_size2i(p_canvas_rect));
}

Vector2 EditorCamera2DController::world_to_screen(const Vector2& p_world_pos, const Rect2& p_canvas_rect) const {
    if (!camera) return p_canvas_rect.position + p_world_pos;
    Vector2 local_pos = camera->world_to_screen(p_world_pos, _rect_to_size2i(p_canvas_rect));
    return p_canvas_rect.position + local_pos;
}