// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#if defined(__EMSCRIPTEN__)
#include <GLES3/gl3.h>
#else
#include <glad/glad.h>
#endif
#include "rendering_geometry.h"
#include <algorithm>
#include <cmath>

/*ciclo de vida*/

RenderingGeometry::RenderingGeometry(RenderingDevice* p_device)
    : rendering_device(p_device) {
    // reserva memoria contigua inicial para evitar reasignaciones durante el renderizado
    batched_vertices.reserve(MAX_BATCH_VERTICES);
    batched_indices.reserve(MAX_BATCH_INDICES);
    clip_stack.reserve(16);
    transform_stack.reserve(16);
}

/*pila de transformacion 2d*/

void RenderingGeometry::push_transform(const Transform2DMatrix& p_matrix) {
    // compone sobre la matriz activa para soportar rotaciones anidadas de padre a hijo
    Transform2DMatrix composed = has_active_transform ? current_transform.multiply(p_matrix) : p_matrix;
    transform_stack.push_back(composed);
    current_transform = composed;
    has_active_transform = true;
}

void RenderingGeometry::push_rotation_around(const Vector2& p_pivot, float p_radians) {
    float c = std::cos(p_radians);
    float s = std::sin(p_radians);

    // matriz afin t(pivot) * r(radians) * t(-pivot)
    Transform2DMatrix rot_mat;
    rot_mat.m00 =  c;
    rot_mat.m01 = -s;
    rot_mat.m10 =  s;
    rot_mat.m11 =  c;
    rot_mat.tx  = p_pivot.x - (p_pivot.x * c - p_pivot.y * s);
    rot_mat.ty  = p_pivot.y - (p_pivot.x * s + p_pivot.y * c);

    push_transform(rot_mat);
}

void RenderingGeometry::push_translation(const Vector2& p_offset) {
    Transform2DMatrix tr;
    tr.tx = p_offset.x;
    tr.ty = p_offset.y;
    push_transform(tr);
}

void RenderingGeometry::pop_transform() {
    if (!transform_stack.empty()) {
        transform_stack.pop_back();
    }

    if (transform_stack.empty()) {
        current_transform = Transform2DMatrix{};
        has_active_transform = false;
    } else {
        current_transform = transform_stack.back();
        has_active_transform = true;
    }
}

void RenderingGeometry::clear_transforms() {
    transform_stack.clear();
    current_transform = Transform2DMatrix{};
    has_active_transform = false;
}

/*recorte por scissor*/

void RenderingGeometry::_apply_scissor() {
    if (clip_stack.empty()) {
        glDisable(GL_SCISSOR_TEST);
        return;
    }

    // usa el viewport cacheado en cpu si existe dispositivo para evitar glgetintegerv
    GLint vp_x = 0, vp_y = 0, vp_w = 0, vp_h = 0;
    if (rendering_device) {
        Point2i pos = rendering_device->get_viewport_position();
        Size2i sz   = rendering_device->get_viewport_size();
        vp_x = static_cast<GLint>(pos.x);
        vp_y = static_cast<GLint>(pos.y);
        vp_w = static_cast<GLint>(sz.width);
        vp_h = static_cast<GLint>(sz.height);
    } else {
        GLint vp[4] = { 0, 0, 0, 0 };
        glGetIntegerv(GL_VIEWPORT, vp);
        vp_x = vp[0]; vp_y = vp[1]; vp_w = vp[2]; vp_h = vp[3];
    }

    // convierte coordenadas logicas (origen arriba-izquierda) a pixeles opengl (abajo-izquierda)
    float scale_x = (logical_viewport_size.x > 0.0f) ? (static_cast<float>(vp_w) / logical_viewport_size.x) : 1.0f;
    float scale_y = (logical_viewport_size.y > 0.0f) ? (static_cast<float>(vp_h) / logical_viewport_size.y) : 1.0f;

    const Rect2& r = clip_stack.back();
    GLint x = vp_x + static_cast<GLint>(std::floor(r.position.x * scale_x));
    GLint w = std::max<GLint>(0, static_cast<GLint>(std::ceil(r.size.x * scale_x)));
    GLint h = std::max<GLint>(0, static_cast<GLint>(std::ceil(r.size.y * scale_y)));
    GLint y = vp_y + vp_h - static_cast<GLint>(std::floor((r.position.y + r.size.y) * scale_y));

    glEnable(GL_SCISSOR_TEST);
    glScissor(x, y, w, h);
}

