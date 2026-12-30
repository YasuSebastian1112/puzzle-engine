// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "command_dispatcher.h"
#include "engine_console.h"
#include "classes/node.h"
#include "classes/interface/interface.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/style_box.h"
#include "classes/resources/texture.h"
#include "core/class_db.h"
#include "core/scene_tree.h"
#include <algorithm>
#include <cctype>
#include <iostream>

/*utilidades de texto y parseo*/

static std::string trim_cli(const std::string& p_str) {
    size_t start = 0;
    while (start < p_str.size() && std::isspace(static_cast<unsigned char>(p_str[start]))) start++;
    size_t end = p_str.size();
    while (end > start && std::isspace(static_cast<unsigned char>(p_str[end - 1]))) end--;
    return p_str.substr(start, end - start);
}

static bool is_integer_token(const std::string& p_str) {
    if (p_str.empty()) return false;
    size_t idx = (p_str[0] == '-' || p_str[0] == '+') ? 1 : 0;
    if (idx >= p_str.size()) return false;
    for (; idx < p_str.size(); ++idx) {
        if (!std::isdigit(static_cast<unsigned char>(p_str[idx]))) return false;
    }
    return true;
}

static const char* property_type_name(PropertyType p_type) {
    switch (p_type) {
        case PropertyType::Bool:     return "bool";
        case PropertyType::Int:      return "int";
        case PropertyType::Float:    return "float";
        case PropertyType::String:   return "String";
        case PropertyType::Vector2:  return "Vector2";
        case PropertyType::Vector2i: return "Vector2i";
        case PropertyType::Rect2:    return "Rect2";
        case PropertyType::Color:    return "Color";
        case PropertyType::Enum:     return "Enum";
        case PropertyType::Resource: return "Resource";
        default:                     return "Variant";
    }
}

/*configuracion, salida y tokenizacion*/

Node* CommandDispatcher::get_scene_root() const {
    // prioriza el proveedor dinamico del editor para mantener una unica raiz activa
    if (scene_root_provider) {
        return scene_root_provider();
    }
    return scene_root;
}

void CommandDispatcher::emit_output(const std::string& p_text, LogLevel p_level) const {
    if (output_callback) {
        output_callback(p_text, p_level);
        return;
    }

    const char* color = "\033[0m";
    switch (p_level) {
        case LogLevel::Info:    color = "\033[38;2;250;197;28m"; break;
        case LogLevel::Success: color = "\033[38;2;74;222;40m";  break;
        case LogLevel::Warning: color = "\033[38;2;245;130;32m"; break;
        case LogLevel::Error:   color = "\033[38;2;245;70;70m";  break;
        default: break;
    }

    std::cout << color << p_text << "\033[0m\n";
}

void CommandDispatcher::notify_scene_modified() const {
    if (on_scene_modified_cb) {
        on_scene_modified_cb();
    }
}

void CommandDispatcher::register_command(const std::string& p_name, CommandCallback p_callback) {
    commands[p_name] = std::move(p_callback);
}

std::vector<std::string> CommandDispatcher::tokenize(const std::string& p_line) const {
    std::vector<std::string> tokens;
    std::string current;
    bool in_quotes = false;
    int paren_depth = 0;

    for (size_t i = 0; i < p_line.size(); ++i) {
        char c = p_line[i];

        if (c == '\\' && in_quotes && i + 1 < p_line.size()) {
            current.push_back(p_line[++i]);
            continue;
        }

        // preserva espacios dentro de comillas y dentro de constructores Tipo(a, b, ...)
        if (c == '"') {
            in_quotes = !in_quotes;
        } else if (!in_quotes && c == '(') {
            paren_depth++;
            current.push_back(c);
        } else if (!in_quotes && c == ')' && paren_depth > 0) {
            paren_depth--;
            current.push_back(c);
        } else if (std::isspace(static_cast<unsigned char>(c)) && !in_quotes && paren_depth == 0) {
            if (!current.empty()) {
                tokens.push_back(current);
                current.clear();
            }
        } else {
            current.push_back(c);
        }
    }

    if (!current.empty()) {
        tokens.push_back(current);
    }

    return tokens;
}

