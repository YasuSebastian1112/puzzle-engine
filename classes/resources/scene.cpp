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
                if (body[i] == '\\' && i + 1 < len) i++;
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

bool Scene::_parse_sub_resource_header(const String& p_line, SceneSubResourceData& r_out) {
    // Extrae atributos id y type de [sub_resource id=... type=...]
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
                if (body[i] == '\\' && i + 1 < len) i++;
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

        if (key == "id")        r_out.id = val;
        else if (key == "type") r_out.type = val;
    }

    return !r_out.id.empty() && !r_out.type.empty();
}

bool Scene::_extract_sub_resource_id(const std::vector<String>& p_args, String& r_out_id) {
    if (p_args.size() != 1) return false;
    const String& tok = p_args[0];
    constexpr const char* PREFIX = "SubResource(";
    constexpr size_t PREFIX_LEN = 12;

    if (tok.size() > PREFIX_LEN + 1 && tok.rfind(PREFIX, 0) == 0 && tok.back() == ')') {
        r_out_id = tok.substr(PREFIX_LEN, tok.size() - PREFIX_LEN - 1);
        return !r_out_id.empty();
    }
    return false;
}

/*empaquetado e instanciacion*/

bool Scene::_should_skip_property(const std::string& p_prop_name) {
    // Omite nombre (guardado en cabecera) y propiedades globales derivadas
    return p_prop_name == "name"
        || p_prop_name == "global_position"
        || p_prop_name == "global_rotation";
}

String Scene::_pack_sub_resource(
    const Object* p_res_obj,
    std::unordered_map<std::string, Object*>& r_defaults,
    std::unordered_map<const Object*, String>& r_packed_subresources
) {
    if (!p_res_obj) return "";

    auto existing = r_packed_subresources.find(p_res_obj);
    if (existing != r_packed_subresources.end()) {
        return existing->second;
    }

    const auto& db = ClassDB::get_singleton();
    std::string res_class = p_res_obj->get_class_name();

    // Registra el id antes de empaquetar propiedades para evitar ciclos infinitos
    String sub_id = "SubRes_" + std::to_string(sub_resources.size() + 1);
    r_packed_subresources[p_res_obj] = sub_id;

    Object* default_res = nullptr;
    auto def_it = r_defaults.find(res_class);
    if (def_it != r_defaults.end()) {
        default_res = def_it->second;
    } else {
        default_res = db.instantiate(res_class);
        r_defaults[res_class] = default_res;
    }

    SceneSubResourceData sub_data;
    sub_data.id = sub_id;
    sub_data.type = res_class;
    _pack_object_properties(p_res_obj, res_class, default_res, sub_data.properties, r_defaults, r_packed_subresources);

    sub_resources.push_back(std::move(sub_data));
    return sub_id;
}

void Scene::_pack_object_properties(
    const Object* p_obj,
    const std::string& p_class_name,
    Object* p_default_obj,
    std::vector<ScenePropertyData>& r_out_props,
    std::unordered_map<std::string, Object*>& r_defaults,
    std::unordered_map<const Object*, String>& r_packed_subresources
) {
    const auto& db = ClassDB::get_singleton();
    auto groups = db.get_property_info_list(p_class_name);

    for (const auto& [_, props] : groups) {
        for (const auto& prop : props) {
            // Omite propiedades que no se persisten en disco o que se derivan del arbol
            if (!has_usage(prop.usage, PropertyUsage::Storage)) continue;
            if (_should_skip_property(prop.name)) continue;

            // Manejo especial para propiedades de tipo Resource
            if (prop.type == PropertyType::Resource) {
                Object* res_obj = db.get_property_object(p_obj, p_class_name, prop.name);
                if (res_obj) {
                    // Ignora fuentes embebidas en memoria (default) o sin cargar para no guardar SubResources vacios
                    if (const FontResource* fnt = Object::cast_to<FontResource>(res_obj)) {
                        if (fnt->is_from_memory() || !fnt->is_loaded()) {
                            continue;
                        }
                    }

                    // Si el recurso vive solo en memoria (sin ruta en disco), se empaqueta como SubResource(id)
                    const Resource* res = Object::cast_to<Resource>(res_obj);
                    if (res && res->get_path().empty()) {
                        String sub_id = _pack_sub_resource(res_obj, r_defaults, r_packed_subresources);
                        if (!sub_id.empty()) {
                            ScenePropertyData prop_data;
                            prop_data.name = prop.name;
                            prop_data.args = { "SubResource(" + sub_id + ")" };
                            r_out_props.push_back(std::move(prop_data));
                            continue;
                        }
                    }
                }
            }

            // Obtiene el valor serializado actual de la propiedad
            std::vector<std::string> current_args = db.get_property_args(p_obj, p_class_name, prop.name);
            if (current_args.empty()) continue;

            // Serializacion delta: omite la propiedad si coincide con el valor por defecto de la clase
            if (p_default_obj) {
                std::vector<std::string> default_args = db.get_property_args(p_default_obj, p_class_name, prop.name);
                if (current_args == default_args) continue;
            }

            // Registra la propiedad modificada en la lista de salida
            ScenePropertyData prop_data;
            prop_data.name = prop.name;
            prop_data.args = std::move(current_args);
            r_out_props.push_back(std::move(prop_data));
        }
    }
}

