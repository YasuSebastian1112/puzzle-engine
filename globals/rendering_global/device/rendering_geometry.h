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
#include <vector>
#include <array>
#include <cstdint>
#include "core/variant.h"
#include "rendering_device.h"
#include "rendering_texture.h"
#include "globals/rendering_global/font_bitmap_primitive.h"

class RenderingGeometry {
public:
    /*estructuras y constantes*/

    // estructura de vertice intercalado enviada al vbo del pipeline 2d
    struct Vertex2D {
        Vector2 position;
        Color color;
        Vector2 uv;
        float tex_index = 0.0f;
    };

    // matriz afin 2d compacta (24 bytes) para rotacion y traslacion en cpu sin flush extra
    struct Transform2DMatrix {
        float m00 = 1.0f, m01 = 0.0f;
        float m10 = 0.0f, m11 = 1.0f;
        float tx  = 0.0f, ty  = 0.0f;

        inline Vector2 transform_point(const Vector2& p_pt) const {
            return Vector2(
                m00 * p_pt.x + m01 * p_pt.y + tx,
                m10 * p_pt.x + m11 * p_pt.y + ty
            );
        }

        // compone la matriz actual con una matriz hija (this * p_child)
        inline Transform2DMatrix multiply(const Transform2DMatrix& p_o) const {
            return {
                m00 * p_o.m00 + m01 * p_o.m10,
                m00 * p_o.m01 + m01 * p_o.m11,
                m10 * p_o.m00 + m11 * p_o.m10,
                m10 * p_o.m01 + m11 * p_o.m11,
                m00 * p_o.tx  + m01 * p_o.ty + tx,
                m10 * p_o.tx  + m11 * p_o.ty + ty
            };
        }
    };

    static constexpr size_t MAX_BATCH_VERTICES = 4096;
    static constexpr size_t MAX_BATCH_INDICES  = MAX_BATCH_VERTICES * 3;
    static constexpr size_t MAX_TEXTURE_SLOTS  = 16;

private:
    /*estado del lote*/
    RenderingDevice* rendering_device = nullptr;

    std::vector<Vertex2D> batched_vertices;
    std::vector<uint32_t> batched_indices;
    std::vector<Rect2> clip_stack;
    std::vector<Transform2DMatrix> transform_stack;

    std::array<uint32_t, MAX_TEXTURE_SLOTS> texture_slots{};
    uint32_t texture_slot_index = 1;

    Vector2 logical_viewport_size = Vector2::ZERO;
    Transform2DMatrix current_transform{};
    uint32_t m_draw_calls = 0;
    bool has_active_transform = false;

    // vacia el lote actual si la insercion excede la capacidad reservada
    inline bool check_batch_overflow(size_t p_extra_vertices, size_t p_extra_indices) {
        if (batched_vertices.size() + p_extra_vertices > MAX_BATCH_VERTICES ||
            batched_indices.size() + p_extra_indices > MAX_BATCH_INDICES) {
            flush();
            return true;
        }
        return false;
    }

    // aplica la transformacion activa solo si la pila no esta vacia (fast-path de coste cero)
    inline Vector2 _xform(const Vector2& p_pt) const {
        return has_active_transform ? current_transform.transform_point(p_pt) : p_pt;
    }

    float get_or_add_texture_slot(uint32_t p_texture_id);
    void _apply_scissor();

public:
    /*ciclo de vida*/
    RenderingGeometry() = default;
    explicit RenderingGeometry(RenderingDevice* p_device);
    ~RenderingGeometry() = default;

    /*pila de transformacion 2d*/
    void push_transform(const Transform2DMatrix& p_matrix);
    void push_rotation_around(const Vector2& p_pivot, float p_radians);
    void push_translation(const Vector2& p_offset);
    void pop_transform();
    void clear_transforms();

    /*recorte por scissor*/
    void set_logical_viewport_size(const Vector2& p_size) { logical_viewport_size = p_size; }
    void push_clip_rect(const Rect2& p_rect);
    void pop_clip_rect();
    void clear_clip_rects();

    /*formas*/
    void draw_line(const Vector2& p_from, const Vector2& p_to, const Color& p_color, float p_width = 1.0f);
    void draw_rect(const Rect2& p_rect, const Color& p_color, bool p_filled = true, float p_width = 1.0f);
    void draw_circle(const Vector2& p_center, float p_radius, const Color& p_color, bool p_filled = true, int p_segments = 32);
    void draw_polygon(const std::vector<Vector2>& p_points, const Color& p_color);
    void draw_polyline(const std::vector<Vector2>& p_points, const Color& p_color, float p_width = 1.0f);

    void push_quad(
        const Vector2& v0, const Vector2& v1, const Vector2& v2, const Vector2& v3,
        const Vector2& uv0, const Vector2& uv1, const Vector2& uv2, const Vector2& uv3,
        const Color& p_color,
        uint32_t p_texture_id = 0
    );

    /*control de lote*/
    void set_rendering_device(RenderingDevice* p_device) { rendering_device = p_device; }
    RenderingDevice* get_rendering_device() const { return rendering_device; }

    void begin();
    void flush();
    void clear();

    uint32_t get_draw_calls() const { return m_draw_calls; }
    const std::vector<Vertex2D>& get_vertices() const { return batched_vertices; }
    const std::vector<uint32_t>& get_indices() const { return batched_indices; }

    /*metodos obsoletos*/
    [[deprecated("Usar RenderingText para dibujar texto tipografico.")]]
    void draw_text(const Vector2& p_pos, const String& p_text, const Color& p_color = Color(1.0f, 1.0f, 1.0f, 1.0f), float p_scale = 2.0f);

    [[deprecated("Usar RenderingTexture::draw() para renderizar texturas.")]]
    void draw_texture(const Rect2& p_rect, const RenderingTexture& p_texture, const Color& p_modulate = Color(1.0f, 1.0f, 1.0f, 1.0f), const Rect2& p_src_rect = Rect2(0.0f, 0.0f, 1.0f, 1.0f));

    [[deprecated("Usar RenderingTexture::draw_quad() para renderizar quads texturizados.")]]
    void draw_quad_textured(
        const Vector2& v0, const Vector2& v1, const Vector2& v2, const Vector2& v3,
        const Vector2& uv0, const Vector2& uv1, const Vector2& uv2, const Vector2& uv3,
        const RenderingTexture& p_texture,
        const Color& p_color
    );
};