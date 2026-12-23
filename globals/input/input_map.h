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

/*estructuras*/

// Enlace individual entre una accion logica y un evento de teclado o mouse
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

    // Compara tipo, codigo de entrada y estado de modificadores para evitar duplicados
    bool operator==(const ActionBinding& p_other) const {
        if (type != p_other.type || shift != p_other.shift || ctrl != p_other.ctrl || alt != p_other.alt) {
            return false;
        }
        return (type == Type::Key) ? (key == p_other.key) : (mouse_button == p_other.mouse_button);
    }
};

class InputMap {
public:
    /*gestion de acciones*/
    static void load_default_actions();
    static void reset_to_defaults();

    static void add_action(const std::string& p_action);
    static void erase_action(const std::string& p_action);
    static bool has_action(const std::string& p_action);

    static void action_add_key(const std::string& p_action, Key p_key, bool p_shift = false, bool p_ctrl = false, bool p_alt = false);
    static void action_add_mouse_button(const std::string& p_action, MouseButton p_button, bool p_shift = false, bool p_ctrl = false, bool p_alt = false);
    static void action_erase_key(const std::string& p_action, Key p_key, bool p_shift = false, bool p_ctrl = false, bool p_alt = false);
    static void action_erase_mouse_button(const std::string& p_action, MouseButton p_button, bool p_shift = false, bool p_ctrl = false, bool p_alt = false);
    static void action_erase_events(const std::string& p_action);

    /*consultas*/
    static const std::vector<ActionBinding>* get_action_bindings(const std::string& p_action);
    static std::vector<std::string> get_actions();

private:
    /*estado interno*/
    static std::unordered_map<std::string, std::vector<ActionBinding>> actions;
    static bool defaults_loaded;

    static void _ensure_defaults();
    static void _add_binding(const std::string& p_action, const ActionBinding& p_binding);
    static void _erase_binding(const std::string& p_action, const ActionBinding& p_binding);
};