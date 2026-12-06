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

GradientTexture2D::GradientTexture2D() {
    stops.push_back({ 0.0f, Color(0.0f, 0.0f, 0.0f, 1.0f) });
    stops.push_back({ 1.0f, Color(1.0f, 1.0f, 1.0f, 1.0f) });
    update();
}

void GradientTexture2D::set_width(int p_width) {
    tex_width = std::max(1, p_width);
    update();
}

void GradientTexture2D::set_height(int p_height) {
    tex_height = std::max(1, p_height);
    update();
}

void GradientTexture2D::set_fill(Fill p_fill) {
    fill = p_fill;
    update();
}

void GradientTexture2D::set_fill_from(const Vector2& p_from) {
    fill_from = p_from;
    update();
}

void GradientTexture2D::set_fill_to(const Vector2& p_to) {
    fill_to = p_to;
    update();
}

void GradientTexture2D::clear_points() {
    stops.clear();
}

void GradientTexture2D::add_point(float p_offset, const Color& p_color) {
    stops.push_back({ std::clamp(p_offset, 0.0f, 1.0f), p_color });
    std::sort(stops.begin(), stops.end(), [](const ColorStop& a, const ColorStop& b) {
        return a.offset < b.offset;
    });
    update();
}

Color GradientTexture2D::sample(float p_offset) const {
    if (stops.empty()) return Color(0.0f, 0.0f, 0.0f, 1.0f);
    if (stops.size() == 1 || p_offset <= stops.front().offset) return stops.front().color;
    if (p_offset >= stops.back().offset) return stops.back().color;

    for (size_t i = 0; i + 1 < stops.size(); ++i) {
        const auto& a = stops[i];
        const auto& b = stops[i + 1];
        if (p_offset >= a.offset && p_offset <= b.offset) {
            float span = b.offset - a.offset;
            float t = (span > 0.00001f) ? ((p_offset - a.offset) / span) : 0.0f;
            return Color(
                a.color.r + (b.color.r - a.color.r) * t,
                a.color.g + (b.color.g - a.color.g) * t,
                a.color.b + (b.color.b - a.color.b) * t,
                a.color.a + (b.color.a - a.color.a) * t
            );
        }
    }
    return stops.back().color;
}

void GradientTexture2D::update() {
    std::vector<uint8_t> pixels(static_cast<size_t>(tex_width) * tex_height * 4);
    Vector2 dir = fill_to - fill_from;
    float dir_len_sq = dir.length_squared();
    float dir_len = std::sqrt(dir_len_sq);

    for (int y = 0; y < tex_height; ++y) {
        float v = (tex_height > 1) ? static_cast<float>(y) / (tex_height - 1) : 0.0f;
        for (int x = 0; x < tex_width; ++x) {
            float u = (tex_width > 1) ? static_cast<float>(x) / (tex_width - 1) : 0.0f;
            Vector2 p(u, v);

            float t = 0.0f;
            if (fill == Fill::Linear) {
                if (dir_len_sq > 0.00001f) {
                    Vector2 rel = p - fill_from;
                    t = (rel.x * dir.x + rel.y * dir.y) / dir_len_sq;
                }
            } else {
                if (dir_len > 0.00001f) {
                    t = (p - fill_from).length() / dir_len;
                }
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
}

void GradientTexture2D::_bind_methods() {
    ClassDB::add_property("fill_from", &GradientTexture2D::set_fill_from, &GradientTexture2D::get_fill_from);
    ClassDB::add_property("fill_to", &GradientTexture2D::set_fill_to, &GradientTexture2D::get_fill_to);
}