void RenderingGeometry::push_clip_rect(const Rect2& p_rect) {
    // envia la geometria acumulada antes de cambiar la region de recorte activa
    flush();

    Rect2 next = p_rect.abs();
    if (!clip_stack.empty()) {
        // intersecta con el recorte padre para soportar contenedores anidados
        const Rect2& prev = clip_stack.back();
        float x1 = std::max(prev.position.x, next.position.x);
        float y1 = std::max(prev.position.y, next.position.y);
        float x2 = std::min(prev.position.x + prev.size.x, next.position.x + next.size.x);
        float y2 = std::min(prev.position.y + prev.size.y, next.position.y + next.size.y);
        next = Rect2(x1, y1, std::max(0.0f, x2 - x1), std::max(0.0f, y2 - y1));
    }

    clip_stack.push_back(next);
    _apply_scissor();
}

void RenderingGeometry::pop_clip_rect() {
    flush();
    if (!clip_stack.empty()) {
        clip_stack.pop_back();
    }
    _apply_scissor();
}

void RenderingGeometry::clear_clip_rects() {
    if (!clip_stack.empty()) {
        flush();
        clip_stack.clear();
        glDisable(GL_SCISSOR_TEST);
    }
}

/*control de lote*/

void RenderingGeometry::begin() {
    m_draw_calls = 0;
    clip_stack.clear();
    clear_transforms();
    glDisable(GL_SCISSOR_TEST);
    clear();
}

void RenderingGeometry::flush() {
    if (batched_vertices.empty() || batched_indices.empty() || !rendering_device) {
        return;
    }

    // mantiene el slot 0 apuntando a la textura blanca base y enlaza las texturas activas del lote
    texture_slots[0] = rendering_device->get_default_white_texture();
    for (uint32_t i = 0; i < texture_slot_index; ++i) {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, texture_slots[i]);
    }

    rendering_device->render_geometry(
        batched_vertices.data(),
        batched_vertices.size() * sizeof(Vertex2D),
        batched_indices.data(),
        batched_indices.size()
    );

    m_draw_calls++;
    clear();
}

void RenderingGeometry::clear() {
    batched_vertices.clear();
    batched_indices.clear();
    texture_slot_index = 1;
}

float RenderingGeometry::get_or_add_texture_slot(uint32_t p_texture_id) {
    // usa el slot 0 para geometria sin textura o con la textura blanca por defecto
    if (p_texture_id == 0 || (rendering_device && p_texture_id == rendering_device->get_default_white_texture())) {
        return 0.0f;
    }

    // reutiliza el indice si la textura ya fue registrada en el lote actual
    for (uint32_t i = 1; i < texture_slot_index; ++i) {
        if (texture_slots[i] == p_texture_id) {
            return static_cast<float>(i);
        }
    }

    // envia el lote actual a gpu si se alcanzo el limite de unidades de textura
    if (texture_slot_index >= MAX_TEXTURE_SLOTS) {
        flush();
    }

    uint32_t slot = texture_slot_index++;
    texture_slots[slot] = p_texture_id;
    return static_cast<float>(slot);
}

/*formas*/

void RenderingGeometry::push_quad(
    const Vector2& v0, const Vector2& v1, const Vector2& v2, const Vector2& v3,
    const Vector2& uv0, const Vector2& uv1, const Vector2& uv2, const Vector2& uv3,
    const Color& p_color,
    uint32_t p_texture_id
) {
    check_batch_overflow(4, 6);
    float tex_idx = get_or_add_texture_slot(p_texture_id);

    uint32_t base_index = static_cast<uint32_t>(batched_vertices.size());

    // transforma los 4 vertices en lote si hay una rotacion o traslacion activa en la pila
    batched_vertices.emplace_back(Vertex2D{ _xform(v0), p_color, uv0, tex_idx });
    batched_vertices.emplace_back(Vertex2D{ _xform(v1), p_color, uv1, tex_idx });
    batched_vertices.emplace_back(Vertex2D{ _xform(v2), p_color, uv2, tex_idx });
    batched_vertices.emplace_back(Vertex2D{ _xform(v3), p_color, uv3, tex_idx });

    batched_indices.emplace_back(base_index + 0);
    batched_indices.emplace_back(base_index + 1);
    batched_indices.emplace_back(base_index + 2);
    batched_indices.emplace_back(base_index + 2);
    batched_indices.emplace_back(base_index + 3);
    batched_indices.emplace_back(base_index + 0);
}

