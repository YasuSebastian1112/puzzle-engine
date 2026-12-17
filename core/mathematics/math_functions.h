// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#pragma once

#include <cmath>
#include <cstdint>
#include "core/core.h"
#include "math_definitions.h"

class Math {
public:
    Math() = delete;

    /*trigonometria*/
    static inline double sin(double p_x) noexcept { return std::sin(p_x); }
    static inline double cos(double p_x) noexcept { return std::cos(p_x); }
    static inline double tan(double p_x) noexcept { return std::tan(p_x); }

    static inline double asin(double p_x) noexcept { return std::asin(p_x); }
    static inline double acos(double p_x) noexcept { return std::acos(p_x); }
    static inline double atan(double p_x) noexcept { return std::atan(p_x); }
    static inline double atan2(double p_y, double p_x) noexcept { return std::atan2(p_y, p_x); }

    /*hiperbolicas*/
    static inline double sinh(double p_x) noexcept { return std::sinh(p_x); }
    static inline double cosh(double p_x) noexcept { return std::cosh(p_x); }
    static inline double tanh(double p_x) noexcept { return std::tanh(p_x); }

    static inline double asinh(double p_x) noexcept { return std::asinh(p_x); }
    static inline double acosh(double p_x) noexcept { return std::acosh(p_x); }
    static inline double atanh(double p_x) noexcept { return std::atanh(p_x); }

    /*conversiones*/
    static inline constexpr double deg_to_rad(double p_deg) noexcept { return p_deg * MathDefs::DEG_TO_RAD; }
    static inline constexpr double rad_to_deg(double p_rad) noexcept { return p_rad * MathDefs::RAD_TO_DEG; }

    /*operaciones basicas*/
    static inline double sqrt(double p_x) noexcept { return std::sqrt(p_x); }
    static inline double pow(double p_x, double p_y) noexcept { return std::pow(p_x, p_y); }
    static inline double log(double p_x) noexcept { return std::log(p_x); }
    static inline double exp(double p_x) noexcept { return std::exp(p_x); }
    static inline double abs(double p_x) noexcept { return std::abs(p_x); }
    static inline double fmod(double p_x, double p_y) noexcept { return std::fmod(p_x, p_y); }
    static double fposmod(double p_x, double p_y);
    static int64_t posmod(int64_t p_x, int64_t p_y);

    /*utilidades*/
    static inline double round(double p_n) noexcept { return std::round(p_n); }
    static inline double floor(double p_n) noexcept { return std::floor(p_n); }
    static inline double ceil(double p_n) noexcept { return std::ceil(p_n); }
    static bool is_equal_approx(double p_a, double p_b, double p_tolerance = MathDefs::CMP_EPSILON);
    static bool is_zero_approx(double p_val, double p_tolerance = MathDefs::CMP_EPSILON);
    static double angle_difference(double p_from, double p_to);
    static double sign(double p_x);

    /*interpolacion y control*/
    static double ease(double p_n, double p_c);
    static double lerp(double p_from, double p_to, double p_weight);
    static double inverse_lerp(double p_from, double p_to, double p_val);
    static double lerp_angle(double p_from, double p_to, double p_weight);
    static double move_toward(double p_from, double p_to, double p_delta);
    static double smoothstep(double p_from, double p_to, double p_val);
    static double snapped(double p_val, double p_step);
    static double wrapf(double p_val, double p_min, double p_max);
    static int64_t wrapi(int64_t p_val, int64_t p_min, int64_t p_max);
    static double pingpong(double p_val, double p_length);
    static double remap(double p_val, double p_in_from, double p_in_to, double p_out_from, double p_out_to);
    static double bezier_interpolate(double p_start, double p_c1, double p_c2, double p_end, double p_t);

    /*randomizacion*/
    static void randomize();
    static void seed(uint64_t p_seed);
    static uint32_t randi();
    static int64_t randi_range(int64_t p_from, int64_t p_to);
    static double randf();
    static double randf_range(double p_from, double p_to);
    static double randfn(double p_mean = 0.0, double p_deviation = 1.0);

    /*plantillas genericas*/
    template <typename T>
    static constexpr T min(T p_a, T p_b) {
        return (p_a < p_b) ? p_a : p_b;
    }

    template <typename T>
    static constexpr T max(T p_a, T p_b) {
        return (p_a > p_b) ? p_a : p_b;
    }

    template <typename T>
    static constexpr T clamp(T p_val, T p_min, T p_max) {
        return (p_val < p_min) ? p_min : ((p_val > p_max) ? p_max : p_val);
    }
};