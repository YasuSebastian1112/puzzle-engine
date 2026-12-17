// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#pragma once

#include <vector>
#include <string>
#include <functional>

class Object;
class Node;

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
    void change_scene_to_node(Node* p_new_scene);

    /*procesamiento*/
    void iteration(float p_delta);
    void call_deferred(std::function<void()> p_callable);
    void flush_deferred_calls();

    void set_pause(bool p_pause) { paused = p_pause; }
    void toggle_pause() { paused = !paused; }
    bool is_paused() const { return paused; }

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
    bool paused = false;

    std::vector<Object*> deletion_queue;
    std::vector<std::function<void()>> deferred_calls;
};