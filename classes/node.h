// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "object.h"
#include <cstdint>
#include <string_view>
#include <vector>

class SceneTree;

class Node : public Object {
    CLASS_TYPE(Node, Object);

public:
    /*ciclo de vida*/
    Node(const String& p_node_name = "Node");
    virtual ~Node() override;

    SceneTree* get_tree() const;

    virtual void _enter_tree() {}
    virtual void _ready() {}
    virtual void _process(float p_delta) { (void)p_delta; }
    virtual void _exit_tree() {}

    /*jerarquia*/
    void add_child(Node* p_child);
    void remove_child(Node* p_child);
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
    void propagate_ready();
    void propagate_process(float p_delta);

    /*propiedades de edicion en el viewport*/
    void set_editor_locked(bool p_locked) {
        if (p_locked) flags |= FLAG_EDITOR_LOCKED;
        else          flags &= static_cast<uint8_t>(~FLAG_EDITOR_LOCKED);
    }
    bool is_editor_locked() const {
        return (flags & FLAG_EDITOR_LOCKED) != 0;
    }

    void set_editor_selectable(bool p_selectable) {
        if (p_selectable) flags |= FLAG_EDITOR_SELECTABLE;
        else              flags &= static_cast<uint8_t>(~FLAG_EDITOR_SELECTABLE);
    }
    bool is_editor_selectable() const {
        return (flags & FLAG_EDITOR_SELECTABLE) != 0;
    }

private:
    /*banderas empaquetadas (1 byte en total)*/
    static constexpr uint8_t FLAG_READY             = 1u << 0;
    static constexpr uint8_t FLAG_EDITOR_LOCKED     = 1u << 1;
    static constexpr uint8_t FLAG_EDITOR_SELECTABLE = 1u << 2;

    /*estado interno*/
    String name;
    Node* parent = nullptr;
    std::vector<Node*> children;
    uint8_t flags = FLAG_EDITOR_SELECTABLE;
};