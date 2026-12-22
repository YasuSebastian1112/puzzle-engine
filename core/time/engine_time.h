// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#pragma once

#include <cstdint>
#include <chrono>

class Time {
public:
    /*ciclo de vida*/
    Time() = delete;

    static void init();
    static void update();

    /*tiempo y delta*/
    static float get_delta() { return delta; }
    static float get_process_delta() { return delta * time_scale; }

    static double get_ticks_sec() { return total_time; }
    static uint64_t get_ticks_msec();
    static uint64_t get_ticks_usec();

    static void set_time_scale(float p_scale) { time_scale = (p_scale < 0.0f) ? 0.0f : p_scale; }
    static float get_time_scale() { return time_scale; }

    static void set_max_delta(float p_max_delta) { max_delta = (p_max_delta > 0.001f) ? p_max_delta : 0.001f; }
    static float get_max_delta() { return max_delta; }

    /*estadisticas y control de fps*/
    static uint32_t get_fps() { return current_fps; }
    static uint64_t get_frame_count() { return frame_count; }

    static void set_target_fps(uint32_t p_fps) { target_fps = p_fps; }
    static uint32_t get_target_fps() { return target_fps; }

    // Activa o desactiva la espera activa final (desactivada por defecto para minimo consumo de CPU)
    static void set_precise_frame_pacing(bool p_enabled) { precise_frame_pacing = p_enabled; }
    static bool is_precise_frame_pacing() { return precise_frame_pacing; }

    static void delay_to_target_fps();

private:
    /*estado interno*/
    using Clock = std::chrono::steady_clock;

    static inline Clock::time_point start_time;
    static inline Clock::time_point prev_time;
    static inline Clock::time_point frame_start_time;

    static inline uint32_t target_fps = 60;
    static inline bool precise_frame_pacing = false;
    static inline float delta = 0.0f;
    static inline float max_delta = 0.1f;
    static inline float time_scale = 1.0f;
    static inline double total_time = 0.0;

    static inline uint64_t frame_count = 0;
    static inline uint32_t current_fps = 0;
    static inline uint32_t fps_counter = 0;
    static inline double fps_timer = 0.0;
};