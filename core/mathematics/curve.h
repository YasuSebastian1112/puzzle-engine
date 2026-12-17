// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#pragma once

#include "math_2d.h"
#include "math_functions.h"
#include "math_definitions.h"
#include <vector>

/*estructuras bezier*/

// Nodo de control con posicion absoluta y tangentes de entrada y salida relativas
struct BezierPoint2D {
    Vector2 position;
    Vector2 in;
    Vector2 out;

    BezierPoint2D(const Vector2& p_pos = Vector2(), const Vector2& p_in = Vector2(), const Vector2& p_out = Vector2())
        : position(p_pos), in(p_in), out(p_out) {}
};

class CurveBezier2D {
private:
    /*estado interno*/
    std::vector<BezierPoint2D> points;

public:
    /*ciclo de vida*/
    CurveBezier2D() = default;

    /*edicion de puntos*/
    void add_point(const Vector2& p_pos, const Vector2& p_in = Vector2(), const Vector2& p_out = Vector2());
    void remove_point(size_t p_index);
    void clear() { points.clear(); }

    size_t get_point_count() const { return points.size(); }
    size_t get_segment_count() const { return points.empty() ? 0 : points.size() - 1; }

    const BezierPoint2D& get_point(size_t p_index) const { return points[p_index]; }
    void set_point(size_t p_index, const BezierPoint2D& p_point) { points[p_index] = p_point; }

    /*evaluacion y horneado*/
    Vector2 sample_segment(size_t p_segment_idx, float p_t) const;
    Vector2 sample_derivative(size_t p_segment_idx, float p_t) const;
    Vector2 sample(float p_t) const;
    float sample_y_at_x(float p_x) const;
    std::vector<Vector2> bake(int p_segments_per_curve = 24) const;

    /*curvas para tweens*/
    static CurveBezier2D create_cubic_bezier(const Vector2& p_c1, const Vector2& p_c2);
    static CurveBezier2D create_linear();
    static CurveBezier2D create_ease_in();
    static CurveBezier2D create_ease_out();
    static CurveBezier2D create_ease_in_out();
};