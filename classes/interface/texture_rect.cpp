// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/texture_rect.h"
#include "classes/resources/atlas_texture.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "core/class_db.h"
#include <algorithm>
#include <cmath>

TextureRect::TextureRect(const String& p_name) : Interface(p_name) {
    set_size(Vector2(64.0f, 64.0f));
}

void TextureRect::set_texture(const Ref<Texture>& p_texture) {
    if (texture != p_texture) {
        texture = p_texture;
        queue_redraw();
    }
}

void TextureRect::set_expand_mode(ExpandMode p_mode) {
    if (expand_mode != p_mode) {
        expand_mode = p_mode;
        queue_redraw();
    }
}

void TextureRect::set_stretch_mode(StretchMode p_mode) {
    if (stretch_mode != p_mode) {
        stretch_mode = p_mode;
        queue_redraw();
    }
}

void TextureRect::set_flip_h(bool p_flip) {
    if (flip_h != p_flip) {
        flip_h = p_flip;
        queue_redraw();
    }
}

void TextureRect::set_flip_v(bool p_flip) {
    if (flip_v != p_flip) {
        flip_v = p_flip;
        queue_redraw();
    }
}

Vector2 TextureRect::get_minimum_size() const {
    if (expand_mode == ExpandMode::KeepSize && texture.is_valid() && texture->is_valid()) {
        return Vector2(
            static_cast<float>(texture->get_width()),
            static_cast<float>(texture->get_height())
        );
    }
    return Vector2(0.0f, 0.0f);
}

void TextureRect::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry || !is_visible_in_tree()) return;
    if (!texture.is_valid() || !texture->is_valid()) return;

    Rect2 rect = get_global_rect();
    float tex_w = static_cast<float>(texture->get_width());
    float tex_h = static_cast<float>(texture->get_height());
    if (tex_w <= 0.0f || tex_h <= 0.0f) return;

    Rect2 draw_rect = rect;

    switch (stretch_mode) {
        case StretchMode::Keep: {
            draw_rect.size = Vector2(tex_w, tex_h);
            break;
        }
        case StretchMode::KeepCentered: {
            draw_rect.size = Vector2(tex_w, tex_h);
            draw_rect.position.x += std::floor((rect.size.x - tex_w) * 0.5f);
            draw_rect.position.y += std::floor((rect.size.y - tex_h) * 0.5f);
            break;
        }
        case StretchMode::KeepAspect:
        case StretchMode::KeepAspectCentered: {
            float scale = std::min(rect.size.x / tex_w, rect.size.y / tex_h);
            draw_rect.size = Vector2(tex_w * scale, tex_h * scale);
            if (stretch_mode == StretchMode::KeepAspectCentered) {
                draw_rect.position.x += std::floor((rect.size.x - draw_rect.size.x) * 0.5f);
                draw_rect.position.y += std::floor((rect.size.y - draw_rect.size.y) * 0.5f);
            }
            break;
        }
        case StretchMode::Scale:
        default:
            break;
    }

    // Coordenadas UV (soporta AtlasTexture automaticamente)
    float u0 = 0.0f, v0_uv = 0.0f, u1 = 1.0f, v1_uv = 1.0f;
    if (const AtlasTexture* atlas = Object::cast_to<AtlasTexture>(texture.operator->())) {
        Rect2 uv = atlas->get_uv_rect();
        u0    = uv.position.x;
        v0_uv = uv.position.y;
        u1    = uv.position.x + uv.size.x;
        v1_uv = uv.position.y + uv.size.y;
    }

    if (flip_h) std::swap(u0, u1);
    if (flip_v) std::swap(v0_uv, v1_uv);

    Vector2 v0(draw_rect.position.x,                    draw_rect.position.y);
    Vector2 v1(draw_rect.position.x + draw_rect.size.x, draw_rect.position.y);
    Vector2 v2(draw_rect.position.x + draw_rect.size.x, draw_rect.position.y + draw_rect.size.y);
    Vector2 v3(draw_rect.position.x,                    draw_rect.position.y + draw_rect.size.y);

    p_geometry->push_quad(
        v0, v1, v2, v3,
        Vector2(u0, v0_uv), Vector2(u1, v0_uv), Vector2(u1, v1_uv), Vector2(u0, v1_uv),
        get_global_modulate(),
        texture->get_rid()
    );
}

void TextureRect::_bind_methods() {
    ClassDB::add_property("texture", &TextureRect::set_texture, &TextureRect::get_texture);
    ClassDB::add_property("flip_h",  &TextureRect::set_flip_h,  &TextureRect::is_flipped_h);
    ClassDB::add_property("flip_v",  &TextureRect::set_flip_v,  &TextureRect::is_flipped_v);
}