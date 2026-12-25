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

struct SignalArgInfo {
    std::string name;
    PropertyType type = PropertyType::Nil;
};

struct SignalInfo {
    std::string name;
    std::string category;
    std::vector<std::string> arguments;
    std::vector<SignalArgInfo> typed_arguments;
};

using MethodCallback = std::function<void(Object*, const std::vector<Variant>&)>;

struct MethodInfo {
    std::string name;
    std::string category = "General";
    std::vector<std::string> arguments;
    MethodCallback callback;
};

struct EnumConstantInfo {
    std::string name;
    int64_t value = 0;
};

// Descriptor completo de propiedad: tipo, pista visual, grupo/subgrupo y callbacks
struct PropertyInfo {
    std::string name;
    std::string group;
    std::string subgroup;
    PropertyType type = PropertyType::Nil;
    PropertyHint hint = PropertyHint::None;
    PropertyUsage usage = PropertyUsage::Default;
    std::string hint_string;
    std::function<void(Object*, const std::vector<std::string>&)> setter;
    std::function<std::string(const Object*)> getter;
    std::function<std::vector<std::string>(const Object*)> getter_args;
    std::function<Object*(const Object*)> getter_object;
    std::function<bool(Object*, Object*)> setter_object;
};

struct ClassInfo {
    std::string name;
    std::string parent_class;
    std::function<Object*()> creator;

    // Contexto activo al registrar propiedades en _bind_methods()
    std::string active_group;
    std::string active_subgroup;

    // Orden de declaracion para que el Inspector respete grupos y subgrupos como en Godot
    std::vector<std::string> property_order;
    std::unordered_map<std::string, PropertyInfo> properties;
    std::unordered_map<std::string, SignalInfo> signals;
    std::unordered_map<std::string, MethodInfo> methods;
    std::unordered_map<std::string, std::vector<EnumConstantInfo>> enums;
};

class ClassDB {
public:
    /*ciclo de vida*/
    static ClassDB& get_singleton() {
        static ClassDB singleton;
        return singleton;
    }

    /*registro de clases y organizacion en grupos*/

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

    // Abre un grupo desplegable en el Inspector (ej. "Layout", "Theme", "Visibility")
    template <typename T>
    static void add_property_group(const std::string& p_group_name) {
        get_singleton().set_active_group_internal(T::get_class_static(), p_group_name);
    }

    // Abre un subgrupo dentro del grupo actual (ej. "Transform" dentro de "Layout")
    template <typename T>
    static void add_property_subgroup(const std::string& p_subgroup_name) {
        get_singleton().set_active_subgroup_internal(T::get_class_static(), p_subgroup_name);
    }

    /*registro de propiedades*/

    template <typename T, typename PropType, typename RetType>
    static void add_property(
        const std::string& p_prop_name,
        void (T::*p_setter)(PropType),
        RetType (T::*p_getter)() const,
        PropertyHint p_hint = PropertyHint::None,
        const std::string& p_hint_string = "",
        PropertyUsage p_usage = PropertyUsage::Default
    ) {
        using CleanType = std::decay_t<PropType>;
        _register_property_impl<T, CleanType>(
            p_prop_name,
            [p_setter](T* p_inst, const CleanType& p_val) { (p_inst->*p_setter)(p_val); },
            p_getter,
            p_hint,
            p_hint_string,
            p_usage
        );
    }

    template <typename T, typename PropType, typename RetType>
    static void add_property(
        const std::string& p_prop_name,
        void (T::*p_setter)(const PropType&),
        RetType (T::*p_getter)() const,
        PropertyHint p_hint = PropertyHint::None,
        const std::string& p_hint_string = "",
        PropertyUsage p_usage = PropertyUsage::Default
    ) {
        using CleanType = std::decay_t<PropType>;
        _register_property_impl<T, CleanType>(
            p_prop_name,
            [p_setter](T* p_inst, const CleanType& p_val) { (p_inst->*p_setter)(p_val); },
            p_getter,
            p_hint,
            p_hint_string,
            p_usage
        );
    }

    /*registro de enums, senales y metodos clasificados*/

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
    static void add_signal(
        const std::string& p_signal_name,
        const std::vector<std::string>& p_args = {},
        const std::string& p_category = ""
    ) {
        SignalInfo sig;
        sig.name = p_signal_name;
        sig.category = p_category;
        sig.arguments = p_args;
        get_singleton().add_signal_internal(T::get_class_static(), std::move(sig));
    }

