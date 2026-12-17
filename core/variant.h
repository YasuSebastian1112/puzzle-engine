// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#pragma once

#include <string>
#include <cstdint>
#include <utility>

#include "mathematics/math_2d.h"
#include "mathematics/transform_2d.h"
#include "mathematics/curve.h"
#include "color.h"

using String = std::string;

class Object;

/*variant*/

// Contenedor polimorfico de tipos basicos y matematicos del motor
class Variant {
public:
    /*tipos*/
    enum class Type {
        NIL,
        BOOL,
        INT,
        FLOAT,
        STRING,

        VECTOR2,
        VECTOR2I,
        RECT2,
        TRANSFORM2D,
        CURVE2D,

        COLOR,
        OBJECT
    };

    /*constructores y ciclo de vida*/
    Variant() : type(Type::NIL) {}
    Variant(bool p_v) : type(Type::BOOL), val_bool(p_v) {}
    Variant(int64_t p_v) : type(Type::INT), val_int(p_v) {}
    Variant(int32_t p_v) : type(Type::INT), val_int(static_cast<int64_t>(p_v)) {}
    Variant(double p_v) : type(Type::FLOAT), val_float(p_v) {}
    Variant(float p_v) : type(Type::FLOAT), val_float(static_cast<double>(p_v)) {}
    Variant(const String& p_v) : type(Type::STRING), val_string(p_v) {}
    Variant(const char* p_v) : type(Type::STRING), val_string(p_v ? p_v : "") {}

    Variant(const Vector2& p_v) : type(Type::VECTOR2), val_vector2(p_v) {}
    Variant(const Vector2i& p_v) : type(Type::VECTOR2I), val_vector2i(p_v) {}
    Variant(const Rect2& p_v) : type(Type::RECT2), val_rect2(p_v) {}
    Variant(const Transform2D& p_v) : type(Type::TRANSFORM2D), val_transform2d(p_v) {}
    Variant(const Color& p_v) : type(Type::COLOR), val_color(p_v) {}
    Variant(const CurveBezier2D& p_v) : type(Type::CURVE2D), val_curve(new CurveBezier2D(p_v)) {}
    Variant(Object* p_v) : type(Type::OBJECT), val_object(p_v) {}

    Variant(const Variant& p_other) : type(Type::NIL) {
        copy_from(p_other);
    }

    Variant(Variant&& p_other) noexcept : type(Type::NIL) {
        move_from(std::move(p_other));
    }

    Variant& operator=(const Variant& p_other) {
        if (this != &p_other) {
            clear();
            copy_from(p_other);
        }
        return *this;
    }

    Variant& operator=(Variant&& p_other) noexcept {
        if (this != &p_other) {
            clear();
            move_from(std::move(p_other));
        }
        return *this;
    }

    ~Variant() {
        clear();
    }

    /*consultas y conversiones*/
    Type get_type() const { return type; }
    bool is_nil() const { return type == Type::NIL; }

    bool as_bool() const { return (type == Type::BOOL) ? val_bool : false; }

    int64_t as_int() const {
        if (type == Type::INT) return val_int;
        if (type == Type::FLOAT) return static_cast<int64_t>(val_float);
        if (type == Type::BOOL) return val_bool ? 1 : 0;
        return 0;
    }

    double as_float() const {
        if (type == Type::FLOAT) return val_float;
        if (type == Type::INT) return static_cast<double>(val_int);
        return 0.0;
    }

    const String& as_string() const { return val_string; }
    Vector2 as_vector2() const { return (type == Type::VECTOR2) ? val_vector2 : Vector2::ZERO; }
    Vector2i as_vector2i() const { return (type == Type::VECTOR2I) ? val_vector2i : Vector2i::ZERO; }
    Rect2 as_rect2() const { return (type == Type::RECT2) ? val_rect2 : Rect2(); }
    Transform2D as_transform2d() const { return (type == Type::TRANSFORM2D) ? val_transform2d : Transform2D::IDENTITY; }
    Color as_color() const { return (type == Type::COLOR) ? val_color : Color::white(); }
    Object* as_object() const { return (type == Type::OBJECT) ? val_object : nullptr; }

    const CurveBezier2D& as_curve2d() const {
        static const CurveBezier2D empty_curve;
        return (type == Type::CURVE2D && val_curve) ? *val_curve : empty_curve;
    }

private:
    /*estado interno*/
    void clear() {
        if (type == Type::CURVE2D && val_curve) {
            delete val_curve;
            val_curve = nullptr;
        } else if (type == Type::STRING) {
            val_string.clear();
        }
        type = Type::NIL;
    }

    // Copia unicamente el miembro activo de la union o el string segun el tipo
    void copy_from(const Variant& p_other) {
        type = p_other.type;

        switch (p_other.type) {
            case Type::BOOL:        val_bool = p_other.val_bool; break;
            case Type::INT:         val_int = p_other.val_int; break;
            case Type::FLOAT:       val_float = p_other.val_float; break;
            case Type::STRING:      val_string = p_other.val_string; break;
            case Type::VECTOR2:     val_vector2 = p_other.val_vector2; break;
            case Type::VECTOR2I:    val_vector2i = p_other.val_vector2i; break;
            case Type::RECT2:       val_rect2 = p_other.val_rect2; break;
            case Type::TRANSFORM2D: val_transform2d = p_other.val_transform2d; break;
            case Type::COLOR:       val_color = p_other.val_color; break;
            case Type::CURVE2D:     val_curve = p_other.val_curve ? new CurveBezier2D(*p_other.val_curve) : nullptr; break;
            case Type::OBJECT:      val_object = p_other.val_object; break;
            default: break;
        }
    }

    // Transfiere recursos dinamicos sin copiar memoria al mover un Variant
    void move_from(Variant&& p_other) noexcept {
        type = p_other.type;

        switch (p_other.type) {
            case Type::BOOL:        val_bool = p_other.val_bool; break;
            case Type::INT:         val_int = p_other.val_int; break;
            case Type::FLOAT:       val_float = p_other.val_float; break;
            case Type::STRING:      val_string = std::move(p_other.val_string); break;
            case Type::VECTOR2:     val_vector2 = p_other.val_vector2; break;
            case Type::VECTOR2I:    val_vector2i = p_other.val_vector2i; break;
            case Type::RECT2:       val_rect2 = p_other.val_rect2; break;
            case Type::TRANSFORM2D: val_transform2d = p_other.val_transform2d; break;
            case Type::COLOR:       val_color = p_other.val_color; break;
            case Type::CURVE2D:     val_curve = p_other.val_curve; p_other.val_curve = nullptr; break;
            case Type::OBJECT:      val_object = p_other.val_object; break;
            default: break;
        }

        p_other.type = Type::NIL;
    }

    Type type;

    union {
        bool val_bool;
        int64_t val_int;
        double val_float;

        Vector2 val_vector2;
        Vector2i val_vector2i;
        Rect2 val_rect2;
        Transform2D val_transform2d;
        Color val_color;
        CurveBezier2D* val_curve;

        Object* val_object;
    };

    String val_string;
};