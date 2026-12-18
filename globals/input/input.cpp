// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#include "input.h"
#include <GLFW/glfw3.h>

/*estado interno*/

std::array<bool, Input::KEY_COUNT> Input::current_keys = { false };
std::array<bool, Input::KEY_COUNT> Input::previous_keys = { false };

std::array<bool, Input::MOUSE_BUTTON_COUNT> Input::current_mouse_buttons = { false };
std::array<bool, Input::MOUSE_BUTTON_COUNT> Input::previous_mouse_buttons = { false };
std::array<Vector2, Input::MOUSE_BUTTON_COUNT> Input::mouse_press_positions = {};

Vector2 Input::mouse_position = Vector2(0.0f, 0.0f);
Vector2 Input::previous_mouse_position = Vector2(0.0f, 0.0f);
Vector2 Input::mouse_scroll_offset = Vector2(0.0f, 0.0f);

std::string Input::text_input_buffer;

void* Input::processing_window = nullptr;
void* Input::hovered_window = nullptr;
void* Input::focused_window = nullptr;
std::string Input::empty_text_buffer;

/*ciclo de actualizacion*/

void Input::update() {
    // Copia el estado actual al frame previo y limpia acumuladores por frame
    previous_keys = current_keys;
    previous_mouse_buttons = current_mouse_buttons;
    previous_mouse_position = mouse_position;
    mouse_scroll_offset = Vector2(0.0f, 0.0f);
    text_input_buffer.clear();
}

/*teclado*/

bool Input::is_key_pressed(Key p_key) {
    // Descarta lecturas de teclado si la ventana en proceso no posee el foco activo
    if (processing_window && focused_window && processing_window != focused_window) return false;

    uint16_t idx = static_cast<uint16_t>(p_key);
    return (idx < KEY_COUNT) ? current_keys[idx] : false;
}

bool Input::is_key_just_pressed(Key p_key) {
    if (processing_window && focused_window && processing_window != focused_window) return false;

    uint16_t idx = static_cast<uint16_t>(p_key);
    return (idx < KEY_COUNT) ? (current_keys[idx] && !previous_keys[idx]) : false;
}

bool Input::is_key_just_released(Key p_key) {
    if (processing_window && focused_window && processing_window != focused_window) return false;

    uint16_t idx = static_cast<uint16_t>(p_key);
    return (idx < KEY_COUNT) ? (!current_keys[idx] && previous_keys[idx]) : false;
}

bool Input::is_shift_pressed() {
    return is_key_pressed(Key::ShiftLeft) || is_key_pressed(Key::ShiftRight);
}

bool Input::is_ctrl_pressed() {
    return is_key_pressed(Key::ControlLeft) || is_key_pressed(Key::ControlRight);
}

bool Input::is_alt_pressed() {
    return is_key_pressed(Key::AltLeft) || is_key_pressed(Key::AltRight);
}

/*acciones*/

bool Input::_modifiers_match(const ActionBinding& p_binding) {
    return (is_shift_pressed() == p_binding.shift) &&
           (is_ctrl_pressed()  == p_binding.ctrl)  &&
           (is_alt_pressed()   == p_binding.alt);
}

bool Input::_check_action(const std::string& p_action, bool (*p_key_fn)(Key), bool (*p_mouse_fn)(MouseButton)) {
    const auto* bindings = InputMap::get_action_bindings(p_action);
    if (!bindings) return false;

    for (const auto& b : *bindings) {
        // Descarta el enlace si los modificadores activos no coinciden
        if (!_modifiers_match(b)) continue;

        // Evalua el estado mediante el predicado correspondiente al dispositivo
        if (b.type == ActionBinding::Type::Key && p_key_fn(b.key)) return true;
        if (b.type == ActionBinding::Type::MouseButton && p_mouse_fn(b.mouse_button)) return true;
    }
    return false;
}

bool Input::is_action_pressed(const std::string& p_action) {
    return _check_action(p_action, &Input::is_key_pressed, &Input::is_mouse_button_pressed);
}