void Scene::_pack_recursive(
    const Node* p_node,
    int32_t p_parent_index,
    std::unordered_map<std::string, Object*>& r_defaults,
    std::unordered_map<const Object*, String>& r_packed_subresources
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

    _pack_object_properties(p_node, class_name, default_obj, data.properties, r_defaults, r_packed_subresources);

    int32_t my_index = static_cast<int32_t>(nodes.size());
    nodes.push_back(std::move(data));

    for (size_t i = 0; i < p_node->get_child_count(); ++i) {
        _pack_recursive(p_node->get_child(i), my_index, r_defaults, r_packed_subresources);
    }
}

bool Scene::pack(const Node* p_root) {
    if (!p_root) return false;

    nodes.clear();
    sub_resources.clear();

    std::unordered_map<std::string, Object*> defaults;
    std::unordered_map<const Object*, String> packed_subresources;
    _pack_recursive(p_root, -1, defaults, packed_subresources);

    for (auto& [_, obj] : defaults) {
        delete obj;
    }

    return !nodes.empty();
}

Node* Scene::instantiate() const {
    if (nodes.empty()) return nullptr;

    auto& db = ClassDB::get_singleton();

    // 1. Instancia todos los sub-recursos embebidos y los mantiene vivos con Ref<Resource>
    std::unordered_map<String, Ref<Resource>> created_subresources;
    for (const auto& sub : sub_resources) {
        Object* raw_res = db.instantiate(sub.type);
        if (!raw_res) continue;

        Resource* res = Object::cast_to<Resource>(raw_res);
        if (!res) {
            delete raw_res;
            continue;
        }
        created_subresources[sub.id] = Ref<Resource>(res);
    }

    // 2. Aplica propiedades a cada sub-recurso (incluyendo referencias anidadas SubResource)
    for (const auto& sub : sub_resources) {
        auto it = created_subresources.find(sub.id);
        if (it == created_subresources.end() || !it->second.is_valid()) continue;

        Resource* res = it->second.ptr();
        for (const auto& prop : sub.properties) {
            String ref_id;
            if (_extract_sub_resource_id(prop.args, ref_id)) {
                auto ref_it = created_subresources.find(ref_id);
                if (ref_it != created_subresources.end() && ref_it->second.is_valid()) {
                    db.set_property_object(res, sub.type, prop.name, ref_it->second.ptr());
                }
            } else {
                db.set_property(res, sub.type, prop.name, prop.args);
            }
        }
    }

    // 3. Instancia nodos y asigna tanto propiedades escalares como sub-recursos vivos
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

        for (const auto& prop : data.properties) {
            String ref_id;
            if (_extract_sub_resource_id(prop.args, ref_id)) {
                auto ref_it = created_subresources.find(ref_id);
                if (ref_it != created_subresources.end() && ref_it->second.is_valid()) {
                    db.set_property_object(node, data.type, prop.name, ref_it->second.ptr());
                }
            } else {
                node->set(prop.name, prop.args);
            }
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

    // Escribe primero los sub-recursos inline para mantener referencias claras
    for (const auto& sub : sub_resources) {
        out << "\n[sub_resource id=" << _escape_token(sub.id)
            << " type=" << _escape_token(sub.type) << "]\n";

        for (const auto& prop : sub.properties) {
            out << prop.name << " =";
            for (const auto& arg : prop.args) {
                out << ' ' << _escape_token(arg);
            }
            out << '\n';
        }
    }

    // Escribe el arbol de nodos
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
    sub_resources.clear();
    last_error.clear();

    std::istringstream in(p_content);
    String raw_line;
    bool header_found = false;
    std::vector<ScenePropertyData>* current_props = nullptr;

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

        if (line.rfind("[sub_resource", 0) == 0) {
            SceneSubResourceData sub_data;
            if (!_parse_sub_resource_header(line, sub_data)) {
                last_error = "Cabecera de sub_resource invalida: " + line;
                clear();
                return false;
            }
            sub_resources.push_back(std::move(sub_data));
            current_props = &sub_resources.back().properties;
            continue;
        }

        if (line.rfind("[node", 0) == 0) {
            SceneNodeData node_data;
            if (!_parse_node_header(line, node_data)) {
                last_error = "Cabecera de nodo invalida: " + line;
                clear();
                return false;
            }
            nodes.push_back(std::move(node_data));
            current_props = &nodes.back().properties;
            continue;
        }

        // Parsea lineas de propiedad con formato "clave = arg1 arg2 ..."
        if (current_props) {
            size_t eq = line.find('=');
            if (eq == String::npos) continue;

            String prop_name = trim_whitespace(line.substr(0, eq));
            String prop_val  = trim_whitespace(line.substr(eq + 1));
            if (prop_name.empty()) continue;

            ScenePropertyData prop;
            prop.name = std::move(prop_name);
            prop.args = _tokenize_args(prop_val);
            current_props->push_back(std::move(prop));
        }
    }

    if (!header_found) {
        last_error = "Archivo sin cabecera [pzs_scene] valida.";
        clear();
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