// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "core/variant.h"
#include "globals/input/input.h"
#include "globals/input/key_codes.h"
#include <algorithm>
#include <functional>
#include <vector>

class EditorCommands {
public:
    /*estructuras*/

    // Descriptor de un atajo de teclado vinculado a una accion del editor
    struct Command {
        String id;
        Key key = Key::Unknown;
        bool ctrl    = false;
        bool shift   = false;
        bool alt     = false;
        bool enabled = true;
        std::function<void()> action;
    };

    /*registro y gestion*/

    // Registra un comando nuevo o actualiza su combinacion y callback si ya existia
    void register_command(const String& p_id, Key p_key, bool p_ctrl, bool p_shift, bool p_alt, std::function<void()> p_action) {
        for (auto& cmd : commands) {
            if (cmd.id == p_id) {
                cmd.key     = p_key;
                cmd.ctrl    = p_ctrl;
                cmd.shift   = p_shift;
                cmd.alt     = p_alt;
                cmd.enabled = true;
                cmd.action  = std::move(p_action);
                return;
            }
        }
        commands.push_back({ p_id, p_key, p_ctrl, p_shift, p_alt, true, std::move(p_action) });
    }

    void unregister_command(const String& p_id) {
        commands.erase(
            std::remove_if(commands.begin(), commands.end(),
                [&p_id](const Command& p_cmd) { return p_cmd.id == p_id; }),
            commands.end()
        );
    }

    bool has_command(const String& p_id) const {
        for (const auto& cmd : commands) {
            if (cmd.id == p_id) return true;
        }
        return false;
    }

    void set_command_enabled(const String& p_id, bool p_enabled) {
        for (auto& cmd : commands) {
            if (cmd.id == p_id) {
                cmd.enabled = p_enabled;
                return;
            }
        }
    }

    /*ejecucion y sondeo*/

    bool execute(const String& p_id) const {
        for (const auto& cmd : commands) {
            if (cmd.id == p_id && cmd.enabled && cmd.action) {
                cmd.action();
                return true;
            }
        }
        return false;
    }

    // Evalua el estado actual del teclado y dispara el primer comando activo coincidente
    bool poll_shortcuts() const {
        if (commands.empty()) return false;

        bool ctrl  = Input::is_ctrl_pressed();
        bool shift = Input::is_shift_pressed();
        bool alt   = Input::is_alt_pressed();

        for (const auto& cmd : commands) {
            if (!cmd.enabled || cmd.key == Key::Unknown || !cmd.action) continue;
            if (cmd.ctrl == ctrl && cmd.shift == shift && cmd.alt == alt && Input::is_key_just_pressed(cmd.key)) {
                cmd.action();
                return true;
            }
        }
        return false;
    }

    void clear() { commands.clear(); }

private:
    std::vector<Command> commands;
};