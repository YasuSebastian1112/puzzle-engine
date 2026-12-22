// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include <cstdint>
#include <atomic>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>
#include <functional>
#include "core/variant.h"

/*macro rtti*/

// Macro de RTTI e introspeccion rapida para clases derivadas de Object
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
    /*tipos y estructuras*/
    using ObjectID = uint64_t;
    using SignalCallback = std::function<void(const std::vector<Variant>&)>;

    struct SignalConnection {
        SignalCallback callback;
        Object* target = nullptr;
        std::string method_name;
    };

    /*rtti y casting*/
    virtual const char* get_class_name() const { return "Object"; }
    virtual bool is_class(std::string_view p_name) const { return p_name == "Object"; }
    static const char* get_class_static() { return "Object"; }
    static const char* get_parent_class_static() { return ""; }
    static bool is_class_static(std::string_view p_name) { return p_name == "Object"; }
    static void _bind_methods();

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

    /*ciclo de vida*/
    Object();
    virtual ~Object();

    Object(const Object&) = delete;
    Object& operator=(const Object&) = delete;
    Object(Object&&) noexcept = default;
    Object& operator=(Object&&) noexcept = default;

    ObjectID get_instance_id() const { return instance_id; }
    void queue_free();
    bool is_queued_for_deletion() const { return (obj_flags & FLAG_QUEUED_FOR_DELETION) != 0; }
    virtual void notification(int p_notification) { (void)p_notification; }

    /*propiedades dinamicas*/
    bool set(const std::string& p_property, const std::vector<std::string>& p_args);
    std::string get(const std::string& p_property) const;

    /*senales*/
    void add_user_signal(const std::string& p_signal);
    bool has_signal(const std::string& p_signal) const;
    void connect(const std::string& p_signal, const SignalCallback& p_callback);
    void connect(const std::string& p_signal, Object* p_target, const std::string& p_method);
    void disconnect(const std::string& p_signal, Object* p_target, const std::string& p_method);
    void emit_signal(const std::string& p_signal, const std::vector<Variant>& p_args = {});
    void disconnect_all(const std::string& p_signal);

    /*metadatos*/
    void set_meta(const std::string& p_name, const Variant& p_value);
    Variant get_meta(const std::string& p_name, const Variant& p_default = Variant()) const;
    bool has_meta(const std::string& p_name) const;
    void remove_meta(const std::string& p_name);

private:
    /*banderas empaquetadas (1 byte)*/
    static constexpr uint8_t FLAG_QUEUED_FOR_DELETION = 1u << 0;

    /*estado interno (mapas alojados bajo demanda para ahorrar RAM en objetos simples)*/
    using SignalMap = std::unordered_map<std::string, std::vector<SignalConnection>>;
    using MetaMap   = std::unordered_map<std::string, Variant>;

    ObjectID instance_id;
    std::unique_ptr<SignalMap> signal_map;
    std::unique_ptr<MetaMap> metadata;
    uint8_t obj_flags = 0;

    static inline std::atomic<ObjectID> next_instance_id{1};
};