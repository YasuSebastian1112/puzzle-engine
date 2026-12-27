// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/resource.h"
#include <vector>
#include <unordered_map>
#include <cstdint>

class Node;
class Interface;

/*estructuras de escena*/

struct ScenePropertyData {
    String name;
    std::vector<String> args;
};

struct SceneSubResourceData {
    String id;
    String type;
    std::vector<ScenePropertyData> properties;
};

struct SceneNodeData {
    String name;
    String type;
    int32_t parent_index = -1;
    std::vector<ScenePropertyData> properties;
};

class Scene : public Resource {
    CLASS_TYPE(Scene, Resource);

public:
    /*ciclo de vida*/
    Scene() = default;
    virtual ~Scene() override = default;

    /*empaquetado e instanciacion*/
    bool pack(const Node* p_root);
    Node* instantiate() const;
    bool can_instantiate() const { return !nodes.empty(); }
    void clear() { nodes.clear(); sub_resources.clear(); }

    /*persistencia pzs*/
    bool save_to_file(const String& p_path);
    bool load_from_file(const String& p_path);
    static Ref<Scene> load(const String& p_path);
    virtual void reload_from_file() override;

    /*consultas*/
    size_t get_node_count() const { return nodes.size(); }
    const std::vector<SceneNodeData>& get_nodes() const { return nodes; }
    void set_nodes(std::vector<SceneNodeData> p_nodes) { nodes = std::move(p_nodes); }
    const std::vector<SceneSubResourceData>& get_sub_resources() const { return sub_resources; }
    const String& get_last_error() const { return last_error; }

private:
    /*estado interno*/
    static constexpr int FORMAT_VERSION = 1;

    std::vector<SceneSubResourceData> sub_resources;
    std::vector<SceneNodeData> nodes;
    String last_error;

    // empaqueta un sub-recurso inline (sin ruta en disco) y devuelve su id unico
    String _pack_sub_resource(
        const Object* p_res_obj,
        std::unordered_map<std::string, Object*>& r_defaults,
        std::unordered_map<const Object*, String>& r_packed_subresources
    );

    // extrae las propiedades modificadas (delta) de un nodo o sub-recurso
    void _pack_object_properties(
        const Object* p_obj,
        const std::string& p_class_name,
        Object* p_default_obj,
        std::vector<ScenePropertyData>& r_out_props,
        std::unordered_map<std::string, Object*>& r_defaults,
        std::unordered_map<const Object*, String>& r_packed_subresources
    );

    // serializa las sobreescrituras de tema locales de un nodo interface
    void _pack_theme_overrides(
        const Interface* p_ui,
        std::vector<ScenePropertyData>& r_out_props,
        std::unordered_map<std::string, Object*>& r_defaults,
        std::unordered_map<const Object*, String>& r_packed_subresources
    );

    // traduce nombres de propiedades de versiones anteriores al formato theme_override_*
    static String _remap_legacy_property(const Interface* p_ui, const String& p_prop_name);

    // aplica una linea theme_override_* sobre un nodo interface al instanciar
    static bool _apply_theme_override(
        Interface* p_ui,
        const String& p_prop_name,
        const std::vector<String>& p_args,
        const std::unordered_map<String, Ref<Resource>>& p_subresources
    );

    void _pack_recursive(
        const Node* p_node,
        int32_t p_parent_index,
        std::unordered_map<std::string, Object*>& r_defaults,
        std::unordered_map<const Object*, String>& r_packed_subresources
    );

    String _serialize_to_string() const;
    bool _deserialize_from_string(const String& p_content);

    static bool _should_skip_property(const std::string& p_prop_name);
    static String _escape_token(const String& p_token);
    static std::vector<String> _tokenize_args(const String& p_raw);
    static bool _parse_node_header(const String& p_line, SceneNodeData& r_out);
    static bool _parse_sub_resource_header(const String& p_line, SceneSubResourceData& r_out);
    static bool _extract_sub_resource_id(const std::vector<String>& p_args, String& r_out_id);
};