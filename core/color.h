// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#pragma once

#include <cstdint>
#include <cmath>
#include <string_view>

/*color*/

// Representacion RGBA en punto flotante normalizado [0.0, 1.0]
struct Color {
    float r = 1.0f;
    float g = 1.0f;
    float b = 1.0f;
    float a = 1.0f;

    /*constructores*/
    constexpr Color() = default;

    constexpr Color(float p_r, float p_g, float p_b, float p_a = 1.0f)
        : r(p_r), g(p_g), b(p_b), a(p_a) {}

    constexpr Color(uint8_t p_r, uint8_t p_g, uint8_t p_b, uint8_t p_a = 255)
        : r(static_cast<float>(p_r) / 255.0f),
          g(static_cast<float>(p_g) / 255.0f),
          b(static_cast<float>(p_b) / 255.0f),
          a(static_cast<float>(p_a) / 255.0f) {}

    explicit constexpr Color(uint32_t p_rgba)
        : r(static_cast<float>((p_rgba >> 24) & 0xFF) / 255.0f),
          g(static_cast<float>((p_rgba >> 16) & 0xFF) / 255.0f),
          b(static_cast<float>((p_rgba >> 8)  & 0xFF) / 255.0f),
          a(static_cast<float>(p_rgba & 0xFF) / 255.0f) {}

    /*fabricas de color*/

    static constexpr Color from_rgba8(uint8_t p_r, uint8_t p_g, uint8_t p_b, uint8_t p_a = 255) {
        return Color(p_r, p_g, p_b, p_a);
    }

    static constexpr Color from_rgb24(uint32_t p_rgb, float p_a = 1.0f) {
        return Color(
            static_cast<float>((p_rgb >> 16) & 0xFF) / 255.0f,
            static_cast<float>((p_rgb >> 8)  & 0xFF) / 255.0f,
            static_cast<float>(p_rgb & 0xFF) / 255.0f,
            p_a
        );
    }

    // Construye un color desde cadena hexadecimal (#RGB, #RGBA, #RRGGBB o #RRGGBBAA)
    static Color from_hex(std::string_view p_hex) {
        if (!p_hex.empty() && p_hex[0] == '#') {
            p_hex.remove_prefix(1);
        }

        auto hex_val = [](char c) -> uint32_t {
            if (c >= '0' && c <= '9') return static_cast<uint32_t>(c - '0');
            if (c >= 'a' && c <= 'f') return static_cast<uint32_t>(c - 'a' + 10);
            if (c >= 'A' && c <= 'F') return static_cast<uint32_t>(c - 'A' + 10);
            return 0;
        };

        // Formato corto de 3 o 4 digitos (#RGB / #RGBA)
        if (p_hex.size() == 3 || p_hex.size() == 4) {
            uint8_t cr = static_cast<uint8_t>(hex_val(p_hex[0]) * 17);
            uint8_t cg = static_cast<uint8_t>(hex_val(p_hex[1]) * 17);
            uint8_t cb = static_cast<uint8_t>(hex_val(p_hex[2]) * 17);
            uint8_t ca = (p_hex.size() == 4) ? static_cast<uint8_t>(hex_val(p_hex[3]) * 17) : 255;
            return Color(cr, cg, cb, ca);
        }

        // Formato estandar de 6 u 8 digitos (#RRGGBB / #RRGGBBAA)
        if (p_hex.size() == 6 || p_hex.size() == 8) {
            uint8_t cr = static_cast<uint8_t>((hex_val(p_hex[0]) << 4) | hex_val(p_hex[1]));
            uint8_t cg = static_cast<uint8_t>((hex_val(p_hex[2]) << 4) | hex_val(p_hex[3]));
            uint8_t cb = static_cast<uint8_t>((hex_val(p_hex[4]) << 4) | hex_val(p_hex[5]));
            uint8_t ca = (p_hex.size() == 8)
                ? static_cast<uint8_t>((hex_val(p_hex[6]) << 4) | hex_val(p_hex[7]))
                : 255;
            return Color(cr, cg, cb, ca);
        }

        return Color(1.0f, 1.0f, 1.0f, 1.0f);
    }

