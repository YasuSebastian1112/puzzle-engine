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

struct SignalInfo {
    std::string name;
    std::vector<std::string> arguments;
};

using MethodCallback = std::function<void(Object*, const std::vector<Variant>&)>;

struct PropertyInfo {
    std::string name;
    std::function<void(Object*, const std::vector<std::string>&)> setter;
    std::function<std::string(const Object*)> getter;
};

struct ClassInfo {
    std::string name;
    std::string parent_class;
    std::unordered_map<std::string, PropertyInfo> properties;
    std::unordered_map<std::string, SignalInfo> signals;
    std::unordered_map<std::string, MethodCallback> methods;
};

class ClassDB {
public:
    static ClassDB& get_singleton() {
        static ClassDB singleton;
        return singleton;
    }

    template <typename T>
    static void register_class() {
        std::string class_name = T::get_class_static();
        std::string parent_name = T::get_parent_class_static();

        get_singleton().register_class_internal(class_name, parent_name);
        T::_bind_methods();
    }

    
    template <typename T, typename PropType, typename RetType>
    static void add_property(
        const std::string& prop_name,
        void (T::*setter)(PropType),
        RetType (T::*getter)() const
    ) {
        using CleanType = std::decay_t<PropType>;

        PropertyInfo prop;
        prop.name = prop_name;

        prop.setter = [setter](Object* obj, const std::vector<std::string>& args) {
            T* instance = static_cast<T*>(obj);
            if (instance) {
                (instance->*setter)(PropertyConverter<CleanType>::from_args(args));
            }
        };

        prop.getter = [getter](const Object* obj) -> std::string {
            const T* instance = static_cast<const T*>(obj);
            if (instance) {
                return PropertyConverter<CleanType>::to_string((instance->*getter)());
            }
            return "";
        };

        get_singleton().add_property_internal(T::get_class_static(), prop);
    }

    template <typename T, typename PropType, typename RetType>
    static void add_property(
        const std::string& prop_name,
        void (T::*setter)(const PropType&),
        RetType (T::*getter)() const
    ) {
        using CleanType = std::decay_t<PropType>;

        PropertyInfo prop;
        prop.name = prop_name;

        prop.setter = [setter](Object* obj, const std::vector<std::string>& args) {
            T* instance = static_cast<T*>(obj);
            if (instance) {
                (instance->*setter)(PropertyConverter<CleanType>::from_args(args));
            }
        };

        prop.getter = [getter](const Object* obj) -> std::string {
            const T* instance = static_cast<const T*>(obj);
            if (instance) {
                return PropertyConverter<CleanType>::to_string((instance->*getter)());
            }
            return "";
        };

        get_singleton().add_property_internal(T::get_class_static(), prop);
    }

    template <typename T>
    static void add_signal(const std::string& signal_name, const std::vector<std::string>& args = {}) {
        SignalInfo sig{ signal_name, args };
        get_singleton().add_signal_internal(T::get_class_static(), sig);
    }

    template <typename T>
    static void bind_method(const std::string& method_name, void (T::*method)()) {
        MethodCallback cb = [method](Object* obj, const std::vector<Variant>&) {
            if (T* instance = static_cast<T*>(obj)) {
                (instance->*method)();
            }
        };
        get_singleton().add_method_internal(T::get_class_static(), method_name, std::move(cb));
    }

    template <typename T>
    static void bind_method(const std::string& method_name, void (T::*method)(const std::vector<Variant>&)) {
        MethodCallback cb = [method](Object* obj, const std::vector<Variant>& args) {
            if (T* instance = static_cast<T*>(obj)) {
                (instance->*method)(args);
            }
        };
        get_singleton().add_method_internal(T::get_class_static(), method_name, std::move(cb));
    }

    bool set_property(Object* obj, const std::string& class_name, const std::string& prop_name, const std::vector<std::string>& args);
    std::string get_property(const Object* obj, const std::string& class_name, const std::string& prop_name) const;
    const ClassInfo* get_class_info(const std::string& class_name) const;
    std::vector<std::pair<std::string, std::vector<std::string>>> get_property_list(const std::string& class_name) const;
    bool has_signal(const std::string& class_name, const std::string& signal_name) const;
    std::vector<std::pair<std::string, std::vector<SignalInfo>>> get_signal_list(const std::string& class_name) const;
    bool call_method(Object* obj, const std::string& class_name, const std::string& method_name, const std::vector<Variant>& args = {}) const;



private:
    ClassDB() = default;
    ~ClassDB() = default;

    void register_class_internal(const std::string& class_name, const std::string& parent_name);
    void add_property_internal(const std::string& class_name, const PropertyInfo& prop);

    void add_signal_internal(const std::string& class_name, const SignalInfo& sig);
    void add_method_internal(const std::string& class_name, const std::string& method_name, MethodCallback cb);

    std::unordered_map<std::string, ClassInfo> classes;
};

template <typename T> // generica, para cada recurso nuveo 
struct PropertyConverter<Ref<T>> {
    static Ref<T> from_args(const std::vector<std::string>& args) {
        (void)args;
        return Ref<T>();
    }

    static std::string to_string(const Ref<T>& val) {
        if (!val.is_valid()) {
            return "null";
        }
        return std::string("<") + val->get_class_name() + ">";
    }
};