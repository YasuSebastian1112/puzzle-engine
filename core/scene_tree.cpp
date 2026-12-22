// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#include "core/scene_tree.h"
#include "core/class_db.h"
#include "classes/object.h"
#include "classes/node.h"
#include "classes/resources/scene.h"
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

    groups.clear();
    deferred_calls.clear();
    deletion_queue.clear();
    current_scene_path.clear();
    physics_accumulator = 0.0f;
}

/*escena y raiz*/

void SceneTree::set_root(Node* p_root) {
    if (root == p_root) return;

    if (root) {
        delete root;
    }

    root = p_root;

    if (root) {
        root->propagate_enter_tree();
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

bool SceneTree::change_scene_to_packed(const Ref<Scene>& p_scene) {
    if (!p_scene.is_valid() || !p_scene->can_instantiate()) return false;

    Node* instance = p_scene->instantiate();
    if (!instance) return false;

    current_scene_path = p_scene->get_path();
    call_deferred([this, instance]() {
        change_scene_to_node(instance);
    });
    return true;
}

bool SceneTree::change_scene_to_file(const String& p_path) {
    Ref<Scene> scene = Scene::load(p_path);
    if (!scene.is_valid()) return false;
    return change_scene_to_packed(scene);
}

bool SceneTree::reload_current_scene() {
    if (current_scene_path.empty()) return false;
    return change_scene_to_file(current_scene_path);
}

/*control global de procesos y fisicas*/

void SceneTree::set_physics_ticks_per_second(int p_tps) {
    physics_tps = std::clamp(p_tps, 1, 240);
}

void SceneTree::iteration(float p_delta) {
    if (root) {
        root->propagate_process(p_delta, Node::ProcessMode::Pausable, processing, paused);
    }
    flush_deferred_calls();
    flush_deletion_queue();
}

void SceneTree::physics_iteration(float p_delta) {
    if (!root) return;

    // Acumulador de paso fijo acotado para evitar espirales de lag
    float fixed_dt = get_physics_delta();
    physics_accumulator += std::min(p_delta, fixed_dt * 4.0f);

    while (physics_accumulator >= fixed_dt) {
        root->propagate_physics_process(fixed_dt);
        physics_accumulator -= fixed_dt;
    }

    flush_deferred_calls();
    flush_deletion_queue();
}

void SceneTree::dispatch_input(const Variant& p_event) {
    if (root) {
        root->propagate_input(p_event, Node::ProcessMode::Pausable, processing, paused);
    }
}

/*llamadas diferidas seguras*/

void SceneTree::call_deferred(std::function<void()> p_callable) {
    if (p_callable) {
        deferred_calls.push_back(std::move(p_callable));
    }
}

void SceneTree::call_deferred(Object* p_target, const String& p_method, const std::vector<Variant>& p_args) {
    if (!p_target || p_method.empty()) return;

    deferred_calls.push_back([this, p_target, p_method, p_args]() {
        if (!is_queued_for_deletion(p_target)) {
            ClassDB::get_singleton().call_method(p_target, p_target->get_class_name(), p_method, p_args);
        }
    });
}

void SceneTree::flush_deferred_calls() {
    if (deferred_calls.empty()) return;

    std::vector<std::function<void()>> calls;
    calls.swap(deferred_calls);

    for (auto& fn : calls) {
        if (fn) {
            fn();
        }
    }
}

/*grupos de nodos*/

void SceneTree::add_node_to_group(Node* p_node, const String& p_group) {
    if (!p_node || p_group.empty()) return;
    auto& list = groups[p_group];
    if (std::find(list.begin(), list.end(), p_node) == list.end()) {
        list.push_back(p_node);
    }
}

void SceneTree::remove_node_from_group(Node* p_node, const String& p_group) {
    if (!p_node || p_group.empty()) return;
    auto it = groups.find(p_group);
    if (it == groups.end()) return;

    auto& list = it->second;
    list.erase(std::remove(list.begin(), list.end(), p_node), list.end());
    if (list.empty()) {
        groups.erase(it);
    }
}

void SceneTree::remove_node_from_all_groups(Node* p_node) {
    if (!p_node || groups.empty()) return;

    for (auto it = groups.begin(); it != groups.end(); ) {
        auto& list = it->second;
        list.erase(std::remove(list.begin(), list.end(), p_node), list.end());
        if (list.empty()) {
            it = groups.erase(it);
        } else {
            ++it;
        }
    }
}

bool SceneTree::is_node_in_group(const Node* p_node, const String& p_group) const {
    if (!p_node || p_group.empty()) return false;
    auto it = groups.find(p_group);
    if (it == groups.end()) return false;
    return std::find(it->second.begin(), it->second.end(), p_node) != it->second.end();
}

std::vector<Node*> SceneTree::get_nodes_in_group(const String& p_group) const {
    auto it = groups.find(p_group);
    return (it != groups.end()) ? it->second : std::vector<Node*>{};
}

void SceneTree::call_group(const String& p_group, const String& p_method, const std::vector<Variant>& p_args) {
    auto it = groups.find(p_group);
    if (it == groups.end() || it->second.empty()) return;

    // Copia local para tolerar inserciones o eliminaciones durante la llamada
    std::vector<Node*> targets = it->second;
    const auto& db = ClassDB::get_singleton();
    for (Node* node : targets) {
        if (node && !is_queued_for_deletion(node)) {
            db.call_method(node, node->get_class_name(), p_method, p_args);
        }
    }
}

/*eliminacion diferida*/

void SceneTree::queue_delete(Object* p_object) {
    if (!p_object) return;

    if (!is_queued_for_deletion(p_object)) {
        deletion_queue.push_back(p_object);
    }
}

bool SceneTree::is_queued_for_deletion(const Object* p_object) const {
    return std::find(deletion_queue.begin(), deletion_queue.end(), p_object) != deletion_queue.end();
}

void SceneTree::flush_deletion_queue() {
    if (deletion_queue.empty()) return;

    std::vector<Object*> to_delete;
    to_delete.swap(deletion_queue);

    for (Object* obj : to_delete) {
        if (!obj) continue;

        if (Node* node = Object::cast_to<Node>(obj)) {
            if (node == root) {
                root = nullptr;
            } else if (node->get_parent()) {
                node->get_parent()->remove_child(node);
            }
        }

        delete obj;
    }
}