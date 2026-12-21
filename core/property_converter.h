// =============================================================================
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#pragma once

#include <string>
#include <vector>
#include <type_traits>
#include <cstdint>
#include "core/mathematics/math_2d.h"
#include "core/mathematics/transform_2d.h"
#include "core/color.h"
#include "classes/resources/texture_2d.h"
#include "classes/resources/font_resource.h"

/*tipos, pistas y banderas de uso de propiedades*/

// Tipo semantico de propiedad para construir controles automaticos en el inspector
enum class PropertyType : uint8_t {
    Nil,
    Bool,
    Int,
    Float,
    String,
    Vector2,
    Vector2i,
    Rect2,
    Color,
    Enum,
    Resource,
    Object
};

// Pista visual opcional para personalizar el widget del inspector
enum class PropertyHint : uint8_t {
    None,
    Range,
    Enum,
    Flags,
    File,
    Dir,
    ColorNoAlpha,
    MultilineText,
    ResourceType
};

// Mascara de bits que define si la propiedad se serializa, se edita o es solo lectura
enum class PropertyUsage : uint8_t {
    None     = 0,
    Storage  = 1u << 0, // Se guarda en archivos .pzs
    Editor   = 1u << 1, // Se muestra en el Inspector
    ReadOnly = 1u << 2, // Visible en el Inspector pero no editable
    Default  = Storage | Editor
};

inline constexpr PropertyUsage operator|(PropertyUsage p_a, PropertyUsage p_b) {
    return static_cast<PropertyUsage>(static_cast<uint8_t>(p_a) | static_cast<uint8_t>(p_b));
}

inline constexpr bool has_usage(PropertyUsage p_flags, PropertyUsage p_bit) {
    return (static_cast<uint8_t>(p_flags) & static_cast<uint8_t>(p_bit)) != 0;
}

/*conversor generico*/

template <typename T, typename Enable = void>
struct PropertyConverter;

/*tipos primitivos*/

template <>
struct PropertyConverter<float> {
    static constexpr PropertyType get_type() { return PropertyType::Float; }

    static float from_args(const std::vector<std::string>& p_args) {
        if (p_args.empty()) return 0.0f;
        try { return std::stof(p_args[0]); } catch (...) { return 0.0f; }
    }

    static std::string to_string(float p_val)             { return std::to_string(p_val); }
    static std::vector<std::string> to_args(float p_val)  { return { std::to_string(p_val) }; }
};

template <>
struct PropertyConverter<double> {
    static constexpr PropertyType get_type() { return PropertyType::Float; }

    static double from_args(const std::vector<std::string>& p_args) {
        if (p_args.empty()) return 0.0;
        try { return std::stod(p_args[0]); } catch (...) { return 0.0; }
    }

    static std::string to_string(double p_val)            { return std::to_string(p_val); }
    static std::vector<std::string> to_args(double p_val) { return { std::to_string(p_val) }; }
};

template <>
struct PropertyConverter<int> {
    static constexpr PropertyType get_type() { return PropertyType::Int; }

    static int from_args(const std::vector<std::string>& p_args) {
        if (p_args.empty()) return 0;
        try { return std::stoi(p_args[0]); } catch (...) { return 0; }
    }

    static std::string to_string(int p_val)               { return std::to_string(p_val); }
    static std::vector<std::string> to_args(int p_val)    { return { std::to_string(p_val) }; }
};

template <>
struct PropertyConverter<int64_t> {
    static constexpr PropertyType get_type() { return PropertyType::Int; }

    static int64_t from_args(const std::vector<std::string>& p_args) {
        if (p_args.empty()) return 0;
        try { return std::stoll(p_args[0]); } catch (...) { return 0; }
    }

    static std::string to_string(int64_t p_val)            { return std::to_string(p_val); }
    static std::vector<std::string> to_args(int64_t p_val) { return { std::to_string(p_val) }; }
};

template <>
struct PropertyConverter<uint32_t> {
    static constexpr PropertyType get_type() { return PropertyType::Int; }

    static uint32_t from_args(const std::vector<std::string>& p_args) {
        if (p_args.empty()) return 0;
        try { return static_cast<uint32_t>(std::stoul(p_args[0])); } catch (...) { return 0; }
    }

    static std::string to_string(uint32_t p_val)            { return std::to_string(p_val); }
    static std::vector<std::string> to_args(uint32_t p_val) { return { std::to_string(p_val) }; }
};

template <>
struct PropertyConverter<bool> {
    static constexpr PropertyType get_type() { return PropertyType::Bool; }

    static bool from_args(const std::vector<std::string>& p_args) {
        if (p_args.empty()) return false;
        return (p_args[0] == "true" || p_args[0] == "1");
    }

    static std::string to_string(bool p_val)             { return p_val ? "true" : "false"; }
    static std::vector<std::string> to_args(bool p_val)  { return { p_val ? "true" : "false" }; }
};

template <>
struct PropertyConverter<std::string> {
    static constexpr PropertyType get_type() { return PropertyType::String; }

