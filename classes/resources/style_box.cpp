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

/*stylebox base y vacio*/

void StyleBox::_bind_methods() {
    ClassDB::add_property_group<StyleBox>("Content Margins");
    ClassDB::add_property("content_margin_left",   &StyleBox::set_content_margin_left,   &StyleBox::get_content_margin_left);
    ClassDB::add_property("content_margin_top",    &StyleBox::set_content_margin_top,    &StyleBox::get_content_margin_top);
    ClassDB::add_property("content_margin_right",  &StyleBox::set_content_margin_right,  &StyleBox::get_content_margin_right);
    ClassDB::add_property("content_margin_bottom", &StyleBox::set_content_margin_bottom, &StyleBox::get_content_margin_bottom);
}

void StyleBoxEmpty::_bind_methods() {}

/*stylebox plano*/

void StyleBoxFlat::draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate) const {
    if (!p_geometry || p_rect.size.x <= 0.0f || p_rect.size.y <= 0.0f) return;

    // Dibuja el relleno interior cuando esta habilitado
    if (draw_center) {
        p_geometry->draw_rect(p_rect, bg_color * p_modulate, true);
    }

    // Dibuja el contorno exterior si el grosor de borde es positivo
    if (border_width > 0.0f) {
        p_geometry->draw_rect(p_rect, border_color * p_modulate, false, border_width);
    }
}

void StyleBoxFlat::_bind_methods() {
    ClassDB::add_property_group<StyleBoxFlat>("StyleBoxFlat");
    ClassDB::add_property("bg_color",     &StyleBoxFlat::set_bg_color,     &StyleBoxFlat::get_bg_color);
    ClassDB::add_property("draw_center",  &StyleBoxFlat::set_draw_center,  &StyleBoxFlat::is_draw_center_enabled);

    ClassDB::add_property_group<StyleBoxFlat>("Border");
    ClassDB::add_property("border_color", &StyleBoxFlat::set_border_color, &StyleBoxFlat::get_border_color);
    ClassDB::add_property("border_width", &StyleBoxFlat::set_border_width, &StyleBoxFlat::get_border_width);
}

/*stylebox linea*/

void StyleBoxLine::draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate) const {
    if (!p_geometry || thickness <= 0.0f || p_rect.size.x <= 0.0f || p_rect.size.y <= 0.0f) return;

    Rect2 line_rect = vertical
        ? Rect2(p_rect.position.x + (p_rect.size.x - thickness) * 0.5f, p_rect.position.y, thickness, p_rect.size.y)
        : Rect2(p_rect.position.x, p_rect.position.y + (p_rect.size.y - thickness) * 0.5f, p_rect.size.x, thickness);

    p_geometry->draw_rect(line_rect, color * p_modulate, true);
}

void StyleBoxLine::_bind_methods() {
    ClassDB::add_property_group<StyleBoxLine>("StyleBoxLine");
    ClassDB::add_property("color",     &StyleBoxLine::set_color,     &StyleBoxLine::get_color);
    ClassDB::add_property("thickness", &StyleBoxLine::set_thickness, &StyleBoxLine::get_thickness);
    ClassDB::add_property("vertical",  &StyleBoxLine::set_vertical,  &StyleBoxLine::is_vertical);
}

/*stylebox textura*/

