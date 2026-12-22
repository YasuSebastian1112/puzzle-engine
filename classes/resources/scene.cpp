// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/resources/scene.h"
#include "classes/node.h"
#include "classes/file_access.h"
#include "core/class_db.h"
#include <sstream>
#include <cctype>

/*utilidades de parseo*/

static String trim_whitespace(const String& p_str) {
    size_t start = 0;
    while (start < p_str.size() && std::isspace(static_cast<unsigned char>(p_str[start]))) {
        start++;
    }
    size_t end = p_str.size();
    while (end > start && std::isspace(static_cast<unsigned char>(p_str[end - 1]))) {
        end--;
    }
    return p_str.substr(start, end - start);
}

String Scene::_escape_token(const String& p_token) {
    // Envuelve en comillas si esta vacio o contiene espacios, comillas o caracteres de control
    bool needs_quotes = p_token.empty();
    if (!needs_quotes) {
        for (char c : p_token) {
            if (std::isspace(static_cast<unsigned char>(c)) || c == '"' || c == '\\') {
                needs_quotes = true;
                break;
            }
        }
    }

    if (!needs_quotes) return p_token;

    String out;
    out.reserve(p_token.size() + 4);
    out.push_back('"');
    for (char c : p_token) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '"':  out += "\\\""; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:   out.push_back(c); break;
        }
    }
    out.push_back('"');
    return out;
}

std::vector<String> Scene::_tokenize_args(const String& p_raw) {
    std::vector<String> result;
    size_t i = 0;
    const size_t len = p_raw.size();

    while (i < len) {
        while (i < len && std::isspace(static_cast<unsigned char>(p_raw[i]))) i++;
        if (i >= len) break;

        String token;
        if (p_raw[i] == '"') {
            // Lee cadena entrecomillada resolviendo secuencias de escape
            i++;
            while (i < len && p_raw[i] != '"') {
                if (p_raw[i] == '\\' && i + 1 < len) {
                    i++;
                    switch (p_raw[i]) {
                        case 'n':  token.push_back('\n'); break;
                        case 'r':  token.push_back('\r'); break;
                        case 't':  token.push_back('\t'); break;
                        case '\\': token.push_back('\\'); break;
                        case '"':  token.push_back('"');  break;
                        default:   token.push_back(p_raw[i]); break;
                    }
                } else {
                    token.push_back(p_raw[i]);
                }
                i++;
            }
            if (i < len && p_raw[i] == '"') i++;
            result.push_back(std::move(token));
        } else {
            while (i < len && !std::isspace(static_cast<unsigned char>(p_raw[i]))) {
                token.push_back(p_raw[i]);
                i++;
            }
            result.push_back(std::move(token));
        }
    }

    return result;
}

bool Scene::_parse_node_header(const String& p_line, SceneNodeData& r_out) {
    // Extrae el contenido interior de [node ...]
    size_t inner_start = p_line.find(' ');
    size_t inner_end = p_line.rfind(']');
    if (inner_start == String::npos || inner_end == String::npos || inner_end <= inner_start) {
        return false;
    }

    String body = p_line.substr(inner_start + 1, inner_end - inner_start - 1);
    size_t i = 0;
    const size_t len = body.size();

    while (i < len) {
        while (i < len && std::isspace(static_cast<unsigned char>(body[i]))) i++;
        if (i >= len) break;

        size_t eq = body.find('=', i);
        if (eq == String::npos) break;

        String key = trim_whitespace(body.substr(i, eq - i));
        i = eq + 1;
        while (i < len && std::isspace(static_cast<unsigned char>(body[i]))) i++;

        String val;
        if (i < len && body[i] == '"') {
            i++;
            while (i < len && body[i] != '"') {
                if (body[i] == '\\' && i + 1 < len) {
                    i++;
                }
                val.push_back(body[i]);
                i++;
            }
            if (i < len && body[i] == '"') i++;
        } else {
            while (i < len && !std::isspace(static_cast<unsigned char>(body[i]))) {
                val.push_back(body[i]);
                i++;
            }
        }

        if (key == "name") {
            r_out.name = val;
        } else if (key == "type") {
            r_out.type = val;
        } else if (key == "parent") {
            try { r_out.parent_index = std::stoi(val); } catch (...) { r_out.parent_index = -1; }
        }
    }

    return !r_out.type.empty();
}

/*empaquetado e instanciacion*/

bool Scene::_should_skip_property(const std::string& p_prop_name) {
    // Omite nombre (guardado en cabecera) y propiedades globales derivadas
    return p_prop_name == "name"
        || p_prop_name == "global_position"
        || p_prop_name == "global_rotation";
}

void Scene::_pack_recursive(
    const Node* p_node,
    int32_t p_parent_index,
    std::unordered_map<std::string, Object*>& r_defaults
) {
    if (!p_node) return;

    const auto& db = ClassDB::get_singleton();
    std::string class_name = p_node->get_class_name();

    // Reutiliza una instancia por defecto por clase para serializacion delta
    Object* default_obj = nullptr;
    auto def_it = r_defaults.find(class_name);
    if (def_it != r_defaults.end()) {
        default_obj = def_it->second;
    } else {
        default_obj = db.instantiate(class_name);
        r_defaults[class_name] = default_obj;
    }

    SceneNodeData data;
    data.name = p_node->get_name();
    data.type = class_name;
    data.parent_index = p_parent_index;

    // Serializa unicamente propiedades marcadas con PropertyUsage::Storage
    auto groups = db.get_property_info_list(class_name);
    for (const auto& [_, props] : groups) {
        for (const auto& prop : props) {
            if (!has_usage(prop.usage, PropertyUsage::Storage)) continue;
            if (_should_skip_property(prop.name)) continue;

            std::vector<std::string> current_args = db.get_property_args(p_node, class_name, prop.name);
            if (current_args.empty()) continue;

            if (default_obj) {
                std::vector<std::string> default_args = db.get_property_args(default_obj, class_name, prop.name);
                if (current_args == default_args) continue;
            }

            ScenePropertyData prop_data;
            prop_data.name = prop.name;
            prop_data.args = std::move(current_args);
            data.properties.push_back(std::move(prop_data));
        }
    }

    int32_t my_index = static_cast<int32_t>(nodes.size());
    nodes.push_back(std::move(data));

    for (size_t i = 0; i < p_node->get_child_count(); ++i) {
        _pack_recursive(p_node->get_child(i), my_index, r_defaults);
    }
}

