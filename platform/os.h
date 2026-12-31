// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "core/variant.h"
#include <cstdint>
#include <vector>

class OS {
public:
    /*ciclo de vida*/
    static OS& get();

    OS(const OS&) = delete;
    OS& operator=(const OS&) = delete;

    void initialize();
    void cleanup();

    /*tiempo y memoria*/
    void delay_msec(uint32_t p_ms) const;
    uint64_t get_ticks_usec() const;
    uint64_t get_ticks_msec() const;
    void trim_memory() const;

    /*shell, navegador y gestor de archivos*/
    bool shell_open(const String& p_uri) const;
    bool shell_show_in_file_manager(const String& p_path, bool p_open_folder = true) const;
    bool move_to_trash(const String& p_path) const;
    void alert(const String& p_message, const String& p_title = "Alerta") const;

    /*gestion de procesos*/
    int execute(
        const String& p_path,
        const std::vector<String>& p_args = {},
        String* r_output = nullptr,
        bool p_read_stderr = true
    ) const;
    int64_t create_process(const String& p_path, const std::vector<String>& p_args = {}) const;
    bool is_process_running(int64_t p_pid) const;
    bool kill_process(int64_t p_pid) const;
    int64_t get_process_id() const;

    /*entorno y rutas del sistema*/
    String get_environment(const String& p_var) const;
    bool has_environment(const String& p_var) const;
    bool set_environment(const String& p_var, const String& p_value) const;

    String get_executable_path() const;
    String get_data_dir() const;
    String get_cache_dir() const;
    String get_config_dir() const;
    String get_home_dir() const;
    String get_locale() const;

    /*plataforma, hardware y caracteristicas*/
    String get_name() const;
    bool has_feature(const String& p_feature) const;
    uint32_t get_processor_count() const;
    bool is_debug_build() const;

    /*librerias dinamicas (.dll / .so)*/
    void* open_dynamic_library(const String& p_path) const;
    bool close_dynamic_library(void* p_handle) const;
    void* get_dynamic_library_symbol(void* p_handle, const String& p_symbol) const;

private:
    OS() = default;
    ~OS() = default;

    bool initialized = false;
};