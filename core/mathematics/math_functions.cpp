// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#include "math_functions.h"
#include <random>

/*estado interno de randomizacion*/

// Generador Mersenne Twister de 64 bits con semilla inicial basada en entropia del sistema
static std::mt19937_64& get_rng() {
    static std::mt19937_64 rng(std::random_device{}());
    return rng;
}

/*operaciones basicas*/

double Math::fposmod(double p_x, double p_y) {
    double val = Math::fmod(p_x, p_y);
    // Ajusta el residuo para que conserve siempre el signo del divisor
    if ((val < 0.0 && p_y > 0.0) || (val > 0.0 && p_y < 0.0)) {
        val += p_y;
    }
    return val;
}

int64_t Math::posmod(int64_t p_x, int64_t p_y) {
    if (p_y == 0) return 0;
    int64_t val = p_x % p_y;
    // Ajusta el residuo entero al mismo signo que p_y
    if ((val < 0 && p_y > 0) || (val > 0 && p_y < 0)) {
        val += p_y;
    }
    return val;
}

/*utilidades*/

bool Math::is_equal_approx(double p_a, double p_b, double p_tolerance) {
    return Math::abs(p_a - p_b) <= p_tolerance;
}

bool Math::is_zero_approx(double p_val, double p_tolerance) {
    return Math::abs(p_val) <= p_tolerance;
}

double Math::angle_difference(double p_from, double p_to) {
    // Calcula la diferencia angular mas corta dentro del intervalo [-PI, PI]
    double diff = Math::fmod(p_to - p_from, MathDefs::TAU);
    return Math::fmod(2.0 * diff, MathDefs::TAU) - diff;
}

double Math::sign(double p_x) {
    return (p_x > 0.0) ? 1.0 : ((p_x < 0.0) ? -1.0 : 0.0);
}

/*interpolacion y control*/

double Math::ease(double p_n, double p_c) {
    // Acota el parametro normalizado al rango [0, 1]
    if (p_n < 0.0) {
        p_n = 0.0;
    } else if (p_n > 1.0) {
        p_n = 1.0;
    }

    // Curva de aceleracion o desaceleracion segun el signo y magnitud del exponente p_c
    if (p_c > 0.0) {
        if (p_c < 1.0) {
            return 1.0 - Math::pow(1.0 - p_n, 1.0 / p_c);
        } else {
            return Math::pow(p_n, p_c);
        }
    } else if (p_c < 0.0) {
        if (p_n < 0.5) {
            return Math::pow(p_n * 2.0, -p_c) * 0.5;
        } else {
            return (1.0 - Math::pow(1.0 - (p_n - 0.5) * 2.0, -p_c)) * 0.5 + 0.5;
        }
    } else {
        return 0.0;
    }
}

double Math::lerp(double p_from, double p_to, double p_weight) {
    return p_from + (p_to - p_from) * p_weight;
}

double Math::inverse_lerp(double p_from, double p_to, double p_val) {
    double denom = p_to - p_from;
    if (Math::is_zero_approx(denom)) return 0.0;
    return (p_val - p_from) / denom;
}

double Math::lerp_angle(double p_from, double p_to, double p_weight) {
    return p_from + Math::angle_difference(p_from, p_to) * p_weight;
}

double Math::move_toward(double p_from, double p_to, double p_delta) {
    if (Math::abs(p_to - p_from) <= p_delta) {
        return p_to;
    }
    return p_from + Math::sign(p_to - p_from) * p_delta;
}

double Math::smoothstep(double p_from, double p_to, double p_val) {
    double denom = p_to - p_from;
    if (Math::is_zero_approx(denom)) return (p_val < p_from) ? 0.0 : 1.0;

    // Polinomio cubico de Hermite 3t^2 - 2t^3 con derivada nula en los extremos
    double t = Math::clamp((p_val - p_from) / denom, 0.0, 1.0);
    return t * t * (3.0 - 2.0 * t);
}

double Math::snapped(double p_val, double p_step) {
    if (p_step != 0.0) {
        return Math::floor(p_val / p_step + 0.5) * p_step;
    }
    return p_val;
}

double Math::wrapf(double p_val, double p_min, double p_max) {
    double range = p_max - p_min;
    return (range != 0.0) ? p_val - (range * Math::floor((p_val - p_min) / range)) : p_min;
}

int64_t Math::wrapi(int64_t p_val, int64_t p_min, int64_t p_max) {
    int64_t range = p_max - p_min;
    if (range == 0) return p_min;
    return p_min + Math::posmod(p_val - p_min, range);
}

double Math::pingpong(double p_val, double p_length) {
    if (p_length <= 0.0) return 0.0;
    return Math::abs(Math::fposmod(p_val - p_length, p_length * 2.0) - p_length);
}

double Math::remap(double p_val, double p_in_from, double p_in_to, double p_out_from, double p_out_to) {
    double t = Math::inverse_lerp(p_in_from, p_in_to, p_val);
    return Math::lerp(p_out_from, p_out_to, t);
}

double Math::bezier_interpolate(double p_start, double p_c1, double p_c2, double p_end, double p_t) {
    // Evaluacion directa de la base polinomica de Bernstein de grado 3
    double u = 1.0 - p_t;
    double uu = u * u;
    double tt = p_t * p_t;
    return (uu * u * p_start) + (3.0 * uu * p_t * p_c1) + (3.0 * u * tt * p_c2) + (tt * p_t * p_end);
}

/*randomizacion*/

void Math::randomize() {
    get_rng().seed(std::random_device{}());
}

void Math::seed(uint64_t p_seed) {
    get_rng().seed(p_seed);
}

uint32_t Math::randi() {
    return static_cast<uint32_t>(get_rng()());
}

int64_t Math::randi_range(int64_t p_from, int64_t p_to) {
    if (p_from > p_to) {
        int64_t tmp = p_from;
        p_from = p_to;
        p_to = tmp;
    }
    std::uniform_int_distribution<int64_t> dist(p_from, p_to);
    return dist(get_rng());
}

double Math::randf() {
    std::uniform_real_distribution<double> dist(0.0, 1.0);
    return dist(get_rng());
}

double Math::randf_range(double p_from, double p_to) {
    if (p_from > p_to) {
        double tmp = p_from;
        p_from = p_to;
        p_to = tmp;
    }
    std::uniform_real_distribution<double> dist(p_from, p_to);
    return dist(get_rng());
}

double Math::randfn(double p_mean, double p_deviation) {
    std::normal_distribution<double> dist(p_mean, p_deviation);
    return dist(get_rng());
}