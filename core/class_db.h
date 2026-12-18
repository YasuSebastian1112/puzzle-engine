// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include <string>
#include <unordered_map>
#include <functional>
#include <vector>
#include <type_traits>
#include "property_converter.h"

class Object;

/*metadatos de reflexion*/

struct SignalInfo {
    std::string name;
    std::vector<std::string> arguments;
};

using MethodCallback = std::function<void(Object*, const std::vector<Variant>&)>;

struct EnumConstantInfo {
    std::string name;
    int64_t value = 0;
};

// Descriptor de propiedad con tipo, pista visual y callbacks de serializacion
struct PropertyInfo {
    std::string name;
    PropertyType type = PropertyType::Nil;
    PropertyHint hint = PropertyHint::None;
    std::string hint_string;
    std::function<void(Object*, const std::vector<std::string>&)> setter;
    std::function<std::string(const Object*)> getter;
    std::function<std::vector<std::string>(const Object*)> getter_args;
};

struct ClassInfo {
    std::string name;
    std::string parent_class;
    std::function<Object*()> creator;
    std::unordered_map<std::string, PropertyInfo> properties;
    std::unordered_map<std::string, SignalInfo> signals;
    std::unordered_map<std::string, MethodCallback> methods;
    std::unordered_map<std::string, std::vector<EnumConstantInfo>> enums;
};

class ClassDB {
public:
    /*ciclo de vida*/
    static ClassDB& get_singleton() {
        static ClassDB singleton;
        return singleton;
    }

    /*registro de clases y miembros*/

    template <typename T>
    static void register_class() {
        std::string class_name = T::get_class_static();
        std::string parent_name = T::get_parent_class_static();

        std::function<Object*()> factory = nullptr;
        if constexpr (std::is_default_constructible_v<T>) {
            factory = []() -> Object* { return new T(); };
        }

        get_singleton().register_class_internal(class_name, parent_name, std::move(factory));
        T::_bind_methods();
    }

    template <typename T, typename PropType, typename RetType>
    static void add_property(
        const std::string& p_prop_name,
        void (T::*p_setter)(PropType),
        RetType (T::*p_getter)() const,
        PropertyHint p_hint = PropertyHint::None,
        const std::string& p_hint_string = ""
    ) {
        using CleanType = std::decay_t<PropType>;
        _register_property_impl<T, CleanType>(
            p_prop_name,
            [p_setter](T* p_inst, const CleanType& p_val) { (p_inst->*p_setter)(p_val); },
            p_getter,
            p_hint,
            p_hint_string
        );
    }

    template <typename T, typename PropType, typename RetType>
    static void add_property(
        const std::string& p_prop_name,
        void (T::*p_setter)(const PropType&),
        RetType (T::*p_getter)() const,
        PropertyHint p_hint = PropertyHint::None,
        const std::string& p_hint_string = ""
    ) {
        using CleanType = std::decay_t<PropType>;
        _register_property_impl<T, CleanType>(
            p_prop_name,
            [p_setter](T* p_inst, const CleanType& p_val) { (p_inst->*p_setter)(p_val); },
            p_getter,
            p_hint,
            p_hint_string
        );
    }

    template <typename T, typename EnumType>
    static void bind_enum_constant(const std::string& p_enum_name, const std::string& p_const_name, EnumType p_value) {
        static_assert(std::is_enum_v<EnumType>, "bind_enum_constant requiere un tipo enum.");
        get_singleton().add_enum_constant_internal(
            T::get_class_static(),
            p_enum_name,
            p_const_name,
            static_cast<int64_t>(p_value)
        );
    }

    template <typename T>
    static void add_signal(const std::string& p_signal_name, const std::vector<std::string>& p_args = {}) {
        SignalInfo sig{ p_signal_name, p_args };
        get_singleton().add_signal_internal(T::get_class_static(), sig);
    }

    template <typename T>
    static void bind_method(const std::string& p_method_name, void (T::*p_method)()) {
        MethodCallback cb = [p_method](Object* p_obj, const std::vector<Variant>&) {
            if (T* instance = static_cast<T*>(p_obj)) {
                (instance->*p_method)();
            }
        };
        get_singleton().add_method_internal(T::get_class_static(), p_method_name, std::move(cb));
    }