void StyleBoxTexture::draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate) const {
    if (!p_geometry || !texture.is_valid() || !texture->is_valid()) return;
    if (p_rect.size.x <= 0.0f || p_rect.size.y <= 0.0f) return;

    float tex_w = static_cast<float>(texture->get_width());
    float tex_h = static_cast<float>(texture->get_height());
    if (tex_w <= 0.0f || tex_h <= 0.0f) return;

    float u0 = 0.0f, v0 = 0.0f, u1 = 1.0f, v1 = 1.0f;
    float src_w = tex_w;
    float src_h = tex_h;

    // Resuelve coordenadas UV desde AtlasTexture o desde region_rect local
    if (const AtlasTexture* atlas = Object::cast_to<AtlasTexture>(texture.ptr())) {
        Rect2 uv = atlas->get_uv_rect();
        u0 = uv.position.x;
        v0 = uv.position.y;
        u1 = uv.position.x + uv.size.x;
        v1 = uv.position.y + uv.size.y;
    } else if (region_rect.size.x > 0.0f && region_rect.size.y > 0.0f) {
        float inv_tw = 1.0f / tex_w;
        float inv_th = 1.0f / tex_h;
        u0 = region_rect.position.x * inv_tw;
        v0 = region_rect.position.y * inv_th;
        u1 = (region_rect.position.x + region_rect.size.x) * inv_tw;
        v1 = (region_rect.position.y + region_rect.size.y) * inv_th;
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

    // Ruta rapida cuando no hay margenes 9-Slice definidos
    if (texture_margin_left <= 0.0f && texture_margin_top <= 0.0f &&
        texture_margin_right <= 0.0f && texture_margin_bottom <= 0.0f) {
        emit_quad(p_rect.position.x, p_rect.position.y, p_rect.size.x, p_rect.size.y, u0, v0, u1, v1);
        return;
    }

    // Normaliza margenes fuente para evitar solapamiento si exceden la textura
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

    // Reduce proporcionalmente las esquinas en pantalla si el rectangulo destino es menor que los margenes
    float dml = ml, dmr = mr, dmt = mt, dmb = mb;
    if (dml + dmr > p_rect.size.x) {
        float s = p_rect.size.x / (dml + dmr);
        dml *= s; dmr *= s;
    }
    if (dmt + dmb > p_rect.size.y) {
        float s = p_rect.size.y / (dmt + dmb);
        dmt *= s; dmb *= s;
    }

    // Subdivicion de coordenadas UV y posiciones en pantalla para la malla 3x3
    const float u_scale = (u1 - u0) / src_w;
    const float v_scale = (v1 - v0) / src_h;
    const float u_left  = u0 + ml * u_scale;
    const float u_right = u1 - mr * u_scale;
    const float v_top   = v0 + mt * v_scale;
    const float v_bot   = v1 - mb * v_scale;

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

    // Emite una celda de la malla 3x3 aplicando Stretch, Tile o TileFit por eje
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

        const float safe_tw = std::max(1.0f, tile_w);
        const float safe_th = std::max(1.0f, tile_h);

        int cols = 1;
        float step_x = pw;
        if (h_mode == AxisStretchMode::Tile) {
            step_x = safe_tw;
            cols = static_cast<int>(std::ceil(pw / step_x));
        } else if (h_mode == AxisStretchMode::TileFit) {
            cols = std::max(1, static_cast<int>(std::round(pw / safe_tw)));
            step_x = pw / static_cast<float>(cols);
        }

        int rows = 1;
        float step_y = ph;
        if (v_mode == AxisStretchMode::Tile) {
            step_y = safe_th;
            rows = static_cast<int>(std::ceil(ph / step_y));
        } else if (v_mode == AxisStretchMode::TileFit) {
            rows = std::max(1, static_cast<int>(std::round(ph / safe_th)));
            step_y = ph / static_cast<float>(rows);
        }

        const bool clip_h = (h_mode == AxisStretchMode::Tile);
        const bool clip_v = (v_mode == AxisStretchMode::Tile);
        const float end_x = px + pw;
        const float end_y = py + ph;
        const float inv_step_x = 1.0f / step_x;
        const float inv_step_y = 1.0f / step_y;
        const float du_patch = pu1 - pu0;
        const float dv_patch = pv1 - pv0;

        for (int r = 0; r < rows; ++r) {
            float cy = py + static_cast<float>(r) * step_y;
            float ch = clip_v ? std::min(step_y, end_y - cy) : step_y;
            float qv1 = clip_v ? (pv0 + dv_patch * (ch * inv_step_y)) : pv1;

            for (int c = 0; c < cols; ++c) {
                float cx = px + static_cast<float>(c) * step_x;
                float cw = clip_h ? std::min(step_x, end_x - cx) : step_x;
                float qu1 = clip_h ? (pu0 + du_patch * (cw * inv_step_x)) : pu1;

                emit_quad(cx, cy, cw, ch, pu0, pv0, qu1, qv1);
            }
        }
    };

    // Esquinas fijas sin estiramiento
    emit_quad(x0, y0, x1 - x0, y1 - y0, u0,      v0,    u_left, v_top);
    emit_quad(x2, y0, x3 - x2, y1 - y0, u_right, v0,    u1,     v_top);
    emit_quad(x0, y2, x1 - x0, y3 - y2, u0,      v_bot, u_left, v1);
    emit_quad(x2, y2, x3 - x2, y3 - y2, u_right, v_bot, u1,     v1);

    // Bordes con escalado o repeticion en su eje correspondiente
    emit_patch(x1, y0, x2 - x1, y1 - y0, u_left,  v0,    u_right, v_top, mid_src_w, mt,        axis_stretch_horizontal, AxisStretchMode::Stretch);
    emit_patch(x1, y2, x2 - x1, y3 - y2, u_left,  v_bot, u_right, v1,    mid_src_w, mb,        axis_stretch_horizontal, AxisStretchMode::Stretch);
    emit_patch(x0, y1, x1 - x0, y2 - y1, u0,      v_top, u_left,  v_bot, ml,        mid_src_h, AxisStretchMode::Stretch, axis_stretch_vertical);
    emit_patch(x2, y1, x3 - x2, y2 - y1, u_right, v_top, u1,      v_bot, mr,        mid_src_h, AxisStretchMode::Stretch, axis_stretch_vertical);

    // Region central opcional
    if (draw_center) {
        emit_patch(x1, y1, x2 - x1, y2 - y1, u_left, v_top, u_right, v_bot, mid_src_w, mid_src_h, axis_stretch_horizontal, axis_stretch_vertical);
    }
}