bool Input::is_action_just_pressed(const std::string& p_action) {
    return _check_action(p_action, &Input::is_key_just_pressed, &Input::is_mouse_button_just_pressed);
}

bool Input::is_action_just_released(const std::string& p_action) {
    return _check_action(p_action, &Input::is_key_just_released, &Input::is_mouse_button_just_released);
}

/*mouse*/

bool Input::is_mouse_button_pressed(MouseButton p_button) {
    // Bloquea lecturas de mouse cuando el puntero pertenece a otra ventana
    if (processing_window && processing_window != hovered_window) return false;

    uint8_t idx = static_cast<uint8_t>(p_button);
    return (idx < MOUSE_BUTTON_COUNT) ? current_mouse_buttons[idx] : false;
}

bool Input::is_mouse_button_just_pressed(MouseButton p_button) {
    if (processing_window && processing_window != hovered_window) return false;

    uint8_t idx = static_cast<uint8_t>(p_button);
    return (idx < MOUSE_BUTTON_COUNT) ? (current_mouse_buttons[idx] && !previous_mouse_buttons[idx]) : false;
}

bool Input::is_mouse_button_just_released(MouseButton p_button) {
    if (processing_window && processing_window != hovered_window) return false;

    uint8_t idx = static_cast<uint8_t>(p_button);
    return (idx < MOUSE_BUTTON_COUNT) ? (!current_mouse_buttons[idx] && previous_mouse_buttons[idx]) : false;
}

Vector2 Input::get_mouse_position() {
    // Devuelve una coordenada fuera del viewport si la ventana no contiene el cursor
    if (processing_window && processing_window != hovered_window) {
        return Vector2(-100000.0f, -100000.0f);
    }
    return mouse_position;
}

Vector2 Input::get_mouse_delta() {
    if (processing_window && processing_window != hovered_window) {
        return Vector2(0.0f, 0.0f);
    }
    return mouse_position - previous_mouse_position;
}

Vector2 Input::get_mouse_direction() {
    Vector2 delta = get_mouse_delta();
    if (delta.length_squared() <= 0.00001f) {
        return Vector2(0.0f, 0.0f);
    }
    return delta.normalized();
}

Vector2 Input::get_mouse_scroll() {
    if (processing_window && processing_window != hovered_window) {
        return Vector2(0.0f, 0.0f);
    }
    return mouse_scroll_offset;
}

bool Input::is_mouse_dragging(MouseButton p_button) {
    if (processing_window && processing_window != hovered_window) return false;

    uint8_t idx = static_cast<uint8_t>(p_button);
    // Verifica rango valido y que el boton siga presionado antes de medir distancia
    if (idx >= MOUSE_BUTTON_COUNT || !current_mouse_buttons[idx]) return false;

    float dist_sq = (mouse_position - mouse_press_positions[idx]).length_squared();
    return dist_sq >= (DRAG_THRESHOLD * DRAG_THRESHOLD);
}

Vector2 Input::get_mouse_drag_origin(MouseButton p_button) {
    uint8_t idx = static_cast<uint8_t>(p_button);
    return (idx < MOUSE_BUTTON_COUNT) ? mouse_press_positions[idx] : Vector2(0.0f, 0.0f);
}

Vector2 Input::get_mouse_drag_delta(MouseButton p_button) {
    if (!is_mouse_dragging(p_button)) return Vector2(0.0f, 0.0f);
    uint8_t idx = static_cast<uint8_t>(p_button);
    return mouse_position - mouse_press_positions[idx];
}

/*texto*/

const std::string& Input::get_text_input() {
    // Evita entregar caracteres tecleados a ventanas que no tienen el foco activo
    if (processing_window && focused_window && processing_window != focused_window) {
        return empty_text_buffer;
    }
    return text_input_buffer;
}

void Input::clear_text_input() {
    text_input_buffer.clear();
}

