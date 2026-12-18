// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#pragma once

#include "key_codes.h"
#include "input_map.h"
#include "globals/rendering_global/window.h"
#include "core/mathematics/math_2d.h"
#include <array>
#include <string>

class Input {
public:
    /*constantes*/
    static constexpr size_t KEY_COUNT = 512;
    static constexpr size_t MOUSE_BUTTON_COUNT = 8;

    /*ciclo de actualizacion*/
    static void update();

    /*teclado*/
    static bool is_key_pressed(Key p_key);
    static bool is_key_just_pressed(Key p_key);
    static bool is_key_just_released(Key p_key);

    static bool is_shift_pressed();
    static bool is_ctrl_pressed();
    static bool is_alt_pressed();

    /*acciones*/
    static bool is_action_pressed(const std::string& p_action);
    static bool is_action_just_pressed(const std::string& p_action);
    static bool is_action_just_released(const std::string& p_action);

    /*mouse*/
    static bool is_mouse_button_pressed(MouseButton p_button);
    static bool is_mouse_button_just_pressed(MouseButton p_button);
    static bool is_mouse_button_just_released(MouseButton p_button);

    static Vector2 get_mouse_position();
    static Vector2 get_mouse_delta();
    static Vector2 get_mouse_direction();
    static Vector2 get_mouse_scroll();

    static bool is_mouse_dragging(MouseButton p_button = MouseButton::Left);
    static Vector2 get_mouse_drag_origin(MouseButton p_button = MouseButton::Left);
    static Vector2 get_mouse_drag_delta(MouseButton p_button = MouseButton::Left);

    /*texto*/
    static const std::string& get_text_input();
    static void clear_text_input();
    static void set_clipboard_text(const std::string& p_text);
    static std::string get_clipboard_text();

    /*eventos de plataforma*/
    static void on_key_event(int p_key, int p_action);
    static void on_mouse_button_event(int p_button, int p_action);
    static void on_mouse_moved_event(double p_xpos, double p_ypos);
    static void on_mouse_scrolled_event(double p_xoffset, double p_yoffset);
    static void on_char_event(uint32_t p_codepoint);
    static void set_processing_window(void* p_window);
    static void on_window_hovered(void* p_window, bool p_entered);
    static void on_window_focused(void* p_window, bool p_focused);

private:
    /*estado interno*/
    static std::array<bool, KEY_COUNT> current_keys;
    static std::array<bool, KEY_COUNT> previous_keys;

    static std::array<bool, MOUSE_BUTTON_COUNT> current_mouse_buttons;
    static std::array<bool, MOUSE_BUTTON_COUNT> previous_mouse_buttons;
    static std::array<Vector2, MOUSE_BUTTON_COUNT> mouse_press_positions;

    static Vector2 mouse_position;
    static Vector2 previous_mouse_position;
    static Vector2 mouse_scroll_offset;

    static std::string text_input_buffer;
    static void* processing_window;
    static void* hovered_window;
    static void* focused_window;
    static std::string empty_text_buffer;

    static constexpr float DRAG_THRESHOLD = 3.0f;

    static bool _modifiers_match(const ActionBinding& p_binding);
    static bool _check_action(const std::string& p_action, bool (*p_key_fn)(Key), bool (*p_mouse_fn)(MouseButton));
};