    static std::string from_args(const std::vector<std::string>& p_args) {
        return p_args.empty() ? "" : p_args[0];
    }

    static std::string to_string(const std::string& p_val)            { return p_val; }
    static std::vector<std::string> to_args(const std::string& p_val) { return { p_val }; }
};

/*enums genericos*/

// Especializacion SFINAE para cualquier enum o enum class del motor
template <typename T>
struct PropertyConverter<T, std::enable_if_t<std::is_enum_v<T>>> {
    using Underlying = std::underlying_type_t<T>;

    static constexpr PropertyType get_type() { return PropertyType::Enum; }

    static T from_args(const std::vector<std::string>& p_args) {
        if (p_args.empty()) return static_cast<T>(0);
        try { return static_cast<T>(std::stoll(p_args[0])); } catch (...) { return static_cast<T>(0); }
    }

    static std::string to_string(T p_val)            { return std::to_string(static_cast<Underlying>(p_val)); }
    static std::vector<std::string> to_args(T p_val) { return { std::to_string(static_cast<Underlying>(p_val)) }; }
};

/*estructuras matematicas y color*/

template <>
struct PropertyConverter<Vector2> {
    static constexpr PropertyType get_type() { return PropertyType::Vector2; }

    static Vector2 from_args(const std::vector<std::string>& p_args) {
        if (p_args.empty()) return Vector2::ZERO;
        try {
            if (p_args.size() == 1) {
                float v = std::stof(p_args[0]);
                return Vector2(v, v);
            }
            return Vector2(std::stof(p_args[0]), std::stof(p_args[1]));
        } catch (...) { return Vector2::ZERO; }
    }

    static std::string to_string(const Vector2& p_v) {
        return "(" + std::to_string(p_v.x) + ", " + std::to_string(p_v.y) + ")";
    }

    static std::vector<std::string> to_args(const Vector2& p_v) {
        return { std::to_string(p_v.x), std::to_string(p_v.y) };
    }
};

template <>
struct PropertyConverter<Vector2i> {
    static constexpr PropertyType get_type() { return PropertyType::Vector2i; }

    static Vector2i from_args(const std::vector<std::string>& p_args) {
        if (p_args.empty()) return Vector2i::ZERO;
        try {
            if (p_args.size() == 1) {
                int32_t v = std::stoi(p_args[0]);
                return Vector2i(v, v);
            }
            return Vector2i(std::stoi(p_args[0]), std::stoi(p_args[1]));
        } catch (...) { return Vector2i::ZERO; }
    }

    static std::string to_string(const Vector2i& p_v) {
        return "(" + std::to_string(p_v.x) + ", " + std::to_string(p_v.y) + ")";
    }

    static std::vector<std::string> to_args(const Vector2i& p_v) {
        return { std::to_string(p_v.x), std::to_string(p_v.y) };
    }
};

template <>
struct PropertyConverter<Rect2> {
    static constexpr PropertyType get_type() { return PropertyType::Rect2; }

    static Rect2 from_args(const std::vector<std::string>& p_args) {
        if (p_args.size() < 4) return Rect2();
        try {
            return Rect2(std::stof(p_args[0]), std::stof(p_args[1]), std::stof(p_args[2]), std::stof(p_args[3]));
        } catch (...) { return Rect2(); }
    }

    static std::string to_string(const Rect2& p_r) {
        return "[P: (" + std::to_string(p_r.position.x) + ", " + std::to_string(p_r.position.y) +
               ") S: (" + std::to_string(p_r.size.x) + ", " + std::to_string(p_r.size.y) + ")]";
    }

    static std::vector<std::string> to_args(const Rect2& p_r) {
        return {
            std::to_string(p_r.position.x), std::to_string(p_r.position.y),
            std::to_string(p_r.size.x),     std::to_string(p_r.size.y)
        };
    }
};

template <>
struct PropertyConverter<Color> {
    static constexpr PropertyType get_type() { return PropertyType::Color; }

    static Color from_args(const std::vector<std::string>& p_args) {
        if (p_args.empty()) return Color::white();
        if (p_args.size() == 1 && !p_args[0].empty() && p_args[0][0] == '#') {
            return Color::from_hex(p_args[0]);
        }
        try {
            if (p_args.size() == 1) {
                float v = std::stof(p_args[0]);
                return Color(v, v, v, 1.0f);
            }
            if (p_args.size() == 3) {
                return Color(std::stof(p_args[0]), std::stof(p_args[1]), std::stof(p_args[2]), 1.0f);
            }
            if (p_args.size() >= 4) {
                return Color(std::stof(p_args[0]), std::stof(p_args[1]), std::stof(p_args[2]), std::stof(p_args[3]));
            }
        } catch (...) {}
        return Color::white();
    }

    static std::string to_string(const Color& p_c) {
        return "Color(" + std::to_string(p_c.r) + ", " + std::to_string(p_c.g) + ", " +
               std::to_string(p_c.b) + ", " + std::to_string(p_c.a) + ")";
    }

