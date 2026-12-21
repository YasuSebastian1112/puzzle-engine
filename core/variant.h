// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#pragma once

#include <string>
#include <cstdint>
#include <new>
#include <utility>

#include "mathematics/math_2d.h"
#include "mathematics/transform_2d.h"
#include "mathematics/curve.h"
#include "color.h"

using String = std::string;

class Object;

/*variant*/

// Contenedor polimorfico compacto de tipos basicos y matematicos del motor
class Variant {
public:
    /*tipos*/
    enum class Type : uint8_t {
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
    Variant() noexcept : type(Type::NIL) {}
    Variant(bool p_v) noexcept : type(Type::BOOL) { data.val_bool = p_v; }
    Variant(int64_t p_v) noexcept : type(Type::INT) { data.val_int = p_v; }
    Variant(int32_t p_v) noexcept : type(Type::INT) { data.val_int = static_cast<int64_t>(p_v); }
    Variant(double p_v) noexcept : type(Type::FLOAT) { data.val_float = p_v; }
    Variant(float p_v) noexcept : type(Type::FLOAT) { data.val_float = static_cast<double>(p_v); }

    Variant(const String& p_v) : type(Type::STRING) {
        new (&data.val_string) String(p_v);
    }

    Variant(String&& p_v) noexcept : type(Type::STRING) {
        new (&data.val_string) String(std::move(p_v));
    }

    Variant(const char* p_v) : type(Type::STRING) {
        new (&data.val_string) String(p_v ? p_v : "");
    }

    Variant(const Vector2& p_v) noexcept : type(Type::VECTOR2) { data.val_vector2 = p_v; }
    Variant(const Vector2i& p_v) noexcept : type(Type::VECTOR2I) { data.val_vector2i = p_v; }
    Variant(const Rect2& p_v) noexcept : type(Type::RECT2) { data.val_rect2 = p_v; }
    Variant(const Transform2D& p_v) noexcept : type(Type::TRANSFORM2D) { data.val_transform2d = p_v; }
    Variant(const Color& p_v) noexcept : type(Type::COLOR) { data.val_color = p_v; }
    Variant(const CurveBezier2D& p_v) : type(Type::CURVE2D) { data.val_curve = new CurveBezier2D(p_v); }
    Variant(Object* p_v) noexcept : type(Type::OBJECT) { data.val_object = p_v; }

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

    static const char* get_type_name(Type p_type) {
        switch (p_type) {
            case Type::NIL:         return "Nil";
            case Type::BOOL:        return "Bool";
            case Type::INT:         return "Int";
            case Type::FLOAT:       return "Float";
            case Type::STRING:      return "String";
            case Type::VECTOR2:     return "Vector2";
            case Type::VECTOR2I:    return "Vector2i";
            case Type::RECT2:       return "Rect2";
            case Type::TRANSFORM2D: return "Transform2D";
            case Type::CURVE2D:     return "Curve2D";
            case Type::COLOR:       return "Color";
            case Type::OBJECT:      return "Object";
            default:                return "Unknown";
        }
    }

    bool as_bool() const { return (type == Type::BOOL) ? data.val_bool : false; }

    int64_t as_int() const {
        if (type == Type::INT)   return data.val_int;
        if (type == Type::FLOAT) return static_cast<int64_t>(data.val_float);
        if (type == Type::BOOL)  return data.val_bool ? 1 : 0;
        return 0;
    }

    double as_float() const {
        if (type == Type::FLOAT) return data.val_float;
        if (type == Type::INT)   return static_cast<double>(data.val_int);
        return 0.0;
    }

    const String& as_string() const {
        static const String k_empty;
        return (type == Type::STRING) ? data.val_string : k_empty;
    }

    Vector2 as_vector2() const         { return (type == Type::VECTOR2)     ? data.val_vector2     : Vector2::ZERO; }
    Vector2i as_vector2i() const       { return (type == Type::VECTOR2I)    ? data.val_vector2i    : Vector2i::ZERO; }
    Rect2 as_rect2() const             { return (type == Type::RECT2)       ? data.val_rect2       : Rect2(); }
    Transform2D as_transform2d() const { return (type == Type::TRANSFORM2D) ? data.val_transform2d : Transform2D::IDENTITY; }
    Color as_color() const             { return (type == Type::COLOR)       ? data.val_color       : Color::white(); }
    Object* as_object() const          { return (type == Type::OBJECT)      ? data.val_object      : nullptr; }

    const CurveBezier2D& as_curve2d() const {
        static const CurveBezier2D empty_curve;
        return (type == Type::CURVE2D && data.val_curve) ? *data.val_curve : empty_curve;
    }

