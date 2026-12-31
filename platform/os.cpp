// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "platform/os.h"
#include "platform/system_info.h"
#include <algorithm>
#include <cctype>

#if defined(_WIN32)
#include "platform/windows/os_windows.h"
#elif defined(__linux__)
#include "platform/linux/os_linux.h"
#elif defined(__EMSCRIPTEN__)
#include <emscripten.h>
#endif

/*utilidades internas*/

static String to_lower_feature(const String& p_str) {
    String out = p_str;
    std::transform(out.begin(), out.end(), out.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return out;
}

/*ciclo de vida*/

OS& OS::get() {
    static OS singleton;
    return singleton;
}

void OS::initialize() {
    if (initialized) return;
    initialized = true;

#if defined(_WIN32)
    OSWindows::initialize();
#elif defined(__linux__)
    OSLinux::initialize();
#endif
    SystemInfo::initialize();
}

void OS::cleanup() {
    if (!initialized) return;
    initialized = false;

#if defined(_WIN32)
    OSWindows::cleanup();
#elif defined(__linux__)
    OSLinux::cleanup();
#endif
}

/*tiempo y memoria*/

void OS::delay_msec(uint32_t p_ms) const {
#if defined(_WIN32)
    OSWindows::sleep_precise(p_ms);
#elif defined(__linux__)
    OSLinux::sleep_precise(p_ms);
#elif defined(__EMSCRIPTEN__)
    emscripten_sleep(p_ms);
#else
    (void)p_ms;
#endif
}

uint64_t OS::get_ticks_usec() const {
#if defined(_WIN32)
    return OSWindows::get_ticks_usec();
#elif defined(__linux__)
    return OSLinux::get_ticks_usec();
#elif defined(__EMSCRIPTEN__)
    return static_cast<uint64_t>(emscripten_get_now() * 1000.0);
#else
    return 0ULL;
#endif
}

uint64_t OS::get_ticks_msec() const {
    return get_ticks_usec() / 1000ULL;
}

void OS::trim_memory() const {
#if defined(_WIN32)
    OSWindows::trim_memory();
#elif defined(__linux__)
    OSLinux::trim_memory();
#endif
}

/*shell, navegador y gestor de archivos*/

bool OS::shell_open(const String& p_uri) const {
    if (p_uri.empty()) return false;
#if defined(_WIN32)
    return OSWindows::shell_open(p_uri);
#elif defined(__linux__)
    return OSLinux::shell_open(p_uri);
#elif defined(__EMSCRIPTEN__)
    EM_ASM({
        window.open(UTF8ToString($0), "_blank");
    }, p_uri.c_str());
    return true;
#else
    return false;
#endif
}

bool OS::shell_show_in_file_manager(const String& p_path, bool p_open_folder) const {
    if (p_path.empty()) return false;
#if defined(_WIN32)
    return OSWindows::shell_show_in_file_manager(p_path, p_open_folder);
#elif defined(__linux__)
    return OSLinux::shell_show_in_file_manager(p_path, p_open_folder);
#else
    (void)p_open_folder;
    return false;
#endif
}

bool OS::move_to_trash(const String& p_path) const {
    if (p_path.empty()) return false;
#if defined(_WIN32)
    return OSWindows::move_to_trash(p_path);
#elif defined(__linux__)
    return OSLinux::move_to_trash(p_path);
#else
    return false;
#endif
}

void OS::alert(const String& p_message, const String& p_title) const {
#if defined(_WIN32)
    OSWindows::alert(p_message, p_title);
#elif defined(__linux__)
    OSLinux::alert(p_message, p_title);
#elif defined(__EMSCRIPTEN__)
    String full = p_title.empty() ? p_message : (p_title + "\n\n" + p_message);
    EM_ASM({
        alert(UTF8ToString($0));
    }, full.c_str());
#else
    (void)p_message;
    (void)p_title;
#endif
}

/*gestion de procesos*/

int OS::execute(
    const String& p_path,
    const std::vector<String>& p_args,
    String* r_output,
    bool p_read_stderr
) const {
#if defined(_WIN32)
    return OSWindows::execute(p_path, p_args, r_output, p_read_stderr);
#elif defined(__linux__)
    return OSLinux::execute(p_path, p_args, r_output, p_read_stderr);
#else
    (void)p_path;
    (void)p_args;
    (void)r_output;
    (void)p_read_stderr;
    return -1;
#endif
}

int64_t OS::create_process(const String& p_path, const std::vector<String>& p_args) const {
#if defined(_WIN32)
    return OSWindows::create_process(p_path, p_args);
#elif defined(__linux__)
    return OSLinux::create_process(p_path, p_args);
#else
    (void)p_path;
    (void)p_args;
    return -1;
#endif
}

bool OS::is_process_running(int64_t p_pid) const {
#if defined(_WIN32)
    return OSWindows::is_process_running(p_pid);
#elif defined(__linux__)
    return OSLinux::is_process_running(p_pid);
#else
    (void)p_pid;
    return false;
#endif
}

bool OS::kill_process(int64_t p_pid) const {
#if defined(_WIN32)
    return OSWindows::kill_process(p_pid);
#elif defined(__linux__)
    return OSLinux::kill_process(p_pid);
#else
    (void)p_pid;
    return false;
#endif
}

int64_t OS::get_process_id() const {
#if defined(_WIN32)
    return OSWindows::get_process_id();
#elif defined(__linux__)
    return OSLinux::get_process_id();
#else
    return 0;
#endif
}

/*entorno y rutas del sistema*/

String OS::get_environment(const String& p_var) const {
#if defined(_WIN32)
    return OSWindows::get_environment(p_var);
#elif defined(__linux__)
    return OSLinux::get_environment(p_var);
#else
    (void)p_var;
    return "";
#endif
}

bool OS::has_environment(const String& p_var) const {
#if defined(_WIN32)
    return OSWindows::has_environment(p_var);
#elif defined(__linux__)
    return OSLinux::has_environment(p_var);
#else
    (void)p_var;
    return false;
#endif
}

bool OS::set_environment(const String& p_var, const String& p_value) const {
#if defined(_WIN32)
    return OSWindows::set_environment(p_var, p_value);
#elif defined(__linux__)
    return OSLinux::set_environment(p_var, p_value);
#else
    (void)p_var;
    (void)p_value;
    return false;
#endif
}

String OS::get_executable_path() const {
#if defined(_WIN32)
    return OSWindows::get_executable_path();
#elif defined(__linux__)
    return OSLinux::get_executable_path();
#else
    return "";
#endif
}

String OS::get_data_dir() const {
#if defined(_WIN32)
    return OSWindows::get_data_dir();
#elif defined(__linux__)
    return OSLinux::get_data_dir();
#else
    return "";
#endif
}

String OS::get_cache_dir() const {
#if defined(_WIN32)
    return OSWindows::get_cache_dir();
#elif defined(__linux__)
    return OSLinux::get_cache_dir();
#else
    return "";
#endif
}

String OS::get_config_dir() const {
#if defined(_WIN32)
    return OSWindows::get_config_dir();
#elif defined(__linux__)
    return OSLinux::get_config_dir();
#else
    return "";
#endif
}

String OS::get_home_dir() const {
#if defined(_WIN32)
    return OSWindows::get_home_dir();
#elif defined(__linux__)
    return OSLinux::get_home_dir();
#else
    return "";
#endif
}

String OS::get_locale() const {
#if defined(_WIN32)
    return OSWindows::get_locale();
#elif defined(__linux__)
    return OSLinux::get_locale();
#else
    return "en_US";
#endif
}

/*plataforma, hardware y caracteristicas*/

String OS::get_name() const {
#if defined(__EMSCRIPTEN__)
    return "Web";
#elif defined(_WIN32)
    return "Windows";
#elif defined(__linux__)
    return "Linux";
#elif defined(__APPLE__)
    return "macOS";
#else
    return "Unknown";
#endif
}

bool OS::has_feature(const String& p_feature) const {
    String f = to_lower_feature(p_feature);

#if defined(__EMSCRIPTEN__)
    if (f == "web" || f == "wasm") return true;
#elif defined(_WIN32)
    if (f == "windows" || f == "pc" || f == "desktop") return true;
#elif defined(__linux__)
    if (f == "linux" || f == "x11" || f == "pc" || f == "desktop") return true;
    if (f == "wayland") return OSLinux::is_wayland();
#elif defined(__APPLE__)
    if (f == "macos" || f == "pc" || f == "desktop") return true;
#endif

#if defined(PUZZLE_BUILD_EDITOR)
    if (f == "editor" || f == "tools") return true;
#endif

#if defined(_DEBUG) || !defined(NDEBUG)
    if (f == "debug") return true;
#else
    if (f == "release") return true;
#endif

    if (f == "64" && sizeof(void*) == 8) return true;
    if (f == "32" && sizeof(void*) == 4) return true;

    return false;
}

uint32_t OS::get_processor_count() const {
    return SystemInfo::get_cpu_logical_core_count();
}

bool OS::is_debug_build() const {
#if defined(_DEBUG) || !defined(NDEBUG)
    return true;
#else
    return false;
#endif
}

/*librerias dinamicas (.dll / .so)*/

void* OS::open_dynamic_library(const String& p_path) const {
#if defined(_WIN32)
    return OSWindows::open_dynamic_library(p_path);
#elif defined(__linux__)
    return OSLinux::open_dynamic_library(p_path);
#else
    (void)p_path;
    return nullptr;
#endif
}

bool OS::close_dynamic_library(void* p_handle) const {
#if defined(_WIN32)
    return OSWindows::close_dynamic_library(p_handle);
#elif defined(__linux__)
    return OSLinux::close_dynamic_library(p_handle);
#else
    (void)p_handle;
    return false;
#endif
}

void* OS::get_dynamic_library_symbol(void* p_handle, const String& p_symbol) const {
#if defined(_WIN32)
    return OSWindows::get_dynamic_library_symbol(p_handle, p_symbol);
#elif defined(__linux__)
    return OSLinux::get_dynamic_library_symbol(p_handle, p_symbol);
#else
    (void)p_handle;
    (void)p_symbol;
    return nullptr;
#endif
}