void StyleBoxTexture::_bind_methods() {
    ClassDB::add_property_group<StyleBoxTexture>("Texture");
    ClassDB::add_property("texture",     &StyleBoxTexture::set_texture,     &StyleBoxTexture::get_texture);
    ClassDB::add_property("modulate",    &StyleBoxTexture::set_modulate,    &StyleBoxTexture::get_modulate);
    ClassDB::add_property("region_rect", &StyleBoxTexture::set_region_rect, &StyleBoxTexture::get_region_rect);
    ClassDB::add_property("draw_center", &StyleBoxTexture::set_draw_center, &StyleBoxTexture::is_draw_center_enabled);

    ClassDB::add_property_group<StyleBoxTexture>("Texture Margins");
    ClassDB::add_property("texture_margin_left",   &StyleBoxTexture::set_texture_margin_left,   &StyleBoxTexture::get_texture_margin_left);
    ClassDB::add_property("texture_margin_top",    &StyleBoxTexture::set_texture_margin_top,    &StyleBoxTexture::get_texture_margin_top);
    ClassDB::add_property("texture_margin_right",  &StyleBoxTexture::set_texture_margin_right,  &StyleBoxTexture::get_texture_margin_right);
    ClassDB::add_property("texture_margin_bottom", &StyleBoxTexture::set_texture_margin_bottom, &StyleBoxTexture::get_texture_margin_bottom);

    ClassDB::add_property_group<StyleBoxTexture>("Axis Stretch");
    ClassDB::add_property("axis_stretch_horizontal", &StyleBoxTexture::set_axis_stretch_horizontal, &StyleBoxTexture::get_axis_stretch_horizontal, PropertyHint::Enum, "AxisStretchMode");
    ClassDB::add_property("axis_stretch_vertical",   &StyleBoxTexture::set_axis_stretch_vertical,   &StyleBoxTexture::get_axis_stretch_vertical,   PropertyHint::Enum, "AxisStretchMode");

    ClassDB::bind_enum_constant<StyleBoxTexture>("AxisStretchMode", "Stretch", AxisStretchMode::Stretch);
    ClassDB::bind_enum_constant<StyleBoxTexture>("AxisStretchMode", "Tile",    AxisStretchMode::Tile);
    ClassDB::bind_enum_constant<StyleBoxTexture>("AxisStretchMode", "TileFit", AxisStretchMode::TileFit);
}