    static std::vector<std::string> to_args(const Color& p_c) {
        return {
            std::to_string(p_c.r), std::to_string(p_c.g),
            std::to_string(p_c.b), std::to_string(p_c.a)
        };
    }
};

/*recursos tipados (exponen su clase automaticamente al Inspector)*/

template <typename T>
struct PropertyConverter<Ref<T>> {
    static constexpr PropertyType get_type() { return PropertyType::Resource; }

    // Expone el tipo concreto del recurso para que el Inspector filtre archivos/recursos validos
    static std::string get_resource_class_name() {
        return T::get_class_static();
    }

    static Ref<T> from_args(const std::vector<std::string>& p_args) {
        (void)p_args;
        return Ref<T>();
    }

    static std::string to_string(const Ref<T>& p_val) {
        if (!p_val.is_valid()) return "null";
        return std::string("<") + p_val->get_class_name() + ">";
    }

    static std::vector<std::string> to_args(const Ref<T>& p_val) {
        (void)p_val;
        return { "null" };
    }
};

template <>
struct PropertyConverter<Ref<Texture>> {
    static constexpr PropertyType get_type()     { return PropertyType::Resource; }
    static std::string get_resource_class_name() { return "Texture"; }

    static Ref<Texture> from_args(const std::vector<std::string>& p_args) {
        if (p_args.empty() || p_args[0] == "null" || p_args[0] == "none") {
            return Ref<Texture>();
        }
        bool filter_linear = (p_args.size() >= 2 && (p_args[1] == "linear" || p_args[1] == "true" || p_args[1] == "1"));
        Ref<Texture2D> tex = Texture2D::load_cached(p_args[0], filter_linear);
        return tex.is_valid() ? Ref<Texture>(tex) : Ref<Texture>();
    }

    static std::string to_string(const Ref<Texture>& p_val) {
        if (!p_val.is_valid()) return "null";
        const std::string& p = p_val->get_path();
        return std::string(p_val->get_class_name()) + "(" + (p.empty() ? "memory" : p) + ", " +
               std::to_string(p_val->get_width()) + "x" + std::to_string(p_val->get_height()) + ")";
    }

    static std::vector<std::string> to_args(const Ref<Texture>& p_val) {
        if (!p_val.is_valid() || p_val->get_path().empty()) return { "null" };
        return { p_val->get_path() };
    }
};

template <>
struct PropertyConverter<Ref<Texture2D>> {
    static constexpr PropertyType get_type()     { return PropertyType::Resource; }
    static std::string get_resource_class_name() { return "Texture2D"; }

    static Ref<Texture2D> from_args(const std::vector<std::string>& p_args) {
        if (p_args.empty() || p_args[0] == "null" || p_args[0] == "none") {
            return Ref<Texture2D>();
        }
        bool filter_linear = (p_args.size() >= 2 && (p_args[1] == "linear" || p_args[1] == "true" || p_args[1] == "1"));
        return Texture2D::load_cached(p_args[0], filter_linear);
    }

    static std::string to_string(const Ref<Texture2D>& p_val) {
        if (!p_val.is_valid()) return "null";
        const std::string& p = p_val->get_path();
        return "Texture2D(" + (p.empty() ? "memory" : p) + ", " +
               std::to_string(p_val->get_width()) + "x" + std::to_string(p_val->get_height()) + ")";
    }

    static std::vector<std::string> to_args(const Ref<Texture2D>& p_val) {
        if (!p_val.is_valid() || p_val->get_path().empty()) return { "null" };
        return { p_val->get_path() };
    }
};

template <>
struct PropertyConverter<Ref<FontResource>> {
    static constexpr PropertyType get_type()     { return PropertyType::Resource; }
    static std::string get_resource_class_name() { return "FontResource"; }

    static Ref<FontResource> from_args(const std::vector<std::string>& p_args) {
        if (p_args.empty() || p_args[0] == "null" || p_args[0] == "none") {
            return Ref<FontResource>();
        }
        uint32_t px_size = 16;
        if (p_args.size() >= 2) {
            try { px_size = static_cast<uint32_t>(std::stoul(p_args[1])); } catch (...) {}
        }
        if (p_args[0] == "default") {
            return FontResource::get_default_font(px_size);
        }
        return FontResource::load_cached(p_args[0], px_size);
    }

    static std::string to_string(const Ref<FontResource>& p_val) {
        if (!p_val.is_valid()) return "null";
        const std::string& p = p_val->get_path();
        return "FontResource(" + (p.empty() ? "embedded_default" : p) + ", " +
               std::to_string(p_val->get_font_size()) + "px)";
    }

    static std::vector<std::string> to_args(const Ref<FontResource>& p_val) {
        if (!p_val.is_valid()) return { "null" };
        const std::string& p = p_val->get_path();
        return { p.empty() ? "default" : p, std::to_string(p_val->get_font_size()) };
    }
};