    template <typename T>
    static void bind_method(const std::string& p_method_name, void (T::*p_method)(const std::vector<Variant>&)) {
        MethodCallback cb = [p_method](Object* p_obj, const std::vector<Variant>& p_args) {
            if (T* instance = static_cast<T*>(p_obj)) {
                (instance->*p_method)(p_args);
            }
        };
        get_singleton().add_method_internal(T::get_class_static(), p_method_name, std::move(cb));
    }

    /*instanciacion y consultas*/
    Object* instantiate(const std::string& p_class_name) const;
    bool can_instantiate(const std::string& p_class_name) const;
    std::vector<std::string> get_registered_classes() const;
    const ClassInfo* get_class_info(const std::string& p_class_name) const;

    /*propiedades, senales y metodos*/
    bool set_property(Object* p_obj, const std::string& p_class_name, const std::string& p_prop_name, const std::vector<std::string>& p_args);
    std::string get_property(const Object* p_obj, const std::string& p_class_name, const std::string& p_prop_name) const;
    std::vector<std::string> get_property_args(const Object* p_obj, const std::string& p_class_name, const std::string& p_prop_name) const;
    std::vector<std::pair<std::string, std::vector<std::string>>> get_property_list(const std::string& p_class_name) const;

    /*soporte para inspector ui*/
    std::vector<std::pair<std::string, std::vector<PropertyInfo>>> get_property_info_list(const std::string& p_class_name) const;
    const PropertyInfo* get_property_info(const std::string& p_class_name, const std::string& p_prop_name) const;
    std::vector<EnumConstantInfo> get_enum_constants(const std::string& p_class_name, const std::string& p_enum_name) const;

    bool has_signal(const std::string& p_class_name, const std::string& p_signal_name) const;
    std::vector<std::pair<std::string, std::vector<SignalInfo>>> get_signal_list(const std::string& p_class_name) const;
    bool call_method(Object* p_obj, const std::string& p_class_name, const std::string& p_method_name, const std::vector<Variant>& p_args = {}) const;

private:
    /*estado interno*/
    ClassDB() = default;
    ~ClassDB() = default;

    template <typename T, typename CleanType, typename SetterFn, typename RetType>
    static void _register_property_impl(
        const std::string& p_prop_name,
        SetterFn p_setter_fn,
        RetType (T::*p_getter)() const,
        PropertyHint p_hint,
        const std::string& p_hint_string
    ) {
        PropertyInfo prop;
        prop.name = p_prop_name;
        prop.type = PropertyConverter<CleanType>::get_type();
        prop.hint = (p_hint == PropertyHint::None && prop.type == PropertyType::Enum) ? PropertyHint::Enum : p_hint;
        prop.hint_string = p_hint_string;

        prop.setter = [p_setter_fn](Object* p_obj, const std::vector<std::string>& p_args) {
            if (T* instance = static_cast<T*>(p_obj)) {
                p_setter_fn(instance, PropertyConverter<CleanType>::from_args(p_args));
            }
        };

        prop.getter = [p_getter](const Object* p_obj) -> std::string {
            if (const T* instance = static_cast<const T*>(p_obj)) {
                return PropertyConverter<CleanType>::to_string((instance->*p_getter)());
            }
            return "";
        };

        // Callback simetrico para serializacion de escenas en formato de tokens
        prop.getter_args = [p_getter](const Object* p_obj) -> std::vector<std::string> {
            if (const T* instance = static_cast<const T*>(p_obj)) {
                return PropertyConverter<CleanType>::to_args((instance->*p_getter)());
            }
            return {};
        };

        get_singleton().add_property_internal(T::get_class_static(), prop);
    }

    void register_class_internal(const std::string& p_class_name, const std::string& p_parent_name, std::function<Object*()> p_creator);
    void add_property_internal(const std::string& p_class_name, const PropertyInfo& p_prop);
    void add_enum_constant_internal(const std::string& p_class_name, const std::string& p_enum_name, const std::string& p_const_name, int64_t p_value);
    void add_signal_internal(const std::string& p_class_name, const SignalInfo& p_sig);
    void add_method_internal(const std::string& p_class_name, const std::string& p_method_name, MethodCallback p_cb);

    std::unordered_map<std::string, ClassInfo> classes;
};