// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "rendering_global.h"
#include "core/time/engine_time.h"
#include "classes/interface/interface.h"
#include "classes/resources/font_resource.h"
#include "globals/input/input.h"
#include <algorithm>
#include <iostream>

#if defined(_WIN32)
#include "platform/windows/os_windows.h"
#endif

/*ciclo de vida*/

RenderingGlobal& RenderingGlobal::get() {
    static RenderingGlobal instance;
    return instance;
}

RenderingGlobal::~RenderingGlobal() {
    shutdown();
}

bool RenderingGlobal::init() {
    return true;
}

void RenderingGlobal::poll_events() {
    if (!windows.empty() && windows[0]) {
        windows[0]->poll_events();
    }
}

void RenderingGlobal::shutdown() {
    m_running = false;

    // Solicita el cierre de todas las ventanas activas antes de liberar recursos compartidos
    for (auto& win : windows) {
        if (win) {
            win->close();
        }
    }

    // Libera la cache de fuentes mientras el contexto OpenGL sigue vigente
    FontResource::clear_cache();
    windows.clear();
}

/*ventanas*/

std::shared_ptr<Window> RenderingGlobal::create_window(
    const Size2i& p_size,
    const String& p_title,
    const Point2i& p_position,
    Window::Type p_type
) {
    auto new_window = std::make_shared<Window>();

    if (!new_window->initialize(p_title, p_size, p_position, p_type)) {
        std::cerr << "[RenderingGlobal] Error al inicializar ventana: " << p_title.c_str() << std::endl;
        return nullptr;
    }

    windows.push_back(new_window);
    return new_window;
}

void RenderingGlobal::register_window(const std::shared_ptr<Window>& p_window) {
    if (!p_window) return;

    // Registra la ventana en el bucle multi-ventana evitando duplicados
    if (std::find(windows.begin(), windows.end(), p_window) == windows.end()) {
        windows.push_back(p_window);
    }
}

void RenderingGlobal::destroy_window(const std::shared_ptr<Window>& p_window) {
    if (!p_window) return;

    auto it = std::find(windows.begin(), windows.end(), p_window);
    if (it != windows.end()) {
        (*it)->close();
        windows.erase(it);
    }
}

std::shared_ptr<Window> RenderingGlobal::get_primary_window() const {
    return windows.empty() ? nullptr : windows[0];
}

void RenderingGlobal::clear_screen(const Color& p_color) {
    if (auto primary = get_primary_window()) {
        primary->clear(p_color);
    }
}

/*bucle principal*/

void RenderingGlobal::run(GlobalUpdateCallback p_global_update, ClosePolicy p_close_policy) {
    if (windows.empty()) return;

#if defined(_WIN32)
    // Eleva la resolucion del temporizador del sistema para estabilizar el frame pacing
    OSWindows::initialize_system_timer();
    uint32_t startup_warmup_frames = 0;
#endif

    Time::init();
    m_running = true;

    // Buffer reutilizable para iterar ventanas sin realocar memoria en cada frame
    std::vector<std::shared_ptr<Window>> active_windows;

    while (m_running && !windows.empty()) {
        // Prepara el estado de entrada antes de recibir los nuevos eventos del SO
        Input::update();

        // Verifica si todas las ventanas activas usan modo de bajo consumo y estan en reposo
        bool all_low_processor = true;
        bool any_needs_work    = Interface::has_redraw_pending();
        double min_idle_sleep  = 0.5;

        for (const auto& win : windows) {
            if (!win) continue;
            if (!win->is_low_processor_mode()) {
                all_low_processor = false;
                break;
            }
            if (win->needs_redraw() || win->is_dragging() || win->is_resizing()) {
                any_needs_work = true;
            }
            min_idle_sleep = std::min(min_idle_sleep, win->get_idle_sleep_seconds());
        }

        // Duerme el hilo hasta que llegue un evento o expire el tiempo de reposo
        if (all_low_processor && !any_needs_work && windows[0]) {
            windows[0]->wait_events_timeout(min_idle_sleep);
        } else {
            poll_events();
        }

        // Consume la bandera global de UI una sola vez por ciclo y la transfiere a la ventana primaria
        bool ui_requested_redraw = Interface::consume_redraw_pending();
        if (ui_requested_redraw && !windows.empty() && windows[0]) {
            windows[0]->request_redraw();
        }

        // Si todas las ventanas siguen en reposo tras el timeout, omite el frame y vuelve a dormir
        if (all_low_processor) {
            bool woke_with_work = ui_requested_redraw;
            for (const auto& win : windows) {
                if (!win) continue;
                if (win->should_close() || win->needs_redraw() || win->is_dragging() || win->is_resizing()) {
                    woke_with_work = true;
                    break;
                }
            }
            if (!woke_with_work) {
                continue;
            }
        }

        Time::update();
        double delta = Time::get_process_delta();

        // Evalua la politica de cierre antes de purgar ventanas cerradas
        if (p_close_policy == ClosePolicy::WhenPrimaryClosed) {
            if (!windows[0] || windows[0]->should_close()) {
                break;
            }
        } else if (p_close_policy == ClosePolicy::WhenAnyClosed) {
            bool any_closed = std::any_of(windows.begin(), windows.end(),
                [](const std::shared_ptr<Window>& w) { return !w || w->should_close(); });
            if (any_closed) {
                break;
            }
        }

        // Remueve ventanas secundarias que hayan sido cerradas durante el frame
        windows.erase(
            std::remove_if(windows.begin(), windows.end(),
                [](const std::shared_ptr<Window>& w) { return !w || w->should_close(); }),
            windows.end()
        );

        if (windows.empty()) break;

        if (p_global_update) {
            p_global_update(delta);
        }

        active_windows = windows;
        for (auto& win : active_windows) {
            if (win && !win->should_close()) {
                win->process_frame(delta);
            }
        }

#if defined(_WIN32)
        // Purga el working set tras los primeros frames de inicializacion del driver grafico
        if (startup_warmup_frames < 3) {
            startup_warmup_frames++;
            if (startup_warmup_frames == 3) {
                OSWindows::trim_memory();
            }
        }
#endif

        // Limita siempre a los FPS objetivo tras procesar un frame (evita 500+ FPS al mover el mouse)
        Time::delay_to_target_fps();
    }

    shutdown();

#if defined(_WIN32)
    OSWindows::restore_system_timer();
#endif
}