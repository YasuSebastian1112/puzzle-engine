// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#pragma once

#include <cstdint>
#include "math_functions.h"

/*vector2*/

// Vector bidimensional de punto flotante con alias para dimensiones
struct Vector2 {
    union {
        float x;
        float width;
    };

    union {
        float y;
        float height;
    };

    _FORCE_INLINE_ float& operator[](int p_idx) { return p_idx ? y : x; }
    _FORCE_INLINE_ const float& operator[](int p_idx) const { return p_idx ? y : x; }

    /*magnitud y distancias*/
    void normalize();
    Vector2 normalized() const;

    float length() const;
    float length_squared() const;
    Vector2 limit_length(float p_max_len) const;

    float get_distance_to(const Vector2& p_vec2) const;
    float get_distance_squared_to(const Vector2& p_vec2) const;
    Vector2 direction_to(const Vector2& p_to) const;
    float get_angle_to(const Vector2& p_vec2) const;
    float get_angle_to_point(const Vector2& p_vec2) const;

    /*operaciones vectoriales*/
    float dot(const Vector2& p_other) const;
    float cross(const Vector2& p_other) const;
    Vector2 cross(float p_other) const;
    Vector2 project(const Vector2& p_to) const;
    Vector2 slide(const Vector2& p_normal) const;

    /*angulos y transformaciones*/
    float angle() const;
    Vector2 rotated(float p_radians) const;
    Vector2 tangent() const;
    Vector2 orthogonal() const;
    float atan2() const;

    Vector2 reflect(const Vector2& p_normal) const;
    Vector2 bounce(const Vector2& p_normal) const;

    /*interpolacion y ajuste*/
    Vector2 lerp(const Vector2& p_to, float p_weight) const;
    Vector2 move_toward(const Vector2& p_to, float p_delta) const;
    Vector2 clamp(const Vector2& p_min, const Vector2& p_max) const;
    Vector2 snapped(const Vector2& p_step) const;
    Vector2 abs() const;
    Vector2 sign() const;
    Vector2 floor() const;
    Vector2 ceil() const;
    Vector2 round() const;
    bool is_zero_approx() const;
    bool is_equal_approx(const Vector2& p_v) const;

    /*constantes*/
    static const Vector2 ZERO;
    static const Vector2 ONE;
    static const Vector2 UP;
    static const Vector2 DOWN;
    static const Vector2 LEFT;
    static const Vector2 RIGHT;

    /*operadores*/
    Vector2 operator+(const Vector2& p_v) const;
    Vector2 operator-(const Vector2& p_v) const;
    Vector2 operator-() const;
    Vector2 operator*(const Vector2& p_v) const;
    Vector2 operator/(const Vector2& p_v) const;

    Vector2 operator*(float p_scalar) const;
    Vector2 operator/(float p_scalar) const;

    Vector2& operator+=(const Vector2& p_v);
    Vector2& operator-=(const Vector2& p_v);
    Vector2& operator*=(const Vector2& p_v);
    Vector2& operator/=(const Vector2& p_v);
    Vector2& operator*=(float p_scalar);
    Vector2& operator/=(float p_scalar);

    bool operator==(const Vector2& p_v) const;
    bool operator!=(const Vector2& p_v) const;
    bool operator<(const Vector2& p_v) const;
    bool operator<=(const Vector2& p_v) const;
    bool operator>(const Vector2& p_v) const;
    bool operator>=(const Vector2& p_v) const;

    constexpr Vector2() : x(0.0f), y(0.0f) {}
    constexpr Vector2(float p_x, float p_y) : x(p_x), y(p_y) {}
};

inline Vector2 operator*(float p_scalar, const Vector2& p_v) {
    return p_v * p_scalar;
}

using Point2 = Vector2;
using Size2  = Vector2;

/*vector2i*/

// Vector bidimensional entero de 32 bits para grillas, pixeles y resoluciones
struct Vector2i {
    union {
        int32_t x;
        int32_t width;
    };

    union {
        int32_t y;
        int32_t height;
    };

    _FORCE_INLINE_ int32_t& operator[](int p_idx) { return p_idx ? y : x; }
    _FORCE_INLINE_ const int32_t& operator[](int p_idx) const { return p_idx ? y : x; }

    /*magnitud y distancias*/
    void normalize();
    Vector2i normalized() const;

    float length() const;
    int64_t length_squared() const;

    float get_distance_to(const Vector2i& p_vec2) const;
    int64_t get_distance_squared_to(const Vector2i& p_vec2) const;
    int32_t distance_manhattan_to(const Vector2i& p_vec2) const;
    float get_angle_to(const Vector2i& p_vec2) const;
    float get_angle_to_point(const Vector2i& p_vec2) const;

