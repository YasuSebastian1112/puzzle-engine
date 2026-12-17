// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#include "math_2d.h"

/*constantes vector2*/

const Vector2 Vector2::ZERO  = Vector2(0.0f, 0.0f);
const Vector2 Vector2::ONE   = Vector2(1.0f, 1.0f);
const Vector2 Vector2::UP    = Vector2(0.0f, -1.0f);
const Vector2 Vector2::DOWN  = Vector2(0.0f, 1.0f);
const Vector2 Vector2::LEFT  = Vector2(-1.0f, 0.0f);
const Vector2 Vector2::RIGHT = Vector2(1.0f, 0.0f);

/*vector2*/

void Vector2::normalize() {
    float len_sq = x * x + y * y;
    if (len_sq != 0.0f) {
        float inv_len = 1.0f / static_cast<float>(Math::sqrt(len_sq));
        x *= inv_len;
        y *= inv_len;
    }
}

Vector2 Vector2::normalized() const {
    Vector2 vec = *this;
    vec.normalize();
    return vec;
}

float Vector2::length() const {
    return static_cast<float>(Math::sqrt(x * x + y * y));
}

float Vector2::length_squared() const {
    return x * x + y * y;
}

Vector2 Vector2::limit_length(float p_max_len) const {
    float len = length();
    if (len > 0.0f && p_max_len < len) {
        return (*this / len) * p_max_len;
    }
    return *this;
}

float Vector2::get_distance_to(const Vector2& p_vec2) const {
    float dx = x - p_vec2.x;
    float dy = y - p_vec2.y;
    return static_cast<float>(Math::sqrt(dx * dx + dy * dy));
}

float Vector2::get_distance_squared_to(const Vector2& p_vec2) const {
    float dx = x - p_vec2.x;
    float dy = y - p_vec2.y;
    return dx * dx + dy * dy;
}

Vector2 Vector2::direction_to(const Vector2& p_to) const {
    return (p_to - *this).normalized();
}

float Vector2::get_angle_to(const Vector2& p_vec2) const {
    return static_cast<float>(Math::atan2(cross(p_vec2), dot(p_vec2)));
}

float Vector2::get_angle_to_point(const Vector2& p_vec2) const {
    return (p_vec2 - *this).angle();
}

float Vector2::dot(const Vector2& p_other) const {
    return x * p_other.x + y * p_other.y;
}

float Vector2::cross(const Vector2& p_other) const {
    return x * p_other.y - y * p_other.x;
}

Vector2 Vector2::cross(float p_other) const {
    return Vector2(p_other * y, -p_other * x);
}

Vector2 Vector2::project(const Vector2& p_to) const {
    float len_sq = p_to.length_squared();
    if (len_sq <= 0.0f) return Vector2::ZERO;
    return p_to * (dot(p_to) / len_sq);
}

Vector2 Vector2::slide(const Vector2& p_normal) const {
    return *this - p_normal * dot(p_normal);
}

float Vector2::angle() const {
    return static_cast<float>(Math::atan2(y, x));
}

Vector2 Vector2::rotated(float p_radians) const {
    // Aplica matriz de rotacion 2D estandar [cos -sin; sin cos]
    float sine = static_cast<float>(Math::sin(p_radians));
    float cosi = static_cast<float>(Math::cos(p_radians));
    return Vector2(x * cosi - y * sine, x * sine + y * cosi);
}

Vector2 Vector2::tangent() const {
    return Vector2(y, -x);
}

Vector2 Vector2::orthogonal() const {
    return Vector2(-y, x);
}

float Vector2::atan2() const {
    return static_cast<float>(Math::atan2(y, x));
}

Vector2 Vector2::reflect(const Vector2& p_normal) const {
    return *this - p_normal * (2.0f * dot(p_normal));
}

Vector2 Vector2::bounce(const Vector2& p_normal) const {
    return -reflect(p_normal);
}

