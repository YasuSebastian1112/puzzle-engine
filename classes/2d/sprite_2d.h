// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "node_2d.h"
#include "classes/resources/texture.h"
#include <cstdint>

class Sprite2D : public Node2D {
    CLASS_TYPE(Sprite2D, Node2D);

public:
    /*ciclo de vida*/
    Sprite2D(const String& p_name = "Sprite2D");
    virtual ~Sprite2D() override = default;

    /*propiedades*/
    void set_texture(const Ref<Texture>& p_texture);
    const Ref<Texture>& get_texture() const { return texture; }

    void set_centered(bool p_centered);
    bool is_centered() const { return (sprite_flags & FLAG_CENTERED) != 0; }

    void set_offset(const Vector2& p_offset);
    Vector2 get_offset() const { return offset; }

    void set_flip_h(bool p_flip);
    bool is_flipped_h() const { return (sprite_flags & FLAG_FLIP_H) != 0; }

    void set_flip_v(bool p_flip);
    bool is_flipped_v() const { return (sprite_flags & FLAG_FLIP_V) != 0; }

    /*render y limites*/
    virtual Rect2 get_editable_rect() const override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

private:
    /*banderas empaquetadas (1 byte)*/
    static constexpr uint8_t FLAG_CENTERED = 1u << 0;
    static constexpr uint8_t FLAG_FLIP_H   = 1u << 1;
    static constexpr uint8_t FLAG_FLIP_V   = 1u << 2;

    /*estado interno*/
    Ref<Texture> texture;
    Vector2 offset = Vector2(0.0f, 0.0f);
    uint8_t sprite_flags = FLAG_CENTERED;
};