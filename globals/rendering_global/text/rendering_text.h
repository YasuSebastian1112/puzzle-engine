// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/resource.h"
#include "core/puzzle_string.h"
#include "core/color.h"
#include "core/mathematics/math_2d.h"
#include "globals/rendering_global/device/rendering_texture.h"

#include <array>

class RenderingGeometry;

/*estructuras*/

// Metricas de posicionamiento y mapeo UV de un glifo en el atlas
struct GlyphMetrics {
    Vector2 uv_min;
    Vector2 uv_max;
    Vector2 size;
    Vector2 bearing;
    float advance = 0.0f;
    bool valid = false;
};

class RenderingText : public Resource {
    CLASS_TYPE(RenderingText, Resource);

public:
    /*ciclo de vida*/
    RenderingText();
    virtual ~RenderingText() override;

    /*carga de fuentes*/
    bool load_font(const String& p_filepath, uint32_t p_pixel_size = 24);
    bool load_font_from_memory(const uint8_t* p_data, size_t p_size, uint32_t p_pixel_size = 24);

    /*metricas y consultas*/
    const GlyphMetrics* get_glyph(uint32_t p_codepoint) const;

    float get_line_height() const { return line_height; }
    float get_ascender() const { return ascender; }
    float get_descender() const { return descender; }
    uint32_t get_font_size() const { return font_size; }

    const RenderingTexture& get_texture() const { return atlas_texture; }
    Vector2 get_string_size(const String& p_text) const;

    /*renderizado*/
    void draw_text(
        RenderingGeometry* p_geometry,
        const Vector2& p_position,
        const String& p_text,
        const Color& p_color = Color(1.0f, 1.0f, 1.0f, 1.0f)
    ) const;

private:
    /*estado interno*/
    RenderingTexture atlas_texture;
    std::array<GlyphMetrics, 256> m_glyphs{};

    uint32_t font_size = 24;
    float line_height = 0.0f;
    float ascender = 0.0f;
    float descender = 0.0f;

    bool _build_texture_atlas(const uint8_t* p_ttf_data);
};