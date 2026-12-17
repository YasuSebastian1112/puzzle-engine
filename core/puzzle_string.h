// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include <string>
#include <string_view>
#include <functional>
#include <ostream>
#include <cstdint>

/*cadena base*/
using String = std::string;

/*stringname*/

// Identificador inmutable con hash FNV-1a de 64 bits para comparaciones en O(1)
struct StringName {
private:
    String m_name;
    uint64_t m_hash = 0;

    static constexpr uint64_t compute_fnv1a(std::string_view p_str) noexcept {
        uint64_t hash = 14695981039346656037ULL;
        for (char c : p_str) {
            hash ^= static_cast<uint8_t>(c);
            hash *= 1099511628211ULL;
        }
        return hash;
    }

public:
    /*constructores*/
    StringName() : m_name(""), m_hash(compute_fnv1a("")) {}

    StringName(const char* p_str)
        : m_name(p_str ? p_str : ""), m_hash(compute_fnv1a(m_name)) {}

    StringName(const String& p_str)
        : m_name(p_str), m_hash(compute_fnv1a(p_str)) {}

    StringName(std::string_view p_str)
        : m_name(p_str), m_hash(compute_fnv1a(p_str)) {}

    /*consultas*/
    const String& get_string() const { return m_name; }
    const char* c_str() const { return m_name.c_str(); }
    uint64_t get_hash() const noexcept { return m_hash; }
    bool is_empty() const noexcept { return m_name.empty(); }

    operator const String&() const { return m_name; }

    /*operadores*/
    bool operator==(const StringName& p_other) const noexcept {
        return m_hash == p_other.m_hash;
    }

    bool operator!=(const StringName& p_other) const noexcept {
        return m_hash != p_other.m_hash;
    }

    bool operator==(std::string_view p_other) const noexcept {
        return m_hash == compute_fnv1a(p_other);
    }

    bool operator!=(std::string_view p_other) const noexcept {
        return m_hash != compute_fnv1a(p_other);
    }

    bool operator<(const StringName& p_other) const noexcept {
        return m_hash < p_other.m_hash;
    }

    friend std::ostream& operator<<(std::ostream& p_os, const StringName& p_sn) {
        return p_os << p_sn.m_name;
    }
};

/*hashers*/

struct StringNameHasher {
    size_t operator()(const StringName& p_sn) const noexcept {
        return static_cast<size_t>(p_sn.get_hash());
    }
};

namespace std {
    template <>
    struct hash<StringName> {
        size_t operator()(const StringName& p_sn) const noexcept {
            return static_cast<size_t>(p_sn.get_hash());
        }
    };
}