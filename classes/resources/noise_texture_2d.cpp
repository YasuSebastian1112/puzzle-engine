// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/resources/noise_texture_2d.h"
#include "core/class_db.h"
#include <algorithm>
#include <cmath>
#include <vector>

NoiseTexture2D::NoiseTexture2D() {
    update();
}

void NoiseTexture2D::set_width(int p_width) {
    tex_width = std::max(1, p_width);
    update();
}

void NoiseTexture2D::set_height(int p_height) {
    tex_height = std::max(1, p_height);
    update();
}

void NoiseTexture2D::set_seed(int p_seed) {
    seed = p_seed;
    update();
}

void NoiseTexture2D::set_frequency(float p_freq) {
    frequency = std::max(0.0001f, p_freq);
    update();
}

void NoiseTexture2D::set_octaves(int p_octaves) {
    octaves = std::clamp(p_octaves, 1, 8);
    update();
}

float NoiseTexture2D::_hash(int x, int y) const {
    uint32_t h = static_cast<uint32_t>(x) * 374761393u
               + static_cast<uint32_t>(y) * 668265263u
               + static_cast<uint32_t>(seed) * 1442695041u;
    h = (h ^ (h >> 13u)) * 1274126177u;
    h = h ^ (h >> 16u);
    return static_cast<float>(h & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
}

float NoiseTexture2D::_value_noise(float x, float y) const {
    int xi = static_cast<int>(std::floor(x));
    int yi = static_cast<int>(std::floor(y));
    float xf = x - static_cast<float>(xi);
    float yf = y - static_cast<float>(yi);

    // Suavizado hermite (smoothstep)
    float u = xf * xf * (3.0f - 2.0f * xf);
    float v = yf * yf * (3.0f - 2.0f * yf);

    float a = _hash(xi,     yi);
    float b = _hash(xi + 1, yi);
    float c = _hash(xi,     yi + 1);
    float d = _hash(xi + 1, yi + 1);

    float x1 = a + (b - a) * u;
    float x2 = c + (d - c) * u;
    return x1 + (x2 - x1) * v;
}

float NoiseTexture2D::_fbm(float x, float y) const {
    float total = 0.0f;
    float amplitude = 0.5f;
    float freq = frequency;
    float max_amp = 0.0f;

    for (int i = 0; i < octaves; ++i) {
        total += _value_noise(x * freq, y * freq) * amplitude;
        max_amp += amplitude;
        amplitude *= 0.5f;
        freq *= 2.0f;
    }

    return (max_amp > 0.0f) ? (total / max_amp) : 0.0f;
}

void NoiseTexture2D::update() {
    std::vector<uint8_t> pixels(static_cast<size_t>(tex_width) * tex_height * 4);

    for (int y = 0; y < tex_height; ++y) {
        for (int x = 0; x < tex_width; ++x) {
            float n = std::clamp(_fbm(static_cast<float>(x), static_cast<float>(y)), 0.0f, 1.0f);
            uint8_t val = static_cast<uint8_t>(n * 255.0f);

            size_t idx = (static_cast<size_t>(y) * tex_width + x) * 4;
            pixels[idx + 0] = val;
            pixels[idx + 1] = val;
            pixels[idx + 2] = val;
            pixels[idx + 3] = 255;
        }
    }

    create_from_rgba8(tex_width, tex_height, pixels.data(), true);
}

void NoiseTexture2D::_bind_methods() {
    ClassDB::add_property("seed", &NoiseTexture2D::set_seed, &NoiseTexture2D::get_seed);
    ClassDB::add_property("frequency", &NoiseTexture2D::set_frequency, &NoiseTexture2D::get_frequency);
    ClassDB::add_property("octaves", &NoiseTexture2D::set_octaves, &NoiseTexture2D::get_octaves);
}