void Input::set_clipboard_text(const std::string& p_text) {
    GLFWwindow* win = static_cast<GLFWwindow*>(focused_window ? focused_window : processing_window);
    if (win) {
        glfwSetClipboardString(win, p_text.c_str());
    }
}

std::string Input::get_clipboard_text() {
    GLFWwindow* win = static_cast<GLFWwindow*>(focused_window ? focused_window : processing_window);
    if (!win) return "";
    const char* clip = glfwGetClipboardString(win);
    return clip ? std::string(clip) : "";
}

/*eventos de plataforma*/

void Input::on_key_event(int p_key, int p_action) {
    if (p_key < 0 || static_cast<size_t>(p_key) >= KEY_COUNT) return;

    // 1 corresponde a presionado y 0 a liberado segun convencion de GLFW
    if (p_action == 1) {
        current_keys[p_key] = true;
    } else if (p_action == 0) {
        current_keys[p_key] = false;
    }
}

void Input::on_mouse_button_event(int p_button, int p_action) {
    if (p_button < 0 || static_cast<size_t>(p_button) >= MOUSE_BUTTON_COUNT) return;

    // Registra origen del clic al presionar y limpia estado al liberar
    if (p_action == 1) {
        current_mouse_buttons[p_button] = true;
        mouse_press_positions[p_button] = mouse_position;
    } else if (p_action == 0) {
        current_mouse_buttons[p_button] = false;
    }
}

void Input::on_mouse_moved_event(double p_xpos, double p_ypos) {
    mouse_position = Vector2(static_cast<float>(p_xpos), static_cast<float>(p_ypos));
}

void Input::on_mouse_scrolled_event(double p_xoffset, double p_yoffset) {
    // Acumula multiples eventos de rueda recibidos dentro del mismo frame
    mouse_scroll_offset.x += static_cast<float>(p_xoffset);
    mouse_scroll_offset.y += static_cast<float>(p_yoffset);
}

void Input::on_char_event(uint32_t p_codepoint) {
    // Descarta caracteres de control no imprimibles
    if (p_codepoint < 32 || p_codepoint == 127) return;

    // Codifica el codepoint Unicode a secuencia UTF-8 de 1 a 4 bytes
    if (p_codepoint < 0x80) {
        text_input_buffer += static_cast<char>(p_codepoint);
    } else if (p_codepoint < 0x800) {
        text_input_buffer += static_cast<char>(0xC0 | (p_codepoint >> 6));
        text_input_buffer += static_cast<char>(0x80 | (p_codepoint & 0x3F));
    } else if (p_codepoint < 0x10000) {
        text_input_buffer += static_cast<char>(0xE0 | (p_codepoint >> 12));
        text_input_buffer += static_cast<char>(0x80 | ((p_codepoint >> 6) & 0x3F));
        text_input_buffer += static_cast<char>(0x80 | (p_codepoint & 0x3F));
    } else if (p_codepoint <= 0x10FFFF) {
        text_input_buffer += static_cast<char>(0xF0 | (p_codepoint >> 18));
        text_input_buffer += static_cast<char>(0x80 | ((p_codepoint >> 12) & 0x3F));
        text_input_buffer += static_cast<char>(0x80 | ((p_codepoint >> 6) & 0x3F));
        text_input_buffer += static_cast<char>(0x80 | (p_codepoint & 0x3F));
    }
}

void Input::set_processing_window(void* p_window) {
    processing_window = p_window;
}

void Input::on_window_hovered(void* p_window, bool p_entered) {
    // Registra la ventana bajo el puntero o limpia el estado al abandonarla
    if (p_entered) {
        hovered_window = p_window;
    } else if (hovered_window == p_window) {
        hovered_window = nullptr;
    }
}

void Input::on_window_focused(void* p_window, bool p_focused) {
    // Actualiza la ventana propietaria del foco de teclado
    if (p_focused) {
        focused_window = p_window;
    } else if (focused_window == p_window) {
        focused_window = nullptr;
    }
}