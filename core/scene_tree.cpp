// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "core/scene_tree.h"
#include "core/class_db.h"
#include "core/project_settings.h"
#include "classes/object.h"
#include "classes/node.h"
#include "classes/resources/scene.h"
#include "globals/input/input.h"
#include <algorithm>

/*ciclo de vida*/

SceneTree::~SceneTree() {
    shutdown();
}

void SceneTree::shutdown() {
    flush_deferred_calls();
    flush_deletion_queue();

    if (root) {
        Node* old_root = root;
        root = nullptr;
        delete old_root;
    }

    input_listeners.clear();
    active_input_targets.clear();
    active_group_targets.clear();
    groups.clear();
    deferred_calls.clear();
    deletion_queue.clear();
    active_deletion_batch.clear();
    current_scene_path.clear();
    on_scene_changed_cb = nullptr;
    on_quit_cb = nullptr;

    physics_accumulator = 0.0f;
    frame_count = 0;
    elapsed_time = 0.0;
    paused = false;
    processing = true;
    quit_requested = false;
    exit_code = 0;
}

/*escena y raiz*/

void SceneTree::set_root(Node* p_root) {
    if (root == p_root) return;

    if (root) {
        Node* old_root = root;
        root = nullptr;
        delete old_root;
    }

    root = p_root;

    if (root) {
        root->propagate_enter_tree();
        root->propagate_ready();
    }

    if (on_scene_changed_cb) {
        on_scene_changed_cb(root);
    }
}

void SceneTree::change_scene_to_node(Node* p_new_scene) {
    if (!p_new_scene || p_new_scene == root) return;

    // envia la raiz previa a la cola diferida para no invalidar iteraciones en curso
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

    String scene_path = p_scene->get_path();
    if (!scene_path.empty()) {
        instance->set_scene_file_path(scene_path);
    }

    call_deferred([this, instance, scene_path]() {
        current_scene_path = scene_path;
        change_scene_to_node(instance);
    });
    return true;
}

bool SceneTree::change_scene_to_file(const String& p_path) {
    if (p_path.empty()) return false;

    // resuelve rutas virtuales res:// y user:// antes de leer desde disco
    String resolved = ProjectSettings::get().resolve_path(p_path);
    Ref<Scene> scene = Scene::load(resolved);
    if (!scene.is_valid() || !scene->can_instantiate()) return false;

    Node* instance = scene->instantiate();
    if (!instance) return false;

    instance->set_scene_file_path(p_path);

    call_deferred([this, instance, logical_path = p_path]() {
        current_scene_path = logical_path;
        change_scene_to_node(instance);
    });
    return true;
}

bool SceneTree::reload_current_scene() {
    if (current_scene_path.empty()) return false;
    return change_scene_to_file(current_scene_path);
}

/*control de salida del juego*/

void SceneTree::quit(int p_exit_code) {
    quit_requested = true;
    exit_code = p_exit_code;

    if (on_quit_cb) {
        on_quit_cb(exit_code);
    }
}

/*control global de procesos y fisicas*/

void SceneTree::set_physics_ticks_per_second(int p_tps) {
    physics_tps = std::clamp(p_tps, 1, 240);
}

void SceneTree::iteration(float p_delta) {
    frame_count++;
    elapsed_time += static_cast<double>(p_delta);

    // despacha eventos de entrada acumulados antes de ejecutar _process() en el arbol
    Input::dispatch_pending_events();

    if (root) {
        root->propagate_process(p_delta, Node::ProcessMode::Pausable, processing, paused);
    }
    flush_deferred_calls();
    flush_deletion_queue();
}

void SceneTree::physics_iteration(float p_delta) {
    if (!root) return;

    // acumulador de paso fijo acotado para evitar espirales de lag
    float fixed_dt = get_physics_delta();
    physics_accumulator += std::min(p_delta, fixed_dt * 4.0f);

    while (root && physics_accumulator >= fixed_dt) {
        root->propagate_physics_process(fixed_dt, Node::ProcessMode::Pausable, processing, paused);
        physics_accumulator -= fixed_dt;
    }

    flush_deferred_calls();
    flush_deletion_queue();
}