std::vector<std::string> CommandDispatcher::normalize_constructor_args(const std::vector<std::string>& p_args) {
    // convierte sintaxis de constructor como Vector2(100, 200) o Color(1, 0, 0, 1) en argumentos planos
    if (p_args.size() != 1) return p_args;

    const std::string& tok = p_args[0];
    size_t lp = tok.find('(');
    size_t rp = tok.rfind(')');
    if (lp == std::string::npos || rp == std::string::npos || rp <= lp) {
        return p_args;
    }

    std::string inner = trim_cli(tok.substr(lp + 1, rp - lp - 1));
    if (inner.empty()) return {};

    std::vector<std::string> out;
    std::string cur;
    for (char c : inner) {
        if (c == ',' || std::isspace(static_cast<unsigned char>(c))) {
            if (!cur.empty()) {
                out.push_back(cur);
                cur.clear();
            }
        } else {
            cur.push_back(c);
        }
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

bool CommandDispatcher::extract_resource_constructor(const std::vector<std::string>& p_args, std::string& r_class_name) {
    // admite "new StyleBoxFlat" o "StyleBoxFlat()"
    if (p_args.size() == 2 && p_args[0] == "new" && !p_args[1].empty()) {
        r_class_name = p_args[1];
        return true;
    }
    if (p_args.size() == 1 && p_args[0].size() > 2 &&
        p_args[0].substr(p_args[0].size() - 2) == "()") {
        r_class_name = p_args[0].substr(0, p_args[0].size() - 2);
        return true;
    }
    return false;
}

Node* CommandDispatcher::resolve_node_path(const std::string& p_raw_path) const {
    Node* root = get_scene_root();
    if (!root) return nullptr;

    // "$", "$.", "$/" o "$root" resuelven directamente al nodo raiz unico de la escena
    if (p_raw_path.empty() || p_raw_path == "." || p_raw_path == "/" ||
        p_raw_path == "root" || p_raw_path == root->get_name()) {
        return root;
    }

    return root->get_node(p_raw_path.c_str());
}

/*soporte de theme overrides desde cli*/

bool CommandDispatcher::apply_theme_override_cli(
    Interface* p_ui,
    const std::string& p_prop_name,
    const std::vector<std::string>& p_args
) {
    if (!p_ui || p_prop_name.rfind("theme_override_", 0) != 0) return false;

    auto strip_prefix = [&](ThemeItemType p_type, std::string& r_item) -> bool {
        const std::string prefix = ClassDB::get_theme_override_prefix(p_type);
        if (p_prop_name.rfind(prefix, 0) == 0 && p_prop_name.size() > prefix.size()) {
            r_item = p_prop_name.substr(prefix.size());
            return true;
        }
        return false;
    };

    bool clear_override = (p_args.size() == 1 && (p_args[0] == "null" || p_args[0] == "none"));
    std::vector<std::string> norm_args = normalize_constructor_args(p_args);
    std::string item_name;

    if (strip_prefix(ThemeItemType::Color, item_name)) {
        if (clear_override) p_ui->remove_theme_color_override(item_name);
        else                p_ui->add_theme_color_override(item_name, PropertyConverter<Color>::from_args(norm_args));
        return true;
    }

    if (strip_prefix(ThemeItemType::Constant, item_name)) {
        if (clear_override) p_ui->remove_theme_constant_override(item_name);
        else                p_ui->add_theme_constant_override(item_name, PropertyConverter<int>::from_args(norm_args));
        return true;
    }

    if (strip_prefix(ThemeItemType::FontSize, item_name)) {
        if (clear_override) p_ui->remove_theme_font_size_override(item_name);
        else                p_ui->add_theme_font_size_override(item_name, PropertyConverter<int>::from_args(norm_args));
        return true;
    }

    if (strip_prefix(ThemeItemType::Font, item_name)) {
        if (clear_override) {
            p_ui->remove_theme_font_override(item_name);
        } else {
            Ref<FontResource> fnt = PropertyConverter<Ref<FontResource>>::from_args(norm_args);
            if (fnt.is_valid() && fnt->is_loaded()) p_ui->add_theme_font_override(item_name, fnt);
        }
        return true;
    }

    if (strip_prefix(ThemeItemType::StyleBox, item_name)) {
        if (clear_override) {
            p_ui->remove_theme_stylebox_override(item_name);
            return true;
        }
        std::string res_cls;
        if (extract_resource_constructor(p_args, res_cls)) {
            Object* inst = ClassDB::get_singleton().instantiate(res_cls);
            if (StyleBox* sb = Object::cast_to<StyleBox>(inst)) {
                p_ui->add_theme_stylebox_override(item_name, Ref<StyleBox>(sb));
                return true;
            }
            delete inst;
        }
        return false;
    }

    return false;
}

/*comandos de escena y nodos*/

void CommandDispatcher::print_tree_recursive(const Node* p_node, const std::string& p_prefix, bool p_is_last) const {
    if (!p_node) return;

    std::string line = p_prefix + (p_is_last ? "+-- " : "|-- ") +
                       p_node->get_name().c_str() + " [" + p_node->get_class_name() + "]";
    emit_output(line, LogLevel::Normal);

    const auto& children = p_node->get_children();
    for (size_t i = 0; i < children.size(); ++i) {
        bool last = (i == children.size() - 1);
        print_tree_recursive(children[i], p_prefix + (p_is_last ? "    " : "|   "), last);
    }
}

void CommandDispatcher::handle_node_command(const std::vector<std::string>& p_tokens) {
    Node* root = get_scene_root();
    if (!root) {
        emit_output("[puzzle_cli] Error: No hay nodo raiz asignado en la escena.", LogLevel::Error);
        return;
    }

    std::string path = p_tokens[0].substr(1);
    Node* target = resolve_node_path(path);
    if (!target) {
        emit_output("[puzzle_cli] Error: Nodo no encontrado en '" + path + "'.", LogLevel::Error);
        return;
    }

    std::string display_path = path.empty() ? std::string(target->get_name().c_str()) : path;

    // consulta basica de existencia y tipo del nodo
    if (p_tokens.size() == 1) {
        emit_output("[puzzle_cli] Nodo: " + std::string(target->get_name().c_str()) +
                    " [" + target->get_class_name() + "] (hijos: " +
                    std::to_string(target->get_child_count()) + ")", LogLevel::Success);
        return;
    }

    std::string prop = p_tokens[1];
    std::vector<std::string> prop_args(p_tokens.begin() + 2, p_tokens.end());
    auto& db = ClassDB::get_singleton();
    std::string class_name = target->get_class_name();

    // lectura de propiedad si no se pasaron argumentos
    if (prop_args.empty()) {
        std::string val = target->get(prop);
        if (!val.empty()) {
            const PropertyInfo* pinfo = db.get_property_info(class_name, prop);
            if (pinfo && pinfo->type == PropertyType::Enum && !pinfo->hint_string.empty() && is_integer_token(val)) {
                std::string ename = db.get_enum_value_name(class_name, pinfo->hint_string, std::stoll(val));
                if (!ename.empty()) val += " (" + ename + ")";
            }
            emit_output(display_path + "." + prop + " = " + val, LogLevel::Info);
        } else {
            emit_output("[puzzle_cli] Propiedad '" + prop + "' no existe o no tiene lectura.", LogLevel::Error);
        }
        return;
    }

    // soporte directo para theme_override_* sobre nodos interface
    if (Interface* ui = Object::cast_to<Interface>(target)) {
        if (apply_theme_override_cli(ui, prop, prop_args)) {
            notify_scene_modified();
            emit_output("[puzzle_cli] OK: " + display_path + "." + prop + " actualizado.", LogLevel::Success);
            return;
        }
    }

    const PropertyInfo* pinfo = db.get_property_info(class_name, prop);
    if (!pinfo) {
        emit_output("[puzzle_cli] Error: Propiedad '" + prop + "' no registrada en " + class_name + ".", LogLevel::Error);
        return;
    }

    // instanciacion o limpieza directa de propiedades de recurso (ej. "new StyleBoxFlat" o "null")
    if (pinfo->type == PropertyType::Resource) {
        if (prop_args.size() == 1 && (prop_args[0] == "null" || prop_args[0] == "none")) {
            if (db.set_property_object(target, class_name, prop, nullptr)) {
                notify_scene_modified();
                emit_output("[puzzle_cli] OK: " + display_path + "." + prop + " limpiado.", LogLevel::Success);
                return;
            }
        }
        std::string res_cls;
        if (extract_resource_constructor(prop_args, res_cls)) {
            Object* inst = db.instantiate(res_cls);
            if (!inst) {
                emit_output("[puzzle_cli] Error: No se pudo instanciar el recurso '" + res_cls + "'.", LogLevel::Error);
                return;
            }
            if (!db.set_property_object(target, class_name, prop, inst)) {
                delete inst;
                emit_output("[puzzle_cli] Error: '" + res_cls + "' no es compatible con " + prop + ".", LogLevel::Error);
                return;
            }
            notify_scene_modified();
            emit_output("[puzzle_cli] OK: " + display_path + "." + prop + " = " + res_cls + "().", LogLevel::Success);
            return;
        }
    }

    // normaliza constructores como Vector2(10, 20), Color(1,0,0,1) o Rect2(0,0,100,50)
    std::vector<std::string> final_args = normalize_constructor_args(prop_args);

    // resuelve constantes de enum por nombre (ej. "ExpandFill", "Center", "Always")
    if (pinfo->type == PropertyType::Enum && !pinfo->hint_string.empty() &&
        final_args.size() == 1 && !is_integer_token(final_args[0])) {
        int64_t enum_val = 0;
        if (db.get_enum_value_from_name(class_name, pinfo->hint_string, final_args[0], enum_val)) {
            final_args[0] = std::to_string(enum_val);
        } else {
            emit_output("[puzzle_cli] Error: Valor '" + final_args[0] + "' invalido para enum " + pinfo->hint_string + ".", LogLevel::Error);
            return;
        }
    }

    if (target->set(prop, final_args)) {
        notify_scene_modified();
        emit_output("[puzzle_cli] OK: " + display_path + "." + prop + " = " + target->get(prop), LogLevel::Success);
    } else {
        emit_output("[puzzle_cli] Error al asignar propiedad '" + prop + "'.", LogLevel::Error);
    }
}

void CommandDispatcher::handle_create_command(const std::vector<std::string>& p_tokens) {
    Node* root = get_scene_root();
    if (!root) {
        emit_output("[puzzle_cli] Error: No hay nodo raiz asignado en la escena.", LogLevel::Error);
        return;
    }

    if (p_tokens.size() < 2) {
        emit_output("Uso: /create [Clase] [NombreOpcional] [$RutaPadreOpcional]", LogLevel::Warning);
        return;
    }

    const std::string& class_name = p_tokens[1];
    std::string node_name = (p_tokens.size() >= 3 && p_tokens[2][0] != '$') ? p_tokens[2] : class_name;
    Node* parent = root;

    for (size_t i = 2; i < p_tokens.size(); ++i) {
        if (!p_tokens[i].empty() && p_tokens[i][0] == '$') {
            std::string parent_path = p_tokens[i].substr(1);
            parent = resolve_node_path(parent_path);
            if (!parent) {
                emit_output("[puzzle_cli] Error: Nodo padre no encontrado en '" + parent_path + "'.", LogLevel::Error);
                return;
            }
            break;
        }
    }

    Object* raw_obj = ClassDB::get_singleton().instantiate(class_name);
    if (!raw_obj) {
        emit_output("[puzzle_cli] Error: No se puede instanciar la clase '" + class_name + "'.", LogLevel::Error);
        return;
    }

    Node* new_node = Object::cast_to<Node>(raw_obj);
    if (!new_node) {
        delete raw_obj;
        emit_output("[puzzle_cli] Error: La clase '" + class_name + "' no hereda de Node.", LogLevel::Error);
        return;
    }

    new_node->set_name(node_name.c_str());
    parent->add_child(new_node);
    new_node->propagate_ready();
    notify_scene_modified();

    emit_output("[puzzle_cli] Nodo creado: " + node_name + " [" + class_name + "] bajo " + parent->get_name().c_str(), LogLevel::Success);
}

void CommandDispatcher::handle_delete_command(const std::vector<std::string>& p_tokens) {
    Node* root = get_scene_root();
    if (!root) {
        emit_output("[puzzle_cli] Error: No hay nodo raiz asignado en la escena.", LogLevel::Error);
        return;
    }

    if (p_tokens.size() < 2 || p_tokens[1].empty() || p_tokens[1][0] != '$') {
        emit_output("Uso: /delete $[Ruta/Al/Nodo]", LogLevel::Warning);
        return;
    }

    std::string path = p_tokens[1].substr(1);
    Node* target = resolve_node_path(path);
    if (!target) {
        emit_output("[puzzle_cli] Error: Nodo no encontrado en '" + path + "'.", LogLevel::Error);
        return;
    }

    // protege la raiz unica de la escena para no dejar el arbol huerfano
    if (target == root) {
        emit_output("[puzzle_cli] Error: No se puede eliminar el nodo raiz activo.", LogLevel::Error);
        return;
    }

    std::string deleted_name = target->get_name().c_str();
    SceneTree::get().queue_delete(target);
    notify_scene_modified();
    emit_output("[puzzle_cli] Nodo encolado para eliminacion: " + deleted_name, LogLevel::Success);
}

void CommandDispatcher::handle_call_command(const std::vector<std::string>& p_tokens) {
    if (p_tokens.size() < 3 || p_tokens[1].empty() || p_tokens[1][0] != '$') {
        emit_output("Uso: /call $[Ruta/Al/Nodo] [Metodo] [ArgsOpcionales...]", LogLevel::Warning);
        return;
    }

    Node* target = resolve_node_path(p_tokens[1].substr(1));
    if (!target) {
        emit_output("[puzzle_cli] Error: Nodo no encontrado.", LogLevel::Error);
        return;
    }

    const std::string& method_name = p_tokens[2];
    std::vector<Variant> args;
    for (size_t i = 3; i < p_tokens.size(); ++i) {
        args.emplace_back(p_tokens[i]);
    }

    if (ClassDB::get_singleton().call_method(target, target->get_class_name(), method_name, args)) {
        notify_scene_modified();
        emit_output("[puzzle_cli] OK: " + std::string(target->get_name().c_str()) + "." + method_name + "() ejecutado.", LogLevel::Success);
    } else {
        emit_output("[puzzle_cli] Error: Metodo '" + method_name + "' no encontrado en " + target->get_class_name() + ".", LogLevel::Error);
    }
}

void CommandDispatcher::handle_classes_command(const std::vector<std::string>& p_tokens) const {
    const auto& db = ClassDB::get_singleton();
    std::vector<std::string> list = (p_tokens.size() >= 2)
        ? db.get_inheriters_from_class(p_tokens[1])
        : db.get_registered_classes();

    std::string header = (p_tokens.size() >= 2)
        ? ("Clases que heredan de " + p_tokens[1] + " (" + std::to_string(list.size()) + "):")
        : ("Clases registradas en ClassDB (" + std::to_string(list.size()) + "):");
    emit_output(header, LogLevel::Info);

    for (const auto& cls : list) {
        std::string tag = db.can_instantiate(cls) ? " [instanciable]" : " [abstracta]";
        emit_output("  - " + cls + tag, LogLevel::Normal);
    }
}

void CommandDispatcher::handle_info_command(const std::vector<std::string>& p_tokens) const {
    if (p_tokens.size() < 2) {
        emit_output("Uso: /info [NombreClase]", LogLevel::Warning);
        return;
    }

    const auto& db = ClassDB::get_singleton();
    const std::string& cls = p_tokens[1];
    if (!db.class_exists(cls)) {
        emit_output("[puzzle_cli] Error: La clase '" + cls + "' no esta registrada en ClassDB.", LogLevel::Error);
        return;
    }

    auto chain = db.get_inheritance_chain(cls);
    std::string chain_str;
    for (size_t i = 0; i < chain.size(); ++i) {
        if (i > 0) chain_str += " -> ";
        chain_str += chain[i];
    }

    emit_output("Clase: " + cls + (db.can_instantiate(cls) ? " [instanciable]" : " [abstracta]"), LogLevel::Info);
    emit_output("  Herencia: " + chain_str, LogLevel::Normal);

    auto enums = db.get_enum_list(cls);
    if (!enums.empty()) {
        emit_output("  Enums:", LogLevel::Info);
        for (const auto& e : enums) {
            auto consts = db.get_enum_constants(cls, e);
            std::string vals;
            for (size_t i = 0; i < consts.size(); ++i) {
                if (i > 0) vals += ", ";
                vals += consts[i].name + "=" + std::to_string(consts[i].value);
            }
            emit_output("    " + e + ": " + vals, LogLevel::Normal);
        }
    }

    auto sig_groups = db.get_signal_list(cls);
    if (!sig_groups.empty()) {
        emit_output("  Senales:", LogLevel::Info);
        for (const auto& [owner, sigs] : sig_groups) {
            for (const auto& s : sigs) {
                emit_output("    - " + s.name + " [" + owner + "]", LogLevel::Normal);
            }
        }
    }

    auto met_groups = db.get_method_list(cls);
    if (!met_groups.empty()) {
        emit_output("  Metodos:", LogLevel::Info);
        for (const auto& [owner, mets] : met_groups) {
            for (const auto& m : mets) {
                emit_output("    - " + m.name + "() [" + owner + "]", LogLevel::Normal);
            }
        }
    }
}

void CommandDispatcher::handle_theme_command(const std::vector<std::string>& p_tokens) const {
    if (p_tokens.size() < 2) {
        emit_output("Uso: /theme [NombreClase]", LogLevel::Warning);
        return;
    }

    const auto& db = ClassDB::get_singleton();
    const std::string& cls = p_tokens[1];
    if (!db.class_exists(cls)) {
        emit_output("[puzzle_cli] Error: La clase '" + cls + "' no existe.", LogLevel::Error);
        return;
    }

    auto items = db.get_theme_item_list(cls);
    emit_output("Theme items de [" + cls + "] (" + std::to_string(items.size()) + "):", LogLevel::Info);
    for (const auto& item : items) {
        std::string full_key = std::string(ClassDB::get_theme_override_prefix(item.type)) + item.name;
        emit_output("  - " + full_key + "  (" + ClassDB::get_theme_item_group_name(item.type) + ")", LogLevel::Normal);
    }
}

void CommandDispatcher::handle_props_command(const std::vector<std::string>& p_tokens) {
    if (p_tokens.size() < 2) {
        emit_output("Uso: /props $[Ruta/Al/Nodo]  o  /props [NombreClase]", LogLevel::Warning);
        return;
    }

    const std::string& arg = p_tokens[1];
    const auto& db = ClassDB::get_singleton();

    if (arg[0] == '$') {
        Node* target = resolve_node_path(arg.substr(1));
        if (!target) {
            emit_output("[puzzle_cli] Error: Nodo no encontrado en '" + arg.substr(1) + "'.", LogLevel::Error);
            return;
        }

        std::string class_name = target->get_class_name();
        auto sections = db.get_property_info_list(class_name);
        emit_output("Propiedades de " + std::string(target->get_name().c_str()) + " [" + class_name + "]:", LogLevel::Info);

        for (const auto& [cls, props] : sections) {
            emit_output("  [" + cls + "]", LogLevel::Info);
            for (const auto& p : props) {
                std::string val = target->get(p.name);
                if (p.type == PropertyType::Enum && !p.hint_string.empty() && is_integer_token(val)) {
                    std::string ename = db.get_enum_value_name(class_name, p.hint_string, std::stoll(val));
                    if (!ename.empty()) val += " (" + ename + ")";
                }
                emit_output("    " + p.name + " : " + property_type_name(p.type) + " = " + val, LogLevel::Normal);
            }
        }
        return;
    }

    if (!db.class_exists(arg)) {
        emit_output("[puzzle_cli] Error: La clase '" + arg + "' no esta registrada en ClassDB.", LogLevel::Error);
        return;
    }

    auto sections = db.get_property_info_list(arg);
    emit_output("Propiedades de clase [" + arg + "]:", LogLevel::Info);
    for (const auto& [cls, props] : sections) {
        emit_output("  [" + cls + "]", LogLevel::Info);
        for (const auto& p : props) {
            std::string extra = p.hint_string.empty() ? "" : (" <" + p.hint_string + ">");
            emit_output("    - " + p.name + " : " + property_type_name(p.type) + extra, LogLevel::Normal);
        }
    }
}

/*autocompletado para terminal integrada*/

void CommandDispatcher::collect_node_paths(const Node* p_node, const std::string& p_prefix, std::vector<std::string>& r_out) const {
    if (!p_node) return;
    std::string cur = p_prefix.empty() ? std::string(p_node->get_name().c_str())
                                       : (p_prefix + "/" + p_node->get_name().c_str());
    r_out.push_back("$" + cur);
    for (const Node* child : p_node->get_children()) {
        collect_node_paths(child, cur, r_out);
    }
}

std::vector<std::string> CommandDispatcher::get_completions(const std::string& p_input) const {
    std::vector<std::string> matches;
    std::vector<std::string> tokens = tokenize(p_input);

    // autocompleta comandos base "/"
    if (tokens.empty() || (tokens.size() == 1 && p_input.back() != ' ' && tokens[0][0] == '/')) {
        static const std::vector<std::string> k_builtins = {
            "/help", "/version", "/clear", "/clearall", "/tree",
            "/classes", "/create", "/delete", "/props", "/info",
            "/theme", "/call", "/history"
        };
        std::string pref = tokens.empty() ? "/" : tokens[0];
        for (const auto& cmd : k_builtins) {
            if (cmd.rfind(pref, 0) == 0) matches.push_back(cmd);
        }
        for (const auto& [name, _] : commands) {
            if (name.rfind(pref, 0) == 0) matches.push_back(name);
        }
        return matches;
    }

    // autocompleta rutas de nodos "$..."
    if (tokens.size() == 1 && tokens[0][0] == '$') {
        if (Node* root = get_scene_root()) {
            std::vector<std::string> all_paths;
            collect_node_paths(root, "", all_paths);
            for (const auto& p : all_paths) {
                if (p.rfind(tokens[0], 0) == 0) matches.push_back(p);
            }
        }
        return matches;
    }

    // autocompleta nombres de clase para /create, /info, /theme y /classes
    if (tokens.size() == 2 && (tokens[0] == "/create" || tokens[0] == "/info" ||
                               tokens[0] == "/theme"  || tokens[0] == "/classes")) {
        for (const auto& cls : ClassDB::get_singleton().get_registered_classes()) {
            if (cls.rfind(tokens[1], 0) == 0) matches.push_back(cls);
        }
    }

    return matches;
}

/*despacho principal*/

void CommandDispatcher::execute(const std::string& p_line) {
    if (p_line.empty()) return;

    std::vector<std::string> tokens = tokenize(p_line);
    if (tokens.empty()) return;

    if (tokens[0][0] == '$') {
        handle_node_command(tokens);
        return;
    }

    if (tokens[0] == "/help") {
        emit_output(
            "Comandos del Sistema CLI (puzzle_cli):\n"
            "  /help                         - Muestra esta lista de comandos.\n"
            "  /version                      - Muestra la version actual de PuzzleEngine.\n"
            "  /clear | /clearall            - Limpia salida (o salida + historial).\n"
            "  /tree                         - Imprime el arbol jerarquico de la escena.\n"
            "  /classes [ClaseBase]          - Lista clases registradas en ClassDB.\n"
            "  /info [Clase]                 - Muestra herencia, enums, senales y metodos.\n"
            "  /theme [Clase]                - Lista theme_override_* disponibles.\n"
            "  /props [$Nodo|Clase]          - Lista propiedades tipadas y valores.\n"
            "  /create [Clase] [Nom] [$P]    - Crea un nodo en la escena activa.\n"
            "  /delete $[Ruta/Nodo]          - Encola un nodo para eliminacion diferida.\n"
            "  /call $[Ruta] [Metodo] [Args] - Invoca un metodo registrado en ClassDB.\n"
            "  /history                      - Muestra el historial de comandos.\n"
            "Inspeccion y edicion de nodos:\n"
            "  $[Ruta] [prop] [valor|Vector2(x,y)|Color(r,g,b,a)|new Clase|null]",
            LogLevel::Info
        );
        return;
    }

    if (tokens[0] == "/version") {
        emit_output("PuzzleEngine v0.1.5 (C++20 / OpenGL / Theme System / WitchCraft ready)", LogLevel::Warning);
        return;
    }

    if (tokens[0] == "/tree") {
        Node* root = get_scene_root();
        if (!root) {
            emit_output("[puzzle_cli] No hay arbol de escena cargado.", LogLevel::Error);
            return;
        }
        emit_output("Scene Tree:", LogLevel::Info);
        print_tree_recursive(root, "", true);
        return;
    }

    if (tokens[0] == "/create")  { handle_create_command(tokens);  return; }
    if (tokens[0] == "/delete")  { handle_delete_command(tokens);  return; }
    if (tokens[0] == "/call")    { handle_call_command(tokens);    return; }
    if (tokens[0] == "/classes") { handle_classes_command(tokens); return; }
    if (tokens[0] == "/info")    { handle_info_command(tokens);    return; }
    if (tokens[0] == "/theme")   { handle_theme_command(tokens);   return; }
    if (tokens[0] == "/props")   { handle_props_command(tokens);   return; }

    if (tokens[0] == "/history") {
        if (console) console->print_history();
        return;
    }

    auto it = commands.find(tokens[0]);
    if (it != commands.end()) {
        tokens.erase(tokens.begin());
        it->second(tokens);
        return;
    }

    emit_output("Comando desconocido: '" + tokens[0] + "'. Escribe /help para ver la lista.", LogLevel::Error);
}