    // Conversion desde espacio HSV (matiz [0..1], saturacion [0..1], valor [0..1])
    static Color from_hsv(float p_h, float p_s, float p_v, float p_a = 1.0f) {
        if (p_s <= 0.0f) {
            return Color(p_v, p_v, p_v, p_a);
        }

        float h = std::fmod(p_h, 1.0f);
        if (h < 0.0f) h += 1.0f;
        h *= 6.0f;

        int sector = static_cast<int>(std::floor(h));
        float f = h - static_cast<float>(sector);
        float p = p_v * (1.0f - p_s);
        float q = p_v * (1.0f - p_s * f);
        float t = p_v * (1.0f - p_s * (1.0f - f));

        switch (sector % 6) {
            case 0: return Color(p_v, t, p, p_a);
            case 1: return Color(q, p_v, p, p_a);
            case 2: return Color(p, p_v, t, p_a);
            case 3: return Color(p, q, p_v, p_a);
            case 4: return Color(t, p, p_v, p_a);
            default: return Color(p_v, p, q, p_a);
        }
    }

    // Conversion desde espacio HSL (matiz [0..1], saturacion [0..1], luminosidad [0..1])
    static Color from_hsl(float p_h, float p_s, float p_l, float p_a = 1.0f) {
        if (p_s <= 0.0f) {
            return Color(p_l, p_l, p_l, p_a);
        }

        float c = (1.0f - std::abs(2.0f * p_l - 1.0f)) * p_s;
        float h = std::fmod(p_h, 1.0f);
        if (h < 0.0f) h += 1.0f;
        float h6 = h * 6.0f;
        float x = c * (1.0f - std::abs(std::fmod(h6, 2.0f) - 1.0f));
        float m = p_l - c * 0.5f;

        int sector = static_cast<int>(std::floor(h6)) % 6;
        switch (sector) {
            case 0: return Color(c + m, x + m, m, p_a);
            case 1: return Color(x + m, c + m, m, p_a);
            case 2: return Color(m, c + m, x + m, p_a);
            case 3: return Color(m, x + m, c + m, p_a);
            case 4: return Color(x + m, m, c + m, p_a);
            default: return Color(c + m, m, x + m, p_a);
        }
    }

    /*conversion y empaquetado*/

    uint32_t to_rgba32() const {
        auto to_u8 = [](float v) -> uint32_t {
            float c = (v < 0.0f) ? 0.0f : ((v > 1.0f) ? 1.0f : v);
            return static_cast<uint32_t>(std::round(c * 255.0f));
        };
        return (to_u8(r) << 24) | (to_u8(g) << 16) | (to_u8(b) << 8) | to_u8(a);
    }

    uint32_t to_abgr32() const {
        auto to_u8 = [](float v) -> uint32_t {
            float c = (v < 0.0f) ? 0.0f : ((v > 1.0f) ? 1.0f : v);
            return static_cast<uint32_t>(std::round(c * 255.0f));
        };
        return (to_u8(a) << 24) | (to_u8(b) << 16) | (to_u8(g) << 8) | to_u8(r);
    }

    /*operaciones de color*/

    Color clamped() const {
        auto c = [](float v) { return (v < 0.0f) ? 0.0f : ((v > 1.0f) ? 1.0f : v); };
        return Color(c(r), c(g), c(b), c(a));
    }

    Color lerp(const Color& p_to, float p_weight) const {
        return Color(
            r + (p_to.r - r) * p_weight,
            g + (p_to.g - g) * p_weight,
            b + (p_to.b - b) * p_weight,
            a + (p_to.a - a) * p_weight
        );
    }

    Color inverted() const {
        return Color(1.0f - r, 1.0f - g, 1.0f - b, a);
    }

