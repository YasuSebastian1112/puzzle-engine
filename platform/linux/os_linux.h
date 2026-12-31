// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#if defined(__linux__)
#include <cstdint>
#include <string>
#include <vector>

class OSLinux {
public:
    /*ciclo de vida y temporizador*/
    static void initialize();
    static void cleanup();
    static void initialize_system_timer();
    static void restore_system_timer();
    static void sleep_precise(uint32_t p_ms);
    static uint64_t get_ticks_usec();

    /*memoria*/
    static void trim_memory();

    /*shell, navegador y gestor de archivos*/
    static bool shell_open(const std::string& p_uri);
    static bool shell_show_in_file_manager(const std::string& p_path, bool p_open_folder = true);
    static bool move_to_trash(const std::string& p_path);
    static void alert(const std::string& p_message, const std::string& p_title = "Alerta");

    /*gestion de procesos*/
    static int execute(
        const std::string& p_path,
        const std::vector<std::string>& p_args,
        std::string* r_output = nullptr,
        bool p_read_stderr = true
    );
    static int64_t create_process(const std::string& p_path, const std::vector<std::string>& p_args);
    static bool is_process_running(int64_t p_pid);
    static bool kill_process(int64_t p_pid);
    static int64_t get_process_id();

    /*entorno y rutas del sistema*/
    static std::string get_environment(const std::string& p_var);
    static bool has_environment(const std::string& p_var);
    static bool set_environment(const std::string& p_var, const std::string& p_value);

    static std::string get_executable_path();
    static std::string get_data_dir();
    static std::string get_cache_dir();
    static std::string get_config_dir();
    static std::string get_home_dir();
    static std::string get_locale();

    /*sesion grafica linux*/
    static bool is_wayland();
    static std::string get_desktop_environment();

    /*librerias dinamicas (.so)*/
    static void* open_dynamic_library(const std::string& p_path);
    static bool close_dynamic_library(void* p_handle);
    static void* get_dynamic_library_symbol(void* p_handle, const std::string& p_symbol);

private:
    static inline uint64_t s_ticks_start_usec = 0;
    static uint64_t _monotonic_now_usec();
};
#endif