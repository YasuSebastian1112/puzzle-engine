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

/*estructuras de escena*/

struct ScenePropertyData {
    String name;
    std::vector<String> args;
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
    void clear() { nodes.clear(); }

    /*persistencia pzs*/
    bool save_to_file(const String& p_path);
    bool load_from_file(const String& p_path);
    static Ref<Scene> load(const String& p_path);
    virtual void reload_from_file() override;

    /*consultas*/
    size_t get_node_count() const { return nodes.size(); }
    const std::vector<SceneNodeData>& get_nodes() const { return nodes; }
    void set_nodes(std::vector<SceneNodeData> p_nodes) { nodes = std::move(p_nodes); }
    const String& get_last_error() const { return last_error; }

private:
    /*estado interno*/
    static constexpr int FORMAT_VERSION = 1;

    std::vector<SceneNodeData> nodes;
    String last_error;

    void _pack_recursive(
        const Node* p_node,
        int32_t p_parent_index,
        std::unordered_map<std::string, Object*>& r_defaults
    );

    String _serialize_to_string() const;
    bool _deserialize_from_string(const String& p_content);

    static bool _should_skip_property(const std::string& p_prop_name);
    static String _escape_token(const String& p_token);
    static std::vector<String> _tokenize_args(const String& p_raw);
    static bool _parse_node_header(const String& p_line, SceneNodeData& r_out);
};