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

    // Politica local de ejecucion del nodo frente a la pausa o detencion global del arbol
    enum class ProcessMode : uint8_t {
        Inherit,    // Hereda el modo de su padre (en la raiz equivale a Pausable)
        Pausable,   // Flujo regular: se ejecuta mientras el arbol este activo y sin pausa
        WhenPaused, // Se ejecuta unicamente cuando el arbol esta pausado
        Always,     // Se ejecuta siempre, sin importar pausa ni set_process(false) global
        Disabled    // Nunca se procesa ni propaga procesos a sus hijos
    };

    /*ciclo de vida*/
    Node(const String& p_node_name = "Node");
    virtual ~Node() override;

    SceneTree* get_tree() const;
    Viewport* get_viewport() const;
    bool is_inside_tree() const { return (flags & FLAG_INSIDE_TREE) != 0; }

    virtual void _enter_tree() {}
    virtual void _ready() {}
    virtual void _process(float p_delta) { (void)p_delta; }
    virtual void _physics_process(float p_delta) { (void)p_delta; }
    virtual void _input(const Variant& p_event) { (void)p_event; }
    virtual void _exit_tree() {}

    /*control de procesos*/
    void set_process_mode(ProcessMode p_mode) { process_mode = p_mode; }
    ProcessMode get_process_mode() const      { return process_mode; }
    bool can_process() const;

    void set_process(bool p_enable)           { _set_flag(FLAG_PROCESS, p_enable); }
    bool is_processing() const                { return (flags & FLAG_PROCESS) != 0; }

    void set_physics_process(bool p_enable)   { _set_flag(FLAG_PHYSICS_PROCESS, p_enable); }
    bool is_physics_processing() const        { return (flags & FLAG_PHYSICS_PROCESS) != 0; }

    // Activa o desactiva _input() y registra/desregistra el nodo en SceneTree::input_listeners
    void set_process_input(bool p_enable);
    bool is_processing_input() const          { return (flags & FLAG_PROCESS_INPUT) != 0; }

    /*llamadas seguras y grupos*/
    void call_deferred(std::function<void()> p_callable);
    void call_deferred(const String& p_method, const std::vector<Variant>& p_args = {});

    void add_to_group(const String& p_group);
    void remove_from_group(const String& p_group);
    bool is_in_group(const String& p_group) const;

    /*jerarquia*/
    void add_child(Node* p_child);
    void remove_child(Node* p_child);
    void reparent(Node* p_new_parent);
    Node* get_parent() const { return parent; }
    const std::vector<Node*>& get_children() const { return children; }
    size_t get_child_count() const { return children.size(); }
    Node* get_child(size_t p_index) const;

    /*rutas y busqueda*/
    Node* find_child(std::string_view p_child_name) const;
    Node* get_node(std::string_view p_path) const;

    const String& get_name() const { return name; }
    void set_name(const String& p_new_name);
    String get_path() const;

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
    /*banderas empaquetadas (1 byte en total)*/
    static constexpr uint8_t FLAG_READY             = 1u << 0;
    static constexpr uint8_t FLAG_EDITOR_LOCKED     = 1u << 1;
    static constexpr uint8_t FLAG_EDITOR_SELECTABLE = 1u << 2;
    static constexpr uint8_t FLAG_PROCESS           = 1u << 3;
    static constexpr uint8_t FLAG_PHYSICS_PROCESS   = 1u << 4;
    static constexpr uint8_t FLAG_PROCESS_INPUT     = 1u << 5;
    static constexpr uint8_t FLAG_INSIDE_TREE       = 1u << 6;

    /*estado interno*/
    String name;
    Node* parent = nullptr;
    std::vector<Node*> children;
    ProcessMode process_mode = ProcessMode::Inherit;
    // FLAG_PROCESS_INPUT desactivado por defecto: solo los nodos que lo necesiten se suscriben
    uint8_t flags = FLAG_EDITOR_SELECTABLE | FLAG_PROCESS | FLAG_PHYSICS_PROCESS;

    void _set_flag(uint8_t p_bit, bool p_val) {
        if (p_val) flags |= p_bit;
        else       flags &= static_cast<uint8_t>(~p_bit);
    }

    ProcessMode _resolve_process_mode() const;
};