    /*operaciones vectoriales*/
    int64_t dot(const Vector2i& p_other) const;
    int64_t cross(const Vector2i& p_other) const;
    Vector2i cross(int32_t p_other) const;

    /*angulos y utilidades*/
    float angle() const;
    Vector2i rotated(float p_radians) const;
    Vector2i tangent() const;
    Vector2i orthogonal() const;
    float atan2() const;
    Vector2i abs() const;
    Vector2i sign() const;
    Vector2i clamp(const Vector2i& p_min, const Vector2i& p_max) const;
    Vector2 to_vector2() const { return Vector2(static_cast<float>(x), static_cast<float>(y)); }

    Vector2i reflect(const Vector2i& p_normal) const;
    Vector2i bounce(const Vector2i& p_normal) const;

    /*constantes*/
    static const Vector2i ZERO;
    static const Vector2i ONE;
    static const Vector2i UP;
    static const Vector2i DOWN;
    static const Vector2i LEFT;
    static const Vector2i RIGHT;

    /*operadores*/
    Vector2i operator+(const Vector2i& p_v) const;
    Vector2i operator-(const Vector2i& p_v) const;
    Vector2i operator-() const;
    Vector2i operator*(const Vector2i& p_v) const;
    Vector2i operator/(const Vector2i& p_v) const;
    Vector2i operator%(const Vector2i& p_v) const;

    Vector2i operator*(int32_t p_scalar) const;
    Vector2i operator/(int32_t p_scalar) const;
    Vector2i operator%(int32_t p_scalar) const;

    Vector2i& operator+=(const Vector2i& p_v);
    Vector2i& operator-=(const Vector2i& p_v);
    Vector2i& operator*=(const Vector2i& p_v);
    Vector2i& operator/=(const Vector2i& p_v);
    Vector2i& operator%=(const Vector2i& p_v);
    Vector2i& operator*=(int32_t p_scalar);
    Vector2i& operator/=(int32_t p_scalar);
    Vector2i& operator%=(int32_t p_scalar);

    bool operator==(const Vector2i& p_v) const;
    bool operator!=(const Vector2i& p_v) const;
    bool operator<(const Vector2i& p_v) const;
    bool operator<=(const Vector2i& p_v) const;
    bool operator>(const Vector2i& p_v) const;
    bool operator>=(const Vector2i& p_v) const;

    constexpr Vector2i() : x(0), y(0) {}
    constexpr Vector2i(int32_t p_x, int32_t p_y) : x(p_x), y(p_y) {}
    explicit Vector2i(const Vector2& p_vec2);
};

inline Vector2i operator*(int32_t p_scalar, const Vector2i& p_v) {
    return p_v * p_scalar;
}

using Point2i = Vector2i;
using Size2i  = Vector2i;

/*rect2*/

// Rectangulo alineado a los ejes (AABB 2D) definido por posicion y tamano
struct Rect2 {
    Vector2 position;
    Vector2 size;

    constexpr Rect2() : position(0.0f, 0.0f), size(0.0f, 0.0f) {}
    constexpr Rect2(float p_x, float p_y, float p_width, float p_height)
        : position(p_x, p_y), size(p_width, p_height) {}
    constexpr Rect2(const Vector2& p_position, const Vector2& p_size)
        : position(p_position), size(p_size) {}

    Vector2 get_position() const { return position; }
    void set_position(const Vector2& p_pos) { position = p_pos; }

    Vector2 get_size() const { return size; }
    void set_size(const Vector2& p_size) { size = p_size; }

    Vector2 get_end() const { return position + size; }
    void set_end(const Vector2& p_end) { size = p_end - position; }

    Vector2 get_center() const { return position + (size * 0.5f); }

    float get_area() const { return size.x * size.y; }
    bool has_area() const { return size.x > 0.0f && size.y > 0.0f; }

    bool has_point(const Vector2& p_point) const {
        return (p_point.x >= position.x && p_point.x <= position.x + size.x &&
                p_point.y >= position.y && p_point.y <= position.y + size.y);
    }

    bool contains(const Vector2& p_point) const {
        return has_point(p_point);
    }

    bool operator==(const Rect2& p_other) const {
        return position == p_other.position && size == p_other.size;
    }

    bool operator!=(const Rect2& p_other) const {
        return !(*this == p_other);
    }

    Rect2 abs() const;
    bool intersects(const Rect2& p_other) const;
    bool encloses(const Rect2& p_other) const;
    Rect2 intersection(const Rect2& p_other) const;
    Rect2 merge(const Rect2& p_other) const;
    Rect2 expand(const Vector2& p_vector) const;
    Rect2 grow(float p_by) const;
    Rect2 grow_individual(float p_left, float p_top, float p_right, float p_bottom) const;
    bool is_equal_approx(const Rect2& p_other) const;
};