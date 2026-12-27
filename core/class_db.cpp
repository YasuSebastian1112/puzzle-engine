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

void ClassDB::set_active_group_internal(const std::string& p_class_name, const std::string& p_group_name) {
    auto it = classes.find(p_class_name);
    if (it == classes.end()) return;
    it->second.active_group = p_group_name;
    it->second.active_subgroup.clear();
}

void ClassDB::set_active_subgroup_internal(const std::string& p_class_name, const std::string& p_subgroup_name) {
    auto it = classes.find(p_class_name);
    if (it == classes.end()) return;
    it->second.active_subgroup = p_subgroup_name;
}

void ClassDB::add_property_internal(const std::string& p_class_name, PropertyInfo p_prop) {
    auto it = classes.find(p_class_name);
    if (it == classes.end()) {
        std::cerr << "[ClassDB] Error: La clase '" << p_class_name << "' debe registrarse antes de anadir propiedades.\n";
        return;
    }

    // asigna el grupo y subgrupo activos declarados en _bind_methods()
    p_prop.group    = it->second.active_group;
    p_prop.subgroup = it->second.active_subgroup;

    if (it->second.properties.find(p_prop.name) == it->second.properties.end()) {
        it->second.property_order.push_back(p_prop.name);
    }
    it->second.properties[p_prop.name] = std::move(p_prop);
}

void ClassDB::add_theme_item_internal(const std::string& p_class_name, ThemeItemType p_type, const std::string& p_name) {
    auto it = classes.find(p_class_name);
    if (it == classes.end()) {
        std::cerr << "[ClassDB] Error: La clase '" << p_class_name << "' debe registrarse antes de anadir theme items.\n";
        return;
    }

    // evita duplicados exactos de tipo y nombre dentro de la misma clase
    auto& list = it->second.theme_items;
    for (const auto& item : list) {
        if (item.type == p_type && item.name == p_name) return;
    }
    list.push_back({ p_type, p_name, p_class_name });
}

void ClassDB::add_enum_constant_internal(const std::string& p_class_name, const std::string& p_enum_name, const std::string& p_const_name, int64_t p_value) {
    auto it = classes.find(p_class_name);
    if (it == classes.end()) {
        std::cerr << "[ClassDB] Error: La clase '" << p_class_name << "' debe registrarse antes de anadir enums.\n";
        return;
    }
    it->second.enums[p_enum_name].push_back({ p_const_name, p_value });
}

void ClassDB::add_signal_internal(const std::string& p_class_name, SignalInfo p_sig) {
    auto it = classes.find(p_class_name);
    if (it == classes.end()) {
        std::cerr << "[ClassDB] Error: La clase '" << p_class_name << "' debe registrarse antes de anadir senales.\n";
        return;
    }
    std::string key = p_sig.name;
    it->second.signals[key] = std::move(p_sig);
}

void ClassDB::add_method_internal(const std::string& p_class_name, MethodInfo p_method) {
    auto it = classes.find(p_class_name);
    if (it == classes.end()) {
        std::cerr << "[ClassDB] Error: La clase '" << p_class_name << "' debe registrarse antes de vincular metodos.\n";
        return;
    }
    std::string key = p_method.name;
    it->second.methods[key] = std::move(p_method);
}

/*instanciacion y consultas de jerarquia*/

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

bool ClassDB::class_exists(const std::string& p_class_name) const {
    return classes.find(p_class_name) != classes.end();
}

std::string ClassDB::get_parent_class(const std::string& p_class_name) const {
    auto it = classes.find(p_class_name);
    return (it != classes.end()) ? it->second.parent_class : "";
}

bool ClassDB::is_parent_class(const std::string& p_class_name, const std::string& p_inherits) const {
    std::string curr = p_class_name;
    while (!curr.empty()) {
        if (curr == p_inherits) return true;
        auto it = classes.find(curr);
        if (it == classes.end()) break;
        curr = it->second.parent_class;
    }
    return false;
}

