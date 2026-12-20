// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "core/mathematics/math_2d.h"
#include "core/color.h"

class RenderingGeometry;
class EditorCamera2DController;

class Viewport2DGuides {
public:
    /*configuracion de dibujo*/
    struct Settings {
        bool show_grid = true;
        bool show_axes = true;
        bool show_window_bounds = true;
        Size2i game_window_size = Size2i(1280, 720);
        float base_grid_step = 8.0f; // Multiplo base en potencias de 2 (8, 16, 32, 64...)
    };

    /*renderizado principal*/
    static void draw(
        RenderingGeometry* p_geometry,
        const Rect2& p_canvas_rect,
        const EditorCamera2DController& p_camera,
        const Settings& p_settings,
        const Color& p_modulate
    );

private:
    static void _draw_grid(
        RenderingGeometry* p_geometry,
        const Rect2& p_canvas_rect,
        const EditorCamera2DController& p_camera,
        float p_base_step,
        const Color& p_modulate
    );

    static void _draw_axes(
        RenderingGeometry* p_geometry,
        const Rect2& p_canvas_rect,
        const EditorCamera2DController& p_camera,
        const Color& p_modulate
    );

    static void _draw_window_bounds(
        RenderingGeometry* p_geometry,
        const Rect2& p_canvas_rect,
        const EditorCamera2DController& p_camera,
        const Size2i& p_window_size,
        const Color& p_modulate
    );
};