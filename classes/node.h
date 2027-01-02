// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "object.h"
#include <cstdint>
#include <functional>
#include <string_view>
#include <vector>

class SceneTree;
class Viewport;

class Node : public Object {
    CLASS_TYPE(Node, Object);

public:
    /*tipos y enums*/

    // politica local de ejecucion del nodo frente a la pausa o detencion global del arbol
    enum class ProcessMode : uint8_t {
        Inherit,    // hereda el modo de su padre
        Pausable,   // se ejecuta mientras el arbol este activo y sin pausa
        WhenPaused, // se ejecuta unicamente cuando el arbol esta pausado
        Always,     // se ejecuta siempre sin importar pausa ni estado global
        Disabled    // nunca se procesa ni propaga procesos a sus hijos
    };

    /*ciclo de vida*/
    Node(const String& p_node_name = "Node");
    virtual ~Node() override;

    SceneTree* get_tree() const;
    Viewport* get_viewport() const;
    bool is_inside_tree() const { return (flags & FLAG_INSIDE_TREE) != 0; }
    bool is_node_ready() const  { return (flags & FLAG_READY) != 0; }
    void request_ready()        { _set_flag(FLAG_READY, false); }

    // encola este nodo para eliminacion segura al final del frame
    void queue_free();
    bool is_queued_for_deletion() const;

    virtual void _enter_tree() {}
    virtual void _ready() {}
    virtual void _process(float p_delta) { (void)p_delta; }
    virtual void _physics_process(float p_delta) { (void)p_delta; }
    virtual void _input(const Variant& p_event) { (void)p_event; }
    virtual void _exit_tree() {}

    /*scripts*/
    void set_script_path(const String& p_path);
    const String& get_script_path() const { return script_path; }

    void set_script_class(const String& p_class_name);
    const String& get_script_class() const { return script_class; }

    void set_script(const String& p_script_path, const String& p_script_class);
    void clear_script();
    bool has_script() const { return !script_path.empty() || !script_class.empty(); }

    /*control de procesos*/
    void set_process_mode(ProcessMode p_mode) { process_mode = p_mode; }
    ProcessMode get_process_mode() const      { return process_mode; }
    bool can_process() const;

    void set_process(bool p_enable)           { _set_flag(FLAG_PROCESS, p_enable); }
    bool is_processing() const                { return (flags & FLAG_PROCESS) != 0; }

    void set_physics_process(bool p_enable)   { _set_flag(FLAG_PHYSICS_PROCESS, p_enable); }
    bool is_physics_processing() const        { return (flags & FLAG_PHYSICS_PROCESS) != 0; }

    // activa o desactiva _input y sincroniza el registro en los listeners del arbol
    void set_process_input(bool p_enable);
    bool is_processing_input() const          { return (flags & FLAG_PROCESS_INPUT) != 0; }

    /*llamadas seguras y grupos*/
    void call_deferred(std::function<void()> p_callable);
    void call_deferred(const String& p_method, const std::vector<Variant>& p_args = {});

    void add_to_group(const String& p_group);
    void remove_from_group(const String& p_group);
    bool is_in_group(const String& p_group) const;

    /*jerarquia y propiedad*/
    void add_child(Node* p_child);
    void add_sibling(Node* p_sibling);
    void remove_child(Node* p_child);
    void move_child(Node* p_child, size_t p_to_index);
    void reparent(Node* p_new_parent);
    void replace_by(Node* p_node);
    bool is_ancestor_of(const Node* p_node) const;

    void set_owner(Node* p_owner);
    Node* get_owner() const { return owner; }

    Node* get_parent() const { return parent; }
    int get_index() const;
    const std::vector<Node*>& get_children() const { return children; }
    size_t get_child_count() const { return children.size(); }
    Node* get_child(size_t p_index) const;

    /*rutas, escena y busqueda*/
    Node* find_child(std::string_view p_child_name, bool p_recursive = false) const;
    std::vector<Node*> find_children(
        std::string_view p_name_substr = "",
        std::string_view p_type = "",
        bool p_recursive = true
    ) const;

    Node* get_node(std::string_view p_path) const;
    Node* get_node_or_null(std::string_view p_path) const { return get_node(p_path); }
    bool has_node(std::string_view p_path) const          { return get_node(p_path) != nullptr; }

    template <typename T>
    T* get_node_as(std::string_view p_path) const {
        return Object::cast_to<T>(get_node(p_path));
    }