void SceneTree::add_input_listener(Node* p_node) {
    if (!p_node) return;
    if (std::find(input_listeners.begin(), input_listeners.end(), p_node) == input_listeners.end()) {
        input_listeners.push_back(p_node);
    }
}

void SceneTree::remove_input_listener(Node* p_node) {
    if (!p_node) return;

    if (!input_listeners.empty()) {
        auto it = std::find(input_listeners.begin(), input_listeners.end(), p_node);
        if (it != input_listeners.end()) {
            input_listeners.erase(it);
        }
    }

    // invalida el puntero si el nodo se destruye o desuscribe mientras dispatch_input() itera
    for (Node*& target : active_input_targets) {
        if (target == p_node) {
            target = nullptr;
        }
    }
}

void SceneTree::dispatch_input(const Variant& p_event) {
    if (input_listeners.empty()) return;

    // reutiliza el buffer miembro y tolera destrucciones sincronas durante _input()
    active_input_targets = input_listeners;
    for (size_t i = 0; i < active_input_targets.size(); ++i) {
        Node* node = active_input_targets[i];
        if (!node || is_queued_for_deletion(node)) continue;
        if (!node->is_inside_tree() || !node->is_processing_input() || !node->can_process()) continue;
        node->_input(p_event);
    }
    active_input_targets.clear();

    flush_deferred_calls();
    flush_deletion_queue();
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
    if (!p_node) return;

    // limpia cualquier referencia en iteraciones activas o colas de borrado para evitar use-after-free
    for (Node*& target : active_group_targets) {
        if (target == p_node) target = nullptr;
    }
    for (Object*& obj : active_deletion_batch) {
        if (obj == p_node) obj = nullptr;
    }
    if (!deletion_queue.empty()) {
        deletion_queue.erase(std::remove(deletion_queue.begin(), deletion_queue.end(), static_cast<Object*>(p_node)), deletion_queue.end());
    }

    if (groups.empty()) return;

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

bool SceneTree::has_group(const String& p_group) const {
    auto it = groups.find(p_group);
    return it != groups.end() && !it->second.empty();
}

size_t SceneTree::get_node_count_in_group(const String& p_group) const {
    auto it = groups.find(p_group);
    return (it != groups.end()) ? it->second.size() : 0;
}

Node* SceneTree::get_first_node_in_group(const String& p_group) const {
    auto it = groups.find(p_group);
    if (it == groups.end() || it->second.empty()) return nullptr;
    return it->second.front();
}

std::vector<Node*> SceneTree::get_nodes_in_group(const String& p_group) const {
    auto it = groups.find(p_group);
    return (it != groups.end()) ? it->second : std::vector<Node*>{};
}

void SceneTree::call_group(const String& p_group, const String& p_method, const std::vector<Variant>& p_args) {
    auto it = groups.find(p_group);
    if (it == groups.end() || it->second.empty()) return;

    // tolera inserciones o destrucciones sincronas durante la llamada al grupo
    active_group_targets = it->second;
    const auto& db = ClassDB::get_singleton();
    for (size_t i = 0; i < active_group_targets.size(); ++i) {
        Node* node = active_group_targets[i];
        if (node && !is_queued_for_deletion(node)) {
            db.call_method(node, node->get_class_name(), p_method, p_args);
        }
    }
    active_group_targets.clear();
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

    active_deletion_batch.clear();
    active_deletion_batch.swap(deletion_queue);

    for (size_t i = 0; i < active_deletion_batch.size(); ++i) {
        Object* obj = active_deletion_batch[i];
        if (!obj) continue;

        active_deletion_batch[i] = nullptr;

        if (Node* node = Object::cast_to<Node>(obj)) {
            if (node == root) {
                root = nullptr;
            } else if (node->get_parent()) {
                node->get_parent()->remove_child(node);
            }
        }

        delete obj;
    }

    active_deletion_batch.clear();
}