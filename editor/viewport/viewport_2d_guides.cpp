// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/viewport/viewport_2d_guides.h"
#include "editor/viewport/editor_camera_2d_controller.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "classes/resources/font_resource.h"
#include <algorithm>
#include <cmath>
#include <string>

/*colores estilo Godot 4 para el espacio 2D*/

namespace {
    const Color COL_AXIS_X        = Color(0.96f, 0.36f, 0.36f, 0.85f); // Eje X rojo/coral
    const Color COL_AXIS_Y        = Color(0.44f, 0.88f, 0.44f, 0.85f); // Eje Y verde
    const Color COL_WINDOW_BORDER = Color(0.42f, 0.58f, 1.00f, 0.90f); // Marco de ventana del juego
    const Color COL_WINDOW_FILL   = Color(0.11f, 0.14f, 0.20f, 0.22f); // Tinte sutil dentro de la ventana
    const Color COL_GRID_BASE     = Color(0.75f, 0.82f, 0.92f, 1.00f); // Tono base de la grilla
}

/*renderizado principal*/

void Viewport2DGuides::draw(
    RenderingGeometry* p_geometry,
    const Rect2& p_canvas_rect,
    const EditorCamera2DController& p_camera,
    const Settings& p_settings,
    const Color& p_modulate
) {
    if (!p_geometry || p_canvas_rect.size.x <= 1.0f || p_canvas_rect.size.y <= 1.0f) return;

    if (p_settings.show_grid) {
        _draw_grid(p_geometry, p_canvas_rect, p_camera, p_settings.base_grid_step, p_modulate);
    }

    if (p_settings.show_window_bounds) {
        _draw_window_bounds(p_geometry, p_canvas_rect, p_camera, p_settings.game_window_size, p_modulate);
    }

    if (p_settings.show_axes) {
        _draw_axes(p_geometry, p_canvas_rect, p_camera, p_modulate);
    }
}

/*grilla adaptativa por potencias de 2 (8, 16, 32, 64, 128...)*/

void Viewport2DGuides::_draw_grid(
    RenderingGeometry* p_geometry,
    const Rect2& p_canvas_rect,
    const EditorCamera2DController& p_camera,
    float p_base_step,
    const Color& p_modulate
) {
    float zoom = p_camera.get_zoom_scalar();
    if (zoom <= 0.0001f) return;

    // Eleva el paso en potencias de 2 hasta que las celdas menores sean legibles en pantalla
    float minor_step = std::max(1.0f, p_base_step);
    while (minor_step * zoom < 10.0f) {
        minor_step *= 2.0f;
    }

    // Define 3 niveles jerarquicos (ej. 8 -> 16 -> 64, o 16 -> 32 -> 128)
    const float steps[3] = {
        minor_step,
        minor_step * 2.0f,
        minor_step * 8.0f
    };

    const float thicknesses[3] = {
        1.0f,
        1.2f,
        1.65f
    };

    Vector2 world_min = p_camera.screen_to_world(p_canvas_rect.position, p_canvas_rect);
    Vector2 world_max = p_camera.screen_to_world(p_canvas_rect.position + p_canvas_rect.size, p_canvas_rect);

    float min_x = std::min(world_min.x, world_max.x);
    float max_x = std::max(world_min.x, world_max.x);
    float min_y = std::min(world_min.y, world_max.y);
    float max_y = std::max(world_min.y, world_max.y);

    for (int level = 0; level < 3; ++level) {
        float step = steps[level];
        float screen_px = step * zoom;

        // Transicion suave de opacidad segun el espacio en pixeles de este nivel
        float fade = std::clamp((screen_px - 8.0f) / 28.0f, 0.0f, 1.0f);
        float base_alpha = (level == 0) ? 0.09f : ((level == 1) ? 0.16f : 0.28f);
        float alpha = base_alpha * fade;
        if (alpha <= 0.01f) continue;

        Color line_col(COL_GRID_BASE.r, COL_GRID_BASE.g, COL_GRID_BASE.b, alpha);
        line_col = line_col * p_modulate;
        float width = thicknesses[level];

        int64_t start_ix = static_cast<int64_t>(std::floor(min_x / step));
        int64_t end_ix   = static_cast<int64_t>(std::ceil(max_x / step));
        int64_t start_iy = static_cast<int64_t>(std::floor(min_y / step));
        int64_t end_iy   = static_cast<int64_t>(std::ceil(max_y / step));

        // Limite de seguridad para evitar bucles excesivos en zooms extremos
        if ((end_ix - start_ix) > 500 || (end_iy - start_iy) > 500) continue;

        // Lineas verticales
        for (int64_t ix = start_ix; ix <= end_ix; ++ix) {
            // Evita redibujar encima de un nivel superior o del eje Y principal
            if (ix == 0) continue;
            if (level == 0 && (ix % 2 == 0)) continue;
            if (level == 1 && (ix % 4 == 0)) continue;

            float wx = static_cast<float>(ix) * step;
            float sx = std::floor(p_camera.world_to_screen(Vector2(wx, 0.0f), p_canvas_rect).x);
            p_geometry->draw_rect(Rect2(sx, p_canvas_rect.position.y, width, p_canvas_rect.size.y), line_col, true);
        }

        // Lineas horizontales
        for (int64_t iy = start_iy; iy <= end_iy; ++iy) {
            if (iy == 0) continue;
            if (level == 0 && (iy % 2 == 0)) continue;
            if (level == 1 && (iy % 4 == 0)) continue;

            float wy = static_cast<float>(iy) * step;
            float sy = std::floor(p_camera.world_to_screen(Vector2(0.0f, wy), p_canvas_rect).y);
            p_geometry->draw_rect(Rect2(p_canvas_rect.position.x, sy, p_canvas_rect.size.x, width), line_col, true);
        }
    }
}