void RenderingGeometry::draw_line(const Vector2& p_from, const Vector2& p_to, const Color& p_color, float p_width) {
    Vector2 delta = p_to - p_from;
    float len_sq = delta.length_squared();
    if (len_sq <= 0.00000001f) return;

    // extrusion perpendicular al vector director para generar el grosor de la linea como quad
    float inv_len = 1.0f / std::sqrt(len_sq);
    Vector2 normal(-delta.y * inv_len * (p_width * 0.5f), delta.x * inv_len * (p_width * 0.5f));

    push_quad(
        p_from + normal, p_to + normal, p_to - normal, p_from - normal,
        Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(1.0f, 1.0f), Vector2(0.0f, 1.0f),
        p_color, 0
    );
}

void RenderingGeometry::draw_polyline(const std::vector<Vector2>& p_points, const Color& p_color, float p_width) {
    if (p_points.size() < 2) return;

    for (size_t i = 0; i < p_points.size() - 1; ++i) {
        draw_line(p_points[i], p_points[i + 1], p_color, p_width);
    }
}

void RenderingGeometry::draw_rect(const Rect2& p_rect, const Color& p_color, bool p_filled, float p_width) {
    Rect2 r = p_rect.abs();
    if (r.size.x <= 0.0f || r.size.y <= 0.0f) return;

    // emite un quad solido o cuatro tiras interiores para evitar cortes subpixel en bordes de 1px
    if (p_filled) {
        Vector2 top_left     = r.position;
        Vector2 top_right    = r.position + Vector2(r.size.x, 0.0f);
        Vector2 bottom_right = r.position + r.size;
        Vector2 bottom_left  = r.position + Vector2(0.0f, r.size.y);

        push_quad(
            top_left, top_right, bottom_right, bottom_left,
            Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(1.0f, 1.0f), Vector2(0.0f, 1.0f),
            p_color, 0
        );
    } else {
        float w = std::max(1.0f, p_width);
        float h_edge = std::min(w, r.size.y * 0.5f);
        float v_edge = std::min(w, r.size.x * 0.5f);

        // borde superior e inferior de ancho completo
        draw_rect(Rect2(r.position.x, r.position.y, r.size.x, h_edge), p_color, true);
        draw_rect(Rect2(r.position.x, r.position.y + r.size.y - h_edge, r.size.x, h_edge), p_color, true);

        // borde izquierdo y derecho entre superior e inferior para no duplicar esquinas con alpha
        float mid_h = r.size.y - (h_edge * 2.0f);
        if (mid_h > 0.0f) {
            draw_rect(Rect2(r.position.x, r.position.y + h_edge, v_edge, mid_h), p_color, true);
            draw_rect(Rect2(r.position.x + r.size.x - v_edge, r.position.y + h_edge, v_edge, mid_h), p_color, true);
        }
    }
}

void RenderingGeometry::draw_circle(const Vector2& p_center, float p_radius, const Color& p_color, bool p_filled, int p_segments) {
    // garantiza al menos tres lados para formar una figura cerrada valida
    if (p_segments < 3) p_segments = 3;

    // precalcula cos/sin del paso angular para rotar el vector incrementalmente sin trigonometria en el bucle
    float step = MathDefs::TAU / static_cast<float>(p_segments);
    float c = std::cos(step);
    float s = std::sin(step);
    float rx = p_radius;
    float ry = 0.0f;

    if (p_filled) {
        size_t required_verts   = static_cast<size_t>(p_segments) + 1;
        size_t required_indices = static_cast<size_t>(p_segments) * 3;
        check_batch_overflow(required_verts, required_indices);

        uint32_t center_idx = static_cast<uint32_t>(batched_vertices.size());
        batched_vertices.emplace_back(Vertex2D{ _xform(p_center), p_color, Vector2(0.5f, 0.5f), 0.0f });

        for (int i = 0; i < p_segments; ++i) {
            batched_vertices.emplace_back(Vertex2D{ _xform(Vector2(p_center.x + rx, p_center.y + ry)), p_color, Vector2(0.0f, 0.0f), 0.0f });
            float next_rx = rx * c - ry * s;
            float next_ry = rx * s + ry * c;
            rx = next_rx;
            ry = next_ry;
        }

        // conecta cada par consecutivo del perimetro cerrando el ultimo triangulo con el primer vertice
        for (int i = 0; i < p_segments; ++i) {
            uint32_t curr = center_idx + 1 + static_cast<uint32_t>(i);
            uint32_t next = center_idx + 1 + static_cast<uint32_t>((i + 1) % p_segments);
            batched_indices.emplace_back(center_idx);
            batched_indices.emplace_back(curr);
            batched_indices.emplace_back(next);
        }
    } else {
        Vector2 prev(p_center.x + rx, p_center.y + ry);
        for (int i = 1; i <= p_segments; ++i) {
            float next_rx = rx * c - ry * s;
            float next_ry = rx * s + ry * c;
            rx = next_rx;
            ry = next_ry;
            Vector2 curr(p_center.x + rx, p_center.y + ry);
            draw_line(prev, curr, p_color, 1.0f);
            prev = curr;
        }
    }
}

