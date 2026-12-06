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

void ClassDB::register_class_internal(const std::string& class_name, const std::string& parent_name) {
    ClassInfo info;
    info.name = class_name;
    info.parent_class = parent_name;
    classes[class_name] = info;
}

void ClassDB::add_property_internal(const std::string& class_name, const PropertyInfo& prop) {
    auto it = classes.find(class_name);
    if (it == classes.end()) {
        std::cerr << "[ClassDB] Error: La clase '" << class_name << "' debe registrarse antes de anadir propiedades.\n";
        return;
    }
    it->second.properties[prop.name] = prop;
}

const ClassInfo* ClassDB::get_class_info(const std::string& class_name) const {
    auto it = classes.find(class_name);
    if (it != classes.end()) {
        return &it->second;
    }
    return nullptr;
}

bool ClassDB::set_property(Object* obj, const std::string& class_name, const std::string& prop_name, const std::vector<std::string>& args) {
    std::string current_class = class_name;

    // Recorre la cadena de herencia hacia arriba hasta encontrar la propiedad
    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) {
            break;
        }

        const ClassInfo& info = it->second;
        auto prop_it = info.properties.find(prop_name);
        if (prop_it != info.properties.end()) {
            prop_it->second.setter(obj, args);
            return true;
        }

        current_class = info.parent_class;
    }

    return false;
}

std::string ClassDB::get_property(const Object* obj, const std::string& class_name, const std::string& prop_name) const {
    std::string current_class = class_name;

    // Recorre la cadena de herencia hacia arriba hasta encontrar el getter
    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) {
            break;
        }

        const ClassInfo& info = it->second;
        auto prop_it = info.properties.find(prop_name);
        if (prop_it != info.properties.end()) {
            return prop_it->second.getter(obj);
        }

        current_class = info.parent_class;
    }

    return "";
}

std::vector<std::pair<std::string, std::vector<std::string>>> ClassDB::get_property_list(const std::string& class_name) const {
    std::vector<std::pair<std::string, std::vector<std::string>>> result;
    std::string current_class = class_name;

    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) {
            break;
        }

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

void ClassDB::add_signal_internal(const std::string& class_name, const SignalInfo& sig) {
    auto it = classes.find(class_name);
    if (it == classes.end()) {
        std::cerr << "[ClassDB] Error: La clase '" << class_name << "' debe registrarse antes de anadir senales.\n";
        return;
    }
    it->second.signals[sig.name] = sig;
}

void ClassDB::add_method_internal(const std::string& class_name, const std::string& method_name, MethodCallback cb) {
    auto it = classes.find(class_name);
    if (it == classes.end()) {
        std::cerr << "[ClassDB] Error: La clase '" << class_name << "' debe registrarse antes de vincular metodos.\n";
        return;
    }
    it->second.methods[method_name] = std::move(cb);
}

bool ClassDB::has_signal(const std::string& class_name, const std::string& signal_name) const {
    std::string current_class = class_name;
    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        if (it->second.signals.find(signal_name) != it->second.signals.end()) {
            return true;
        }
        current_class = it->second.parent_class;
    }
    return false;
}

std::vector<std::pair<std::string, std::vector<SignalInfo>>> ClassDB::get_signal_list(const std::string& class_name) const {
    std::vector<std::pair<std::string, std::vector<SignalInfo>>> result;
    std::string current_class = class_name;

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

bool ClassDB::call_method(Object* obj, const std::string& class_name, const std::string& method_name, const std::vector<Variant>& args) const {
    std::string current_class = class_name;
    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        auto method_it = it->second.methods.find(method_name);
        if (method_it != it->second.methods.end()) {
            method_it->second(obj, args);
            return true;
        }
        current_class = it->second.parent_class;
    }
    return false;
}