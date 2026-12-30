// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "node.h"
#include "core/class_db.h"
#include "core/scene_tree.h"
#include "core/viewport.h"
#include <algorithm>

/*ciclo de vida*/

Node::Node(const String& p_node_name)
    : name(p_node_name),
      parent(nullptr),
      process_mode(ProcessMode::Inherit),
      flags(FLAG_EDITOR_SELECTABLE | FLAG_PROCESS | FLAG_PHYSICS_PROCESS) {
}

Node::~Node() {
    // limpia la pertenencia a grupos y listeners de entrada antes de destruir el nodo
    SceneTree::get().remove_node_from_all_groups(this);
    SceneTree::get().remove_input_listener(this);

    if (parent) {
        parent->remove_child(this);
    } else if (is_inside_tree()) {
        propagate_exit_tree();
    } else {
        _exit_tree();
    }

    for (Node* child : children) {
        if (child) {
            child->parent = nullptr;
            delete child;
        }
    }
    children.clear();
}

SceneTree* Node::get_tree() const {
    return &SceneTree::get();
}

Viewport* Node::get_viewport() const {
    const Node* curr = this;
    while (curr) {
        if (const Viewport* vp = Object::cast_to<Viewport>(curr)) {
            return const_cast<Viewport*>(vp);
        }
        curr = curr->parent;
    }
    return nullptr;
}

void Node::queue_free() {
    SceneTree::get().queue_delete(this);
}

bool Node::is_queued_for_deletion() const {
    return SceneTree::get().is_queued_for_deletion(this);
}

/*control de procesos*/

void Node::set_process_input(bool p_enable) {
    if (is_processing_input() == p_enable) return;

    _set_flag(FLAG_PROCESS_INPUT, p_enable);
    if (is_inside_tree()) {
        if (p_enable) {
            SceneTree::get().add_input_listener(this);
        } else {
            SceneTree::get().remove_input_listener(this);
        }
    }
}

Node::ProcessMode Node::_resolve_process_mode() const {
    const Node* curr = this;
    while (curr) {
        if (curr->process_mode != ProcessMode::Inherit) {
            return curr->process_mode;
        }
        curr = curr->parent;
    }
    return ProcessMode::Pausable;
}

bool Node::can_process() const {
    ProcessMode effective = _resolve_process_mode();
    if (effective == ProcessMode::Disabled) return false;
    if (effective == ProcessMode::Always)   return true;

    const SceneTree& tree = SceneTree::get();
    if (!tree.is_processing()) return false;

    bool paused = tree.is_paused();
    if (effective == ProcessMode::WhenPaused) return paused;
    return !paused; // ProcessMode::Pausable
}

/*llamadas seguras y grupos*/

void Node::call_deferred(std::function<void()> p_callable) {
    SceneTree::get().call_deferred(std::move(p_callable));
}

void Node::call_deferred(const String& p_method, const std::vector<Variant>& p_args) {
    SceneTree::get().call_deferred(this, p_method, p_args);
}

void Node::add_to_group(const String& p_group) {
    SceneTree::get().add_node_to_group(this, p_group);
}

void Node::remove_from_group(const String& p_group) {
    SceneTree::get().remove_node_from_group(this, p_group);
}

bool Node::is_in_group(const String& p_group) const {
    return SceneTree::get().is_node_in_group(this, p_group);
}

/*jerarquia*/

void Node::set_name(const String& p_new_name) {
    if (name != p_new_name) {
        name = p_new_name;
        emit_signal("renamed");
    }
}

void Node::add_child(Node* p_child) {
    if (!p_child || p_child == this) return;

    if (p_child->parent) {
        p_child->parent->remove_child(p_child);
    }

    p_child->parent = this;
    children.push_back(p_child);

    p_child->propagate_enter_tree();
    emit_signal("child_entered_tree");

    // inicializa al hijo de inmediato si el padre ya paso por _ready
    if ((flags & FLAG_READY) && !(p_child->flags & FLAG_READY)) {
        p_child->propagate_ready();
    }
}

void Node::remove_child(Node* p_child) {
    if (!p_child) return;

    auto it = std::find(children.begin(), children.end(), p_child);
    if (it != children.end()) {
        emit_signal("child_exiting_tree");
        p_child->propagate_exit_tree();
        p_child->parent = nullptr;
        children.erase(it);
    }
}

