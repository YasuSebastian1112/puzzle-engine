// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "window.h"
#include "core/variant.h"
#include <functional>
#include <memory>
#include <vector>

class RenderingGlobal {
public:
    /*tipos y enums*/

    // politicas de cierre para el bucle principal multi-ventana
    enum class ClosePolicy {
        WhenAllClosed,
        WhenPrimaryClosed,
        WhenAnyClosed
    };

    using GlobalUpdateCallback = std::function<void(double delta)>;

    /*ciclo de vida*/
    static RenderingGlobal& get();

    bool init();
    void poll_events();
    void shutdown();
    void request_wakeup();
    /*bucle principal*/
    void run(GlobalUpdateCallback p_global_update = nullptr,
             ClosePolicy p_close_policy = ClosePolicy::WhenPrimaryClosed);
    void stop() { m_running = false; }

    /*ventanas*/
    std::shared_ptr<Window> create_window(
        const Size2i& p_size,
        const String& p_title,
        const Point2i& p_position = Point2i(100, 100),
        Window::Type p_type = Window::Type::Game
    );

    void register_window(const std::shared_ptr<Window>& p_window);
    void destroy_window(const std::shared_ptr<Window>& p_window);

    std::shared_ptr<Window> get_primary_window() const;
    const std::vector<std::shared_ptr<Window>>& get_windows() const { return windows; }
    bool has_active_windows() const { return !windows.empty(); }

    void clear_screen(const Color& p_color);

private:
    /*estado interno*/
    RenderingGlobal() = default;
    ~RenderingGlobal();

    RenderingGlobal(const RenderingGlobal&) = delete;
    RenderingGlobal& operator=(const RenderingGlobal&) = delete;

    bool _step_frame(const GlobalUpdateCallback& p_global_update, ClosePolicy p_close_policy);

#if defined(__EMSCRIPTEN__)
    static void _emscripten_main_loop(void* p_arg);
    GlobalUpdateCallback web_update_cb = nullptr;
    ClosePolicy web_close_policy = ClosePolicy::WhenPrimaryClosed;
#endif

    std::vector<std::shared_ptr<Window>> windows;
    std::vector<std::shared_ptr<Window>> active_windows_scratch;
    std::atomic<bool> m_wake_requested{false};
    bool m_running = false;
};