    Color darkened(float p_amount) const {
        float f = 1.0f - p_amount;
        return Color(r * f, g * f, b * f, a);
    }

    Color lightened(float p_amount) const {
        return Color(
            r + (1.0f - r) * p_amount,
            g + (1.0f - g) * p_amount,
            b + (1.0f - b) * p_amount,
            a
        );
    }

    // Mezcla alfa Porter-Duff (p_over sobre el color actual)
    Color blend(const Color& p_over) const {
        float sa = 1.0f - p_over.a;
        float out_a = a * sa + p_over.a;
        if (out_a <= 0.0f) return Color(0.0f, 0.0f, 0.0f, 0.0f);

        return Color(
            (r * a * sa + p_over.r * p_over.a) / out_a,
            (g * a * sa + p_over.g * p_over.a) / out_a,
            (b * a * sa + p_over.b * p_over.a) / out_a,
            out_a
        );
    }

    float get_luminance() const {
        return 0.2126f * r + 0.7152f * g + 0.0722f * b;
    }

    bool is_equal_approx(const Color& p_other, float p_eps = 0.0001f) const {
        return std::abs(r - p_other.r) <= p_eps &&
               std::abs(g - p_other.g) <= p_eps &&
               std::abs(b - p_other.b) <= p_eps &&
               std::abs(a - p_other.a) <= p_eps;
    }

    /*constantes*/
    static constexpr Color white()       { return Color(1.0f, 1.0f, 1.0f, 1.0f); }
    static constexpr Color black()       { return Color(0.0f, 0.0f, 0.0f, 1.0f); }
    static constexpr Color transparent() { return Color(0.0f, 0.0f, 0.0f, 0.0f); }
    static constexpr Color red()         { return Color(1.0f, 0.0f, 0.0f, 1.0f); }
    static constexpr Color green()       { return Color(0.0f, 1.0f, 0.0f, 1.0f); }
    static constexpr Color blue()        { return Color(0.0f, 0.0f, 1.0f, 1.0f); }

    /*operadores*/
    constexpr Color operator*(float p_scalar) const {
        return Color(r * p_scalar, g * p_scalar, b * p_scalar, a * p_scalar);
    }

    Color& operator*=(float p_scalar) {
        r *= p_scalar; g *= p_scalar; b *= p_scalar; a *= p_scalar;
        return *this;
    }

    Color operator/(float p_scalar) const {
        float inv = 1.0f / p_scalar;
        return Color(r * inv, g * inv, b * inv, a * inv);
    }

    Color& operator/=(float p_scalar) {
        float inv = 1.0f / p_scalar;
        r *= inv; g *= inv; b *= inv; a *= inv;
        return *this;
    }

    constexpr Color operator*(const Color& p_o) const {
        return Color(r * p_o.r, g * p_o.g, b * p_o.b, a * p_o.a);
    }

    Color& operator*=(const Color& p_o) {
        r *= p_o.r; g *= p_o.g; b *= p_o.b; a *= p_o.a;
        return *this;
    }

    constexpr Color operator+(const Color& p_o) const {
        return Color(r + p_o.r, g + p_o.g, b + p_o.b, a + p_o.a);
    }

    Color& operator+=(const Color& p_o) {
        r += p_o.r; g += p_o.g; b += p_o.b; a += p_o.a;
        return *this;
    }

    constexpr Color operator-(const Color& p_o) const {
        return Color(r - p_o.r, g - p_o.g, b - p_o.b, a - p_o.a);
    }

    Color& operator-=(const Color& p_o) {
        r -= p_o.r; g -= p_o.g; b -= p_o.b; a -= p_o.a;
        return *this;
    }

    constexpr bool operator==(const Color& p_o) const {
        return r == p_o.r && g == p_o.g && b == p_o.b && a == p_o.a;
    }

    constexpr bool operator!=(const Color& p_o) const {
        return !(*this == p_o);
    }
};

constexpr inline Color operator*(float p_scalar, const Color& p_c) {
    return p_c * p_scalar;
}