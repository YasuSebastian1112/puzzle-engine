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

/*ciclo de vida*/

NoiseTexture2D::NoiseTexture2D() {
    dirty = true;
}

/*configuracion*/

void NoiseTexture2D::set_width(int p_width) {
    int clamped = std::max(1, p_width);
    if (tex_width == clamped) return;
    tex_width = clamped;
    dirty = true;
}

void NoiseTexture2D::set_height(int p_height) {
    int clamped = std::max(1, p_height);
    if (tex_height == clamped) return;
    tex_height = clamped;
    dirty = true;
}

void NoiseTexture2D::set_seed(int p_seed) {
    if (seed == p_seed) return;
    seed = p_seed;
    dirty = true;
}

void NoiseTexture2D::set_frequency(float p_freq) {
    float clamped = std::max(0.0001f, p_freq);
    if (frequency == clamped) return;
    frequency = clamped;
    dirty = true;
}

void NoiseTexture2D::set_octaves(int p_octaves) {
    int clamped = std::clamp(p_octaves, 1, 8);
    if (octaves == clamped) return;
    octaves = clamped;
    dirty = true;
}

/*sintesis de ruido*/

float NoiseTexture2D::_hash(int p_x, int p_y) const {
    // Mezcla determinista de enteros para obtener ruido pseudoaleatorio uniforme [0, 1]
    uint32_t h = static_cast<uint32_t>(p_x) * 374761393u
               + static_cast<uint32_t>(p_y) * 668265263u
               + static_cast<uint32_t>(seed) * 1442695041u;
    h = (h ^ (h >> 13u)) * 1274126177u;
    h = h ^ (h >> 16u);
    return static_cast<float>(h & 0x00FFFFFFu) / static_cast<float>(0x01000000u);
}

float NoiseTexture2D::_value_noise(float p_x, float p_y) const {
    int xi = static_cast<int>(std::floor(p_x));
    int yi = static_cast<int>(std::floor(p_y));
    float xf = p_x - static_cast<float>(xi);
    float yf = p_y - static_cast<float>(yi);

    // Interpolacion bilineal suavizada mediante polinomio de Hermite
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

float NoiseTexture2D::_fbm(float p_x, float p_y, float p_inv_max_amp) const {
    // Movimiento browniano fraccional acumulando octavas con persistencia 0.5 y lacunaridad 2.0
    float total = 0.0f;
    float amplitude = 0.5f;
    float freq = frequency;

    for (int i = 0; i < octaves; ++i) {
        total += _value_noise(p_x * freq, p_y * freq) * amplitude;
        amplitude *= 0.5f;
        freq *= 2.0f;
    }

    return total * p_inv_max_amp;
}

/*generacion y consultas*/

void NoiseTexture2D::_ensure_updated() const {
    if (dirty) {
        const_cast<NoiseTexture2D*>(this)->update();
    }
}

uint32_t NoiseTexture2D::get_rid() const {
    _ensure_updated();
    return Texture2D::get_rid();
}

bool NoiseTexture2D::is_valid() const {
    _ensure_updated();
    return Texture2D::is_valid();
}

void NoiseTexture2D::update() {
    std::vector<uint8_t> pixels(static_cast<size_t>(tex_width) * tex_height * 4);

    // Precalcula la amplitud maxima de la serie geometrica de octavas una sola vez
    float max_amp = 1.0f - std::pow(0.5f, static_cast<float>(octaves));
    float inv_max_amp = (max_amp > 0.0f) ? (1.0f / max_amp) : 0.0f;

    for (int y = 0; y < tex_height; ++y) {
        for (int x = 0; x < tex_width; ++x) {
            float n = std::clamp(_fbm(static_cast<float>(x), static_cast<float>(y), inv_max_amp), 0.0f, 1.0f);
            uint8_t val = static_cast<uint8_t>(n * 255.0f);

            size_t idx = (static_cast<size_t>(y) * tex_width + x) * 4;
            pixels[idx + 0] = val;
            pixels[idx + 1] = val;
            pixels[idx + 2] = val;
            pixels[idx + 3] = 255;
        }
    }

    create_from_rgba8(tex_width, tex_height, pixels.data(), true);
    dirty = false;
}

/*registro de clase*/

/*registro de clase*/

void NoiseTexture2D::_bind_methods() {
    ClassDB::add_property_group<NoiseTexture2D>("NoiseTexture2D");
    ClassDB::add_property("width",     &NoiseTexture2D::set_width,     &NoiseTexture2D::get_width);
    ClassDB::add_property("height",    &NoiseTexture2D::set_height,    &NoiseTexture2D::get_height);
    ClassDB::add_property("seed",      &NoiseTexture2D::set_seed,      &NoiseTexture2D::get_seed);
    ClassDB::add_property("frequency", &NoiseTexture2D::set_frequency, &NoiseTexture2D::get_frequency);
    ClassDB::add_property("octaves",   &NoiseTexture2D::set_octaves,   &NoiseTexture2D::get_octaves);

    ClassDB::bind_method("update", &NoiseTexture2D::update, "Texture");
}