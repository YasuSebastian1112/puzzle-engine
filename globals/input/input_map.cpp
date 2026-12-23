// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#include "input_map.h"
#include <algorithm>

/*estado interno*/

std::unordered_map<std::string, std::vector<ActionBinding>> InputMap::actions;
bool InputMap::defaults_loaded = false;

void InputMap::_ensure_defaults() {
    if (!defaults_loaded) {
        load_default_actions();
    }
}

void InputMap::_add_binding(const std::string& p_action, const ActionBinding& p_binding) {
    _ensure_defaults();
    auto& list = actions[p_action];

    // Inserta el enlace solo si no existe una combinacion identica registrada
    if (std::find(list.begin(), list.end(), p_binding) == list.end()) {
        list.push_back(p_binding);
    }
}

void InputMap::_erase_binding(const std::string& p_action, const ActionBinding& p_binding) {
    _ensure_defaults();
    auto it = actions.find(p_action);
    if (it == actions.end()) return;

    auto& list = it->second;
    list.erase(std::remove(list.begin(), list.end(), p_binding), list.end());
}

/*gestion de acciones*/

void InputMap::load_default_actions() {
    if (defaults_loaded) return;
    defaults_loaded = true;

    // Reserva cubetas iniciales para evitar rehash durante el registro base
    actions.reserve(24);

    action_add_key("ui_accept", Key::Enter);
    action_add_key("ui_accept", Key::Space);
    action_add_key("ui_select", Key::Space);
    action_add_key("ui_cancel", Key::Escape);

    action_add_key("ui_focus_next", Key::Tab, false, false, false);
    action_add_key("ui_focus_prev", Key::Tab, true, false, false);

    action_add_key("ui_left", Key::Left);
    action_add_key("ui_right", Key::Right);
    action_add_key("ui_up", Key::Up);
    action_add_key("ui_down", Key::Down);

    action_add_key("ui_page_up", Key::PageUp);
    action_add_key("ui_page_down", Key::PageDown);
    action_add_key("ui_home", Key::Home);
    action_add_key("ui_end", Key::End);

    action_add_key("ui_text_backspace", Key::Backspace);
    action_add_key("ui_text_delete", Key::Delete);
    action_add_key("ui_cut", Key::X, false, true, false);
    action_add_key("ui_copy", Key::C, false, true, false);
    action_add_key("ui_paste", Key::V, false, true, false);
    action_add_key("ui_undo", Key::Z, false, true, false);
    action_add_key("ui_redo", Key::Y, false, true, false);
    action_add_key("ui_redo", Key::Z, true, true, false);
    action_add_key("ui_select_all", Key::A, false, true, false);

    action_add_mouse_button("ui_click", MouseButton::Left);
    action_add_mouse_button("ui_context_menu", MouseButton::Right);
    action_add_key("ui_context_menu", Key::Menu);
}

void InputMap::reset_to_defaults() {
    actions.clear();
    defaults_loaded = false;
    load_default_actions();
}

void InputMap::add_action(const std::string& p_action) {
    _ensure_defaults();
    actions[p_action];
}

void InputMap::erase_action(const std::string& p_action) {
    _ensure_defaults();
    actions.erase(p_action);
}

bool InputMap::has_action(const std::string& p_action) {
    _ensure_defaults();
    return actions.find(p_action) != actions.end();
}

void InputMap::action_add_key(const std::string& p_action, Key p_key, bool p_shift, bool p_ctrl, bool p_alt) {
    _add_binding(p_action, ActionBinding::from_key(p_key, p_shift, p_ctrl, p_alt));
}

void InputMap::action_add_mouse_button(const std::string& p_action, MouseButton p_button, bool p_shift, bool p_ctrl, bool p_alt) {
    _add_binding(p_action, ActionBinding::from_mouse(p_button, p_shift, p_ctrl, p_alt));
}

void InputMap::action_erase_key(const std::string& p_action, Key p_key, bool p_shift, bool p_ctrl, bool p_alt) {
    _erase_binding(p_action, ActionBinding::from_key(p_key, p_shift, p_ctrl, p_alt));
}

void InputMap::action_erase_mouse_button(const std::string& p_action, MouseButton p_button, bool p_shift, bool p_ctrl, bool p_alt) {
    _erase_binding(p_action, ActionBinding::from_mouse(p_button, p_shift, p_ctrl, p_alt));
}

void InputMap::action_erase_events(const std::string& p_action) {
    _ensure_defaults();
    auto it = actions.find(p_action);
    if (it != actions.end()) {
        it->second.clear();
    }
}

/*consultas*/

const std::vector<ActionBinding>* InputMap::get_action_bindings(const std::string& p_action) {
    _ensure_defaults();
    auto it = actions.find(p_action);
    return (it != actions.end()) ? &it->second : nullptr;
}

std::vector<std::string> InputMap::get_actions() {
    _ensure_defaults();
    std::vector<std::string> list;
    list.reserve(actions.size());
    for (const auto& pair : actions) {
        list.push_back(pair.first);
    }
    return list;
}