    template <typename T>
    static void add_signal_typed(
        const std::string& p_signal_name,
        const std::vector<SignalArgInfo>& p_typed_args,
        const std::string& p_category = ""
    ) {
        SignalInfo sig;
        sig.name = p_signal_name;
        sig.category = p_category;
        sig.typed_arguments = p_typed_args;
        for (const auto& a : p_typed_args) sig.arguments.push_back(a.name);
        get_singleton().add_signal_internal(T::get_class_static(), std::move(sig));
    }

    template <typename T>
    static void bind_method(
        const std::string& p_method_name,
        void (T::*p_method)(),
        const std::string& p_category = "General"
    ) {
        MethodInfo info;
        info.name = p_method_name;
        info.category = p_category;
        info.callback = [p_method](Object* p_obj, const std::vector<Variant>&) {
            if (T* instance = static_cast<T*>(p_obj)) {
                (instance->*p_method)();
            }
        };
        get_singleton().add_method_internal(T::get_class_static(), std::move(info));
    }

    template <typename T>
    static void bind_method(
        const std::string& p_method_name,
        void (T::*p_method)(const std::vector<Variant>&),
        const std::string& p_category = "General",
        const std::vector<std::string>& p_arg_names = {}
    ) {
        MethodInfo info;
        info.name = p_method_name;
        info.category = p_category;
        info.arguments = p_arg_names;
        info.callback = [p_method](Object* p_obj, const std::vector<Variant>& p_args) {
            if (T* instance = static_cast<T*>(p_obj)) {
                (instance->*p_method)(p_args);
            }
        };
        get_singleton().add_method_internal(T::get_class_static(), std::move(info));
    }

    /*instanciacion y consultas de jerarquia*/
    Object* instantiate(const std::string& p_class_name) const;
    bool can_instantiate(const std::string& p_class_name) const;
    bool class_exists(const std::string& p_class_name) const;
    std::string get_parent_class(const std::string& p_class_name) const;
    bool is_parent_class(const std::string& p_class_name, const std::string& p_inherits) const;
    std::vector<std::string> get_registered_classes() const;
    std::vector<std::string> get_inheriters_from_class(const std::string& p_base_class) const;
    const ClassInfo* get_class_info(const std::string& p_class_name) const;

    /*propiedades*/
    bool set_property(Object* p_obj, const std::string& p_class_name, const std::string& p_prop_name, const std::vector<std::string>& p_args);
    std::string get_property(const Object* p_obj, const std::string& p_class_name, const std::string& p_prop_name) const;
    std::vector<std::string> get_property_args(const Object* p_obj, const std::string& p_class_name, const std::string& p_prop_name) const;
    Object* get_property_object(const Object* p_obj, const std::string& p_class_name, const std::string& p_prop_name) const;
    bool set_property_object(Object* p_obj, const std::string& p_class_name, const std::string& p_prop_name, Object* p_value);
    std::vector<std::pair<std::string, std::vector<std::string>>> get_property_list(const std::string& p_class_name) const;
    std::vector<std::pair<std::string, std::vector<PropertyInfo>>> get_property_info_list(const std::string& p_class_name) const;
    const PropertyInfo* get_property_info(const std::string& p_class_name, const std::string& p_prop_name) const;

    /*enums*/
    std::vector<std::string> get_enum_list(const std::string& p_class_name) const;
    std::vector<EnumConstantInfo> get_enum_constants(const std::string& p_class_name, const std::string& p_enum_name) const;
    std::string get_enum_value_name(const std::string& p_class_name, const std::string& p_enum_name, int64_t p_value) const;
    bool get_enum_value_from_name(const std::string& p_class_name, const std::string& p_enum_name, const std::string& p_const_name, int64_t& r_out_val) const;

    /*senales y metodos*/
    bool has_signal(const std::string& p_class_name, const std::string& p_signal_name) const;
    std::vector<std::pair<std::string, std::vector<SignalInfo>>> get_signal_list(const std::string& p_class_name) const;