    // Representacion legible para consola, depuracion y senales
    String to_string() const {
        switch (type) {
            case Type::NIL:      return "null";
            case Type::BOOL:     return data.val_bool ? "true" : "false";
            case Type::INT:      return std::to_string(data.val_int);
            case Type::FLOAT:    return std::to_string(data.val_float);
            case Type::STRING:   return data.val_string;
            case Type::VECTOR2:  return "(" + std::to_string(data.val_vector2.x) + ", " + std::to_string(data.val_vector2.y) + ")";
            case Type::VECTOR2I: return "(" + std::to_string(data.val_vector2i.x) + ", " + std::to_string(data.val_vector2i.y) + ")";
            case Type::COLOR:    return "Color(" + std::to_string(data.val_color.r) + ", " + std::to_string(data.val_color.g) + ", " +
                                        std::to_string(data.val_color.b) + ", " + std::to_string(data.val_color.a) + ")";
            case Type::OBJECT:   return data.val_object ? "<Object>" : "null";
            default:             return get_type_name(type);
        }
    }

    /*operadores de comparacion*/
    bool operator==(const Variant& p_o) const {
        if (type != p_o.type) return false;
        switch (type) {
            case Type::NIL:      return true;
            case Type::BOOL:     return data.val_bool == p_o.data.val_bool;
            case Type::INT:      return data.val_int == p_o.data.val_int;
            case Type::FLOAT:    return data.val_float == p_o.data.val_float;
            case Type::STRING:   return data.val_string == p_o.data.val_string;
            case Type::VECTOR2:  return data.val_vector2 == p_o.data.val_vector2;
            case Type::VECTOR2I: return data.val_vector2i == p_o.data.val_vector2i;
            case Type::RECT2:    return data.val_rect2 == p_o.data.val_rect2;
            case Type::COLOR:    return data.val_color == p_o.data.val_color;
            case Type::OBJECT:   return data.val_object == p_o.data.val_object;
            default:             return false;
        }
    }

    bool operator!=(const Variant& p_o) const { return !(*this == p_o); }

private:
    /*almacenamiento interno compacto (String vive dentro de la union)*/
    union Storage {
        bool val_bool;
        int64_t val_int;
        double val_float;
        String val_string;

        Vector2 val_vector2;
        Vector2i val_vector2i;
        Rect2 val_rect2;
        Transform2D val_transform2d;
        Color val_color;
        CurveBezier2D* val_curve;
        Object* val_object;

        Storage() noexcept {}
        ~Storage() noexcept {}
    };

    void clear() noexcept {
        if (type == Type::STRING) {
            data.val_string.~basic_string();
        } else if (type == Type::CURVE2D && data.val_curve) {
            delete data.val_curve;
            data.val_curve = nullptr;
        }
        type = Type::NIL;
    }

    void copy_from(const Variant& p_other) {
        type = p_other.type;
        switch (p_other.type) {
            case Type::BOOL:        data.val_bool = p_other.data.val_bool; break;
            case Type::INT:         data.val_int = p_other.data.val_int; break;
            case Type::FLOAT:       data.val_float = p_other.data.val_float; break;
            case Type::STRING:      new (&data.val_string) String(p_other.data.val_string); break;
            case Type::VECTOR2:     data.val_vector2 = p_other.data.val_vector2; break;
            case Type::VECTOR2I:    data.val_vector2i = p_other.data.val_vector2i; break;
            case Type::RECT2:       data.val_rect2 = p_other.data.val_rect2; break;
            case Type::TRANSFORM2D: data.val_transform2d = p_other.data.val_transform2d; break;
            case Type::COLOR:       data.val_color = p_other.data.val_color; break;
            case Type::CURVE2D:     data.val_curve = p_other.data.val_curve ? new CurveBezier2D(*p_other.data.val_curve) : nullptr; break;
            case Type::OBJECT:      data.val_object = p_other.data.val_object; break;
            default: break;
        }
    }

    void move_from(Variant&& p_other) noexcept {
        type = p_other.type;
        switch (p_other.type) {
            case Type::BOOL:        data.val_bool = p_other.data.val_bool; break;
            case Type::INT:         data.val_int = p_other.data.val_int; break;
            case Type::FLOAT:       data.val_float = p_other.data.val_float; break;
            case Type::STRING:      new (&data.val_string) String(std::move(p_other.data.val_string)); p_other.data.val_string.~basic_string(); break;
            case Type::VECTOR2:     data.val_vector2 = p_other.data.val_vector2; break;
            case Type::VECTOR2I:    data.val_vector2i = p_other.data.val_vector2i; break;
            case Type::RECT2:       data.val_rect2 = p_other.data.val_rect2; break;
            case Type::TRANSFORM2D: data.val_transform2d = p_other.data.val_transform2d; break;
            case Type::COLOR:       data.val_color = p_other.data.val_color; break;
            case Type::CURVE2D:     data.val_curve = p_other.data.val_curve; p_other.data.val_curve = nullptr; break;
            case Type::OBJECT:      data.val_object = p_other.data.val_object; break;
            default: break;
        }
        p_other.type = Type::NIL;
    }

    Storage data;
    Type type = Type::NIL;
};