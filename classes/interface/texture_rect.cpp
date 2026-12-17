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

/*ciclo de vida*/

TextureRect::TextureRect(const String& p_name) : Interface(p_name) {
    set_size(Vector2(64.0f, 64.0f));
}

/*propiedades*/

void TextureRect::set_texture(const Ref<Texture>& p_texture) {
    if (texture != p_texture) {
        texture = p_texture;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void TextureRect::set_expand_mode(ExpandMode p_mode) {
    if (expand_mode != p_mode) {
        expand_mode = p_mode;
        _invalidate_global_rect();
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

/*layout y render*/

Vector2 TextureRect::get_minimum_size() const {
    Vector2 custom = get_custom_minimum_size();
    if (expand_mode == ExpandMode::KeepSize && texture.is_valid() && texture->is_valid()) {
        return Vector2(
            std::max(static_cast<float>(texture->get_width()), custom.x),
            std::max(static_cast<float>(texture->get_height()), custom.y)
        );
    }
    return custom;
}

void TextureRect::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry || !texture.is_valid() || !texture->is_valid()) return;

    Rect2 rect = get_global_rect();
    float tex_w = static_cast<float>(texture->get_width());
    float tex_h = static_cast<float>(texture->get_height());
    if (tex_w <= 0.0f || tex_h <= 0.0f) return;

    Rect2 draw_rect = rect;

    switch (stretch_mode) {
        // Conserva el tamano nativo alineado a la esquina superior izquierda
        case StretchMode::Keep: {
            draw_rect.size = Vector2(tex_w, tex_h);
            break;
        }
        // Conserva el tamano nativo centrado en el rectangulo destino
        case StretchMode::KeepCentered: {
            draw_rect.size = Vector2(tex_w, tex_h);
            draw_rect.position.x += std::floor((rect.size.x - tex_w) * 0.5f);
            draw_rect.position.y += std::floor((rect.size.y - tex_h) * 0.5f);
            break;
        }
        // Escala uniformemente preservando la relacion de aspecto con centrado opcional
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
        // Estira la textura para cubrir el rectangulo completo
        case StretchMode::Scale:
        default:
            break;
    }

    float u0 = 0.0f, v0_uv = 0.0f, u1 = 1.0f, v1_uv = 1.0f;
    // Extrae sub-region UV cuando la textura asignada es un AtlasTexture
    if (const AtlasTexture* atlas = Object::cast_to<AtlasTexture>(texture.ptr())) {
        Rect2 uv = atlas->get_uv_rect();
        u0    = uv.position.x;
        v0_uv = uv.position.y;
        u1    = uv.position.x + uv.size.x;
        v1_uv = uv.position.y + uv.size.y;
    }

    if (flip_h) std::swap(u0, u1);
    if (flip_v) std::swap(v0_uv, v1_uv);

    p_geometry->push_quad(
        Vector2(draw_rect.position.x,                    draw_rect.position.y),
        Vector2(draw_rect.position.x + draw_rect.size.x, draw_rect.position.y),
        Vector2(draw_rect.position.x + draw_rect.size.x, draw_rect.position.y + draw_rect.size.y),
        Vector2(draw_rect.position.x,                    draw_rect.position.y + draw_rect.size.y),
        Vector2(u0, v0_uv), Vector2(u1, v0_uv), Vector2(u1, v1_uv), Vector2(u0, v1_uv),
        get_global_modulate(),
        texture->get_rid()
    );
}

/*registro de clase*/

void TextureRect::_bind_methods() {
    ClassDB::add_property("texture",      &TextureRect::set_texture,      &TextureRect::get_texture);
    ClassDB::add_property("expand_mode",  &TextureRect::set_expand_mode,  &TextureRect::get_expand_mode);
    ClassDB::add_property("stretch_mode", &TextureRect::set_stretch_mode, &TextureRect::get_stretch_mode);
    ClassDB::add_property("flip_h",       &TextureRect::set_flip_h,       &TextureRect::is_flipped_h);
    ClassDB::add_property("flip_v",       &TextureRect::set_flip_v,       &TextureRect::is_flipped_v);

    ClassDB::bind_enum_constant<TextureRect>("ExpandMode", "KeepSize",   ExpandMode::KeepSize);
    ClassDB::bind_enum_constant<TextureRect>("ExpandMode", "IgnoreSize", ExpandMode::IgnoreSize);

    ClassDB::bind_enum_constant<TextureRect>("StretchMode", "Scale",              StretchMode::Scale);
    ClassDB::bind_enum_constant<TextureRect>("StretchMode", "Keep",               StretchMode::Keep);
    ClassDB::bind_enum_constant<TextureRect>("StretchMode", "KeepCentered",       StretchMode::KeepCentered);
    ClassDB::bind_enum_constant<TextureRect>("StretchMode", "KeepAspect",         StretchMode::KeepAspect);
    ClassDB::bind_enum_constant<TextureRect>("StretchMode", "KeepAspectCentered", StretchMode::KeepAspectCentered);
}