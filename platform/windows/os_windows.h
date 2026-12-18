// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#if defined(_WIN32)
#include <windows.h>
#include <functional>
#include <cstdint>
#include <unordered_map>

class OSWindows {
public:
    /*tipos*/
    using FramePumpCallback = std::function<void()>;

    /*ciclo de vida y temporizador*/
    static void initialize();
    static void cleanup();
    static void initialize_system_timer();
    static void restore_system_timer();
    static void sleep_precise(uint32_t p_ms);

    /*memoria*/
    static void trim_memory();

    /*hooks de ventana*/
    static void install_window_hooks(HWND p_hwnd, FramePumpCallback p_callback);
    static void remove_window_hooks(HWND p_hwnd);
    static void enable_borderless_snap(HWND p_hwnd);

private:
    /*estado interno*/
    struct WindowHookData {
        WNDPROC original_wndproc = nullptr;
        FramePumpCallback frame_callback = nullptr;
        bool initial_trim_done = false;
        bool in_callback = false;
    };

    static constexpr UINT_PTR INITIAL_TRIM_TIMER_ID = 0x505A;
    static constexpr UINT INITIAL_TRIM_DELAY_MS = 250;

    static LRESULT CALLBACK custom_wndproc(HWND p_hwnd, UINT p_msg, WPARAM p_wparam, LPARAM p_lparam);

    static inline std::unordered_map<HWND, WindowHookData> s_hooks;
    static inline int s_timer_ref_count = 0;
};
#endif