// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <functional>
#include "core/variant.h"

// Macro de RTTI e introspección rápida inspirada en la arquitectura de Godot
#define CLASS_TYPE(m_class, m_inherits)                                            \
private:                                                                           \
    void operator=(const m_class &);                                               \
public:                                                                            \
    virtual const char* get_class_name() const override {                          \
        return #m_class;                                                           \
    }                                                                              \
    virtual bool is_class(std::string_view p_name) const override {                \
        if (p_name == #m_class) return true;                                       \
        return m_inherits::is_class(p_name);                                       \
    }                                                                              \
    static const char* get_class_static() {                                        \
        return #m_class;                                                           \
    }                                                                              \
    static const char* get_parent_class_static() {                                 \
        return #m_inherits;                                                        \
    }                                                                              \
    static bool is_class_static(std::string_view p_name) {                         \
        if (p_name == #m_class) return true;                                       \
        return m_inherits::is_class_static(p_name);                                \
    }                                                                              \
    static void _bind_methods();

class Object {
public:


    using ObjectID = uint64_t;
    using SignalCallback = std::function<void(const std::vector<Variant>&)>;

    struct SignalConnection {
        SignalCallback callback;
        Object* target = nullptr;
        std::string method_name;
    };
    // RTTI BÁSICO DE LA RAÍZ
    virtual const char* get_class_name() const { return "Object"; }
    virtual bool is_class(std::string_view p_name) const { return p_name == "Object"; }
    static const char* get_class_static() { return "Object"; }
    static const char* get_parent_class_static() { return ""; }
    static bool is_class_static(std::string_view p_name) { return p_name == "Object"; }
    static void _bind_methods();

    // CASTING SEGURO
    template <typename T>
    static T* cast_to(Object* p_object) {
        if (!p_object) return nullptr;
        if (p_object->is_class(T::get_class_static())) {
            return static_cast<T*>(p_object);
        }
        return nullptr;
    }

    template <typename T>
    static const T* cast_to(const Object* p_object) {
        if (!p_object) return nullptr;
        if (p_object->is_class(T::get_class_static())) {
            return static_cast<const T*>(p_object);
        }
        return nullptr;
    }

    ObjectID get_instance_id() const { return instance_id; }

    // Destrucción diferida segura
    void queue_free();
    bool is_queued_for_deletion() const { return queued_for_deletion; }

    // SISTEMA DE PROPIEDADES DINÁMICAS (ClassDB)
    bool set(const std::string& p_property, const std::vector<std::string>& p_args);
    std::string get(const std::string& p_property) const;

    // SISTEMA DE SEÑALES / EVENTOS (Observer Pattern)
    void add_user_signal(const std::string& p_signal);
    bool has_signal(const std::string& p_signal) const;
    void connect(const std::string& p_signal, const SignalCallback& p_callback);
    void connect(const std::string& p_signal, Object* p_target, const std::string& p_method);
    void disconnect(const std::string& p_signal, Object* p_target, const std::string& p_method);
    void emit_signal(const std::string& p_signal, const std::vector<Variant>& p_args = {});
    void disconnect_all(const std::string& p_signal);

    // METADATOS Y PROPIEDADES DINÁMICAS (Variants)
    void set_meta(const std::string& p_name, const Variant& p_value);
    Variant get_meta(const std::string& p_name, const Variant& p_default = Variant()) const;
    bool has_meta(const std::string& p_name) const;
    void remove_meta(const std::string& p_name);

    // NOTIFICACIONES INTERNAS DEL MOTOR
    virtual void notification(int p_notification) {}

    // CONSTRUCTOR Y CICLO DE VIDA
    Object();
    virtual ~Object();

    // No copiable, pero movible (compatible con std::unique_ptr y std::vector)
    Object(const Object&) = delete;
    Object& operator=(const Object&) = delete;
    Object(Object&&) noexcept = default;
    Object& operator=(Object&&) noexcept = default;

private:
    using SignalMap = std::unordered_map<std::string, std::vector<SignalConnection>>;
    using MetaMap   = std::unordered_map<std::string, Variant>;

    ObjectID instance_id;
    std::unique_ptr<SignalMap> signal_map;
    std::unique_ptr<MetaMap> metadata;
    bool queued_for_deletion = false;

    static inline ObjectID next_instance_id = 1;
};