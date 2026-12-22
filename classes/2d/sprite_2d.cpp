// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "sprite_2d.h"
#include "classes/resources/atlas_texture.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "core/class_db.h"
#include <utility>

/*ciclo de vida*/

Sprite2D::Sprite2D(const String& p_name) : Node2D(p_name) {}

/*propiedades*/

void Sprite2D::set_texture(const Ref<Texture>& p_texture) {
    if (texture == p_texture) return;
    texture = p_texture;
    queue_redraw();
}

void Sprite2D::set_centered(bool p_centered) {
    if (is_centered() == p_centered) return;
    if (p_centered) sprite_flags |= FLAG_CENTERED;
    else            sprite_flags &= static_cast<uint8_t>(~FLAG_CENTERED);
    queue_redraw();
}

void Sprite2D::set_offset(const Vector2& p_offset) {
    if (offset == p_offset) return;
    offset = p_offset;
    queue_redraw();
}

void Sprite2D::set_flip_h(bool p_flip) {
    if (is_flipped_h() == p_flip) return;
    if (p_flip) sprite_flags |= FLAG_FLIP_H;
    else        sprite_flags &= static_cast<uint8_t>(~FLAG_FLIP_H);
    queue_redraw();
}

void Sprite2D::set_flip_v(bool p_flip) {
    if (is_flipped_v() == p_flip) return;
    if (p_flip) sprite_flags |= FLAG_FLIP_V;
    else        sprite_flags &= static_cast<uint8_t>(~FLAG_FLIP_V);
    queue_redraw();
}

/*render y limites*/

Rect2 Sprite2D::get_editable_rect() const {
    if (!texture.is_valid() || !texture->is_valid()) {
        return Spatial2D::get_editable_rect();
    }

    Vector2 tex_size(static_cast<float>(texture->get_width()), static_cast<float>(texture->get_height()));
    Vector2 local_pos = is_centered() ? (offset - tex_size * 0.5f) : offset;
    return Rect2(local_pos, tex_size);
}

void Sprite2D::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry || !texture.is_valid() || !texture->is_valid()) return;

    int w = texture->get_width();
    int h = texture->get_height();
    if (w <= 0 || h <= 0) return;

    Vector2 tex_size(static_cast<float>(w), static_cast<float>(h));
    Vector2 local_pos = is_centered() ? (offset - tex_size * 0.5f) : offset;

    // Proyeccion de las cuatro esquinas locales al espacio global mediante la matriz afin de Node2D
    Transform2D xform = get_global_transform();
    Vector2 v0 = xform.xform(local_pos);
    Vector2 v1 = xform.xform(local_pos + Vector2(tex_size.x, 0.0f));
    Vector2 v2 = xform.xform(local_pos + tex_size);
    Vector2 v3 = xform.xform(local_pos + Vector2(0.0f, tex_size.y));

    float u0 = 0.0f, v_uv0 = 0.0f, u1 = 1.0f, v_uv1 = 1.0f;
    // Aplica recorte UV si la textura asignada es un AtlasTexture
    if (const AtlasTexture* atlas = Object::cast_to<AtlasTexture>(texture.ptr())) {
        Rect2 uv = atlas->get_uv_rect();
        u0    = uv.position.x;
        v_uv0 = uv.position.y;
        u1    = uv.position.x + uv.size.x;
        v_uv1 = uv.position.y + uv.size.y;
    }

    if (is_flipped_h()) std::swap(u0, u1);
    if (is_flipped_v()) std::swap(v_uv0, v_uv1);

    p_geometry->push_quad(
        v0, v1, v2, v3,
        Vector2(u0, v_uv0), Vector2(u1, v_uv0), Vector2(u1, v_uv1), Vector2(u0, v_uv1),
        get_global_modulate(),
        texture->get_rid()
    );
}

/*registro de clase*/

void Sprite2D::_bind_methods() {
    ClassDB::add_property_group<Sprite2D>("Texture");
    ClassDB::add_property("texture",  &Sprite2D::set_texture,  &Sprite2D::get_texture);

    ClassDB::add_property_group<Sprite2D>("Offset");
    ClassDB::add_property("centered", &Sprite2D::set_centered, &Sprite2D::is_centered);
    ClassDB::add_property("offset",   &Sprite2D::set_offset,   &Sprite2D::get_offset);
    ClassDB::add_property("flip_h",   &Sprite2D::set_flip_h,   &Sprite2D::is_flipped_h);
    ClassDB::add_property("flip_v",   &Sprite2D::set_flip_v,   &Sprite2D::is_flipped_v);
}