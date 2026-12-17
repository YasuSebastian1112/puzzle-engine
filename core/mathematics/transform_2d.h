// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#pragma once

#include "core/mathematics/math_2d.h"
#include "core/mathematics/math_functions.h"

/*transform2d*/

// Matriz afin 2x3 almacenada en tres columnas: eje X, eje Y y traslacion de origen
struct Transform2D {
    Vector2 columns[3];

    /*ciclo de vida*/
    constexpr Transform2D() : columns{
        Vector2(1.0f, 0.0f),
        Vector2(0.0f, 1.0f),
        Vector2(0.0f, 0.0f)
    } {}

    constexpr Transform2D(const Vector2& p_x, const Vector2& p_y, const Vector2& p_origin) : columns{
        p_x, p_y, p_origin
    } {}

    Transform2D(float p_rotation, const Vector2& p_pos);
    Transform2D(float p_rotation, const Vector2& p_scale, const Vector2& p_pos);

    /*constantes*/
    static const Transform2D IDENTITY;

    /*acceso*/
    Vector2& get_x() { return columns[0]; }
    const Vector2& get_x() const { return columns[0]; }

    Vector2& get_y() { return columns[1]; }
    const Vector2& get_y() const { return columns[1]; }

    Vector2& get_origin() { return columns[2]; }
    const Vector2& get_origin() const { return columns[2]; }
    void set_origin(const Vector2& p_origin) { columns[2] = p_origin; }

    Vector2 get_i() const { return columns[0]; }
    Vector2 get_j() const { return columns[1]; }
    Vector2 get_forward() const { return columns[0].normalized(); }
    Vector2 get_up() const { return columns[1].normalized(); }

    /*transformaciones de puntos*/
    Vector2 xform(const Vector2& p_point) const {
        return columns[2] + columns[0] * p_point.x + columns[1] * p_point.y;
    }

    Vector2 basis_xform(const Vector2& p_vec) const {
        return columns[0] * p_vec.x + columns[1] * p_vec.y;
    }

    float determinant() const {
        return columns[0].x * columns[1].y - columns[0].y * columns[1].x;
    }

    /*operaciones matriciales*/
    void set_rotation_and_scale(float p_rot, const Vector2& p_scale);
    float get_rotation() const;
    Vector2 get_scale() const;

    Transform2D affine_inverse() const;
    Transform2D orthonormalized() const;
    Transform2D translated(const Vector2& p_offset) const;
    Transform2D rotated(float p_radians) const;
    Transform2D scaled(const Vector2& p_scale) const;
    Transform2D interpolate_with(const Transform2D& p_other, float p_weight) const;

    /*operadores*/
    Vector2 operator*(const Vector2& p_point) const { return xform(p_point); }
    Transform2D operator*(const Transform2D& p_other) const;
    Transform2D& operator*=(const Transform2D& p_other);
    bool operator==(const Transform2D& p_other) const;
    bool operator!=(const Transform2D& p_other) const;
};