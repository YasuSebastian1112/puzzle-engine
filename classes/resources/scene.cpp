// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/resources/scene.h"
#include "classes/node.h"
#include "classes/interface/interface.h"
#include "classes/file_access.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/style_box.h"
#include "classes/resources/texture.h"
#include "core/class_db.h"
#include <sstream>
#include <cctype>

#include "core/project_settings.h"
#include <filesystem>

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
    // envuelve en comillas si esta vacio o contiene espacios, comillas o caracteres de control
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

// convierte rutas absolutas dentro del proyecto a res:// antes de escribirlas en el .pzs
static String localize_resource_path(const String& p_path) {
    if (p_path.empty() || p_path == "null" ||
        p_path.rfind("res://", 0) == 0 ||
        p_path.rfind("SubResource(", 0) == 0) {
        return p_path;
    }

    const String& proj_dir = ProjectSettings::get().get_project_dir();
    if (proj_dir.empty()) return p_path;

    std::error_code ec;
    std::filesystem::path abs_target = std::filesystem::weakly_canonical(std::filesystem::path(p_path), ec);
    if (ec) return p_path;
    std::filesystem::path abs_root = std::filesystem::weakly_canonical(std::filesystem::path(proj_dir), ec);
    if (ec) return p_path;

    std::filesystem::path rel = std::filesystem::relative(abs_target, abs_root, ec);
    if (!ec) {
        String rel_str = rel.generic_string();
        if (!rel_str.empty() && rel_str != "." && rel_str.rfind("..", 0) != 0) {
            return "res://" + rel_str;
        }
    }
    return p_path;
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
            // lee cadena entrecomillada resolviendo secuencias de escape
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
    // extrae el contenido interior de [node ...]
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
    // extrae atributos id y type de [sub_resource id=... type=...]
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

/*migracion de propiedades heredadas*/

String Scene::_remap_legacy_property(const Interface* p_ui, const String& p_prop_name) {
    if (!p_ui) return p_prop_name;

    // mapa estatico de propiedades viejas migradas al sistema de theme overrides
    static const std::unordered_map<String, String> k_legacy_map = {
        { "font",                         "theme_override_fonts/font" },
        { "font_color",                   "theme_override_colors/font_color" },
        { "panel_style",                  "theme_override_styles/panel" },
        { "style_normal",                 "theme_override_styles/normal" },
        { "style_hover",                  "theme_override_styles/hover" },
        { "style_pressed",                "theme_override_styles/pressed" },
        { "style_disabled",               "theme_override_styles/disabled" },
        { "style_focus",                  "theme_override_styles/focus" },
        { "style_read_only",              "theme_override_styles/read_only" },
        { "style_slider",                 "theme_override_styles/slider" },
        { "style_grabber_area",           "theme_override_styles/grabber_area" },
        { "style_grabber_area_highlight", "theme_override_styles/grabber_area_highlight" },
        { "icon_grabber",                 "theme_override_icons/grabber" },
        { "icon_grabber_highlight",       "theme_override_icons/grabber_highlight" },
        { "icon_grabber_disabled",        "theme_override_icons/grabber_disabled" }
    };

    auto it = k_legacy_map.find(p_prop_name);
    return (it != k_legacy_map.end()) ? it->second : p_prop_name;
}

/*empaquetado e instanciacion*/

bool Scene::_should_skip_property(const std::string& p_prop_name) {
    // omite nombre (guardado en cabecera) y propiedades globales derivadas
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

    // registra el id antes de empaquetar propiedades para evitar ciclos infinitos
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

void Scene::_pack_theme_overrides(
    const Interface* p_ui,
    std::vector<ScenePropertyData>& r_out_props,
    std::unordered_map<std::string, Object*>& r_defaults,
    std::unordered_map<const Object*, String>& r_packed_subresources
) {
    if (!p_ui) return;
    const Interface::ThemeOverrides* ov = p_ui->get_theme_overrides();
    if (!ov || ov->empty()) return;

    // colores
    const String color_prefix = ClassDB::get_theme_override_prefix(ThemeItemType::Color);
    for (const auto& [name, col] : ov->colors) {
        r_out_props.push_back({ color_prefix + name, PropertyConverter<Color>::to_args(col) });
    }

    // constantes enteras
    const String const_prefix = ClassDB::get_theme_override_prefix(ThemeItemType::Constant);
    for (const auto& [name, val] : ov->constants) {
        r_out_props.push_back({ const_prefix + name, PropertyConverter<int>::to_args(val) });
    }

    // tamanos de fuente
    const String fsize_prefix = ClassDB::get_theme_override_prefix(ThemeItemType::FontSize);
    for (const auto& [name, val] : ov->font_sizes) {
        r_out_props.push_back({ fsize_prefix + name, PropertyConverter<int>::to_args(val) });
    }

    // fuentes (omite fuentes embebidas en memoria sin ruta en disco)
    const String font_prefix = ClassDB::get_theme_override_prefix(ThemeItemType::Font);
    for (const auto& [name, fnt] : ov->fonts) {
        if (!fnt.is_valid() || !fnt->is_loaded() || fnt->is_from_memory()) continue;
        r_out_props.push_back({ font_prefix + name, PropertyConverter<Ref<FontResource>>::to_args(fnt) });
    }

    // iconos (ruta externa o sub-recurso inline)
    const String icon_prefix = ClassDB::get_theme_override_prefix(ThemeItemType::Icon);
    for (const auto& [name, tex] : ov->icons) {
        if (!tex.is_valid()) continue;
        if (tex->get_path().empty()) {
            String sub_id = _pack_sub_resource(tex.ptr(), r_defaults, r_packed_subresources);
            if (!sub_id.empty()) {
                r_out_props.push_back({ icon_prefix + name, { "SubResource(" + sub_id + ")" } });
            }
        } else {
            r_out_props.push_back({ icon_prefix + name, PropertyConverter<Ref<Texture>>::to_args(tex) });
        }
    }

    // estilos (sub-recurso inline o ruta externa)
    const String style_prefix = ClassDB::get_theme_override_prefix(ThemeItemType::StyleBox);
    for (const auto& [name, sb] : ov->styles) {
        if (!sb.is_valid()) continue;
        if (sb->get_path().empty()) {
            String sub_id = _pack_sub_resource(sb.ptr(), r_defaults, r_packed_subresources);
            if (!sub_id.empty()) {
                r_out_props.push_back({ style_prefix + name, { "SubResource(" + sub_id + ")" } });
            }
        } else {
            r_out_props.push_back({ style_prefix + name, { sb->get_path() } });
        }
    }
}

bool Scene::_apply_theme_override(
    Interface* p_ui,
    const String& p_prop_name,
    const std::vector<String>& p_args,
    const std::unordered_map<String, Ref<Resource>>& p_subresources
) {
    if (!p_ui || p_args.empty() || p_prop_name.rfind("theme_override_", 0) != 0) return false;

    auto strip_prefix = [&](ThemeItemType p_type, String& r_item_name) -> bool {
        const String prefix = ClassDB::get_theme_override_prefix(p_type);
        if (p_prop_name.rfind(prefix, 0) == 0 && p_prop_name.size() > prefix.size()) {
            r_item_name = p_prop_name.substr(prefix.size());
            return true;
        }
        return false;
    };

    try {
        String item_name;
        if (strip_prefix(ThemeItemType::Color, item_name)) {
            p_ui->add_theme_color_override(item_name, PropertyConverter<Color>::from_args(p_args));
            return true;
        }

        if (strip_prefix(ThemeItemType::Constant, item_name)) {
            p_ui->add_theme_constant_override(item_name, PropertyConverter<int>::from_args(p_args));
            return true;
        }

        if (strip_prefix(ThemeItemType::FontSize, item_name)) {
            p_ui->add_theme_font_size_override(item_name, PropertyConverter<int>::from_args(p_args));
            return true;
        }

        if (strip_prefix(ThemeItemType::Font, item_name)) {
            // ignora valores "null" o referencias a subrecursos viejos de fuentes en memoria
            String ref_id;
            if (p_args[0] == "null" || _extract_sub_resource_id(p_args, ref_id)) {
                return true;
            }
            Ref<FontResource> fnt = PropertyConverter<Ref<FontResource>>::from_args(p_args);
            if (fnt.is_valid() && fnt->is_loaded()) {
                p_ui->add_theme_font_override(item_name, fnt);
            }
            return true;
        }

        if (strip_prefix(ThemeItemType::Icon, item_name)) {
            if (p_args[0] == "null") return true;
            String ref_id;
            if (_extract_sub_resource_id(p_args, ref_id)) {
                auto it = p_subresources.find(ref_id);
                if (it != p_subresources.end() && it->second.is_valid()) {
                    if (Texture* tex = Object::cast_to<Texture>(it->second.ptr())) {
                        p_ui->add_theme_icon_override(item_name, Ref<Texture>(tex));
                    }
                }
            } else {
                Ref<Texture> tex = PropertyConverter<Ref<Texture>>::from_args(p_args);
                if (tex.is_valid()) {
                    p_ui->add_theme_icon_override(item_name, tex);
                }
            }
            return true;
        }

        if (strip_prefix(ThemeItemType::StyleBox, item_name)) {
            if (p_args[0] == "null") return true;
            String ref_id;
            if (_extract_sub_resource_id(p_args, ref_id)) {
                auto it = p_subresources.find(ref_id);
                if (it != p_subresources.end() && it->second.is_valid()) {
                    if (StyleBox* sb = Object::cast_to<StyleBox>(it->second.ptr())) {
                        p_ui->add_theme_stylebox_override(item_name, Ref<StyleBox>(sb));
                    }
                }
            }
            return true;
        }
    } catch (...) {
        // ignora silenciosamente overrides malformados de versiones anteriores
        return true;
    }

    return false;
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
            // omite propiedades que no se persisten en disco o que se derivan del arbol
            if (!has_usage(prop.usage, PropertyUsage::Storage)) continue;
            if (_should_skip_property(prop.name)) continue;

            // manejo especial para propiedades de tipo resource
            if (prop.type == PropertyType::Resource) {
                Object* res_obj = db.get_property_object(p_obj, p_class_name, prop.name);
                if (res_obj) {
                    // ignora fuentes embebidas en memoria o sin cargar para no guardar subresources vacios
                    if (const FontResource* fnt = Object::cast_to<FontResource>(res_obj)) {
                        if (fnt->is_from_memory() || !fnt->is_loaded()) {
                            continue;
                        }
                    }

                    // si el recurso vive solo en memoria (sin ruta en disco), se empaqueta como subresource(id)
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

            // obtiene el valor serializado actual de la propiedad
            std::vector<std::string> current_args = db.get_property_args(p_obj, p_class_name, prop.name);
            if (current_args.empty()) continue;

            // res://
            if (prop.type == PropertyType::Resource) {
                current_args[0] = localize_resource_path(current_args[0]);
            }

            // serializacion delta: omite la propiedad si coincide con el valor por defecto de la clase
            if (p_default_obj) {
                std::vector<std::string> default_args = db.get_property_args(p_default_obj, p_class_name, prop.name);
                if (current_args == default_args) continue;
            }

            // registra la propiedad modificada en la lista de salida
            ScenePropertyData prop_data;
            prop_data.name = prop.name;
            prop_data.args = std::move(current_args);
            r_out_props.push_back(std::move(prop_data));
        }
    }

    // serializa sobreescrituras locales de tema si el objeto es un nodo interface
    if (const Interface* ui = Object::cast_to<Interface>(p_obj)) {
        _pack_theme_overrides(ui, r_out_props, r_defaults, r_packed_subresources);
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

    // reutiliza una instancia por defecto por clase para serializacion delta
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

    // 1. instancia todos los sub-recursos embebidos y los mantiene vivos con ref<resource>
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

    // 2. aplica propiedades a cada sub-recurso de forma segura (ignora propiedades obsoletas o invalidas)
    for (const auto& sub : sub_resources) {
        auto it = created_subresources.find(sub.id);
        if (it == created_subresources.end() || !it->second.is_valid()) continue;

        Resource* res = it->second.ptr();
        for (const auto& prop : sub.properties) {
            if (prop.args.empty()) continue;
            try {
                String ref_id;
                if (_extract_sub_resource_id(prop.args, ref_id)) {
                    auto ref_it = created_subresources.find(ref_id);
                    if (ref_it != created_subresources.end() && ref_it->second.is_valid()) {
                        db.set_property_object(res, sub.type, prop.name, ref_it->second.ptr());
                    }
                } else {
                    db.set_property(res, sub.type, prop.name, prop.args);
                }
            } catch (...) {
                // omite propiedades incompatibles sin interrumpir la carga
            }
        }
    }

    // 3. instancia nodos, migra propiedades viejas y ensambla la jerarquia sin fugas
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
        Interface* ui_node = Object::cast_to<Interface>(node);

        for (const auto& prop : data.properties) {
            if (prop.args.empty()) continue;

            // traduce propiedades heredadas (ej. style_normal -> theme_override_styles/normal)
            String prop_name = ui_node ? _remap_legacy_property(ui_node, prop.name) : prop.name;

            if (ui_node && _apply_theme_override(ui_node, prop_name, prop.args, created_subresources)) {
                continue;
            }

            try {
                String ref_id;
                if (_extract_sub_resource_id(prop.args, ref_id)) {
                    auto ref_it = created_subresources.find(ref_id);
                    if (ref_it != created_subresources.end() && ref_it->second.is_valid()) {
                        db.set_property_object(node, data.type, prop_name, ref_it->second.ptr());
                    }
                } else {
                    node->set(prop_name, prop.args);
                }
            } catch (...) {
                // ignora propiedades eliminadas o con formato antiguo incompatible
            }
        }

        // busca el ancestro valido mas cercano si el padre directo no pudo instanciarse
        if (i > 0) {
            int32_t p_idx = data.parent_index;
            Node* parent = nullptr;
            while (p_idx >= 0 && static_cast<size_t>(p_idx) < i) {
                if (created[static_cast<size_t>(p_idx)]) {
                    parent = created[static_cast<size_t>(p_idx)];
                    break;
                }
                p_idx = nodes[static_cast<size_t>(p_idx)].parent_index;
            }
            if (!parent) parent = created[0];

            if (parent) {
                parent->add_child(node);
            } else {
                // sin raiz valida: libera el nodo para evitar fugas de memoria
                delete node;
                continue;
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

    // escribe primero los sub-recursos inline para mantener referencias claras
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

    // escribe el arbol de nodos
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

        // parsea lineas de propiedad con formato "clave = arg1 arg2 ..."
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