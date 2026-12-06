// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#pragma once

#include <cstdint>
#include <string>
#include "core/mathematics/math_2d.h"
#include "core/color.h"

class RenderingGeometry;

class RenderingTexture {
public:
    RenderingTexture();
    ~RenderingTexture();

    // Evitar copias accidentales que borren el handle de OpenGL
    RenderingTexture(const RenderingTexture&) = delete;
    RenderingTexture& operator=(const RenderingTexture&) = delete;

    // Permitir semántica de movimiento (Move semantics)
    RenderingTexture(RenderingTexture&& p_other) noexcept;
    RenderingTexture& operator=(RenderingTexture&& p_other) noexcept;

    // Carga desde archivo de imagen en disco (PNG, JPG, BMP)
    bool load_from_file(const std::string& p_filepath, bool p_filter_linear = false);
    bool load_from_memory(const uint8_t* p_buffer, size_t p_size, bool p_filter_linear = false);

    // Creación directa desde búfer de memoria (píxeles crudos RGBA8)
    bool create_from_memory(uint32_t p_width, uint32_t p_height, const uint8_t* p_pixels, bool p_filter_linear = false);

    // Activación y enlace en la unidad de textura especificada
    void bind(uint32_t p_slot = 0) const;
    void unbind() const;

    // Renderizado desacoplado de la textura usando el batcher de geometría
    void draw(
        RenderingGeometry* p_geometry,
        const Rect2& p_rect,
        const Color& p_modulate = Color(1.0f, 1.0f, 1.0f, 1.0f),
        const Rect2& p_src_rect = Rect2(0.0f, 0.0f, 1.0f, 1.0f)
    ) const;

    void draw_quad(
        RenderingGeometry* p_geometry,
        const Vector2& v0, const Vector2& v1, const Vector2& v2, const Vector2& v3,
        const Vector2& uv0, const Vector2& uv1, const Vector2& uv2, const Vector2& uv3,
        const Color& p_color = Color(1.0f, 1.0f, 1.0f, 1.0f)
    ) const;

    
    // Destrucción explícita del recurso en GPU
    void release();

    [[nodiscard]] uint32_t get_id() const { return m_texture_id; }
    [[nodiscard]] uint32_t get_width() const { return m_width; }
    [[nodiscard]] uint32_t get_height() const { return m_height; }
    [[nodiscard]] Size2i get_size() const { return Size2i(static_cast<int>(m_width), static_cast<int>(m_height)); }
    [[nodiscard]] bool is_valid() const { return m_texture_id != 0; }

    // Asignación de identificador y dimensiones para texturas generadas externamente
    void set_id(uint32_t p_id);
    void set_size(const Size2i& p_size);
    void set_native_handle(uint32_t p_texture_id, uint32_t p_width, uint32_t p_height);

    bool create_from_rgba8(int p_width, int p_height, const uint8_t* p_pixels, bool p_filter_linear = true);

private:
    uint32_t m_texture_id = 0;
    uint32_t m_width = 0;
    uint32_t m_height = 0;
};