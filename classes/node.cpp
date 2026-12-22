// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "node.h"
#include "core/class_db.h"
#include "core/scene_tree.h"
#include <algorithm>

/*ciclo de vida*/

Node::Node(const String& p_node_name)
    : name(p_node_name), parent(nullptr), flags(FLAG_EDITOR_SELECTABLE) {
}

Node::~Node() {
    // Si tiene padre, remove_child ejecuta _exit_tree y desvincula; en caso contrario se invoca aqui
    if (parent) {
        parent->remove_child(this);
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

/*jerarquia*/

void Node::set_name(const String& p_new_name) {
    if (name != p_new_name) {
        name = p_new_name;
        emit_signal("renamed");
    }
}

void Node::add_child(Node* p_child) {
    if (!p_child || p_child == this) return;

    // Desvincula del padre anterior antes de reasignar jerarquia
    if (p_child->parent) {
        p_child->parent->remove_child(p_child);
    }

    p_child->parent = this;
    children.push_back(p_child);

    p_child->_enter_tree();
    p_child->emit_signal("tree_entered");
    emit_signal("child_entered_tree");

    // Inicializa al hijo de inmediato si el padre ya paso por _ready
    if ((flags & FLAG_READY) && !(p_child->flags & FLAG_READY)) {
        p_child->propagate_ready();
    }
}

void Node::remove_child(Node* p_child) {
    if (!p_child) return;

    auto it = std::find(children.begin(), children.end(), p_child);
    if (it != children.end()) {
        emit_signal("child_exiting_tree");
        p_child->emit_signal("tree_exiting");
        p_child->_exit_tree();
        p_child->parent = nullptr;
        children.erase(it);
    }
}

Node* Node::get_child(size_t p_index) const {
    return (p_index < children.size()) ? children[p_index] : nullptr;
}

/*rutas y busqueda*/

Node* Node::find_child(std::string_view p_child_name) const {
    for (Node* child : children) {
        if (child && child->name == p_child_name) {
            return child;
        }
    }
    return nullptr;
}

Node* Node::get_node(std::string_view p_path) const {
    if (p_path.empty()) return nullptr;

    const Node* current = this;
    size_t start = 0;

    // Sube hasta la raiz del arbol cuando la ruta comienza con '/'
    if (p_path[0] == '/') {
        while (current->parent) {
            current = current->parent;
        }
        start = 1;
    }

    // Recorre segmentos mediante vistas sin realizar asignaciones en heap
    while (start < p_path.size()) {
        size_t slash = p_path.find('/', start);
        size_t end = (slash == std::string_view::npos) ? p_path.size() : slash;
        std::string_view segment = p_path.substr(start, end - start);

        if (!segment.empty() && segment != ".") {
            if (segment == "..") {
                current = current->parent;
                if (!current) return nullptr;
            } else {
                current = current->find_child(segment);
                if (!current) return nullptr;
            }
        }

        if (slash == std::string_view::npos) break;
        start = slash + 1;
    }

    return const_cast<Node*>(current);
}

String Node::get_path() const {
    // Recolecta la cadena de ancestros y construye la ruta en una sola asignacion de memoria
    std::vector<std::string_view> chain;
    size_t total_len = 0;

    for (const Node* curr = this; curr != nullptr; curr = curr->parent) {
        chain.push_back(curr->name);
        total_len += curr->name.size() + 1; // +1 por cada '/'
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

void Node::propagate_ready() {
    for (Node* child : children) {
        if (child && !(child->flags & FLAG_READY)) {
            child->propagate_ready();
        }
    }

    if (!(flags & FLAG_READY)) {
        flags |= FLAG_READY;
        _ready();
        emit_signal("ready");
    }
}

void Node::propagate_process(float p_delta) {
    _process(p_delta);

    // Recorre por indice para tolerar inserciones o eliminaciones durante _process
    for (size_t i = 0; i < children.size(); ++i) {
        if (children[i]) {
            children[i]->propagate_process(p_delta);
        }
    }
}

/*registro de clase*/

/*registro de clase*/

void Node::_bind_methods() {
    ClassDB::add_property_group<Node>("Node");
    ClassDB::add_property("name",              &Node::set_name,              &Node::get_name);

    ClassDB::add_property_group<Node>("Editor");
    ClassDB::add_property("editor_locked",     &Node::set_editor_locked,     &Node::is_editor_locked);
    ClassDB::add_property("editor_selectable", &Node::set_editor_selectable, &Node::is_editor_selectable);

    ClassDB::add_signal<Node>("ready",              {}, "Lifecycle");
    ClassDB::add_signal<Node>("tree_entered",       {}, "Lifecycle");
    ClassDB::add_signal<Node>("tree_exiting",       {}, "Lifecycle");
    ClassDB::add_signal<Node>("child_entered_tree", {}, "Hierarchy");
    ClassDB::add_signal<Node>("child_exiting_tree", {}, "Hierarchy");
    ClassDB::add_signal<Node>("renamed",            {}, "Hierarchy");
}