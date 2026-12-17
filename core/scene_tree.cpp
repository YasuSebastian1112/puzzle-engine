// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#include "core/scene_tree.h"
#include "classes/object.h"
#include "classes/node.h"
#include <algorithm>

/*ciclo de vida*/

SceneTree::~SceneTree() {
    shutdown();
}

void SceneTree::shutdown() {
    flush_deferred_calls();
    flush_deletion_queue();

    if (root) {
        delete root;
        root = nullptr;
    }

    deferred_calls.clear();
    deletion_queue.clear();
}

/*escena y raiz*/

void SceneTree::set_root(Node* p_root) {
    if (root == p_root) return;

    if (root) {
        delete root;
    }

    root = p_root;

    if (root) {
        root->propagate_ready();
    }
}

void SceneTree::change_scene_to_node(Node* p_new_scene) {
    if (!p_new_scene || p_new_scene == root) return;

    // Envia la raiz previa a la cola diferida para no invalidar iteraciones en curso
    if (root) {
        queue_delete(root);
        root = nullptr;
    }

    set_root(p_new_scene);
}

/*procesamiento*/

void SceneTree::iteration(float p_delta) {
    // Ejecuta la logica del arbol mientras el juego no este pausado
    if (root && !paused) {
        root->propagate_process(p_delta);
    }

    flush_deferred_calls();
    flush_deletion_queue();
}

void SceneTree::call_deferred(std::function<void()> p_callable) {
    if (p_callable) {
        deferred_calls.push_back(std::move(p_callable));
    }
}

void SceneTree::flush_deferred_calls() {
    if (deferred_calls.empty()) return;

    // Intercambia el buffer antes de invocar por si una llamada encola nuevas tareas
    std::vector<std::function<void()>> calls;
    calls.swap(deferred_calls);

    for (auto& fn : calls) {
        if (fn) {
            fn();
        }
    }
}

/*eliminacion diferida*/

void SceneTree::queue_delete(Object* p_object) {
    if (!p_object) return;

    // Evita registrar el mismo objeto multiples veces en el mismo frame
    if (!is_queued_for_deletion(p_object)) {
        deletion_queue.push_back(p_object);
    }
}

bool SceneTree::is_queued_for_deletion(const Object* p_object) const {
    return std::find(deletion_queue.begin(), deletion_queue.end(), p_object) != deletion_queue.end();
}

void SceneTree::flush_deletion_queue() {
    if (deletion_queue.empty()) return;

    // Mueve la cola a un buffer local por si algun destructor invoca queue_delete
    std::vector<Object*> to_delete;
    to_delete.swap(deletion_queue);

    for (Object* obj : to_delete) {
        if (!obj) continue;

        // Desvincula el nodo de su padre antes de destruirlo para mantener el arbol consistente
        Node* node = Object::cast_to<Node>(obj);
        if (node) {
            if (node == root) {
                root = nullptr;
            } else if (node->get_parent()) {
                node->get_parent()->remove_child(node);
            }
        }

        delete obj;
    }
}