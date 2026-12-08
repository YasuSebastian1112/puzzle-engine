// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/resources/style_box.h"
#include "classes/resources/atlas_texture.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "core/class_db.h"
#include <algorithm>

void StyleBox::_bind_methods() {
    ClassDB::add_property("content_margin_left",   &StyleBox::set_content_margin_left,   &StyleBox::get_content_margin_left);
    ClassDB::add_property("content_margin_top",    &StyleBox::set_content_margin_top,    &StyleBox::get_content_margin_top);
    ClassDB::add_property("content_margin_right",  &StyleBox::set_content_margin_right,  &StyleBox::get_content_margin_right);
    ClassDB::add_property("content_margin_bottom", &StyleBox::set_content_margin_bottom, &StyleBox::get_content_margin_bottom);
}

void StyleBoxEmpty::_bind_methods() {}

void StyleBoxFlat::draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate) const {
    if (!p_geometry) return;

    if (draw_center) {
        p_geometry->draw_rect(p_rect, bg_color * p_modulate, true);
    }
    if (border_width > 0.0f) {
        p_geometry->draw_rect(p_rect, border_color * p_modulate, false, border_width);
    }
}

void StyleBoxFlat::_bind_methods() {
    ClassDB::add_property("bg_color",     &StyleBoxFlat::set_bg_color,     &StyleBoxFlat::get_bg_color);
    ClassDB::add_property("border_color", &StyleBoxFlat::set_border_color, &StyleBoxFlat::get_border_color);
    ClassDB::add_property("border_width", &StyleBoxFlat::set_border_width, &StyleBoxFlat::get_border_width);
    ClassDB::add_property("draw_center",  &StyleBoxFlat::set_draw_center,  &StyleBoxFlat::is_draw_center_enabled);
}

void StyleBoxLine::draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate) const {
    if (!p_geometry || thickness <= 0.0f) return;

    Rect2 line_rect = vertical
        ? Rect2(p_rect.position.x + (p_rect.size.x - thickness) * 0.5f, p_rect.position.y, thickness, p_rect.size.y)
        : Rect2(p_rect.position.x, p_rect.position.y + (p_rect.size.y - thickness) * 0.5f, p_rect.size.x, thickness);

    p_geometry->draw_rect(line_rect, color * p_modulate, true);
}

void StyleBoxLine::_bind_methods() {
    ClassDB::add_property("color",     &StyleBoxLine::set_color,     &StyleBoxLine::get_color);
    ClassDB::add_property("thickness", &StyleBoxLine::set_thickness, &StyleBoxLine::get_thickness);
    ClassDB::add_property("vertical",  &StyleBoxLine::set_vertical,  &StyleBoxLine::is_vertical);
}

void StyleBoxTexture::draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate) const {
    if (!p_geometry || !texture.is_valid() || !texture->is_valid()) return;

    Vector2 v0(p_rect.position.x,                 p_rect.position.y);
    Vector2 v1(p_rect.position.x + p_rect.size.x, p_rect.position.y);
    Vector2 v2(p_rect.position.x + p_rect.size.x, p_rect.position.y + p_rect.size.y);
    Vector2 v3(p_rect.position.x,                 p_rect.position.y + p_rect.size.y);

    float u0 = 0.0f, v_top = 0.0f, u1 = 1.0f, v_bot = 1.0f;

    if (const AtlasTexture* atlas = Object::cast_to<AtlasTexture>(texture.ptr())) {
        Rect2 uv = atlas->get_uv_rect();
        u0    = uv.position.x;
        v_top = uv.position.y;
        u1    = uv.position.x + uv.size.x;
        v_bot = uv.position.y + uv.size.y;
    } else if (region_rect.size.x > 0.0f && region_rect.size.y > 0.0f) {
        float w = static_cast<float>(texture->get_width());
        float h = static_cast<float>(texture->get_height());
        if (w > 0.0f && h > 0.0f) {
            u0    = region_rect.position.x / w;
            v_top = region_rect.position.y / h;
            u1    = (region_rect.position.x + region_rect.size.x) / w;
            v_bot = (region_rect.position.y + region_rect.size.y) / h;
        }
    }

    p_geometry->push_quad(
        v0, v1, v2, v3,
        Vector2(u0, v_top), Vector2(u1, v_top), Vector2(u1, v_bot), Vector2(u0, v_bot),
        modulate_color * p_modulate,
        texture->get_rid()
    );
}

void StyleBoxTexture::_bind_methods() {
    ClassDB::add_property("texture",     &StyleBoxTexture::set_texture,     &StyleBoxTexture::get_texture);
    ClassDB::add_property("modulate",    &StyleBoxTexture::set_modulate,    &StyleBoxTexture::get_modulate);
    ClassDB::add_property("region_rect", &StyleBoxTexture::set_region_rect, &StyleBoxTexture::get_region_rect);
}