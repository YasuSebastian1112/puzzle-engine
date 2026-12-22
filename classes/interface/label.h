// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include "classes/ref_counted.h"
#include "globals/rendering_global/text/rendering_text.h"
#include "classes/resources/font_resource.h"
#include <cstdint>

class Label : public Interface {
    CLASS_TYPE(Label, Interface);

public:
    /*tipos y enums*/

    // Alineacion horizontal del texto dentro del rectangulo
    enum HorizontalAlignment : uint8_t {
        ALIGN_LEFT,
        ALIGN_CENTER,
        ALIGN_RIGHT
    };

    // Alineacion vertical del texto dentro del rectangulo
    enum VerticalAlignment : uint8_t {
        VALIGN_TOP,
        VALIGN_CENTER,
        VALIGN_BOTTOM
    };

    /*ciclo de vida*/
    Label(const String& p_name = "Label");
    virtual ~Label() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*propiedades*/
    void set_text(const String& p_text);
    const String& get_text() const { return text; }

    void set_font(const Ref<FontResource>& p_font);
    const Ref<FontResource>& get_font() const { return font; }

    void set_font_color(const Color& p_color);
    Color get_font_color() const { return font_color; }

    void set_horizontal_alignment(HorizontalAlignment p_alignment);
    HorizontalAlignment get_horizontal_alignment() const { return h_align; }

    void set_vertical_alignment(VerticalAlignment p_alignment);
    VerticalAlignment get_vertical_alignment() const { return v_align; }

private:
    /*banderas empaquetadas*/
    static constexpr uint8_t FLAG_TEXT_SIZE_DIRTY = 1u << 0;

    /*estado interno*/
    String text = "";
    Ref<FontResource> font;
    Color font_color = Color(0.92f, 0.92f, 0.95f, 1.0f);
    mutable Vector2 cached_text_size = Vector2::ZERO;

    HorizontalAlignment h_align = ALIGN_LEFT;
    VerticalAlignment v_align = VALIGN_TOP;
    mutable uint8_t label_flags = FLAG_TEXT_SIZE_DIRTY;

    void _ensure_default_font() const;
    Vector2 _get_cached_text_size() const;
};