    template <typename T>
    T* get_node_or_null_as(std::string_view p_path) const {
        return Object::cast_to<T>(get_node(p_path));
    }

    template <typename T>
    T* find_child_as(std::string_view p_child_name, bool p_recursive = false) const {
        return Object::cast_to<T>(find_child(p_child_name, p_recursive));
    }

    template <typename T>
    std::vector<T*> find_children_of_type(bool p_recursive = true) const {
        std::vector<T*> out;
        _collect_children_of_type<T>(this, p_recursive, out);
        return out;
    }

    const String& get_name() const { return name; }
    void set_name(const String& p_new_name);
    String get_path() const;
    String get_path_to(const Node* p_node) const;
    String get_tree_string_pretty() const;

    void set_unique_name_in_owner(bool p_enable) { _set_flag(FLAG_UNIQUE_NAME, p_enable); }
    bool is_unique_name_in_owner() const         { return (flags & FLAG_UNIQUE_NAME) != 0; }

    // ruta virtual del archivo de escena desde el que fue instanciado este nodo raiz
    void set_scene_file_path(const String& p_path) { scene_file_path = p_path; }
    const String& get_scene_file_path() const      { return scene_file_path; }

    /*propagacion*/
    void propagate_enter_tree();
    void propagate_exit_tree();
    void propagate_ready();
    void propagate_process(float p_delta, ProcessMode p_inherited = ProcessMode::Pausable, bool p_tree_active = true, bool p_tree_paused = false);
    void propagate_physics_process(float p_delta, ProcessMode p_inherited = ProcessMode::Pausable, bool p_tree_active = true, bool p_tree_paused = false);
    void propagate_input(const Variant& p_event, ProcessMode p_inherited = ProcessMode::Pausable, bool p_tree_active = true, bool p_tree_paused = false);
    void propagate_call(const String& p_method, const std::vector<Variant>& p_args = {});

    /*propiedades de edicion en el viewport*/
    void set_editor_locked(bool p_locked)         { _set_flag(FLAG_EDITOR_LOCKED, p_locked); }
    bool is_editor_locked() const                 { return (flags & FLAG_EDITOR_LOCKED) != 0; }

    void set_editor_selectable(bool p_selectable) { _set_flag(FLAG_EDITOR_SELECTABLE, p_selectable); }
    bool is_editor_selectable() const             { return (flags & FLAG_EDITOR_SELECTABLE) != 0; }

private:
    /*banderas empaquetadas en un byte*/
    static constexpr uint8_t FLAG_READY             = 1u << 0;
    static constexpr uint8_t FLAG_EDITOR_LOCKED     = 1u << 1;
    static constexpr uint8_t FLAG_EDITOR_SELECTABLE = 1u << 2;
    static constexpr uint8_t FLAG_PROCESS           = 1u << 3;
    static constexpr uint8_t FLAG_PHYSICS_PROCESS   = 1u << 4;
    static constexpr uint8_t FLAG_PROCESS_INPUT     = 1u << 5;
    static constexpr uint8_t FLAG_INSIDE_TREE       = 1u << 6;
    static constexpr uint8_t FLAG_UNIQUE_NAME       = 1u << 7;

    /*estado interno*/
    String name;
    String scene_file_path;
    String script_path;
    String script_class;
    Node* parent = nullptr;
    Node* owner = nullptr;
    std::vector<Node*> children;
    ProcessMode process_mode = ProcessMode::Inherit;
    // flag de entrada desactivado por defecto para que solo los nodos que lo usen se suscriban
    uint8_t flags = FLAG_EDITOR_SELECTABLE | FLAG_PROCESS | FLAG_PHYSICS_PROCESS;

    void _set_flag(uint8_t p_bit, bool p_val) {
        if (p_val) flags |= p_bit;
        else       flags &= static_cast<uint8_t>(~p_bit);
    }

    template <typename T>
    static void _collect_children_of_type(const Node* p_node, bool p_recursive, std::vector<T*>& r_out) {
        if (!p_node) return;
        for (Node* child : p_node->children) {
            if (!child) continue;
            if (T* typed = Object::cast_to<T>(child)) {
                r_out.push_back(typed);
            }
            if (p_recursive) {
                _collect_children_of_type<T>(child, true, r_out);
            }
        }
    }

    ProcessMode _resolve_process_mode() const;
    Node* _find_unique_child_recursive(std::string_view p_target_name) const;
    void _build_tree_string_pretty(const String& p_prefix, bool p_last, String& r_out) const;
};