void Node::move_child(Node* p_child, size_t p_to_index) {
    if (!p_child || p_child->parent != this || children.empty()) return;

    auto it = std::find(children.begin(), children.end(), p_child);
    if (it == children.end()) return;

    size_t target = std::min(p_to_index, children.size() - 1);
    children.erase(it);
    children.insert(children.begin() + static_cast<ptrdiff_t>(target), p_child);
}

void Node::reparent(Node* p_new_parent) {
    if (!p_new_parent || p_new_parent == this || p_new_parent == parent) return;
    p_new_parent->add_child(this);
}

bool Node::is_ancestor_of(const Node* p_node) const {
    const Node* curr = p_node;
    while (curr) {
        if (curr == this) return true;
        curr = curr->parent;
    }
    return false;
}

int Node::get_index() const {
    if (!parent) return -1;
    const auto& siblings = parent->children;
    for (size_t i = 0; i < siblings.size(); ++i) {
        if (siblings[i] == this) return static_cast<int>(i);
    }
    return -1;
}

Node* Node::get_child(size_t p_index) const {
    return (p_index < children.size()) ? children[p_index] : nullptr;
}

/*rutas, escena y busqueda*/

Node* Node::find_child(std::string_view p_child_name, bool p_recursive) const {
    for (Node* child : children) {
        if (child && child->name == p_child_name) {
            return child;
        }
    }

    if (p_recursive) {
        for (Node* child : children) {
            if (!child) continue;
            if (Node* found = child->find_child(p_child_name, true)) {
                return found;
            }
        }
    }
    return nullptr;
}

Node* Node::get_node(std::string_view p_path) const {
    if (p_path.empty()) return nullptr;

    const Node* current = this;
    size_t start = 0;

    if (p_path[0] == '/') {
        while (current->parent) {
            current = current->parent;
        }
        start = 1;
    }

    while (start < p_path.size()) {
        size_t slash = p_path.find('/', start);
        size_t end = (slash == std::string_view::npos) ? p_path.size() : slash;
        std::string_view segment = p_path.substr(start, end - start);

        if (!segment.empty() && segment != ".") {
            if (segment == "..") {
                current = current->parent;
                if (!current) return nullptr;
            } else {
                current = current->find_child(segment, false);
                if (!current) return nullptr;
            }
        }

        if (slash == std::string_view::npos) break;
        start = slash + 1;
    }

    return const_cast<Node*>(current);
}

String Node::get_path() const {
    std::vector<std::string_view> chain;
    size_t total_len = 0;

    for (const Node* curr = this; curr != nullptr; curr = curr->parent) {
        chain.push_back(curr->name);
        total_len += curr->name.size() + 1;
    }

    String out;
    out.reserve(total_len);
    for (auto it = chain.rbegin(); it != chain.rend(); ++it) {
        out.push_back('/');
        out.append(it->data(), it->size());
    }
    return out;
}

/*propagacion*/

void Node::propagate_enter_tree() {
    flags |= FLAG_INSIDE_TREE;
    if (is_processing_input()) {
        SceneTree::get().add_input_listener(this);
    }

    _enter_tree();
    emit_signal("tree_entered");

    for (size_t i = 0; i < children.size(); ++i) {
        if (children[i]) {
            children[i]->propagate_enter_tree();
        }
    }
}

void Node::propagate_exit_tree() {
    for (size_t i = children.size(); i > 0; --i) {
        if (children[i - 1]) {
            children[i - 1]->propagate_exit_tree();
        }
    }

    emit_signal("tree_exiting");
    _exit_tree();

    if (is_processing_input()) {
        SceneTree::get().remove_input_listener(this);
    }
    flags &= static_cast<uint8_t>(~FLAG_INSIDE_TREE);
}

void Node::propagate_ready() {
    for (size_t i = 0; i < children.size(); ++i) {
        if (children[i] && !(children[i]->flags & FLAG_READY)) {
            children[i]->propagate_ready();
        }
    }

    if (!(flags & FLAG_READY)) {
        flags |= FLAG_READY;
        _ready();
        emit_signal("ready");
    }
}