bool Scene::pack(const Node* p_root) {
    if (!p_root) return false;

    nodes.clear();
    std::unordered_map<std::string, Object*> defaults;
    _pack_recursive(p_root, -1, defaults);

    for (auto& [_, obj] : defaults) {
        delete obj;
    }

    return !nodes.empty();
}

Node* Scene::instantiate() const {
    if (nodes.empty()) return nullptr;

    const auto& db = ClassDB::get_singleton();
    std::vector<Node*> created(nodes.size(), nullptr);

    for (size_t i = 0; i < nodes.size(); ++i) {
        const SceneNodeData& data = nodes[i];

        Object* raw_obj = db.instantiate(data.type);
        if (!raw_obj) continue;

        Node* node = Object::cast_to<Node>(raw_obj);
        if (!node) {
            delete raw_obj;
            continue;
        }

        node->set_name(data.name);

        // Aplica las propiedades antes de vincular el nodo a su padre
        for (const auto& prop : data.properties) {
            node->set(prop.name, prop.args);
        }

        if (data.parent_index >= 0 && static_cast<size_t>(data.parent_index) < i) {
            Node* parent = created[static_cast<size_t>(data.parent_index)];
            if (parent) {
                parent->add_child(node);
            }
        }

        created[i] = node;
    }

    return created[0];
}

/*persistencia pzs*/

String Scene::_serialize_to_string() const {
    std::ostringstream out;
    out << "[pzs_scene format=" << FORMAT_VERSION << "]\n";

    for (const auto& node : nodes) {
        out << "\n[node name=" << _escape_token(node.name)
            << " type=" << _escape_token(node.type);

        if (node.parent_index >= 0) {
            out << " parent=" << node.parent_index;
        }
        out << "]\n";

        for (const auto& prop : node.properties) {
            out << prop.name << " =";
            for (const auto& arg : prop.args) {
                out << ' ' << _escape_token(arg);
            }
            out << '\n';
        }
    }

    return out.str();
}

bool Scene::_deserialize_from_string(const String& p_content) {
    nodes.clear();
    last_error.clear();

    std::istringstream in(p_content);
    String raw_line;
    bool header_found = false;
    SceneNodeData* current_node = nullptr;

    while (std::getline(in, raw_line)) {
        if (!raw_line.empty() && raw_line.back() == '\r') {
            raw_line.pop_back();
        }

        String line = trim_whitespace(raw_line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;

        if (line.rfind("[pzs_scene", 0) == 0) {
            header_found = true;
            continue;
        }

        if (line.rfind("[node", 0) == 0) {
            SceneNodeData node_data;
            if (!_parse_node_header(line, node_data)) {
                last_error = "Cabecera de nodo invalida: " + line;
                nodes.clear();
                return false;
            }
            nodes.push_back(std::move(node_data));
            current_node = &nodes.back();
            continue;
        }

        // Parsea lineas de propiedad con formato "clave = arg1 arg2 ..."
        if (current_node) {
            size_t eq = line.find('=');
            if (eq == String::npos) continue;

            String prop_name = trim_whitespace(line.substr(0, eq));
            String prop_val  = trim_whitespace(line.substr(eq + 1));
            if (prop_name.empty()) continue;

            ScenePropertyData prop;
            prop.name = std::move(prop_name);
            prop.args = _tokenize_args(prop_val);
            current_node->properties.push_back(std::move(prop));
        }
    }

    if (!header_found) {
        last_error = "Archivo sin cabecera [pzs_scene] valida.";
        nodes.clear();
        return false;
    }

    return !nodes.empty();
}

bool Scene::save_to_file(const String& p_path) {
    if (nodes.empty()) {
        last_error = "No hay nodos empaquetados para guardar.";
        return false;
    }

    String content = _serialize_to_string();
    if (!FileAccess::store_string_atomic(p_path, content)) {
        last_error = "No se pudo guardar la escena en: " + p_path;
        return false;
    }

    set_path(p_path);
    return true;
}

bool Scene::load_from_file(const String& p_path) {
    if (!FileAccess::file_exists(p_path)) {
        last_error = "El archivo de escena no existe: " + p_path;
        return false;
    }

    String content = FileAccess::get_file_as_string(p_path);
    if (!_deserialize_from_string(content)) {
        return false;
    }

    set_path(p_path);
    return true;
}

Ref<Scene> Scene::load(const String& p_path) {
    Ref<Scene> scene = new Scene();
    if (scene->load_from_file(p_path)) {
        return scene;
    }
    return Ref<Scene>();
}

void Scene::reload_from_file() {
    if (!get_path().empty()) {
        load_from_file(get_path());
    }
}

/*registro de clase*/

void Scene::_bind_methods() {
    ClassDB::bind_method("clear", &Scene::clear, "Scene");
}