Vector2 Vector2::lerp(const Vector2& p_to, float p_weight) const {
    return Vector2(
        x + (p_to.x - x) * p_weight,
        y + (p_to.y - y) * p_weight
    );
}

Vector2 Vector2::move_toward(const Vector2& p_to, float p_delta) const {
    Vector2 diff = p_to - *this;
    float len = diff.length();
    if (len <= p_delta || len < MathDefs::CMP_EPSILON_F) {
        return p_to;
    }
    return *this + (diff / len) * p_delta;
}

Vector2 Vector2::clamp(const Vector2& p_min, const Vector2& p_max) const {
    return Vector2(
        Math::clamp(x, p_min.x, p_max.x),
        Math::clamp(y, p_min.y, p_max.y)
    );
}

Vector2 Vector2::snapped(const Vector2& p_step) const {
    return Vector2(
        static_cast<float>(Math::snapped(x, p_step.x)),
        static_cast<float>(Math::snapped(y, p_step.y))
    );
}

Vector2 Vector2::abs() const {
    return Vector2(static_cast<float>(Math::abs(x)), static_cast<float>(Math::abs(y)));
}

Vector2 Vector2::sign() const {
    return Vector2(static_cast<float>(Math::sign(x)), static_cast<float>(Math::sign(y)));
}

Vector2 Vector2::floor() const {
    return Vector2(static_cast<float>(Math::floor(x)), static_cast<float>(Math::floor(y)));
}

Vector2 Vector2::ceil() const {
    return Vector2(static_cast<float>(Math::ceil(x)), static_cast<float>(Math::ceil(y)));
}

Vector2 Vector2::round() const {
    return Vector2(static_cast<float>(Math::round(x)), static_cast<float>(Math::round(y)));
}

bool Vector2::is_zero_approx() const {
    return Math::is_zero_approx(x, MathDefs::CMP_EPSILON_F) && Math::is_zero_approx(y, MathDefs::CMP_EPSILON_F);
}

bool Vector2::is_equal_approx(const Vector2& p_v) const {
    return Math::is_equal_approx(x, p_v.x, MathDefs::CMP_EPSILON_F) && Math::is_equal_approx(y, p_v.y, MathDefs::CMP_EPSILON_F);
}

/*operadores vector2*/

Vector2 Vector2::operator+(const Vector2& p_v) const { return Vector2(x + p_v.x, y + p_v.y); }
Vector2 Vector2::operator-(const Vector2& p_v) const { return Vector2(x - p_v.x, y - p_v.y); }
Vector2 Vector2::operator-() const                   { return Vector2(-x, -y); }
Vector2 Vector2::operator*(const Vector2& p_v) const { return Vector2(x * p_v.x, y * p_v.y); }
Vector2 Vector2::operator/(const Vector2& p_v) const { return Vector2(x / p_v.x, y / p_v.y); }

Vector2 Vector2::operator*(float p_scalar) const { return Vector2(x * p_scalar, y * p_scalar); }
Vector2 Vector2::operator/(float p_scalar) const { return Vector2(x / p_scalar, y / p_scalar); }

Vector2& Vector2::operator+=(const Vector2& p_v) { x += p_v.x; y += p_v.y; return *this; }
Vector2& Vector2::operator-=(const Vector2& p_v) { x -= p_v.x; y -= p_v.y; return *this; }
Vector2& Vector2::operator*=(const Vector2& p_v) { x *= p_v.x; y *= p_v.y; return *this; }
Vector2& Vector2::operator/=(const Vector2& p_v) { x /= p_v.x; y /= p_v.y; return *this; }
Vector2& Vector2::operator*=(float p_scalar)     { x *= p_scalar; y *= p_scalar; return *this; }
Vector2& Vector2::operator/=(float p_scalar)     { x /= p_scalar; y /= p_scalar; return *this; }

