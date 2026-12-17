// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include "classes/ref_counted.h"
#include "classes/resources/texture.h"

class TextureRect : public Interface {
    CLASS_TYPE(TextureRect, Interface);

public:
    /*tipos y enums*/

    // Comportamiento del tamano minimo respecto a las dimensiones de la textura
    enum class ExpandMode {
        KeepSize,
        IgnoreSize
    };

    // Modo de ajuste visual de la textura dentro del rectangulo asignado
    enum class StretchMode {
        Scale,
        Keep,
        KeepCentered,
        KeepAspect,
        KeepAspectCentered
    };

    /*ciclo de vida*/
    TextureRect(const String& p_name = "TextureRect");
    virtual ~TextureRect() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*propiedades*/
    void set_texture(const Ref<Texture>& p_texture);
    const Ref<Texture>& get_texture() const { return texture; }

    void set_expand_mode(ExpandMode p_mode);
    ExpandMode get_expand_mode() const { return expand_mode; }

    void set_stretch_mode(StretchMode p_mode);
    StretchMode get_stretch_mode() const { return stretch_mode; }

    void set_flip_h(bool p_flip);
    bool is_flipped_h() const { return flip_h; }

    void set_flip_v(bool p_flip);
    bool is_flipped_v() const { return flip_v; }

private:
    /*estado interno*/
    Ref<Texture> texture;
    ExpandMode expand_mode = ExpandMode::KeepSize;
    StretchMode stretch_mode = StretchMode::Scale;
    bool flip_h = false;
    bool flip_v = false;
};