// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#pragma once

#include <limits>

namespace MathDefs {
    /*constantes matematicas*/
    inline constexpr double PI      = 3.14159265358979323846;
    inline constexpr double TAU     = 6.28318530717958647692;
    inline constexpr double HALF_PI = 1.57079632679489661923;
    inline constexpr double SQRT2   = 1.41421356237309504880;
    inline constexpr double SQRT12  = 0.70710678118654752440;
    inline constexpr double E       = 2.71828182845904523536;
    inline constexpr double LN2     = 0.69314718055994530942;

    /*factores de conversion*/
    inline constexpr double DEG_TO_RAD = PI / 180.0;
    inline constexpr double RAD_TO_DEG = 180.0 / PI;

    /*tolerancias y limites*/
    inline constexpr double CMP_EPSILON   = 0.00001;
    inline constexpr double CMP_EPSILON2  = CMP_EPSILON * CMP_EPSILON;
    inline constexpr float  CMP_EPSILON_F = 0.0001f;

    inline constexpr double INF_DOUBLE = std::numeric_limits<double>::infinity();
    inline constexpr float  INF_FLOAT  = std::numeric_limits<float>::infinity();
    inline constexpr double NAN_DOUBLE = std::numeric_limits<double>::quiet_NaN();
    inline constexpr float  NAN_FLOAT  = std::numeric_limits<float>::quiet_NaN();
}