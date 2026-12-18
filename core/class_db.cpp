// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "class_db.h"
#include "object.h"
#include <algorithm>
#include <iostream>

/*registro interno*/

void ClassDB::register_class_internal(const std::string& p_class_name, const std::string& p_parent_name, std::function<Object*()> p_creator) {
    ClassInfo info;
    info.name = p_class_name;
    info.parent_class = p_parent_name;
    info.creator = std::move(p_creator);
    classes[p_class_name] = std::move(info);
}

void ClassDB::add_property_internal(const std::string& p_class_name, const PropertyInfo& p_prop) {
    auto it = classes.find(p_class_name);
    if (it == classes.end()) {
        std::cerr << "[ClassDB] Error: La clase '" << p_class_name << "' debe registrarse antes de anadir propiedades.\n";
        return;
    }
    it->second.properties[p_prop.name] = p_prop;
}

void ClassDB::add_enum_constant_internal(const std::string& p_class_name, const std::string& p_enum_name, const std::string& p_const_name, int64_t p_value) {
    auto it = classes.find(p_class_name);
    if (it == classes.end()) {
        std::cerr << "[ClassDB] Error: La clase '" << p_class_name << "' debe registrarse antes de anadir enums.\n";
        return;
    }
    it->second.enums[p_enum_name].push_back({ p_const_name, p_value });
}

void ClassDB::add_signal_internal(const std::string& p_class_name, const SignalInfo& p_sig) {
    auto it = classes.find(p_class_name);
    if (it == classes.end()) {
        std::cerr << "[ClassDB] Error: La clase '" << p_class_name << "' debe registrarse antes de anadir senales.\n";
        return;
    }
    it->second.signals[p_sig.name] = p_sig;
}

void ClassDB::add_method_internal(const std::string& p_class_name, const std::string& p_method_name, MethodCallback p_cb) {
    auto it = classes.find(p_class_name);
    if (it == classes.end()) {
        std::cerr << "[ClassDB] Error: La clase '" << p_class_name << "' debe registrarse antes de vincular metodos.\n";
        return;
    }
    it->second.methods[p_method_name] = std::move(p_cb);
}

/*instanciacion y consultas*/

Object* ClassDB::instantiate(const std::string& p_class_name) const {
    auto it = classes.find(p_class_name);
    if (it != classes.end() && it->second.creator) {
        return it->second.creator();
    }
    return nullptr;
}

bool ClassDB::can_instantiate(const std::string& p_class_name) const {
    auto it = classes.find(p_class_name);
    return (it != classes.end() && static_cast<bool>(it->second.creator));
}

std::vector<std::string> ClassDB::get_registered_classes() const {
    std::vector<std::string> list;
    list.reserve(classes.size());
    for (const auto& [name, _] : classes) {
        list.push_back(name);
    }
    std::sort(list.begin(), list.end());
    return list;
}

const ClassInfo* ClassDB::get_class_info(const std::string& p_class_name) const {
    auto it = classes.find(p_class_name);
    if (it != classes.end()) {
        return &it->second;
    }
    return nullptr;
}

/*propiedades, senales y metodos*/

bool ClassDB::set_property(Object* p_obj, const std::string& p_class_name, const std::string& p_prop_name, const std::vector<std::string>& p_args) {
    std::string current_class = p_class_name;

    // Recorre la cadena de herencia ascendente hasta localizar el setter
    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        const ClassInfo& info = it->second;
        auto prop_it = info.properties.find(p_prop_name);
        if (prop_it != info.properties.end()) {
            prop_it->second.setter(p_obj, p_args);
            return true;
        }

        current_class = info.parent_class;
    }

    return false;
}

std::string ClassDB::get_property(const Object* p_obj, const std::string& p_class_name, const std::string& p_prop_name) const {
    std::string current_class = p_class_name;

    // Recorre la cadena de herencia ascendente hasta localizar el getter
    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        const ClassInfo& info = it->second;
        auto prop_it = info.properties.find(p_prop_name);
        if (prop_it != info.properties.end()) {
            return prop_it->second.getter(p_obj);
        }

        current_class = info.parent_class;
    }

    return "";
}

