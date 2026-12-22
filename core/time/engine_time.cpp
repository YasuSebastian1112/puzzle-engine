// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#include "core/time/engine_time.h"
#include <thread>

/*ciclo de vida*/

void Time::init() {
    start_time = Clock::now();
    prev_time = start_time;
    frame_start_time = start_time;
    delta = 0.0f;
    time_scale = 1.0f;
    total_time = 0.0;
    frame_count = 0;
    current_fps = 0;
    fps_counter = 0;
    fps_timer = 0.0;
}

void Time::update() {
    auto current_time = Clock::now();
    double raw_delta = std::chrono::duration<double>(current_time - prev_time).count();
    prev_time = current_time;
    frame_start_time = current_time;

    delta = static_cast<float>(raw_delta);

    // Acota el delta para evitar inestabilidad fisica tras pausas o congelamientos
    if (delta > max_delta) {
        delta = max_delta;
    }

    total_time = std::chrono::duration<double>(current_time - start_time).count();
    frame_count++;

    // Acumula el tiempo real sin acotar para calcular la tasa de fotogramas por segundo
    fps_counter++;
    fps_timer += raw_delta;
    if (fps_timer >= 1.0) {
        current_fps = fps_counter;
        fps_counter = 0;
        fps_timer = (fps_timer >= 2.0) ? 0.0 : (fps_timer - 1.0);
    }
}

/*tiempo y delta*/

uint64_t Time::get_ticks_msec() {
    auto now = Clock::now();
    return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::milliseconds>(now - start_time).count());
}

uint64_t Time::get_ticks_usec() {
    auto now = Clock::now();
    return static_cast<uint64_t>(std::chrono::duration_cast<std::chrono::microseconds>(now - start_time).count());
}

/*estadisticas y control de fps*/

void Time::delay_to_target_fps() {
    if (target_fps == 0) return;

    const auto target_duration = std::chrono::duration<double>(1.0 / static_cast<double>(target_fps));
    const auto target_end = frame_start_time + std::chrono::duration_cast<Clock::duration>(target_duration);

    auto now = Clock::now();
    if (now >= target_end) return;

    // Modo pasivo (Editor / bajo consumo): cede el hilo por completo sin quemar ciclos en spin-wait
    if (!precise_frame_pacing) {
        std::this_thread::sleep_until(target_end);
        return;
    }

    // Modo preciso (juegos sin VSync): duerme hasta el margen y afina el tramo final
    const auto sleep_margin = std::chrono::microseconds(1500);
    if (target_end - now > sleep_margin) {
        std::this_thread::sleep_until(target_end - sleep_margin);
    }

    while (Clock::now() < target_end) {
        std::this_thread::yield();
    }
}