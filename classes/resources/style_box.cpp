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
#include <vector>

/*utilidades de geometria para styleboxflat*/

namespace {

// construye el contorno de un rectangulo con esquinas redondeadas e inclinacion opcional
static void build_rounded_rect_points(
    const Rect2& p_rect,
    float p_rtl, float p_rtr, float p_rbr, float p_rbl,
    int p_detail,
    const Vector2& p_skew,
    std::vector<Vector2>& r_out
) {
    r_out.clear();
    if (p_rect.size.x <= 0.0f || p_rect.size.y <= 0.0f) return;

    // limita radios para evitar solapamientos cuando el rectangulo es pequeno
    float max_r = std::min(p_rect.size.x, p_rect.size.y) * 0.5f;
    float rtl = std::clamp(p_rtl, 0.0f, max_r);
    float rtr = std::clamp(p_rtr, 0.0f, max_r);
    float rbr = std::clamp(p_rbr, 0.0f, max_r);
    float rbl = std::clamp(p_rbl, 0.0f, max_r);

    const float x0 = p_rect.position.x;
    const float y0 = p_rect.position.y;
    const float x1 = x0 + p_rect.size.x;
    const float y1 = y0 + p_rect.size.y;
    const int segs = std::max(1, p_detail);

    auto append_corner = [&](float cx, float cy, float r, float start_ang, float end_ang) {
        if (r <= 0.001f) {
            r_out.emplace_back(cx, cy);
            return;
        }
        for (int i = 0; i <= segs; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(segs);
            float ang = start_ang + (end_ang - start_ang) * t;
            r_out.emplace_back(cx + std::cos(ang) * r, cy + std::sin(ang) * r);
        }
    };

    constexpr float HALF_PI = MathDefs::PI * 0.5f;
    r_out.reserve(static_cast<size_t>((segs + 1) * 4));

    // recorre las cuatro esquinas en sentido horario
    append_corner(x0 + rtl, y0 + rtl, rtl, MathDefs::PI,         MathDefs::PI + HALF_PI);
    append_corner(x1 - rtr, y0 + rtr, rtr, MathDefs::PI + HALF_PI, MathDefs::TAU);
    append_corner(x1 - rbr, y1 - rbr, rbr, 0.0f,                 HALF_PI);
    append_corner(x0 + rbl, y1 - rbl, rbl, HALF_PI,              MathDefs::PI);

    // aplica cizallamiento respecto al centro del rectangulo si esta activo
    if (std::abs(p_skew.x) > 0.0001f || std::abs(p_skew.y) > 0.0001f) {
        Vector2 center = p_rect.position + p_rect.size * 0.5f;
        for (Vector2& pt : r_out) {
            float dx = pt.x - center.x;
            float dy = pt.y - center.y;
            pt.x += dy * p_skew.x;
            pt.y += dx * p_skew.y;
        }
    }
}

} // namespace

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

    // aplica margenes de expansion sobre el rectangulo destino
    Rect2 r(
        p_rect.position.x - expand_margin_left,
        p_rect.position.y - expand_margin_top,
        p_rect.size.x + expand_margin_left + expand_margin_right,
        p_rect.size.y + expand_margin_top + expand_margin_bottom
    );
    if (r.size.x <= 0.0f || r.size.y <= 0.0f) return;

    const bool has_radius = (corner_radius_top_left > 0.0f || corner_radius_top_right > 0.0f
                          || corner_radius_bottom_right > 0.0f || corner_radius_bottom_left > 0.0f);
    const bool has_skew   = (std::abs(skew.x) > 0.0001f || std::abs(skew.y) > 0.0001f);

    // dibuja sombra paralela detras del panel si shadow_size es positivo
    if (shadow_size > 0.0f && shadow_color.a > 0.0f) {
        Rect2 shadow_r(
            r.position.x + shadow_offset.x - shadow_size,
            r.position.y + shadow_offset.y - shadow_size,
            r.size.x + shadow_size * 2.0f,
            r.size.y + shadow_size * 2.0f
        );
        if (!has_radius && !has_skew) {
            p_geometry->draw_rect(shadow_r, shadow_color * p_modulate, true);
        } else {
            std::vector<Vector2> shadow_pts;
            build_rounded_rect_points(
                shadow_r,
                corner_radius_top_left + shadow_size,
                corner_radius_top_right + shadow_size,
                corner_radius_bottom_right + shadow_size,
                corner_radius_bottom_left + shadow_size,
                corner_detail, skew, shadow_pts
            );
            p_geometry->draw_polygon(shadow_pts, shadow_color * p_modulate);
        }
    }

    // ruta rapida sin esquinas redondeadas ni inclinacion
    if (!has_radius && !has_skew) {
        if (draw_center) {
            p_geometry->draw_rect(r, bg_color * p_modulate, true);
        }
        if (border_width > 0.0f) {
            p_geometry->draw_rect(r, border_color * p_modulate, false, border_width);
        }
        return;
    }

    // genera el poligono exterior para relleno y anillo de borde
    std::vector<Vector2> outer_pts;
    build_rounded_rect_points(
        r,
        corner_radius_top_left, corner_radius_top_right,
        corner_radius_bottom_right, corner_radius_bottom_left,
        corner_detail, skew, outer_pts
    );

    if (draw_center && outer_pts.size() >= 3) {
        p_geometry->draw_polygon(outer_pts, bg_color * p_modulate);
    }

    // dibuja el borde como una cinta continua de quads entre el contorno exterior y el interior
    if (border_width > 0.0f && outer_pts.size() >= 3) {
        float bw = std::min(border_width, std::min(r.size.x, r.size.y) * 0.5f);
        Rect2 inner_r(r.position.x + bw, r.position.y + bw, r.size.x - bw * 2.0f, r.size.y - bw * 2.0f);

        std::vector<Vector2> inner_pts;
        build_rounded_rect_points(
            inner_r,
            std::max(0.0f, corner_radius_top_left - bw),
            std::max(0.0f, corner_radius_top_right - bw),
            std::max(0.0f, corner_radius_bottom_right - bw),
            std::max(0.0f, corner_radius_bottom_left - bw),
            corner_detail, skew, inner_pts
        );

        Color bcol = border_color * p_modulate;
        if (inner_pts.size() == outer_pts.size()) {
            const size_t n = outer_pts.size();
            for (size_t i = 0; i < n; ++i) {
                size_t next = (i + 1) % n;
                p_geometry->push_quad(
                    outer_pts[i], outer_pts[next], inner_pts[next], inner_pts[i],
                    Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(1.0f, 1.0f), Vector2(0.0f, 1.0f),
                    bcol, 0
                );
            }
        } else {
            // respaldo por lineas si el rectangulo interior colapso
            const size_t n = outer_pts.size();
            for (size_t i = 0; i < n; ++i) {
                p_geometry->draw_line(outer_pts[i], outer_pts[(i + 1) % n], bcol, bw);
            }
        }
    }
}

