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
      owner(nullptr),
      process_mode(ProcessMode::Inherit),
      flags(FLAG_EDITOR_SELECTABLE | FLAG_PROCESS | FLAG_PHYSICS_PROCESS) {
}

Node::~Node() {
    // limpia pertenencia a grupos y listeners de entrada antes de destruir el nodo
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
            child->owner = nullptr;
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

/*scripts*/

void Node::set_script_path(const String& p_path) {
    if (script_path != p_path) {
        script_path = p_path;
        emit_signal("script_changed");
    }
}

void Node::set_script_class(const String& p_class_name) {
    if (script_class != p_class_name) {
        script_class = p_class_name;
        emit_signal("script_changed");
    }
}

void Node::set_script(const String& p_script_path, const String& p_script_class) {
    if (script_path != p_script_path || script_class != p_script_class) {
        script_path = p_script_path;
        script_class = p_script_class;
        emit_signal("script_changed");
    }
}

void Node::clear_script() {
    if (!script_path.empty() || !script_class.empty()) {
        script_path.clear();
        script_class.clear();
        emit_signal("script_changed");
    }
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
    return !paused;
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

/*jerarquia y propiedad*/

void Node::set_name(const String& p_new_name) {
    if (name != p_new_name) {
        name = p_new_name;
        emit_signal("renamed");
    }
}

void Node::set_owner(Node* p_owner) {
    if (p_owner == this) return;
    if (p_owner && !p_owner->is_ancestor_of(this)) return;
    owner = p_owner;
}

void Node::add_child(Node* p_child) {
    if (!p_child || p_child == this || p_child->is_ancestor_of(this)) return;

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

void Node::add_sibling(Node* p_sibling) {
    if (!p_sibling || !parent || p_sibling == this) return;

    int my_idx = get_index();
    parent->add_child(p_sibling);
    if (my_idx >= 0) {
        parent->move_child(p_sibling, static_cast<size_t>(my_idx + 1));
    }
}

void Node::remove_child(Node* p_child) {
    if (!p_child) return;

    auto it = std::find(children.begin(), children.end(), p_child);
    if (it != children.end()) {
        emit_signal("child_exiting_tree");
        p_child->propagate_exit_tree();
        p_child->parent = nullptr;
        if (p_child->owner && !p_child->owner->is_ancestor_of(p_child)) {
            p_child->owner = nullptr;
        }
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

void Node::replace_by(Node* p_node) {
    if (!p_node || p_node == this || !parent) return;

    Node* old_parent = parent;
    int old_idx = get_index();

    // transfiere los hijos actuales hacia el nodo reemplazo
    std::vector<Node*> moved_children = children;
    for (Node* child : moved_children) {
        if (child) {
            p_node->add_child(child);
        }
    }

    old_parent->remove_child(this);
    old_parent->add_child(p_node);
    if (old_idx >= 0) {
        old_parent->move_child(p_node, static_cast<size_t>(old_idx));
    }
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

std::vector<Node*> Node::find_children(
    std::string_view p_name_substr,
    std::string_view p_type,
    bool p_recursive
) const {
    std::vector<Node*> result;
    const ClassDB& cdb = ClassDB::get_singleton();
    String type_str(p_type);

    std::function<void(const Node*)> visit = [&](const Node* p_node) {
        for (Node* child : p_node->children) {
            if (!child) continue;

            bool name_ok = p_name_substr.empty() || child->name.find(p_name_substr) != String::npos;
            bool type_ok = type_str.empty() || cdb.is_parent_class(child->get_class_name(), type_str);
            if (name_ok && type_ok) {
                result.push_back(child);
            }

            if (p_recursive) {
                visit(child);
            }
        }
    };

    visit(this);
    return result;
}

Node* Node::_find_unique_child_recursive(std::string_view p_target_name) const {
    for (Node* child : children) {
        if (!child) continue;
        if (child->is_unique_name_in_owner() && child->name == p_target_name) {
            return child;
        }
        if (Node* found = child->_find_unique_child_recursive(p_target_name)) {
            return found;
        }
    }
    return nullptr;
}

Node* Node::get_node(std::string_view p_path) const {
    if (p_path.empty()) return nullptr;

    // soporte para nombres unicos en escena con prefijo de porcentaje
    if (p_path[0] == '%') {
        size_t slash = p_path.find('/');
        std::string_view unique_name = (slash == std::string_view::npos)
            ? p_path.substr(1)
            : p_path.substr(1, slash - 1);
        if (unique_name.empty()) return nullptr;

        const Node* scope = owner ? owner : this;
        if (!owner) {
            while (scope->parent) scope = scope->parent;
        }

        Node* target = (scope->is_unique_name_in_owner() && scope->name == unique_name)
            ? const_cast<Node*>(scope)
            : scope->_find_unique_child_recursive(unique_name);

        if (!target || slash == std::string_view::npos) return target;
        return target->get_node(p_path.substr(slash + 1));
    }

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

String Node::get_path_to(const Node* p_node) const {
    if (!p_node) return "";
    if (p_node == this) return ".";

    std::vector<const Node*> a_chain;
    for (const Node* n = this; n != nullptr; n = n->parent) a_chain.push_back(n);

    std::vector<const Node*> b_chain;
    for (const Node* n = p_node; n != nullptr; n = n->parent) b_chain.push_back(n);

    std::reverse(a_chain.begin(), a_chain.end());
    std::reverse(b_chain.begin(), b_chain.end());

    // si no comparten raiz no existe ruta relativa
    if (a_chain.empty() || b_chain.empty() || a_chain[0] != b_chain[0]) return "";

    size_t common = 0;
    while (common < a_chain.size() && common < b_chain.size() && a_chain[common] == b_chain[common]) {
        common++;
    }

    String out;
    for (size_t i = common; i < a_chain.size(); ++i) {
        if (!out.empty()) out.push_back('/');
        out += "..";
    }
    for (size_t i = common; i < b_chain.size(); ++i) {
        if (!out.empty()) out.push_back('/');
        out += b_chain[i]->name;
    }
    return out.empty() ? "." : out;
}

void Node::_build_tree_string_pretty(const String& p_prefix, bool p_last, String& r_out) const {
    r_out += p_prefix;
    if (!p_prefix.empty()) {
        r_out += p_last ? "`-- " : "|-- ";
    }
    r_out += name + " [" + get_class_name() + "]";
    if (!script_class.empty()) {
        r_out += " (" + script_class + ")";
    }
    r_out.push_back('\n');

    String next_prefix = p_prefix;
    if (!p_prefix.empty()) {
        next_prefix += p_last ? "    " : "|   ";
    } else {
        next_prefix = " ";
    }

    for (size_t i = 0; i < children.size(); ++i) {
        if (children[i]) {
            children[i]->_build_tree_string_pretty(next_prefix, i + 1 == children.size(), r_out);
        }
    }
}

String Node::get_tree_string_pretty() const {
    String out;
    _build_tree_string_pretty("", true, out);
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
    // resuelve el modo efectivo hacia abajo en tiempo constante sin subir por los padres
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
    ClassDB::add_property("name",                 &Node::set_name,                 &Node::get_name);
    ClassDB::add_property("unique_name_in_owner", &Node::set_unique_name_in_owner, &Node::is_unique_name_in_owner);

    ClassDB::add_property_group<Node>("Script");
    ClassDB::add_property("script_path",  &Node::set_script_path,  &Node::get_script_path);
    ClassDB::add_property("script_class", &Node::set_script_class, &Node::get_script_class);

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

    ClassDB::bind_method("queue_free",    &Node::queue_free,    "Lifecycle");
    ClassDB::bind_method("request_ready", &Node::request_ready, "Lifecycle");
    ClassDB::bind_method("clear_script",  &Node::clear_script,  "Script");

    ClassDB::add_signal<Node>("ready",              {}, "Lifecycle");
    ClassDB::add_signal<Node>("tree_entered",       {}, "Lifecycle");
    ClassDB::add_signal<Node>("tree_exiting",       {}, "Lifecycle");
    ClassDB::add_signal<Node>("child_entered_tree", {}, "Hierarchy");
    ClassDB::add_signal<Node>("child_exiting_tree", {}, "Hierarchy");
    ClassDB::add_signal<Node>("renamed",            {}, "Hierarchy");
    ClassDB::add_signal<Node>("script_changed",     {}, "Script");
}