bool Vector2::operator==(const Vector2& p_v) const { return (x == p_v.x) && (y == p_v.y); }
bool Vector2::operator!=(const Vector2& p_v) const { return !(*this == p_v); }
bool Vector2::operator<(const Vector2& p_v) const  { return (x == p_v.x) ? (y < p_v.y) : (x < p_v.x); }
bool Vector2::operator<=(const Vector2& p_v) const { return (x == p_v.x) ? (y <= p_v.y) : (x < p_v.x); }
bool Vector2::operator>(const Vector2& p_v) const  { return (x == p_v.x) ? (y > p_v.y) : (x > p_v.x); }
bool Vector2::operator>=(const Vector2& p_v) const { return (x == p_v.x) ? (y >= p_v.y) : (x > p_v.x); }

/*constantes vector2i*/

const Vector2i Vector2i::ZERO  = Vector2i(0, 0);
const Vector2i Vector2i::ONE   = Vector2i(1, 1);
const Vector2i Vector2i::UP    = Vector2i(0, -1);
const Vector2i Vector2i::DOWN  = Vector2i(0, 1);
const Vector2i Vector2i::LEFT  = Vector2i(-1, 0);
const Vector2i Vector2i::RIGHT = Vector2i(1, 0);

/*vector2i*/

Vector2i::Vector2i(const Vector2& p_vec2)
    : x(static_cast<int32_t>(p_vec2.x)), y(static_cast<int32_t>(p_vec2.y)) {}

void Vector2i::normalize() {
    float l = length();
    if (!Math::is_zero_approx(l)) {
        x = static_cast<int32_t>(Math::round(static_cast<float>(x) / l));
        y = static_cast<int32_t>(Math::round(static_cast<float>(y) / l));
    }
}

Vector2i Vector2i::normalized() const {
    Vector2i v = *this;
    v.normalize();
    return v;
}

float Vector2i::length() const {
    return static_cast<float>(Math::sqrt(static_cast<double>(length_squared())));
}

int64_t Vector2i::length_squared() const {
    return static_cast<int64_t>(x) * x + static_cast<int64_t>(y) * y;
}

float Vector2i::get_distance_to(const Vector2i& p_vec2) const {
    return (*this - p_vec2).length();
}

int64_t Vector2i::get_distance_squared_to(const Vector2i& p_vec2) const {
    return (*this - p_vec2).length_squared();
}

int32_t Vector2i::distance_manhattan_to(const Vector2i& p_vec2) const {
    int32_t dx = x - p_vec2.x;
    int32_t dy = y - p_vec2.y;
    return (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy);
}

float Vector2i::get_angle_to(const Vector2i& p_vec2) const {
    return static_cast<float>(Math::atan2(static_cast<double>(cross(p_vec2)), static_cast<double>(dot(p_vec2))));
}

float Vector2i::get_angle_to_point(const Vector2i& p_vec2) const {
    return (p_vec2 - *this).angle();
}

int64_t Vector2i::dot(const Vector2i& p_other) const {
    return static_cast<int64_t>(x) * p_other.x + static_cast<int64_t>(y) * p_other.y;
}

int64_t Vector2i::cross(const Vector2i& p_other) const {
    return static_cast<int64_t>(x) * p_other.y - static_cast<int64_t>(y) * p_other.x;
}

Vector2i Vector2i::cross(int32_t p_other) const {
    return Vector2i(p_other * y, -p_other * x);
}

float Vector2i::angle() const {
    return static_cast<float>(Math::atan2(static_cast<double>(y), static_cast<double>(x)));
}

Vector2i Vector2i::rotated(float p_radians) const {
    float sine = static_cast<float>(Math::sin(p_radians));
    float cosi = static_cast<float>(Math::cos(p_radians));
    return Vector2i(
        static_cast<int32_t>(Math::round(static_cast<float>(x) * cosi - static_cast<float>(y) * sine)),
        static_cast<int32_t>(Math::round(static_cast<float>(x) * sine + static_cast<float>(y) * cosi))
    );
}