void Node::propagate_process(float p_delta, ProcessMode p_inherited, bool p_tree_active, bool p_tree_paused) {
    // resuelve el modo efectivo hacia abajo en O(1) sin subir por los padres
    ProcessMode effective = (process_mode == ProcessMode::Inherit) ? p_inherited : process_mode;
    if (effective == ProcessMode::Disabled) return;

    bool allowed = (effective == ProcessMode::Always) ||
                   (p_tree_active && (effective == ProcessMode::WhenPaused ? p_tree_paused : !p_tree_paused));

    if (allowed && is_processing()) {
        _process(p_delta);
    }

    for (size_t i = 0; i < children.size(); ++i) {
        if (children[i]) {
            children[i]->propagate_process(p_delta, effective, p_tree_active, p_tree_paused);
        }
    }
}

void Node::propagate_physics_process(float p_delta, ProcessMode p_inherited, bool p_tree_active, bool p_tree_paused) {
    ProcessMode effective = (process_mode == ProcessMode::Inherit) ? p_inherited : process_mode;
    if (effective == ProcessMode::Disabled) return;

    bool allowed = (effective == ProcessMode::Always) ||
                   (p_tree_active && (effective == ProcessMode::WhenPaused ? p_tree_paused : !p_tree_paused));

    if (allowed && is_physics_processing()) {
        _physics_process(p_delta);
    }

    for (size_t i = 0; i < children.size(); ++i) {
        if (children[i]) {
            children[i]->propagate_physics_process(p_delta, effective, p_tree_active, p_tree_paused);
        }
    }
}

void Node::propagate_input(const Variant& p_event, ProcessMode p_inherited, bool p_tree_active, bool p_tree_paused) {
    ProcessMode effective = (process_mode == ProcessMode::Inherit) ? p_inherited : process_mode;
    if (effective == ProcessMode::Disabled) return;

    bool allowed = (effective == ProcessMode::Always) ||
                   (p_tree_active && (effective == ProcessMode::WhenPaused ? p_tree_paused : !p_tree_paused));

    if (allowed && is_processing_input()) {
        _input(p_event);
    }

    for (size_t i = 0; i < children.size(); ++i) {
        if (children[i]) {
            children[i]->propagate_input(p_event, effective, p_tree_active, p_tree_paused);
        }
    }
}

void Node::propagate_call(const String& p_method, const std::vector<Variant>& p_args) {
    ClassDB::get_singleton().call_method(this, get_class_name(), p_method, p_args);

    for (size_t i = 0; i < children.size(); ++i) {
        if (children[i]) {
            children[i]->propagate_call(p_method, p_args);
        }
    }
}

/*registro de clase*/

void Node::_bind_methods() {
    ClassDB::add_property_group<Node>("Node");
    ClassDB::add_property("name", &Node::set_name, &Node::get_name);

    ClassDB::add_property_group<Node>("Process");
    ClassDB::add_property("process_mode", &Node::set_process_mode, &Node::get_process_mode, PropertyHint::Enum, "ProcessMode");

    ClassDB::add_property_group<Node>("Editor");
    ClassDB::add_property("editor_locked",     &Node::set_editor_locked,     &Node::is_editor_locked);
    ClassDB::add_property("editor_selectable", &Node::set_editor_selectable, &Node::is_editor_selectable);

    ClassDB::bind_enum_constant<Node>("ProcessMode", "Inherit",    ProcessMode::Inherit);
    ClassDB::bind_enum_constant<Node>("ProcessMode", "Pausable",   ProcessMode::Pausable);
    ClassDB::bind_enum_constant<Node>("ProcessMode", "WhenPaused", ProcessMode::WhenPaused);
    ClassDB::bind_enum_constant<Node>("ProcessMode", "Always",     ProcessMode::Always);
    ClassDB::bind_enum_constant<Node>("ProcessMode", "Disabled",   ProcessMode::Disabled);

    ClassDB::bind_method("queue_free", &Node::queue_free, "Lifecycle");

    ClassDB::add_signal<Node>("ready",              {}, "Lifecycle");
    ClassDB::add_signal<Node>("tree_entered",       {}, "Lifecycle");
    ClassDB::add_signal<Node>("tree_exiting",       {}, "Lifecycle");
    ClassDB::add_signal<Node>("child_entered_tree", {}, "Hierarchy");
    ClassDB::add_signal<Node>("child_exiting_tree", {}, "Hierarchy");
    ClassDB::add_signal<Node>("renamed",            {}, "Hierarchy");
}