void StyleBoxFlat::_bind_methods() {
    ClassDB::add_property_group<StyleBoxFlat>("StyleBoxFlat");
    ClassDB::add_property("bg_color",    &StyleBoxFlat::set_bg_color,    &StyleBoxFlat::get_bg_color);
    ClassDB::add_property("draw_center", &StyleBoxFlat::set_draw_center, &StyleBoxFlat::is_draw_center_enabled);
    ClassDB::add_property("skew",        &StyleBoxFlat::set_skew,        &StyleBoxFlat::get_skew);

    ClassDB::add_property_group<StyleBoxFlat>("Border");
    ClassDB::add_property("border_color", &StyleBoxFlat::set_border_color, &StyleBoxFlat::get_border_color);
    ClassDB::add_property("border_width", &StyleBoxFlat::set_border_width, &StyleBoxFlat::get_border_width);

    ClassDB::add_property_group<StyleBoxFlat>("Corner Radius");
    ClassDB::add_property("corner_radius_top_left",     &StyleBoxFlat::set_corner_radius_top_left,     &StyleBoxFlat::get_corner_radius_top_left);
    ClassDB::add_property("corner_radius_top_right",    &StyleBoxFlat::set_corner_radius_top_right,    &StyleBoxFlat::get_corner_radius_top_right);
    ClassDB::add_property("corner_radius_bottom_right", &StyleBoxFlat::set_corner_radius_bottom_right, &StyleBoxFlat::get_corner_radius_bottom_right);
    ClassDB::add_property("corner_radius_bottom_left",  &StyleBoxFlat::set_corner_radius_bottom_left,  &StyleBoxFlat::get_corner_radius_bottom_left);
    ClassDB::add_property("corner_detail",              &StyleBoxFlat::set_corner_detail,              &StyleBoxFlat::get_corner_detail);

    ClassDB::add_property_group<StyleBoxFlat>("Shadow");
    ClassDB::add_property("shadow_color",  &StyleBoxFlat::set_shadow_color,  &StyleBoxFlat::get_shadow_color);
    ClassDB::add_property("shadow_size",   &StyleBoxFlat::set_shadow_size,   &StyleBoxFlat::get_shadow_size);
    ClassDB::add_property("shadow_offset", &StyleBoxFlat::set_shadow_offset, &StyleBoxFlat::get_shadow_offset);

    ClassDB::add_property_group<StyleBoxFlat>("Expand Margins");
    ClassDB::add_property("expand_margin_left",   &StyleBoxFlat::set_expand_margin_left,   &StyleBoxFlat::get_expand_margin_left);
    ClassDB::add_property("expand_margin_top",    &StyleBoxFlat::set_expand_margin_top,    &StyleBoxFlat::get_expand_margin_top);
    ClassDB::add_property("expand_margin_right",  &StyleBoxFlat::set_expand_margin_right,  &StyleBoxFlat::get_expand_margin_right);
    ClassDB::add_property("expand_margin_bottom", &StyleBoxFlat::set_expand_margin_bottom, &StyleBoxFlat::get_expand_margin_bottom);
}