std::vector<std::string> ClassDB::get_inheritance_chain(const std::string& p_class_name) const {
    std::vector<std::string> chain;
    std::string curr = p_class_name;
    while (!curr.empty()) {
        chain.push_back(curr);
        auto it = classes.find(curr);
        if (it == classes.end()) break;
        curr = it->second.parent_class;
    }
    return chain;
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

std::vector<std::string> ClassDB::get_inheriters_from_class(const std::string& p_base_class) const {
    std::vector<std::string> list;
    for (const auto& [name, _] : classes) {
        if (name != p_base_class && is_parent_class(name, p_base_class)) {
            list.push_back(name);
        }
    }
    std::sort(list.begin(), list.end());
    return list;
}

const ClassInfo* ClassDB::get_class_info(const std::string& p_class_name) const {
    auto it = classes.find(p_class_name);
    return (it != classes.end()) ? &it->second : nullptr;
}

/*propiedades*/

bool ClassDB::has_property(const std::string& p_class_name, const std::string& p_prop_name) const {
    return get_property_info(p_class_name, p_prop_name) != nullptr;
}

bool ClassDB::set_property(Object* p_obj, const std::string& p_class_name, const std::string& p_prop_name, const std::vector<std::string>& p_args) {
    std::string current_class = p_class_name;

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

Object* ClassDB::get_property_object(const Object* p_obj, const std::string& p_class_name, const std::string& p_prop_name) const {
    std::string current_class = p_class_name;

    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        auto prop_it = it->second.properties.find(p_prop_name);
        if (prop_it != it->second.properties.end() && prop_it->second.getter_object) {
            return prop_it->second.getter_object(p_obj);
        }
        current_class = it->second.parent_class;
    }
    return nullptr;
}

bool ClassDB::set_property_object(Object* p_obj, const std::string& p_class_name, const std::string& p_prop_name, Object* p_value) {
    std::string current_class = p_class_name;

    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        auto prop_it = it->second.properties.find(p_prop_name);
        if (prop_it != it->second.properties.end() && prop_it->second.setter_object) {
            return prop_it->second.setter_object(p_obj, p_value);
        }
        current_class = it->second.parent_class;
    }
    return false;
}

std::vector<std::pair<std::string, std::vector<std::string>>> ClassDB::get_property_list(const std::string& p_class_name) const {
    std::vector<std::pair<std::string, std::vector<std::string>>> result;
    std::string current_class = p_class_name;

    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        const ClassInfo& info = it->second;
        if (!info.property_order.empty()) {
            result.emplace_back(info.name, info.property_order);
        }
        current_class = info.parent_class;
    }
    return result;
}

std::vector<std::pair<std::string, std::vector<PropertyInfo>>> ClassDB::get_property_info_list(const std::string& p_class_name) const {
    std::vector<std::pair<std::string, std::vector<PropertyInfo>>> result;
    std::string current_class = p_class_name;

    // preserva el orden exacto de declaracion (y grupos/subgrupos) en cada clase
    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        const ClassInfo& info = it->second;
        if (!info.property_order.empty()) {
            std::vector<PropertyInfo> props;
            props.reserve(info.property_order.size());
            for (const std::string& prop_name : info.property_order) {
                auto pit = info.properties.find(prop_name);
                if (pit != info.properties.end()) {
                    props.push_back(pit->second);
                }
            }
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

/*elementos de tema*/

bool ClassDB::has_theme_item(const std::string& p_class_name, ThemeItemType p_type, const std::string& p_name) const {
    std::string current_class = p_class_name;
    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        for (const auto& item : it->second.theme_items) {
            if (item.type == p_type && item.name == p_name) return true;
        }
        current_class = it->second.parent_class;
    }
    return false;
}

std::vector<ThemeItemInfo> ClassDB::get_theme_item_list(const std::string& p_class_name) const {
    std::vector<ThemeItemInfo> result;
    std::string current_class = p_class_name;

    // recolecta los theme items desde la clase mas derivada hasta sus clases base sin duplicados
    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        for (const auto& item : it->second.theme_items) {
            bool exists = false;
            for (const auto& existing : result) {
                if (existing.type == item.type && existing.name == item.name) {
                    exists = true;
                    break;
                }
            }
            if (!exists) {
                result.push_back(item);
            }
        }
        current_class = it->second.parent_class;
    }
    return result;
}