std::vector<std::string> ClassDB::get_property_args(const Object* p_obj, const std::string& p_class_name, const std::string& p_prop_name) const {
    std::string current_class = p_class_name;

    // Recorre la cadena de herencia ascendente hasta localizar el serializador de argumentos
    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        const ClassInfo& info = it->second;
        auto prop_it = info.properties.find(p_prop_name);
        if (prop_it != info.properties.end() && prop_it->second.getter_args) {
            return prop_it->second.getter_args(p_obj);
        }

        current_class = info.parent_class;
    }

    return {};
}

std::vector<std::pair<std::string, std::vector<std::string>>> ClassDB::get_property_list(const std::string& p_class_name) const {
    std::vector<std::pair<std::string, std::vector<std::string>>> result;
    std::string current_class = p_class_name;

    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        const ClassInfo& info = it->second;
        if (!info.properties.empty()) {
            std::vector<std::string> prop_names;
            prop_names.reserve(info.properties.size());
            for (const auto& [name, _] : info.properties) {
                prop_names.push_back(name);
            }
            std::sort(prop_names.begin(), prop_names.end());
            result.emplace_back(info.name, std::move(prop_names));
        }

        current_class = info.parent_class;
    }

    return result;
}

/*soporte para inspector ui*/

std::vector<std::pair<std::string, std::vector<PropertyInfo>>> ClassDB::get_property_info_list(const std::string& p_class_name) const {
    std::vector<std::pair<std::string, std::vector<PropertyInfo>>> result;
    std::string current_class = p_class_name;

    // Agrupa descriptores completos por clase para generar secciones en el inspector
    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        const ClassInfo& info = it->second;
        if (!info.properties.empty()) {
            std::vector<PropertyInfo> props;
            props.reserve(info.properties.size());
            for (const auto& [_, prop] : info.properties) {
                props.push_back(prop);
            }
            std::sort(props.begin(), props.end(), [](const PropertyInfo& a, const PropertyInfo& b) {
                return a.name < b.name;
            });
            result.emplace_back(info.name, std::move(props));
        }

        current_class = info.parent_class;
    }

    return result;
}

const PropertyInfo* ClassDB::get_property_info(const std::string& p_class_name, const std::string& p_prop_name) const {
    std::string current_class = p_class_name;

    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        auto prop_it = it->second.properties.find(p_prop_name);
        if (prop_it != it->second.properties.end()) {
            return &prop_it->second;
        }
        current_class = it->second.parent_class;
    }

    return nullptr;
}

std::vector<EnumConstantInfo> ClassDB::get_enum_constants(const std::string& p_class_name, const std::string& p_enum_name) const {
    std::string current_class = p_class_name;

    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        auto enum_it = it->second.enums.find(p_enum_name);
        if (enum_it != it->second.enums.end()) {
            return enum_it->second;
        }
        current_class = it->second.parent_class;
    }

    return {};
}

bool ClassDB::has_signal(const std::string& p_class_name, const std::string& p_signal_name) const {
    std::string current_class = p_class_name;
    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        if (it->second.signals.find(p_signal_name) != it->second.signals.end()) {
            return true;
        }
        current_class = it->second.parent_class;
    }
    return false;
}

std::vector<std::pair<std::string, std::vector<SignalInfo>>> ClassDB::get_signal_list(const std::string& p_class_name) const {
    std::vector<std::pair<std::string, std::vector<SignalInfo>>> result;
    std::string current_class = p_class_name;

    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        const ClassInfo& info = it->second;
        if (!info.signals.empty()) {
            std::vector<SignalInfo> sigs;
            sigs.reserve(info.signals.size());
            for (const auto& [_, sig] : info.signals) {
                sigs.push_back(sig);
            }
            std::sort(sigs.begin(), sigs.end(), [](const SignalInfo& a, const SignalInfo& b) {
                return a.name < b.name;
            });
            result.emplace_back(info.name, std::move(sigs));
        }

        current_class = info.parent_class;
    }

    return result;
}

bool ClassDB::call_method(Object* p_obj, const std::string& p_class_name, const std::string& p_method_name, const std::vector<Variant>& p_args) const {
    std::string current_class = p_class_name;
    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        auto method_it = it->second.methods.find(p_method_name);
        if (method_it != it->second.methods.end()) {
            method_it->second(p_obj, p_args);
            return true;
        }
        current_class = it->second.parent_class;
    }
    return false;
}