/*stylebox linea*/

void StyleBoxLine::draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate) const {
    if (!p_geometry || thickness <= 0.0f || p_rect.size.x <= 0.0f || p_rect.size.y <= 0.0f) return;

    Rect2 line_rect = vertical
        ? Rect2(
            p_rect.position.x + (p_rect.size.x - thickness) * 0.5f,
            p_rect.position.y - grow_begin,
            thickness,
            std::max(0.0f, p_rect.size.y + grow_begin + grow_end)
        )
        : Rect2(
            p_rect.position.x - grow_begin,
            p_rect.position.y + (p_rect.size.y - thickness) * 0.5f,
            std::max(0.0f, p_rect.size.x + grow_begin + grow_end),
            thickness
        );

    if (line_rect.size.x > 0.0f && line_rect.size.y > 0.0f) {
        p_geometry->draw_rect(line_rect, color * p_modulate, true);
    }
}

void StyleBoxLine::_bind_methods() {
    ClassDB::add_property_group<StyleBoxLine>("StyleBoxLine");
    ClassDB::add_property("color",      &StyleBoxLine::set_color,      &StyleBoxLine::get_color);
    ClassDB::add_property("thickness",  &StyleBoxLine::set_thickness,  &StyleBoxLine::get_thickness);
    ClassDB::add_property("grow_begin", &StyleBoxLine::set_grow_begin, &StyleBoxLine::get_grow_begin);
    ClassDB::add_property("grow_end",   &StyleBoxLine::set_grow_end,   &StyleBoxLine::get_grow_end);
    ClassDB::add_property("vertical",   &StyleBoxLine::set_vertical,   &StyleBoxLine::is_vertical);
}

/*stylebox textura*/