Vector2i Vector2i::tangent() const {
    return Vector2i(y, -x);
}

Vector2i Vector2i::orthogonal() const {
    return Vector2i(-y, x);
}

float Vector2i::atan2() const {
    return static_cast<float>(Math::atan2(static_cast<double>(y), static_cast<double>(x)));
}

Vector2i Vector2i::abs() const {
    return Vector2i(x < 0 ? -x : x, y < 0 ? -y : y);
}

Vector2i Vector2i::sign() const {
    return Vector2i(x > 0 ? 1 : (x < 0 ? -1 : 0), y > 0 ? 1 : (y < 0 ? -1 : 0));
}

Vector2i Vector2i::clamp(const Vector2i& p_min, const Vector2i& p_max) const {
    return Vector2i(
        Math::clamp(x, p_min.x, p_max.x),
        Math::clamp(y, p_min.y, p_max.y)
    );
}

Vector2i Vector2i::reflect(const Vector2i& p_normal) const {
    int64_t d = dot(p_normal);
    return *this - p_normal * static_cast<int32_t>(2 * d);
}

Vector2i Vector2i::bounce(const Vector2i& p_normal) const {
    return -reflect(p_normal);
}

/*operadores vector2i*/

Vector2i Vector2i::operator+(const Vector2i& p_v) const { return Vector2i(x + p_v.x, y + p_v.y); }
Vector2i Vector2i::operator-(const Vector2i& p_v) const { return Vector2i(x - p_v.x, y - p_v.y); }
Vector2i Vector2i::operator-() const                    { return Vector2i(-x, -y); }
Vector2i Vector2i::operator*(const Vector2i& p_v) const { return Vector2i(x * p_v.x, y * p_v.y); }
Vector2i Vector2i::operator/(const Vector2i& p_v) const { return Vector2i(x / p_v.x, y / p_v.y); }
Vector2i Vector2i::operator%(const Vector2i& p_v) const { return Vector2i(x % p_v.x, y % p_v.y); }

Vector2i Vector2i::operator*(int32_t p_scalar) const { return Vector2i(x * p_scalar, y * p_scalar); }
Vector2i Vector2i::operator/(int32_t p_scalar) const { return Vector2i(x / p_scalar, y / p_scalar); }
Vector2i Vector2i::operator%(int32_t p_scalar) const { return Vector2i(x % p_scalar, y % p_scalar); }

Vector2i& Vector2i::operator+=(const Vector2i& p_v) { x += p_v.x; y += p_v.y; return *this; }
Vector2i& Vector2i::operator-=(const Vector2i& p_v) { x -= p_v.x; y -= p_v.y; return *this; }
Vector2i& Vector2i::operator*=(const Vector2i& p_v) { x *= p_v.x; y *= p_v.y; return *this; }
Vector2i& Vector2i::operator/=(const Vector2i& p_v) { x /= p_v.x; y /= p_v.y; return *this; }
Vector2i& Vector2i::operator%=(const Vector2i& p_v) { x %= p_v.x; y %= p_v.y; return *this; }
Vector2i& Vector2i::operator*=(int32_t p_scalar)    { x *= p_scalar; y *= p_scalar; return *this; }
Vector2i& Vector2i::operator/=(int32_t p_scalar)    { x /= p_scalar; y /= p_scalar; return *this; }
Vector2i& Vector2i::operator%=(int32_t p_scalar)    { x %= p_scalar; y %= p_scalar; return *this; }

