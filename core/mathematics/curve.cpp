// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#include "curve.h"

/*edicion de puntos*/

void CurveBezier2D::add_point(const Vector2& p_pos, const Vector2& p_in, const Vector2& p_out) {
    points.emplace_back(p_pos, p_in, p_out);
}

void CurveBezier2D::remove_point(size_t p_index) {
    if (p_index < points.size()) {
        points.erase(points.begin() + p_index);
    }
}

/*evaluacion y horneado*/

Vector2 CurveBezier2D::sample_segment(size_t p_segment_idx, float p_t) const {
    if (p_segment_idx + 1 >= points.size()) {
        return Vector2::ZERO;
    }

    float t = Math::clamp(p_t, 0.0f, 1.0f);
    float u = 1.0f - t;

    const Vector2& p0 = points[p_segment_idx].position;
    Vector2 p1 = p0 + points[p_segment_idx].out;
    const Vector2& p3 = points[p_segment_idx + 1].position;
    Vector2 p2 = p3 + points[p_segment_idx + 1].in;

    // Evaluacion cubica de Bezier mediante base polinomica de Bernstein
    float uu = u * u;
    float tt = t * t;
    float b0 = uu * u;
    float b1 = 3.0f * uu * t;
    float b2 = 3.0f * u * tt;
    float b3 = tt * t;

    return (p0 * b0) + (p1 * b1) + (p2 * b2) + (p3 * b3);
}

Vector2 CurveBezier2D::sample_derivative(size_t p_segment_idx, float p_t) const {
    if (p_segment_idx + 1 >= points.size()) {
        return Vector2::ZERO;
    }

    float t = Math::clamp(p_t, 0.0f, 1.0f);
    float u = 1.0f - t;

    const Vector2& p0 = points[p_segment_idx].position;
    Vector2 p1 = p0 + points[p_segment_idx].out;
    const Vector2& p3 = points[p_segment_idx + 1].position;
    Vector2 p2 = p3 + points[p_segment_idx + 1].in;

    // Primera derivada analitica B'(t) para obtener velocidad y tangente
    return ((p1 - p0) * (3.0f * u * u)) +
           ((p2 - p1) * (6.0f * u * t)) +
           ((p3 - p2) * (3.0f * t * t));
}

Vector2 CurveBezier2D::sample(float p_t) const {
    if (points.empty()) return Vector2::ZERO;
    if (points.size() == 1) return points[0].position;

    float t = Math::clamp(p_t, 0.0f, 1.0f);
    size_t seg_count = points.size() - 1;
    float scaled = t * static_cast<float>(seg_count);
    size_t seg_idx = static_cast<size_t>(scaled);

    // Ajusta el indice al ultimo segmento cuando t llega exactamente a 1.0
    if (seg_idx >= seg_count) {
        return sample_segment(seg_count - 1, 1.0f);
    }

    return sample_segment(seg_idx, scaled - static_cast<float>(seg_idx));
}

float CurveBezier2D::sample_y_at_x(float p_x) const {
    if (points.empty()) return 0.0f;
    if (points.size() == 1) return points[0].position.y;

    // Devuelve extremos directamente si p_x cae fuera del dominio de la curva
    if (p_x <= points.front().position.x) return points.front().position.y;
    if (p_x >= points.back().position.x)  return points.back().position.y;

    // Localiza el segmento cuyo intervalo horizontal contiene a p_x
    size_t seg_idx = 0;
    for (size_t i = 0; i + 1 < points.size(); ++i) {
        if (p_x >= points[i].position.x && p_x <= points[i + 1].position.x) {
            seg_idx = i;
            break;
        }
    }

    // Resuelve B_x(t) = p_x mediante Newton-Raphson con respaldo de biseccion
    float lo = 0.0f;
    float hi = 1.0f;
    float t = (p_x - points[seg_idx].position.x) /
              Math::max(points[seg_idx + 1].position.x - points[seg_idx].position.x, MathDefs::CMP_EPSILON_F);

    for (int iter = 0; iter < 8; ++iter) {
        Vector2 pt = sample_segment(seg_idx, t);
        float err = pt.x - p_x;

        if (Math::abs(err) < MathDefs::CMP_EPSILON_F) {
            return pt.y;
        }

        if (err < 0.0f) lo = t;
        else hi = t;

        float dx = sample_derivative(seg_idx, t).x;
        float next_t = (Math::abs(dx) > MathDefs::CMP_EPSILON_F) ? (t - err / dx) : ((lo + hi) * 0.5f);

        // Si el paso de Newton sale del intervalo acotado, cae a biseccion
        if (next_t <= lo || next_t >= hi) {
            t = (lo + hi) * 0.5f;
        } else {
            t = next_t;
        }
    }

    return sample_segment(seg_idx, t).y;
}

std::vector<Vector2> CurveBezier2D::bake(int p_segments_per_curve) const {
    std::vector<Vector2> baked_points;
    if (points.size() < 2) {
        return baked_points;
    }

    int steps = Math::max(p_segments_per_curve, 1);
    size_t segment_count = points.size() - 1;
    baked_points.reserve((segment_count * steps) + 1);

    for (size_t i = 0; i < segment_count; ++i) {
        for (int step = 0; step <= steps; ++step) {
            // Omite el vertice inicial a partir del segundo segmento para evitar duplicados
            if (step == 0 && !baked_points.empty()) {
                continue;
            }

            float t = static_cast<float>(step) / static_cast<float>(steps);
            baked_points.push_back(sample_segment(i, t));
        }
    }

    return baked_points;
}

/*curvas para tweens*/

CurveBezier2D CurveBezier2D::create_cubic_bezier(const Vector2& p_c1, const Vector2& p_c2) {
    CurveBezier2D curve;
    // Punto inicial en (0,0) con salida p_c1 y punto final en (1,1) con entrada relativa p_c2 - (1,1)
    curve.add_point(Vector2(0.0f, 0.0f), Vector2::ZERO, p_c1);
    curve.add_point(Vector2(1.0f, 1.0f), p_c2 - Vector2::ONE, Vector2::ZERO);
    return curve;
}

CurveBezier2D CurveBezier2D::create_linear() {
    return create_cubic_bezier(Vector2(0.0f, 0.0f), Vector2(1.0f, 1.0f));
}

CurveBezier2D CurveBezier2D::create_ease_in() {
    return create_cubic_bezier(Vector2(0.42f, 0.0f), Vector2(1.0f, 1.0f));
}

CurveBezier2D CurveBezier2D::create_ease_out() {
    return create_cubic_bezier(Vector2(0.0f, 0.0f), Vector2(0.58f, 1.0f));
}

CurveBezier2D CurveBezier2D::create_ease_in_out() {
    return create_cubic_bezier(Vector2(0.42f, 0.0f), Vector2(0.58f, 1.0f));
}