    bool has_method(const std::string& p_class_name, const std::string& p_method_name) const;
    std::vector<std::pair<std::string, std::vector<MethodInfo>>> get_method_list(const std::string& p_class_name) const;
    bool call_method(Object* p_obj, const std::string& p_class_name, const std::string& p_method_name, const std::vector<Variant>& p_args = {}) const;

private:
    /*estado interno*/
    ClassDB() = default;
    ~ClassDB() = default;

    // Detector SFINAE para extraer automaticamente el nombre de clase de Ref<Resource>
    template <typename C, typename = void>
    struct HasResourceClassName : std::false_type {};

    template <typename C>
    struct HasResourceClassName<C, std::void_t<decltype(C::get_resource_class_name())>> : std::true_type {};

    // Detector SFINAE para propiedades de tipo Ref<Resource> (exponen .ptr())
    template <typename C, typename = void>
    struct IsResourceRef : std::false_type {};

    template <typename C>
    struct IsResourceRef<C, std::void_t<decltype(std::declval<const C&>().ptr())>> : std::true_type {
        using ValueType = std::remove_pointer_t<decltype(std::declval<const C&>().ptr())>;
    };

    template <typename T, typename CleanType, typename SetterFn, typename RetType>
    static void _register_property_impl(
        const std::string& p_prop_name,
        SetterFn p_setter_fn,
        RetType (T::*p_getter)() const,
        PropertyHint p_hint,
        const std::string& p_hint_string,
        PropertyUsage p_usage
    ) {
        PropertyInfo prop;
        prop.name  = p_prop_name;
        prop.type  = PropertyConverter<CleanType>::get_type();
        prop.usage = p_usage;

        // Deduce automaticamente PropertyHint::Enum o PropertyHint::ResourceType si no se especifico
        if (p_hint == PropertyHint::None && prop.type == PropertyType::Enum) {
            prop.hint = PropertyHint::Enum;
            prop.hint_string = p_hint_string;
        } else if (p_hint == PropertyHint::None && prop.type == PropertyType::Resource) {
            prop.hint = PropertyHint::ResourceType;
            if (!p_hint_string.empty()) {
                prop.hint_string = p_hint_string;
            } else if constexpr (HasResourceClassName<PropertyConverter<CleanType>>::value) {
                prop.hint_string = PropertyConverter<CleanType>::get_resource_class_name();
            }
        } else {
            prop.hint = p_hint;
            prop.hint_string = p_hint_string;
        }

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

        prop.getter_args = [p_getter](const Object* p_obj) -> std::vector<std::string> {
            if (const T* instance = static_cast<const T*>(p_obj)) {
                return PropertyConverter<CleanType>::to_args((instance->*p_getter)());
            }
            return {};
        };

        // Acceso directo al puntero vivo de propiedades Ref<Resource> para sub-inspector y serializacion
        if constexpr (IsResourceRef<CleanType>::value) {
            using ResType = typename IsResourceRef<CleanType>::ValueType;
            prop.getter_object = [p_getter](const Object* p_obj) -> Object* {
                if (const T* instance = static_cast<const T*>(p_obj)) {
                    CleanType ref_val = (instance->*p_getter)();
                    return static_cast<Object*>(ref_val.ptr());
                }
                return nullptr;
            };
            prop.setter_object = [p_setter_fn](Object* p_obj, Object* p_val) -> bool {
                T* instance = static_cast<T*>(p_obj);
                if (!instance) return false;
                if (!p_val) {
                    p_setter_fn(instance, CleanType());
                    return true;
                }
                ResType* typed = Object::cast_to<ResType>(p_val);
                if (!typed) return false;
                p_setter_fn(instance, CleanType(typed));
                return true;
            };
        }

        get_singleton().add_property_internal(T::get_class_static(), std::move(prop));
    }

    void register_class_internal(const std::string& p_class_name, const std::string& p_parent_name, std::function<Object*()> p_creator);
    void set_active_group_internal(const std::string& p_class_name, const std::string& p_group_name);
    void set_active_subgroup_internal(const std::string& p_class_name, const std::string& p_subgroup_name);
    void add_property_internal(const std::string& p_class_name, PropertyInfo p_prop);
    void add_enum_constant_internal(const std::string& p_class_name, const std::string& p_enum_name, const std::string& p_const_name, int64_t p_value);
    void add_signal_internal(const std::string& p_class_name, SignalInfo p_sig);
    void add_method_internal(const std::string& p_class_name, MethodInfo p_method);

    std::unordered_map<std::string, ClassInfo> classes;
};