void StyleBoxTexture::draw(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_modulate) const {
    if (!p_geometry || !texture.is_valid() || !texture->is_valid()) return;
    if (p_rect.size.x <= 0.0f || p_rect.size.y <= 0.0f) return;

    Rect2 dst(
        p_rect.position.x - expand_margin_left,
        p_rect.position.y - expand_margin_top,
        p_rect.size.x + expand_margin_left + expand_margin_right,
        p_rect.size.y + expand_margin_top + expand_margin_bottom
    );
    if (dst.size.x <= 0.0f || dst.size.y <= 0.0f) return;

    float tex_w = static_cast<float>(texture->get_width());
    float tex_h = static_cast<float>(texture->get_height());
    if (tex_w <= 0.0f || tex_h <= 0.0f) return;

    float u0 = 0.0f, v0 = 0.0f, u1 = 1.0f, v1 = 1.0f;
    float src_w = tex_w;
    float src_h = tex_h;

    // resuelve coordenadas uv desde atlastexture o desde region_rect local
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

    // ruta rapida cuando no hay margenes 9-slice definidos
    if (texture_margin_left <= 0.0f && texture_margin_top <= 0.0f &&
        texture_margin_right <= 0.0f && texture_margin_bottom <= 0.0f) {
        emit_quad(dst.position.x, dst.position.y, dst.size.x, dst.size.y, u0, v0, u1, v1);
        return;
    }

    // normaliza margenes fuente para evitar solapamiento si exceden la textura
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

    // reduce proporcionalmente las esquinas en pantalla si el rectangulo destino es menor que los margenes
    float dml = ml, dmr = mr, dmt = mt, dmb = mb;
    if (dml + dmr > dst.size.x) {
        float s = dst.size.x / (dml + dmr);
        dml *= s; dmr *= s;
    }
    if (dmt + dmb > dst.size.y) {
        float s = dst.size.y / (dmt + dmb);
        dmt *= s; dmb *= s;
    }

    // subdivision de coordenadas uv y posiciones en pantalla para la malla 3x3
    const float u_scale = (u1 - u0) / src_w;
    const float v_scale = (v1 - v0) / src_h;
    const float u_left  = u0 + ml * u_scale;
    const float u_right = u1 - mr * u_scale;
    const float v_top   = v0 + mt * v_scale;
    const float v_bot   = v1 - mb * v_scale;

    const float x0 = dst.position.x;
    const float x1 = x0 + dml;
    const float x2 = x0 + dst.size.x - dmr;
    const float x3 = x0 + dst.size.x;

    const float y0 = dst.position.y;
    const float y1 = y0 + dmt;
    const float y2 = y0 + dst.size.y - dmb;
    const float y3 = y0 + dst.size.y;

    const float mid_src_w = std::max(1.0f, src_w - ml - mr);
    const float mid_src_h = std::max(1.0f, src_h - mt - mb);

    // emite una celda de la malla 3x3 aplicando stretch, tile o tilefit por eje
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

    // esquinas fijas sin estiramiento
    emit_quad(x0, y0, x1 - x0, y1 - y0, u0,      v0,    u_left, v_top);
    emit_quad(x2, y0, x3 - x2, y1 - y0, u_right, v0,    u1,     v_top);
    emit_quad(x0, y2, x1 - x0, y3 - y2, u0,      v_bot, u_left, v1);
    emit_quad(x2, y2, x3 - x2, y3 - y2, u_right, v_bot, u1,     v1);

    // bordes con escalado o repeticion en su eje correspondiente
    emit_patch(x1, y0, x2 - x1, y1 - y0, u_left,  v0,    u_right, v_top, mid_src_w, mt,        axis_stretch_horizontal, AxisStretchMode::Stretch);
    emit_patch(x1, y2, x2 - x1, y3 - y2, u_left,  v_bot, u_right, v1,    mid_src_w, mb,        axis_stretch_horizontal, AxisStretchMode::Stretch);
    emit_patch(x0, y1, x1 - x0, y2 - y1, u0,      v_top, u_left,  v_bot, ml,        mid_src_h, AxisStretchMode::Stretch, axis_stretch_vertical);
    emit_patch(x2, y1, x3 - x2, y2 - y1, u_right, v_top, u1,      v_bot, mr,        mid_src_h, AxisStretchMode::Stretch, axis_stretch_vertical);

    // region central opcional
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

    ClassDB::add_property_group<StyleBoxTexture>("Expand Margins");
    ClassDB::add_property("expand_margin_left",   &StyleBoxTexture::set_expand_margin_left,   &StyleBoxTexture::get_expand_margin_left);
    ClassDB::add_property("expand_margin_top",    &StyleBoxTexture::set_expand_margin_top,    &StyleBoxTexture::get_expand_margin_top);
    ClassDB::add_property("expand_margin_right",  &StyleBoxTexture::set_expand_margin_right,  &StyleBoxTexture::get_expand_margin_right);
    ClassDB::add_property("expand_margin_bottom", &StyleBoxTexture::set_expand_margin_bottom, &StyleBoxTexture::get_expand_margin_bottom);

    ClassDB::add_property_group<StyleBoxTexture>("Axis Stretch");
    ClassDB::add_property("axis_stretch_horizontal", &StyleBoxTexture::set_axis_stretch_horizontal, &StyleBoxTexture::get_axis_stretch_horizontal, PropertyHint::Enum, "AxisStretchMode");
    ClassDB::add_property("axis_stretch_vertical",   &StyleBoxTexture::set_axis_stretch_vertical,   &StyleBoxTexture::get_axis_stretch_vertical,   PropertyHint::Enum, "AxisStretchMode");

    ClassDB::bind_enum_constant<StyleBoxTexture>("AxisStretchMode", "Stretch", AxisStretchMode::Stretch);
    ClassDB::bind_enum_constant<StyleBoxTexture>("AxisStretchMode", "Tile",    AxisStretchMode::Tile);
    ClassDB::bind_enum_constant<StyleBoxTexture>("AxisStretchMode", "TileFit", AxisStretchMode::TileFit);
}