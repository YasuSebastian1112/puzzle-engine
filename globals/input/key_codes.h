// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include <cstdint>

/*teclado*/

// codigos de tecla alineados con el mapeo estandar de glfw
enum class Key : uint16_t {
    Unknown = 0,

    // caracteres imprimibles (ASCII)
    Space = 32,
    Apostrophe = 39,   // '
    Comma = 44,        // ,
    Minus = 45,        // -
    Period = 46,       // .
    Slash = 47,        // /

    Num0 = 48, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,

    Semicolon = 59,    // ;
    Equal = 61,        // =

    A = 65, B, C, D, E, F, G, H, I, J, K, L, M,
    N, O, P, Q, R, S, T, U, V, W, X, Y, Z,

    LeftBracket = 91,  // [
    Backslash = 92,    // \
    RightBracket = 93, // ]
    GraveAccent = 96,  // `

    // teclas no-US (ej. < > en teclados ISO/espanol)
    World1 = 161,
    World2 = 162,

    // control y navegacion
    Escape = 256,
    Enter,
    Tab,
    Backspace,
    Insert,
    Delete,
    Right,
    Left,
    Down,
    Up,
    PageUp,
    PageDown,
    Home,
    End,

    CapsLock = 280,
    ScrollLock,
    NumLock,
    PrintScreen,
    Pause,

    // teclas de funcion
    F1 = 290, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,
    F13, F14, F15, F16, F17, F18, F19, F20, F21, F22, F23, F24, F25,

    // teclado numerico (numpad)
    KP0 = 320, KP1, KP2, KP3, KP4, KP5, KP6, KP7, KP8, KP9,
    KPDecimal = 330,
    KPDivide,
    KPMultiply,
    KPSubtract,
    KPAdd,
    KPEnter,
    KPEqual,

    // modificadores y menu contextual
    ShiftLeft = 340,
    ControlLeft,
    AltLeft,
    SuperLeft,
    ShiftRight,
    ControlRight,
    AltRight,
    SuperRight,
    Menu
};

/*mouse*/

// botones fisicos soportados para dispositivos apuntadores (alineados con GLFW_MOUSE_BUTTON_*)
enum class MouseButton : uint8_t {
    Left = 0,
    Right = 1,
    Middle = 2,
    Button4 = 3,
    Button5 = 4,
    Button6 = 5,
    Button7 = 6,
    Button8 = 7
};