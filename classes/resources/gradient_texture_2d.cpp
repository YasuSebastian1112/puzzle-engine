// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/resources/gradient_texture_2d.h"
#include "core/class_db.h"
#include <algorithm>
#include <cmath>

/*ciclo de vida*/

GradientTexture2D::GradientTexture2D() {
    stops.push_back({ 0.0f, Color(0.0f, 0.0f, 0.0f, 1.0f) });
    stops.push_back({ 1.0f, Color(1.0f, 1.0f, 1.0f, 1.0f) });
    dirty = true;
}

/*configuracion*/

void GradientTexture2D::set_width(int p_width) {
    int clamped = std::max(1, p_width);
    if (tex_width == clamped) return;
    tex_width = clamped;
    dirty = true;
}

void GradientTexture2D::set_height(int p_height) {
    int clamped = std::max(1, p_height);
    if (tex_height == clamped) return;
    tex_height = clamped;
    dirty = true;
}

void GradientTexture2D::set_fill(Fill p_fill) {
    if (fill == p_fill) return;
    fill = p_fill;
    dirty = true;
}

void GradientTexture2D::set_fill_from(const Vector2& p_from) {
    if (fill_from == p_from) return;
    fill_from = p_from;
    dirty = true;
}

void GradientTexture2D::set_fill_to(const Vector2& p_to) {
    if (fill_to == p_to) return;
    fill_to = p_to;
    dirty = true;
}

/*paradas y muestreo*/

void GradientTexture2D::clear_points() {
    stops.clear();
    dirty = true;
}

void GradientTexture2D::add_point(float p_offset, const Color& p_color) {
    stops.push_back({ std::clamp(p_offset, 0.0f, 1.0f), p_color });
    std::sort(stops.begin(), stops.end(), [](const ColorStop& a, const ColorStop& b) {
        return a.offset < b.offset;
    });
    dirty = true;
}

Color GradientTexture2D::sample(float p_offset) const {
    if (stops.empty()) return Color(0.0f, 0.0f, 0.0f, 1.0f);
    if (stops.size() == 1 || p_offset <= stops.front().offset) return stops.front().color;
    if (p_offset >= stops.back().offset) return stops.back().color;

    // Localiza el par de paradas adyacentes que acotan p_offset e interpola linealmente
    for (size_t i = 0; i + 1 < stops.size(); ++i) {
        const auto& a = stops[i];
        const auto& b = stops[i + 1];
        if (p_offset >= a.offset && p_offset <= b.offset) {
            float span = b.offset - a.offset;
            float t = (span > 0.00001f) ? ((p_offset - a.offset) / span) : 0.0f;
            return a.color.lerp(b.color, t);
        }
    }
    return stops.back().color;
}

/*generacion y consultas*/

void GradientTexture2D::_ensure_updated() const {
    if (dirty) {
        const_cast<GradientTexture2D*>(this)->update();
    }
}

uint32_t GradientTexture2D::get_rid() const {
    _ensure_updated();
    return Texture2D::get_rid();
}

bool GradientTexture2D::is_valid() const {
    _ensure_updated();
    return Texture2D::is_valid();
}

void GradientTexture2D::update() {
    std::vector<uint8_t> pixels(static_cast<size_t>(tex_width) * tex_height * 4);
    Vector2 dir = fill_to - fill_from;
    float dir_len_sq = dir.length_squared();
    float inv_dir_len_sq = (dir_len_sq > 0.00001f) ? (1.0f / dir_len_sq) : 0.0f;
    float inv_dir_len = (dir_len_sq > 0.00001f) ? (1.0f / std::sqrt(dir_len_sq)) : 0.0f;

    float inv_w = (tex_width > 1) ? (1.0f / static_cast<float>(tex_width - 1)) : 0.0f;
    float inv_h = (tex_height > 1) ? (1.0f / static_cast<float>(tex_height - 1)) : 0.0f;

    for (int y = 0; y < tex_height; ++y) {
        float v = static_cast<float>(y) * inv_h;
        for (int x = 0; x < tex_width; ++x) {
            float u = static_cast<float>(x) * inv_w;
            Vector2 rel(u - fill_from.x, v - fill_from.y);

            float t = 0.0f;
            // Proyeccion escalar para gradiente lineal o distancia euclidiana para radial
            if (fill == Fill::Linear) {
                t = (rel.x * dir.x + rel.y * dir.y) * inv_dir_len_sq;
            } else {
                t = rel.length() * inv_dir_len;
            }

            Color c = sample(std::clamp(t, 0.0f, 1.0f));
            size_t idx = (static_cast<size_t>(y) * tex_width + x) * 4;
            pixels[idx + 0] = static_cast<uint8_t>(std::clamp(c.r, 0.0f, 1.0f) * 255.0f);
            pixels[idx + 1] = static_cast<uint8_t>(std::clamp(c.g, 0.0f, 1.0f) * 255.0f);
            pixels[idx + 2] = static_cast<uint8_t>(std::clamp(c.b, 0.0f, 1.0f) * 255.0f);
            pixels[idx + 3] = static_cast<uint8_t>(std::clamp(c.a, 0.0f, 1.0f) * 255.0f);
        }
    }

    create_from_rgba8(tex_width, tex_height, pixels.data(), true);
    dirty = false;
}

/*registro de clase*/

/*registro de clase*/

void GradientTexture2D::_bind_methods() {
    ClassDB::add_property_group<GradientTexture2D>("GradientTexture2D");
    ClassDB::add_property("width",     &GradientTexture2D::set_width,     &GradientTexture2D::get_width);
    ClassDB::add_property("height",    &GradientTexture2D::set_height,    &GradientTexture2D::get_height);
    ClassDB::add_property("fill",      &GradientTexture2D::set_fill,      &GradientTexture2D::get_fill, PropertyHint::Enum, "Fill");
    ClassDB::add_property("fill_from", &GradientTexture2D::set_fill_from, &GradientTexture2D::get_fill_from);
    ClassDB::add_property("fill_to",   &GradientTexture2D::set_fill_to,   &GradientTexture2D::get_fill_to);

    ClassDB::bind_method("update",       &GradientTexture2D::update,       "Texture");
    ClassDB::bind_method("clear_points", &GradientTexture2D::clear_points, "Gradient");

    ClassDB::bind_enum_constant<GradientTexture2D>("Fill", "Linear", Fill::Linear);
    ClassDB::bind_enum_constant<GradientTexture2D>("Fill", "Radial", Fill::Radial);
}