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
#include <functional>
#include <vector>

class EditorCommands {
public:
    /*estructuras*/
    struct Command {
        String id;
        Key key = Key::Unknown;
        bool ctrl  = false;
        bool shift = false;
        bool alt   = false;
        std::function<void()> action;
    };

    /*registro y ejecucion*/
    void register_command(const String& p_id, Key p_key, bool p_ctrl, bool p_shift, bool p_alt, std::function<void()> p_action) {
        for (auto& cmd : commands) {
            if (cmd.id == p_id) {
                cmd.key    = p_key;
                cmd.ctrl   = p_ctrl;
                cmd.shift  = p_shift;
                cmd.alt    = p_alt;
                cmd.action = std::move(p_action);
                return;
            }
        }
        commands.push_back({ p_id, p_key, p_ctrl, p_shift, p_alt, std::move(p_action) });
    }

    bool execute(const String& p_id) const {
        for (const auto& cmd : commands) {
            if (cmd.id == p_id && cmd.action) {
                cmd.action();
                return true;
            }
        }
        return false;
    }

    // Evalua el estado actual del teclado y dispara el primer comando coincidente
    bool poll_shortcuts() const {
        bool ctrl  = Input::is_ctrl_pressed();
        bool shift = Input::is_shift_pressed();
        bool alt   = Input::is_alt_pressed();

        for (const auto& cmd : commands) {
            if (cmd.key == Key::Unknown || !cmd.action) continue;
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