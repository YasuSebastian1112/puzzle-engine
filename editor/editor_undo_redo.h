// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "core/variant.h"
#include <functional>
#include <vector>

class EditorUndoRedo {
public:
    /*estructuras*/

    // representa una accion reversible dentro del historial de una escena
    struct Action {
        String name;
        std::function<void()> do_cb;
        std::function<void()> undo_cb;
    };

    /*registro y ejecucion*/

    // registra una accion, descarta la rama futura si se habia deshecho y opcionalmente la ejecuta
    void commit_action(
        const String& p_name,
        std::function<void()> p_do,
        std::function<void()> p_undo,
        bool p_execute_now = true
    ) {
        if (executing) return;

        // si estamos en medio del historial, limpia las acciones futuras (rama redo)
        if (current_index + 1 < static_cast<int>(actions.size())) {
            actions.resize(static_cast<size_t>(current_index + 1));
        }

        actions.push_back({ p_name, std::move(p_do), std::move(p_undo) });
        current_index = static_cast<int>(actions.size()) - 1;

        // limita el tamano maximo del historial para mantener bajo consumo de memoria
        if (actions.size() > max_actions) {
            size_t excess = actions.size() - max_actions;
            actions.erase(actions.begin(), actions.begin() + static_cast<ptrdiff_t>(excess));
            current_index = std::max(-1, current_index - static_cast<int>(excess));
        }

        if (p_execute_now && actions.back().do_cb) {
            executing = true;
            actions.back().do_cb();
            executing = false;
        }

        _notify_changed();
    }

    bool can_undo() const { return current_index >= 0; }
    bool can_redo() const { return current_index + 1 < static_cast<int>(actions.size()); }
    bool is_executing() const { return executing; }

    bool undo() {
        if (!can_undo() || executing) return false;
        executing = true;
        if (actions[static_cast<size_t>(current_index)].undo_cb) {
            actions[static_cast<size_t>(current_index)].undo_cb();
        }
        current_index--;
        executing = false;
        _notify_changed();
        return true;
    }

    bool redo() {
        if (!can_redo() || executing) return false;
        executing = true;
        current_index++;
        if (actions[static_cast<size_t>(current_index)].do_cb) {
            actions[static_cast<size_t>(current_index)].do_cb();
        }
        executing = false;
        _notify_changed();
        return true;
    }

    // salta directamente a un indice del historial (-1 = estado inicial)
    void jump_to(int p_target_index) {
        if (executing) return;
        int clamped = std::max(-1, std::min(p_target_index, static_cast<int>(actions.size()) - 1));
        if (clamped == current_index) return;

        executing = true;
        while (current_index > clamped) {
            if (actions[static_cast<size_t>(current_index)].undo_cb) {
                actions[static_cast<size_t>(current_index)].undo_cb();
            }
            current_index--;
        }
        while (current_index < clamped) {
            current_index++;
            if (actions[static_cast<size_t>(current_index)].do_cb) {
                actions[static_cast<size_t>(current_index)].do_cb();
            }
        }
        executing = false;
        _notify_changed();
    }

    void clear() {
        if (actions.empty() && current_index == -1) return;
        actions.clear();
        current_index = -1;
        _notify_changed();
    }

    /*consultas y callbacks*/
    const std::vector<Action>& get_actions() const { return actions; }
    int get_current_index() const { return current_index; }
    void set_max_actions(size_t p_max) { max_actions = std::max<size_t>(10, p_max); }
    void set_on_history_changed(std::function<void()> p_cb) { on_history_changed_cb = std::move(p_cb); }

private:
    std::vector<Action> actions;
    int current_index = -1;
    size_t max_actions = 200;
    bool executing = false;
    std::function<void()> on_history_changed_cb;

    void _notify_changed() {
        if (on_history_changed_cb) on_history_changed_cb();
    }
};