void RenderingGeometry::draw_polygon(const std::vector<Vector2>& p_points, const Color& p_color) {
    if (p_points.size() < 3) return;

    size_t vert_count  = p_points.size();
    size_t index_count = (vert_count - 2) * 3;
    check_batch_overflow(vert_count, index_count);

    uint32_t base_index = static_cast<uint32_t>(batched_vertices.size());

    for (const auto& pt : p_points) {
        batched_vertices.emplace_back(Vertex2D{ _xform(pt), p_color, Vector2(0.0f, 0.0f), 0.0f });
    }

    // triangulacion en abanico tomando el primer vertice como pivote
    for (size_t i = 1; i < vert_count - 1; ++i) {
        batched_indices.emplace_back(base_index);
        batched_indices.emplace_back(base_index + static_cast<uint32_t>(i));
        batched_indices.emplace_back(base_index + static_cast<uint32_t>(i + 1));
    }
}

/*metodos obsoletos*/

void RenderingGeometry::draw_text(const Vector2& p_pos, const String& p_text, const Color& p_color, float p_scale) {
    float cur_x = p_pos.x;
    float cur_y = p_pos.y;

    for (size_t i = 0; i < p_text.length(); ++i) {
        char c = p_text[i];

        if (c == '\n') {
            cur_x = p_pos.x;
            cur_y += (DefaultFont::GLYPH_HEIGHT + 2) * p_scale;
            continue;
        }

        if (c < 32 || c > 126) {
            c = '?';
        }

        int glyph_idx = c - DefaultFont::FIRST_CHAR;
        const uint8_t* glyph = DefaultFont::FONT_8X8[glyph_idx];

        // agrupa pixeles horizontales contiguos en un solo rectangulo para reducir quads
        for (int row = 0; row < DefaultFont::GLYPH_HEIGHT; ++row) {
            uint8_t row_bits = glyph[row];
            if (!row_bits) continue;

            for (int col = 0; col < DefaultFont::GLYPH_WIDTH; ++col) {
                if (row_bits & (0x80 >> col)) {
                    int run_len = 1;
                    while ((col + run_len < DefaultFont::GLYPH_WIDTH) && (row_bits & (0x80 >> (col + run_len)))) {
                        run_len++;
                    }

                    Vector2 run_pos(cur_x + static_cast<float>(col) * p_scale, cur_y + static_cast<float>(row) * p_scale);
                    Vector2 run_size(static_cast<float>(run_len) * p_scale, p_scale);
                    draw_rect(Rect2(run_pos, run_size), p_color, true);

                    col += run_len - 1;
                }
            }
        }

        cur_x += (DefaultFont::GLYPH_WIDTH + 1) * p_scale;
    }
}

void RenderingGeometry::draw_texture(const Rect2& p_rect, const RenderingTexture& p_texture, const Color& p_modulate, const Rect2& p_src_rect) {
    p_texture.draw(this, p_rect, p_modulate, p_src_rect);
}

void RenderingGeometry::draw_quad_textured(
    const Vector2& v0, const Vector2& v1, const Vector2& v2, const Vector2& v3,
    const Vector2& uv0, const Vector2& uv1, const Vector2& uv2, const Vector2& uv3,
    const RenderingTexture& p_texture,
    const Color& p_color
) {
    p_texture.draw_quad(this, v0, v1, v2, v3, uv0, uv1, uv2, uv3, p_color);
}