bool Vector2i::operator==(const Vector2i& p_v) const { return (x == p_v.x) && (y == p_v.y); }
bool Vector2i::operator!=(const Vector2i& p_v) const { return !(*this == p_v); }
bool Vector2i::operator<(const Vector2i& p_v) const  { return (x == p_v.x) ? (y < p_v.y) : (x < p_v.x); }
bool Vector2i::operator<=(const Vector2i& p_v) const { return (x == p_v.x) ? (y <= p_v.y) : (x < p_v.x); }
bool Vector2i::operator>(const Vector2i& p_v) const  { return (x == p_v.x) ? (y > p_v.y) : (x > p_v.x); }
bool Vector2i::operator>=(const Vector2i& p_v) const { return (x == p_v.x) ? (y >= p_v.y) : (x > p_v.x); }

/*rect2*/

Rect2 Rect2::abs() const {
    Vector2 pos = position;
    Vector2 sz = size;

    // Corrige dimensiones negativas desplazando el origen al vertice superior izquierdo
    if (sz.x < 0.0f) {
        pos.x += sz.x;
        sz.x = -sz.x;
    }
    if (sz.y < 0.0f) {
        pos.y += sz.y;
        sz.y = -sz.y;
    }

    return Rect2(pos, sz);
}

bool Rect2::intersects(const Rect2& p_other) const {
    // Prueba de separacion por ejes (SAT 2D)
    if (position.x >= (p_other.position.x + p_other.size.x)) return false;
    if ((position.x + size.x) <= p_other.position.x) return false;
    if (position.y >= (p_other.position.y + p_other.size.y)) return false;
    if ((position.y + size.y) <= p_other.position.y) return false;
    return true;
}

bool Rect2::encloses(const Rect2& p_other) const {
    return (p_other.position.x >= position.x) &&
           (p_other.position.y >= position.y) &&
           ((p_other.position.x + p_other.size.x) <= (position.x + size.x)) &&
           ((p_other.position.y + p_other.size.y) <= (position.y + size.y));
}

Rect2 Rect2::intersection(const Rect2& p_other) const {
    if (!intersects(p_other)) {
        return Rect2();
    }

    Rect2 new_rect;
    new_rect.position.x = Math::max(position.x, p_other.position.x);
    new_rect.position.y = Math::max(position.y, p_other.position.y);

    Vector2 end = position + size;
    Vector2 other_end = p_other.position + p_other.size;

    new_rect.size.x = Math::min(end.x, other_end.x) - new_rect.position.x;
    new_rect.size.y = Math::min(end.y, other_end.y) - new_rect.position.y;

    return new_rect;
}

Rect2 Rect2::merge(const Rect2& p_other) const {
    Rect2 new_rect;
    new_rect.position.x = Math::min(position.x, p_other.position.x);
    new_rect.position.y = Math::min(position.y, p_other.position.y);

    Vector2 end = position + size;
    Vector2 other_end = p_other.position + p_other.size;

    new_rect.size.x = Math::max(end.x, other_end.x) - new_rect.position.x;
    new_rect.size.y = Math::max(end.y, other_end.y) - new_rect.position.y;

    return new_rect;
}

Rect2 Rect2::expand(const Vector2& p_vector) const {
    Vector2 begin = position;
    Vector2 end = position + size;

    // Amplia los limites del rectangulo para incluir el punto recibido
    if (p_vector.x < begin.x) begin.x = p_vector.x;
    if (p_vector.y < begin.y) begin.y = p_vector.y;
    if (p_vector.x > end.x)   end.x = p_vector.x;
    if (p_vector.y > end.y)   end.y = p_vector.y;

    return Rect2(begin, end - begin);
}

Rect2 Rect2::grow(float p_by) const {
    return grow_individual(p_by, p_by, p_by, p_by);
}

Rect2 Rect2::grow_individual(float p_left, float p_top, float p_right, float p_bottom) const {
    Rect2 res = *this;
    res.position.x -= p_left;
    res.position.y -= p_top;
    res.size.x += p_left + p_right;
    res.size.y += p_top + p_bottom;
    return res;
}

bool Rect2::is_equal_approx(const Rect2& p_other) const {
    return position.is_equal_approx(p_other.position) && size.is_equal_approx(p_other.size);
}