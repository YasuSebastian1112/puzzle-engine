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
#include <cmath>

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
    if (p_rect.size.x <= 0.0f || p_rect.size.y <= 0.0f) return;

    float tex_w = static_cast<float>(texture->get_width());
    float tex_h = static_cast<float>(texture->get_height());
    if (tex_w <= 0.0f || tex_h <= 0.0f) return;

    float u0 = 0.0f, v0 = 0.0f, u1 = 1.0f, v1 = 1.0f;
    float src_w = tex_w;
    float src_h = tex_h;

    if (const AtlasTexture* atlas = Object::cast_to<AtlasTexture>(texture.ptr())) {
        Rect2 uv = atlas->get_uv_rect();
        u0 = uv.position.x;
        v0 = uv.position.y;
        u1 = uv.position.x + uv.size.x;
        v1 = uv.position.y + uv.size.y;
    } else if (region_rect.size.x > 0.0f && region_rect.size.y > 0.0f) {
        u0 = region_rect.position.x / tex_w;
        v0 = region_rect.position.y / tex_h;
        u1 = (region_rect.position.x + region_rect.size.x) / tex_w;
        v1 = (region_rect.position.y + region_rect.size.y) / tex_h;
        src_w = region_rect.size.x;
        src_h = region_rect.size.y;
    }

    const Color final_color = modulate_color * p_modulate;
    const uint32_t rid = texture->get_rid();

    auto emit_quad = [&](float px, float py, float pw, float ph, float qu0, float qv0, float qu1, float qv1) {
        if (pw <= 0.0f || ph <= 0.0f) return;
        p_geometry->push_quad(
            Vector2(px,      py),
            Vector2(px + pw, py),
            Vector2(px + pw, py + ph),
            Vector2(px,      py + ph),
            Vector2(qu0, qv0),
            Vector2(qu1, qv0),
            Vector2(qu1, qv1),
            Vector2(qu0, qv1),
            final_color,
            rid
        );
    };

    // Fast path: sin margenes 9-Slice, dibuja 1 solo quad
    if (texture_margin_left <= 0.0f && texture_margin_top <= 0.0f &&
        texture_margin_right <= 0.0f && texture_margin_bottom <= 0.0f) {
        emit_quad(p_rect.position.x, p_rect.position.y, p_rect.size.x, p_rect.size.y, u0, v0, u1, v1);
        return;
    }

    // Clamp de margenes en espacio fuente (evita solapar si los margenes exceden la textura)
    float ml = std::max(0.0f, texture_margin_left);
    float mr = std::max(0.0f, texture_margin_right);
    float mt = std::max(0.0f, texture_margin_top);
    float mb = std::max(0.0f, texture_margin_bottom);

    if (ml + mr > src_w) {
        float s = src_w / (ml + mr);
        ml *= s; mr *= s;
    }
    if (mt + mb > src_h) {
        float s = src_h / (mt + mb);
        mt *= s; mb *= s;
    }

    // Margenes en pantalla (si el panel es mas chico que las esquinas, las reduce proporcionalmente)
    float dml = ml, dmr = mr, dmt = mt, dmb = mb;
    if (dml + dmr > p_rect.size.x) {
        float s = p_rect.size.x / (dml + dmr);
        dml *= s; dmr *= s;
    }
    if (dmt + dmb > p_rect.size.y) {
        float s = p_rect.size.y / (dmt + dmb);
        dmt *= s; dmb *= s;
    }

    // Cortes de coordenadas UV
    const float du = u1 - u0;
    const float dv = v1 - v0;
    const float u_left  = u0 + (ml / src_w) * du;
    const float u_right = u1 - (mr / src_w) * du;
    const float v_top   = v0 + (mt / src_h) * dv;
    const float v_bot   = v1 - (mb / src_h) * dv;

    // Cortes en pantalla
    const float x0 = p_rect.position.x;
    const float x1 = x0 + dml;
    const float x2 = x0 + p_rect.size.x - dmr;
    const float x3 = x0 + p_rect.size.x;

    const float y0 = p_rect.position.y;
    const float y1 = y0 + dmt;
    const float y2 = y0 + p_rect.size.y - dmb;
    const float y3 = y0 + p_rect.size.y;

    const float mid_src_w = std::max(1.0f, src_w - ml - mr);
    const float mid_src_h = std::max(1.0f, src_h - mt - mb);

    // Helper para dibujar una seccion con Stretch, Tile o TileFit
    auto emit_patch = [&](
        float px, float py, float pw, float ph,
        float pu0, float pv0, float pu1, float pv1,
        float tile_w, float tile_h,
        AxisStretchMode h_mode, AxisStretchMode v_mode
    ) {
        if (pw <= 0.0f || ph <= 0.0f) return;

        if (h_mode == AxisStretchMode::Stretch && v_mode == AxisStretchMode::Stretch) {
            emit_quad(px, py, pw, ph, pu0, pv0, pu1, pv1);
            return;
        }

        int cols = 1;
        float step_x = pw;
        if (h_mode == AxisStretchMode::Tile) {
            step_x = tile_w;
            cols = static_cast<int>(std::ceil(pw / step_x));
        } else if (h_mode == AxisStretchMode::TileFit) {
            cols = std::max(1, static_cast<int>(std::round(pw / tile_w)));
            step_x = pw / static_cast<float>(cols);
        }

        int rows = 1;
        float step_y = ph;
        if (v_mode == AxisStretchMode::Tile) {
            step_y = tile_h;
            rows = static_cast<int>(std::ceil(ph / step_y));
        } else if (v_mode == AxisStretchMode::TileFit) {
            rows = std::max(1, static_cast<int>(std::round(ph / tile_h)));
            step_y = ph / static_cast<float>(rows);
        }

        for (int r = 0; r < rows; ++r) {
            float cy = py + r * step_y;
            float ch = (v_mode == AxisStretchMode::Tile) ? std::min(step_y, (py + ph) - cy) : step_y;
            float qv1 = (v_mode == AxisStretchMode::Tile) ? (pv0 + (pv1 - pv0) * (ch / step_y)) : pv1;

            for (int c = 0; c < cols; ++c) {
                float cx = px + c * step_x;
                float cw = (h_mode == AxisStretchMode::Tile) ? std::min(step_x, (px + pw) - cx) : step_x;
                float qu1 = (h_mode == AxisStretchMode::Tile) ? (pu0 + (pu1 - pu0) * (cw / step_x)) : pu1;

                emit_quad(cx, cy, cw, ch, pu0, pv0, qu1, qv1);
            }
        }
    };

    // 1. Cuatro esquinas (siempre fijas, sin estirar ni repetir)
    emit_quad(x0, y0, x1 - x0, y1 - y0, u0,      v0,    u_left, v_top); // Top-Left
    emit_quad(x2, y0, x3 - x2, y1 - y0, u_right, v0,    u1,     v_top); // Top-Right
    emit_quad(x0, y2, x1 - x0, y3 - y2, u0,      v_bot, u_left, v1);    // Bottom-Left
    emit_quad(x2, y2, x3 - x2, y3 - y2, u_right, v_bot, u1,     v1);    // Bottom-Right

    // 2. Cuatro bordes (se estiran o repiten en su eje)
    emit_patch(x1, y0, x2 - x1, y1 - y0, u_left,  v0,    u_right, v_top, mid_src_w, mt,        axis_stretch_horizontal, AxisStretchMode::Stretch); // Top
    emit_patch(x1, y2, x2 - x1, y3 - y2, u_left,  v_bot, u_right, v1,    mid_src_w, mb,        axis_stretch_horizontal, AxisStretchMode::Stretch); // Bottom
    emit_patch(x0, y1, x1 - x0, y2 - y1, u0,      v_top, u_left,  v_bot, ml,        mid_src_h, AxisStretchMode::Stretch, axis_stretch_vertical);   // Left
    emit_patch(x2, y1, x3 - x2, y2 - y1, u_right, v_top, u1,      v_bot, mr,        mid_src_h, AxisStretchMode::Stretch, axis_stretch_vertical);   // Right

    // 3. Centro
    if (draw_center) {
        emit_patch(x1, y1, x2 - x1, y2 - y1, u_left, v_top, u_right, v_bot, mid_src_w, mid_src_h, axis_stretch_horizontal, axis_stretch_vertical);
    }
}

void StyleBoxTexture::_bind_methods() {
    ClassDB::add_property("texture",               &StyleBoxTexture::set_texture,               &StyleBoxTexture::get_texture);
    ClassDB::add_property("modulate",              &StyleBoxTexture::set_modulate,              &StyleBoxTexture::get_modulate);
    ClassDB::add_property("region_rect",           &StyleBoxTexture::set_region_rect,           &StyleBoxTexture::get_region_rect);
    ClassDB::add_property("texture_margin_left",   &StyleBoxTexture::set_texture_margin_left,   &StyleBoxTexture::get_texture_margin_left);
    ClassDB::add_property("texture_margin_top",    &StyleBoxTexture::set_texture_margin_top,    &StyleBoxTexture::get_texture_margin_top);
    ClassDB::add_property("texture_margin_right",  &StyleBoxTexture::set_texture_margin_right,  &StyleBoxTexture::get_texture_margin_right);
    ClassDB::add_property("texture_margin_bottom", &StyleBoxTexture::set_texture_margin_bottom, &StyleBoxTexture::get_texture_margin_bottom);
    ClassDB::add_property("draw_center",           &StyleBoxTexture::set_draw_center,           &StyleBoxTexture::is_draw_center_enabled);
}