std::vector<ThemeItemInfo> ClassDB::get_theme_items_by_type(const std::string& p_class_name, ThemeItemType p_type) const {
    std::vector<ThemeItemInfo> all = get_theme_item_list(p_class_name);
    std::vector<ThemeItemInfo> filtered;
    for (auto& item : all) {
        if (item.type == p_type) {
            filtered.push_back(std::move(item));
        }
    }
    return filtered;
}

const char* ClassDB::get_theme_item_group_name(ThemeItemType p_type) {
    switch (p_type) {
        case ThemeItemType::Color:    return "Colors";
        case ThemeItemType::Constant: return "Constants";
        case ThemeItemType::Font:     return "Fonts";
        case ThemeItemType::FontSize: return "Font Sizes";
        case ThemeItemType::Icon:     return "Icons";
        case ThemeItemType::StyleBox: return "Styles";
        default:                      return "Other";
    }
}

const char* ClassDB::get_theme_override_prefix(ThemeItemType p_type) {
    switch (p_type) {
        case ThemeItemType::Color:    return "theme_override_colors/";
        case ThemeItemType::Constant: return "theme_override_constants/";
        case ThemeItemType::Font:     return "theme_override_fonts/";
        case ThemeItemType::FontSize: return "theme_override_font_sizes/";
        case ThemeItemType::Icon:     return "theme_override_icons/";
        case ThemeItemType::StyleBox: return "theme_override_styles/";
        default:                      return "theme_override/";
    }
}

/*enums*/

std::vector<std::string> ClassDB::get_enum_list(const std::string& p_class_name) const {
    std::vector<std::string> result;
    std::string current_class = p_class_name;

    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        for (const auto& [enum_name, _] : it->second.enums) {
            if (std::find(result.begin(), result.end(), enum_name) == result.end()) {
                result.push_back(enum_name);
            }
        }
        current_class = it->second.parent_class;
    }
    std::sort(result.begin(), result.end());
    return result;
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

std::string ClassDB::get_enum_value_name(const std::string& p_class_name, const std::string& p_enum_name, int64_t p_value) const {
    auto constants = get_enum_constants(p_class_name, p_enum_name);
    for (const auto& c : constants) {
        if (c.value == p_value) return c.name;
    }
    return "";
}

bool ClassDB::get_enum_value_from_name(const std::string& p_class_name, const std::string& p_enum_name, const std::string& p_const_name, int64_t& r_out_val) const {
    auto constants = get_enum_constants(p_class_name, p_enum_name);
    for (const auto& c : constants) {
        if (c.name == p_const_name) {
            r_out_val = c.value;
            return true;
        }
    }
    return false;
}

/*senales y metodos*/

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

bool ClassDB::has_method(const std::string& p_class_name, const std::string& p_method_name) const {
    std::string current_class = p_class_name;
    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        if (it->second.methods.find(p_method_name) != it->second.methods.end()) {
            return true;
        }
        current_class = it->second.parent_class;
    }
    return false;
}

std::vector<std::pair<std::string, std::vector<MethodInfo>>> ClassDB::get_method_list(const std::string& p_class_name) const {
    std::vector<std::pair<std::string, std::vector<MethodInfo>>> result;
    std::string current_class = p_class_name;

    while (!current_class.empty()) {
        auto it = classes.find(current_class);
        if (it == classes.end()) break;

        const ClassInfo& info = it->second;
        if (!info.methods.empty()) {
            std::vector<MethodInfo> list;
            list.reserve(info.methods.size());
            for (const auto& [_, m] : info.methods) {
                list.push_back(m);
            }
            std::sort(list.begin(), list.end(), [](const MethodInfo& a, const MethodInfo& b) {
                if (a.category != b.category) return a.category < b.category;
                return a.name < b.name;
            });
            result.emplace_back(info.name, std::move(list));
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
        if (method_it != it->second.methods.end() && method_it->second.callback) {
            method_it->second.callback(p_obj, p_args);
            return true;
        }
        current_class = it->second.parent_class;
    }
    return false;
}