/*ejes principales x / y*/

void Viewport2DGuides::_draw_axes(
    RenderingGeometry* p_geometry,
    const Rect2& p_canvas_rect,
    const EditorCamera2DController& p_camera,
    const Color& p_modulate
) {
    Vector2 origin = p_camera.world_to_screen(Vector2::ZERO, p_canvas_rect);
    float ox = std::floor(origin.x);
    float oy = std::floor(origin.y);

    // Eje X (y = 0)
    if (oy >= p_canvas_rect.position.y - 2.0f && oy <= p_canvas_rect.position.y + p_canvas_rect.size.y + 2.0f) {
        p_geometry->draw_rect(
            Rect2(p_canvas_rect.position.x, oy, p_canvas_rect.size.x, 1.8f),
            COL_AXIS_X * p_modulate,
            true
        );
    }

    // Eje Y (x = 0)
    if (ox >= p_canvas_rect.position.x - 2.0f && ox <= p_canvas_rect.position.x + p_canvas_rect.size.x + 2.0f) {
        p_geometry->draw_rect(
            Rect2(ox, p_canvas_rect.position.y, 1.8f, p_canvas_rect.size.y),
            COL_AXIS_Y * p_modulate,
            true
        );
    }

    // Indicador de origen (0, 0)
    if (p_canvas_rect.has_point(origin)) {
        p_geometry->draw_circle(origin, 3.5f, Color(0.95f, 0.97f, 1.0f, 0.95f) * p_modulate, true, 16);
    }
}

/*marco de la ventana del proyecto*/

void Viewport2DGuides::_draw_window_bounds(
    RenderingGeometry* p_geometry,
    const Rect2& p_canvas_rect,
    const EditorCamera2DController& p_camera,
    const Size2i& p_window_size,
    const Color& p_modulate
) {
    Vector2 tl = p_camera.world_to_screen(Vector2::ZERO, p_canvas_rect);
    Vector2 br = p_camera.world_to_screen(
        Vector2(static_cast<float>(p_window_size.width), static_cast<float>(p_window_size.height)),
        p_canvas_rect
    );

    Rect2 win_rect(
        std::floor(tl.x),
        std::floor(tl.y),
        std::ceil(br.x - tl.x),
        std::ceil(br.y - tl.y)
    );

    if (win_rect.size.x <= 0.0f || win_rect.size.y <= 0.0f) return;

    // Fondo sutil y contorno del viewport de juego (estilo Godot)
    p_geometry->draw_rect(win_rect, COL_WINDOW_FILL * p_modulate, true);
    p_geometry->draw_rect(win_rect, COL_WINDOW_BORDER * p_modulate, false, 2.0f);

    // Etiqueta con la resolucion de ventana en la esquina superior izquierda del marco
    Ref<FontResource> font = FontResource::get_default_font(11);
    if (font.is_valid()) {
        String label = std::to_string(p_window_size.width) + " x " + std::to_string(p_window_size.height);
        font->draw_text(
            p_geometry,
            Vector2(win_rect.position.x + 6.0f, win_rect.position.y - 16.0f),
            label,
            COL_WINDOW_BORDER * p_modulate
        );
    }
}