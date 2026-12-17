// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "command_dispatcher.h"
#include "classes/node.h"
#include "engine_console.h"
#include "core/class_db.h"
#include "core/scene_tree.h"
#include <iostream>

/*salida y tokenizacion*/

void CommandDispatcher::emit_output(const std::string& p_text, LogLevel p_level) const {
    // Redirige la salida al callback si existe una consola UI integrada conectada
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

void CommandDispatcher::register_command(const std::string& p_name, CommandCallback p_callback) {
    commands[p_name] = std::move(p_callback);
}

std::vector<std::string> CommandDispatcher::tokenize(const std::string& p_line) const {
    std::vector<std::string> tokens;
    std::string current;
    bool in_quotes = false;

    for (char c : p_line) {
        // Alterna modo comillas para preservar espacios dentro de argumentos de texto
        if (c == '"') {
            in_quotes = !in_quotes;
        } else if (c == ' ' && !in_quotes) {
            if (!current.empty()) {
                tokens.push_back(current);
                current.clear();
            }
        } else {
            current += c;
        }
    }

    if (!current.empty()) {
        tokens.push_back(current);
    }

    return tokens;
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
    if (!scene_root) {
        emit_output("[puzzle_cli] Error: No hay nodo raiz asignado en la escena.", LogLevel::Error);
        return;
    }

    std::string path = p_tokens[0].substr(1);
    Node* target = scene_root->get_node(path.c_str());

    if (!target) {
        emit_output("[puzzle_cli] Error: Nodo no encontrado en '" + path + "'.", LogLevel::Error);
        return;
    }

    // Solo consulta existencia e informacion basica del nodo
    if (p_tokens.size() == 1) {
        emit_output("[puzzle_cli] Nodo encontrado: " + std::string(target->get_name().c_str()) +
                    " [" + target->get_class_name() + "]", LogLevel::Success);
        return;
    }

    std::string prop = p_tokens[1];
    std::vector<std::string> prop_args(p_tokens.begin() + 2, p_tokens.end());

    // Invoca getter si no se proporcionaron valores adicionales
    if (prop_args.empty()) {
        std::string val = target->get(prop);
        if (!val.empty()) {
            emit_output(path + "." + prop + " = " + val, LogLevel::Info);
        } else {
            emit_output("[puzzle_cli] Propiedad '" + prop + "' no existe o no tiene lectura.", LogLevel::Error);
        }
        return;
    }

    if (target->set(prop, prop_args)) {
        emit_output("[puzzle_cli] OK: " + path + "." + prop + " actualizado.", LogLevel::Success);
    } else {
        emit_output("[puzzle_cli] Error al asignar propiedad '" + prop + "'.", LogLevel::Error);
    }
}

void CommandDispatcher::handle_create_command(const std::vector<std::string>& p_tokens) {
    if (!scene_root) {
        emit_output("[puzzle_cli] Error: No hay nodo raiz asignado en la escena.", LogLevel::Error);
        return;
    }

    if (p_tokens.size() < 2) {
        emit_output("Uso: /create [Clase] [NombreOpcional] [$RutaPadreOpcional]", LogLevel::Warning);
        return;
    }

    const std::string& class_name = p_tokens[1];
    std::string node_name = (p_tokens.size() >= 3 && p_tokens[2][0] != '$') ? p_tokens[2] : class_name;
    Node* parent = scene_root;

    // Resuelve padre personalizado si se paso un token con prefijo '$'
    for (size_t i = 2; i < p_tokens.size(); ++i) {
        if (!p_tokens[i].empty() && p_tokens[i][0] == '$') {
            std::string parent_path = p_tokens[i].substr(1);
            parent = scene_root->get_node(parent_path.c_str());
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
    // Libera el objeto si la clase instanciada no hereda de Node
    if (!new_node) {
        delete raw_obj;
        emit_output("[puzzle_cli] Error: La clase '" + class_name + "' no es un Node.", LogLevel::Error);
        return;
    }

    new_node->set_name(node_name.c_str());
    parent->add_child(new_node);
    new_node->propagate_ready();

    emit_output("[puzzle_cli] Nodo creado: " + node_name + " [" + class_name + "] bajo " + parent->get_name().c_str(), LogLevel::Success);
}

void CommandDispatcher::handle_delete_command(const std::vector<std::string>& p_tokens) {
    if (!scene_root) {
        emit_output("[puzzle_cli] Error: No hay nodo raiz asignado en la escena.", LogLevel::Error);
        return;
    }

    if (p_tokens.size() < 2 || p_tokens[1].empty() || p_tokens[1][0] != '$') {
        emit_output("Uso: /delete $[Ruta/Al/Nodo]", LogLevel::Warning);
        return;
    }

    std::string path = p_tokens[1].substr(1);
    Node* target = scene_root->get_node(path.c_str());
    if (!target) {
        emit_output("[puzzle_cli] Error: Nodo no encontrado en '" + path + "'.", LogLevel::Error);
        return;
    }

    // Impide destruir el nodo raiz principal desde el CLI para no dejar la escena huerfana
    if (target == scene_root) {
        emit_output("[puzzle_cli] Error: No se puede eliminar el nodo raiz activo.", LogLevel::Error);
        return;
    }

    std::string deleted_name = target->get_name().c_str();
    SceneTree::get().queue_delete(target);
    emit_output("[puzzle_cli] Nodo encolado para eliminacion: " + deleted_name, LogLevel::Success);
}

void CommandDispatcher::handle_classes_command() const {
    const auto& db = ClassDB::get_singleton();
    auto list = db.get_registered_classes();

    emit_output("Clases registradas en ClassDB (" + std::to_string(list.size()) + "):", LogLevel::Info);
    for (const auto& cls : list) {
        std::string tag = db.can_instantiate(cls) ? " [instanciable]" : " [abstracta]";
        emit_output("  - " + cls + tag, LogLevel::Normal);
    }
}

void CommandDispatcher::handle_props_command(const std::vector<std::string>& p_tokens) {
    if (p_tokens.size() < 2) {
        emit_output("Uso: /props $[Ruta/Al/Nodo]  o  /props [NombreClase]", LogLevel::Warning);
        return;
    }

    const std::string& arg = p_tokens[1];
    const auto& db = ClassDB::get_singleton();

    // Inspeccion de instancia activa con lectura de valores en vivo
    if (arg[0] == '$') {
        if (!scene_root) {
            emit_output("[puzzle_cli] Error: No hay nodo raiz asignado en la escena.", LogLevel::Error);
            return;
        }

        std::string path = arg.substr(1);
        Node* target = scene_root->get_node(path.c_str());
        if (!target) {
            emit_output("[puzzle_cli] Error: Nodo no encontrado en '" + path + "'.", LogLevel::Error);
            return;
        }

        std::string class_name = target->get_class_name();
        auto groups = db.get_property_list(class_name);

        emit_output("Propiedades de " + std::string(target->get_name().c_str()) + " [" + class_name + "]:", LogLevel::Info);

        if (groups.empty()) {
            emit_output("  (Sin propiedades registradas)", LogLevel::Normal);
            return;
        }

        for (const auto& [cls, props] : groups) {
            emit_output("  [" + cls + "]", LogLevel::Info);
            for (const auto& prop : props) {
                emit_output("    " + prop + " = " + target->get(prop), LogLevel::Normal);
            }
        }
        return;
    }

    if (!db.get_class_info(arg)) {
        emit_output("[puzzle_cli] Error: La clase '" + arg + "' no esta registrada en ClassDB.", LogLevel::Error);
        return;
    }

    auto groups = db.get_property_list(arg);
    emit_output("Propiedades de clase [" + arg + "]:", LogLevel::Info);

    if (groups.empty()) {
        emit_output("  (Sin propiedades registradas)", LogLevel::Normal);
        return;
    }

    for (const auto& [cls, props] : groups) {
        emit_output("  [" + cls + "]", LogLevel::Info);
        for (const auto& prop : props) {
            emit_output("    - " + prop, LogLevel::Normal);
        }
    }
}

/*despacho principal*/

void CommandDispatcher::execute(const std::string& p_line) {
    if (p_line.empty()) return;

    std::vector<std::string> tokens = tokenize(p_line);
    if (tokens.empty()) return;

    // Comandos directos sobre nodos del arbol con prefijo '$'
    if (tokens[0][0] == '$') {
        handle_node_command(tokens);
        return;
    }

    if (tokens[0] == "/help") {
        emit_output(
            "Comandos del Sistema CLI:\n"
            "  /help                       - Muestra esta lista de comandos.\n"
            "  /version                    - Muestra la version actual de PuzzleEngine.\n"
            "  /clear                      - Limpia la pantalla preservando historial.\n"
            "  /clearall                   - Limpia la pantalla y vacia el historial.\n"
            "  /tree                       - Imprime el arbol jerarquico de nodos activos.\n"
            "  /classes                    - Lista clases registradas en ClassDB.\n"
            "  /create [Clase] [Nom] [$P]  - Crea un nodo nuevo en la escena.\n"
            "  /delete $[Ruta/Nodo]        - Encola un nodo para eliminacion diferida.\n"
            "  /props [$Nodo|Clase]        - Lista propiedades de un nodo o clase.\n"
            "  /history                    - Muestra el historial de comandos.\n"
            "Inspeccion de nodos:\n"
            "  $[Ruta] [prop] [valores...] - Consulta o modifica propiedades.",
            LogLevel::Info
        );
        return;
    }

    if (tokens[0] == "/version") {
        emit_output("PuzzleEngine v0.1.0-dev (C++20 / OpenGL / WitchCraft ready)", LogLevel::Warning);
        return;
    }

    if (tokens[0] == "/tree") {
        if (!scene_root) {
            emit_output("[puzzle_cli] No hay arbol de escena cargado.", LogLevel::Error);
            return;
        }
        emit_output("Scene Tree:", LogLevel::Info);
        print_tree_recursive(scene_root, "", true);
        return;
    }

    if (tokens[0] == "/create") {
        handle_create_command(tokens);
        return;
    }

    if (tokens[0] == "/delete") {
        handle_delete_command(tokens);
        return;
    }

    if (tokens[0] == "/classes") {
        handle_classes_command();
        return;
    }

    if (tokens[0] == "/props") {
        handle_props_command(tokens);
        return;
    }

    if (tokens[0] == "/history") {
        if (console) {
            console->print_history();
        }
        return;
    }

    // Despacha comandos personalizados registrados por el usuario
    auto it = commands.find(tokens[0]);
    if (it != commands.end()) {
        tokens.erase(tokens.begin());
        it->second(tokens);
        return;
    }

    emit_output("Comando desconocido: '" + tokens[0] + "'. Escribe /help para ver la lista.", LogLevel::Error);
}