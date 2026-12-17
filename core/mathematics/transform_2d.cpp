// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#include "transform_2d.h"

/*constantes*/

const Transform2D Transform2D::IDENTITY = Transform2D();

/*ciclo de vida*/

Transform2D::Transform2D(float p_rotation, const Vector2& p_pos) {
    set_rotation_and_scale(p_rotation, Vector2::ONE);
    columns[2] = p_pos;
}

Transform2D::Transform2D(float p_rotation, const Vector2& p_scale, const Vector2& p_pos) {
    set_rotation_and_scale(p_rotation, p_scale);
    columns[2] = p_pos;
}

/*operaciones matriciales*/

void Transform2D::set_rotation_and_scale(float p_rot, const Vector2& p_scale) {
    float cr = static_cast<float>(Math::cos(p_rot));
    float sr = static_cast<float>(Math::sin(p_rot));
    columns[0] = Vector2(cr, sr) * p_scale.x;
    columns[1] = Vector2(-sr, cr) * p_scale.y;
}

float Transform2D::get_rotation() const {
    return static_cast<float>(Math::atan2(columns[0].y, columns[0].x));
}

Vector2 Transform2D::get_scale() const {
    // Preserva el signo del determinante en el eje Y para detectar reflexiones
    float det_sign = (determinant() < 0.0f) ? -1.0f : 1.0f;
    return Vector2(
        columns[0].length(),
        columns[1].length() * det_sign
    );
}

Transform2D Transform2D::affine_inverse() const {
    float det = determinant();
    // Retorna identidad si la matriz es singular y no admite inversa
    if (Math::abs(det) < MathDefs::CMP_EPSILON) {
        return Transform2D::IDENTITY;
    }

    // Inversa de la base 2x2 mediante matriz adjunta dividida por el determinante
    float inv_det = 1.0f / det;
    Transform2D inv;
    inv.columns[0].x =  columns[1].y * inv_det;
    inv.columns[0].y = -columns[0].y * inv_det;
    inv.columns[1].x = -columns[1].x * inv_det;
    inv.columns[1].y =  columns[0].x * inv_det;

    // Proyecta la traslacion negada sobre la base invertida
    inv.columns[2] = inv.basis_xform(-columns[2]);
    return inv;
}

Transform2D Transform2D::orthonormalized() const {
    // Ortogonalizacion de Gram-Schmidt para eliminar escala y sesgo
    Vector2 x = columns[0].normalized();
    Vector2 y = (columns[1] - x * x.dot(columns[1])).normalized();
    return Transform2D(x, y, columns[2]);
}

Transform2D Transform2D::translated(const Vector2& p_offset) const {
    return Transform2D(columns[0], columns[1], columns[2] + p_offset);
}

Transform2D Transform2D::rotated(float p_radians) const {
    return Transform2D(p_radians, Vector2::ZERO) * (*this);
}

Transform2D Transform2D::scaled(const Vector2& p_scale) const {
    return Transform2D(columns[0] * p_scale, columns[1] * p_scale, columns[2] * p_scale);
}

Transform2D Transform2D::interpolate_with(const Transform2D& p_other, float p_weight) const {
    // Interpola rotacion por camino mas corto, escala y posicion de forma independiente
    float rot = static_cast<float>(Math::lerp_angle(get_rotation(), p_other.get_rotation(), p_weight));
    Vector2 sc = get_scale().lerp(p_other.get_scale(), p_weight);
    Vector2 pos = columns[2].lerp(p_other.columns[2], p_weight);
    return Transform2D(rot, sc, pos);
}

/*operadores*/

Transform2D Transform2D::operator*(const Transform2D& p_other) const {
    // Composicion afin: la nueva base transforma los ejes y el origen se aplica al completo
    Transform2D result;
    result.columns[0] = basis_xform(p_other.columns[0]);
    result.columns[1] = basis_xform(p_other.columns[1]);
    result.columns[2] = xform(p_other.columns[2]);
    return result;
}

Transform2D& Transform2D::operator*=(const Transform2D& p_other) {
    *this = (*this) * p_other;
    return *this;
}

bool Transform2D::operator==(const Transform2D& p_other) const {
    return columns[0] == p_other.columns[0] &&
           columns[1] == p_other.columns[1] &&
           columns[2] == p_other.columns[2];
}

bool Transform2D::operator!=(const Transform2D& p_other) const {
    return !(*this == p_other);
}