// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#pragma once

#include "key_codes.h"
#include <string>
#include <vector>
#include <unordered_map>

struct ActionBinding {
    enum class Type : uint8_t {
        Key,
        MouseButton
    };

    Type type = Type::Key;
    Key key = Key::Unknown;
    MouseButton mouse_button = MouseButton::Left;

    bool shift = false;
    bool ctrl = false;
    bool alt = false;

    static ActionBinding from_key(Key p_key, bool p_shift = false, bool p_ctrl = false, bool p_alt = false) {
        ActionBinding b;
        b.type = Type::Key;
        b.key = p_key;
        b.shift = p_shift;
        b.ctrl = p_ctrl;
        b.alt = p_alt;
        return b;
    }

    static ActionBinding from_mouse(MouseButton p_button, bool p_shift = false, bool p_ctrl = false, bool p_alt = false) {
        ActionBinding b;
        b.type = Type::MouseButton;
        b.mouse_button = p_button;
        b.shift = p_shift;
        b.ctrl = p_ctrl;
        b.alt = p_alt;
        return b;
    }
};

class InputMap {
public:
    static void load_default_actions();

    static void add_action(const std::string& p_action);
    static void erase_action(const std::string& p_action);
    static bool has_action(const std::string& p_action);

    static void action_add_key(const std::string& p_action, Key p_key, bool p_shift = false, bool p_ctrl = false, bool p_alt = false);
    static void action_add_mouse_button(const std::string& p_action, MouseButton p_button, bool p_shift = false, bool p_ctrl = false, bool p_alt = false);
    static void action_erase_events(const std::string& p_action);

    static const std::vector<ActionBinding>* get_action_bindings(const std::string& p_action);
    static std::vector<std::string> get_actions();

private:
    static std::unordered_map<std::string, std::vector<ActionBinding>> actions;
    static bool defaults_loaded;

    static void _ensure_defaults();
};