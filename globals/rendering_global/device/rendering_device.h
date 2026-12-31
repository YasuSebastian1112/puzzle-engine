// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#if defined(__EMSCRIPTEN__)
#include <GLES3/gl3.h>
#else
#include <glad/glad.h>
#endif
#include <GLFW/glfw3.h>
#include "core/variant.h"
#include <functional>

using WindowHandle = void*;

class RenderingDevice {
public:
    /*tipos y enums*/
    using FrameRenderCallback = std::function<void()>;

    // modos de visualizacion soportados por la ventana nativa
    enum class WindowMode {
        Windowed,
        Maximized,
        Fullscreen
    };

private:
    /*estado interno*/
    WindowHandle native_window = nullptr;
    GLuint m_default_white_texture = 0;

    // identificadores de objetos opengl para el pipeline geometrico 2d
    uint32_t geom_vao = 0;
    uint32_t geom_vbo = 0;
    uint32_t geom_ebo = 0;
    uint32_t geom_shader = 0;
    int32_t geom_proj_loc = -1;

    // capacidad actual en bytes de los buffers dinamicos en gpu
    size_t current_max_vertex_bytes = 1024 * 256;
    size_t current_max_index_bytes  = 1024 * 128;

    // metricas de ventana y respaldo de geometria para restaurar desde pantalla completa
    Size2i current_screen_size = Size2i(1280, 720);
    Size2i windowed_size = Size2i(1280, 720);
    Point2i windowed_pos = Point2i(100, 100);

    // cache del viewport fisico activo para evitar llamadas a glgetintegerv en cada scissor
    Point2i m_viewport_pos = Point2i(0, 0);
    Size2i m_viewport_size = Size2i(1280, 720);

    // matriz de proyeccion ortografica en orden column-major y bandera de recalculo
    float m_cached_ortho_mat[16] = {0};
    bool m_proj_dirty = true;

    FrameRenderCallback render_callback = nullptr;

    void update_orthographic_projection();
    static GLuint compile_shader(GLenum p_type, const char* p_source);

public:
    /*ciclo de vida*/
    RenderingDevice() = default;
    ~RenderingDevice();

    // prohibe copias para evitar doble liberacion de contextos y recursos de gpu
    RenderingDevice(const RenderingDevice&) = delete;
    RenderingDevice& operator=(const RenderingDevice&) = delete;

    /*proyeccion*/
    void set_orthographic_projection(float left, float right, float bottom, float top);

    /*ventana*/
    bool create_window(const String& p_title, const Size2i& p_size, const Point2i& p_pos);
    void destroy_window();
    void poll_events();
    void wait_events_timeout(double p_timeout_seconds);
    static void post_empty_event();
    void swap_buffers();
    bool window_should_close() const;

    void set_window_size(const Size2i& p_size);
    Size2i get_window_size() const;
    Size2i get_framebuffer_size() const;

    void set_window_position(const Point2i& p_pos);
    Point2i get_window_position() const;

    void set_window_title(const String& p_title);
    void set_vsync(bool p_enabled);

    void set_window_mode(WindowMode p_mode);
    bool is_window_maximized() const;

    // actualiza las dimensiones de pantalla y marca la matriz de proyeccion para recalculo
    void set_screen_size(const Size2i& p_size) {
        if (current_screen_size.width != p_size.width || current_screen_size.height != p_size.height) {
            current_screen_size = p_size;
            m_proj_dirty = true;
        }
    }

    void set_render_callback(const FrameRenderCallback& p_callback) { render_callback = p_callback; }
    void trigger_frame_update();
    void make_current();
    WindowHandle get_native_handle() const { return native_window; }

    /*estado de renderizado*/
    void set_viewport(const Point2i& p_position, const Size2i& p_size);
    Point2i get_viewport_position() const { return m_viewport_pos; }
    Size2i get_viewport_size() const      { return m_viewport_size; }

    void set_clear_color(const Color& p_color);
    void clear_buffers(bool p_color = true, bool p_depth = true, bool p_stencil = false);
    void set_scissor(const Point2i& p_position, const Size2i& p_size);
    void set_scissor_enabled(bool p_enabled);
    void set_blend_enabled(bool p_enabled);

    /*pipeline geometrico*/
    void init_geometry_pipeline();
    void render_geometry(const void* p_vertices, size_t p_vertex_bytes, const uint32_t* p_indices, size_t p_index_count);
    [[nodiscard]] GLuint get_default_white_texture() const { return m_default_white_texture; }
};