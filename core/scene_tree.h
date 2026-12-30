// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <vector>
#include "core/variant.h"
#include "classes/ref_counted.h"

class Object;
class Node;
class Scene;

class SceneTree {
public:
    /*ciclo de vida*/
    static SceneTree& get() {
        static SceneTree instance;
        return instance;
    }

    void shutdown();

    /*escena y raiz*/
    void set_root(Node* p_root);
    Node* get_root() const { return root; }
    Node* get_current_scene() const { return root; }
    const String& get_current_scene_path() const { return current_scene_path; }

    void change_scene_to_node(Node* p_new_scene);
    bool change_scene_to_packed(const Ref<Scene>& p_scene);
    bool change_scene_to_file(const String& p_path);
    bool reload_current_scene();

    // notifica al editor, cli o sistemas externos cuando cambia la escena activa
    void set_on_scene_changed(std::function<void(Node*)> p_cb) { on_scene_changed_cb = std::move(p_cb); }

    /*control de salida del juego*/
    void quit(int p_exit_code = 0);
    bool is_quit_requested() const { return quit_requested; }
    int get_exit_code() const      { return exit_code; }
    void set_on_quit_callback(std::function<void(int)> p_cb) { on_quit_cb = std::move(p_cb); }

    /*control global de procesos y pausa*/
    void set_process(bool p_enabled) { processing = p_enabled; }
    bool is_processing() const       { return processing; }

    void set_pause(bool p_pause)     { paused = p_pause; }
    void toggle_pause()              { paused = !paused; }
    bool is_paused() const           { return paused; }

    void set_physics_ticks_per_second(int p_tps);
    int get_physics_ticks_per_second() const { return physics_tps; }
    float get_physics_delta() const          { return 1.0f / static_cast<float>(physics_tps); }

    uint64_t get_frame_count() const { return frame_count; }
    double get_elapsed_time() const  { return elapsed_time; }

    /*bucles y despacho de eventos*/
    void iteration(float p_delta);
    void physics_iteration(float p_delta);
    void dispatch_input(const Variant& p_event);

    /*suscripcion directa de nodos que procesan entrada*/
    void add_input_listener(Node* p_node);
    void remove_input_listener(Node* p_node);

    /*llamadas diferidas seguras*/
    void call_deferred(std::function<void()> p_callable);
    void call_deferred(Object* p_target, const String& p_method, const std::vector<Variant>& p_args = {});
    void flush_deferred_calls();

    /*grupos de nodos*/
    void add_node_to_group(Node* p_node, const String& p_group);
    void remove_node_from_group(Node* p_node, const String& p_group);
    void remove_node_from_all_groups(Node* p_node);
    bool is_node_in_group(const Node* p_node, const String& p_group) const;
    bool has_group(const String& p_group) const;
    size_t get_node_count_in_group(const String& p_group) const;
    Node* get_first_node_in_group(const String& p_group) const;
    std::vector<Node*> get_nodes_in_group(const String& p_group) const;
    void call_group(const String& p_group, const String& p_method, const std::vector<Variant>& p_args = {});

    /*eliminacion diferida*/
    void queue_delete(Object* p_object);
    bool is_queued_for_deletion(const Object* p_object) const;
    void flush_deletion_queue();

private:
    /*estado interno*/
    SceneTree() = default;
    ~SceneTree();

    SceneTree(const SceneTree&) = delete;
    SceneTree& operator=(const SceneTree&) = delete;

    Node* root = nullptr;
    String current_scene_path;

    int physics_tps = 60;
    float physics_accumulator = 0.0f;
    uint64_t frame_count = 0;
    double elapsed_time = 0.0;

    bool processing = true;
    bool paused = false;
    bool quit_requested = false;
    int exit_code = 0;

    std::function<void(Node*)> on_scene_changed_cb;
    std::function<void(int)> on_quit_cb;

    std::vector<Node*> input_listeners;
    std::vector<Node*> active_input_targets;
    std::vector<Node*> active_group_targets;
    std::vector<Object*> deletion_queue;
    std::vector<Object*> active_deletion_batch;
    std::vector<std::function<void()>> deferred_calls;
    std::unordered_map<String, std::vector<Node*>> groups;
};