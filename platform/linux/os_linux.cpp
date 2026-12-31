// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#if defined(__linux__)

#include "os_linux.h"
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <fcntl.h>
#include <filesystem>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#if defined(__GLIBC__)
#include <malloc.h>
#endif

namespace fs = std::filesystem;

/*utilidades internas*/

uint64_t OSLinux::_monotonic_now_usec() {
    struct timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<uint64_t>(ts.tv_sec) * 1000000ULL + static_cast<uint64_t>(ts.tv_nsec) / 1000ULL;
}

/*ciclo de vida y temporizador*/

void OSLinux::initialize() {
    s_ticks_start_usec = _monotonic_now_usec();
}

void OSLinux::cleanup() {}

void OSLinux::initialize_system_timer() {}

void OSLinux::restore_system_timer() {}

void OSLinux::sleep_precise(uint32_t p_ms) {
    if (p_ms == 0) return;
    struct timespec req{};
    req.tv_sec  = static_cast<time_t>(p_ms / 1000u);
    req.tv_nsec = static_cast<long>((p_ms % 1000u) * 1000000u);
    nanosleep(&req, nullptr);
}

uint64_t OSLinux::get_ticks_usec() {
    if (s_ticks_start_usec == 0) {
        s_ticks_start_usec = _monotonic_now_usec();
    }
    return _monotonic_now_usec() - s_ticks_start_usec;
}

/*memoria*/

void OSLinux::trim_memory() {
#if defined(__GLIBC__)
    // solicita a glibc devolver paginas libres del heap al kernel
    malloc_trim(0);
#endif
}

/*shell, navegador y gestor de archivos*/

bool OSLinux::shell_open(const std::string& p_uri) {
    if (p_uri.empty()) return false;
    return create_process("xdg-open", { p_uri }) > 0;
}

bool OSLinux::shell_show_in_file_manager(const std::string& p_path, bool p_open_folder) {
    if (p_path.empty()) return false;

    std::error_code ec;
    fs::path abs_p = fs::weakly_canonical(fs::path(p_path), ec);
    fs::path target = ec ? fs::path(p_path) : abs_p;

    if (fs::is_directory(target, ec) && p_open_folder) {
        return shell_open(target.generic_string());
    }

    // intenta resaltar el archivo mediante el servicio estandar freedesktop FileManager1 (DBus)
    std::string uri = "file://" + target.generic_string();
    std::vector<std::string> dbus_args = {
        "--session",
        "--dest=org.freedesktop.FileManager1",
        "--type=method_call",
        "/org/freedesktop/FileManager1",
        "org.freedesktop.FileManager1.ShowItems",
        "array:string:" + uri,
        "string:"
    };

    if (execute("dbus-send", dbus_args, nullptr, false) == 0) {
        return true;
    }

    // respaldo universal: abre la carpeta contenedora con xdg-open
    fs::path parent = target.has_parent_path() ? target.parent_path() : target;
    return shell_open(parent.generic_string());
}

bool OSLinux::move_to_trash(const std::string& p_path) {
    if (p_path.empty()) return false;

    // intenta primero con gio (GNOME/XFCE/GTK) y luego con kioclient5 (KDE)
    if (execute("gio", { "trash", p_path }, nullptr, false) == 0) {
        return true;
    }
    if (execute("kioclient5", { "move", p_path, "trash:/" }, nullptr, false) == 0) {
        return true;
    }
    return false;
}

void OSLinux::alert(const std::string& p_message, const std::string& p_title) {
    if (execute("zenity", { "--info", "--title=" + p_title, "--text=" + p_message }, nullptr, false) == 0) {
        return;
    }
    if (execute("kdialog", { "--title", p_title, "--msgbox", p_message }, nullptr, false) == 0) {
        return;
    }
    std::fprintf(stderr, "[%s] %s\n", p_title.c_str(), p_message.c_str());
}

/*gestion de procesos*/

int OSLinux::execute(
    const std::string& p_path,
    const std::vector<std::string>& p_args,
    std::string* r_output,
    bool p_read_stderr
) {
    if (p_path.empty()) return -1;

    int pipe_fds[2] = { -1, -1 };
    if (r_output) {
        r_output->clear();
        if (pipe(pipe_fds) != 0) return -1;
    }

    pid_t pid = fork();
    if (pid < 0) {
        if (r_output) {
            close(pipe_fds[0]);
            close(pipe_fds[1]);
        }
        return -1;
    }

    if (pid == 0) {
        // proceso hijo: redirige salida al pipe y ejecuta el binario sin pasar por shell
        if (r_output) {
            close(pipe_fds[0]);
            dup2(pipe_fds[1], STDOUT_FILENO);
            if (p_read_stderr) {
                dup2(pipe_fds[1], STDERR_FILENO);
            }
            close(pipe_fds[1]);
        } else {
            int devnull = open("/dev/null", O_WRONLY);
            if (devnull >= 0) {
                dup2(devnull, STDOUT_FILENO);
                if (!p_read_stderr) dup2(devnull, STDERR_FILENO);
                close(devnull);
            }
        }

        std::vector<char*> argv;
        argv.reserve(p_args.size() + 2);
        argv.push_back(const_cast<char*>(p_path.c_str()));
        for (const std::string& a : p_args) {
            argv.push_back(const_cast<char*>(a.c_str()));
        }
        argv.push_back(nullptr);

        execvp(p_path.c_str(), argv.data());
        _exit(127);
    }

    // proceso padre: lee la salida del hijo y espera su codigo de retorno
    if (r_output) {
        close(pipe_fds[1]);
        char buf[1024];
        ssize_t n = 0;
        while ((n = read(pipe_fds[0], buf, sizeof(buf))) > 0) {
            r_output->append(buf, static_cast<size_t>(n));
        }
        close(pipe_fds[0]);
    }

    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) return -1;
    }

    if (WIFEXITED(status)) return WEXITSTATUS(status);
    return -1;
}

int64_t OSLinux::create_process(const std::string& p_path, const std::vector<std::string>& p_args) {
    if (p_path.empty()) return -1;

    pid_t pid = fork();
    if (pid < 0) return -1;

    if (pid == 0) {
        // desacopla el proceso hijo en su propia sesion y silencia su salida estandar
        setsid();
        int devnull = open("/dev/null", O_RDWR);
        if (devnull >= 0) {
            dup2(devnull, STDIN_FILENO);
            dup2(devnull, STDOUT_FILENO);
            dup2(devnull, STDERR_FILENO);
            if (devnull > 2) close(devnull);
        }

        std::vector<char*> argv;
        argv.reserve(p_args.size() + 2);
        argv.push_back(const_cast<char*>(p_path.c_str()));
        for (const std::string& a : p_args) {
            argv.push_back(const_cast<char*>(a.c_str()));
        }
        argv.push_back(nullptr);

        execvp(p_path.c_str(), argv.data());
        _exit(127);
    }

    return static_cast<int64_t>(pid);
}

bool OSLinux::is_process_running(int64_t p_pid) {
    if (p_pid <= 0) return false;

    // recoge estado si es un proceso hijo que ya termino para evitar zombies
    int status = 0;
    pid_t w = waitpid(static_cast<pid_t>(p_pid), &status, WNOHANG);
    if (w == static_cast<pid_t>(p_pid)) {
        return false;
    }

    return (kill(static_cast<pid_t>(p_pid), 0) == 0) || (errno == EPERM);
}

bool OSLinux::kill_process(int64_t p_pid) {
    if (p_pid <= 0) return false;

    pid_t pid = static_cast<pid_t>(p_pid);
    bool ok = (kill(pid, SIGTERM) == 0);
    if (ok) {
        int status = 0;
        waitpid(pid, &status, WNOHANG);
    }
    return ok;
}

int64_t OSLinux::get_process_id() {
    return static_cast<int64_t>(getpid());
}

/*entorno y rutas del sistema*/

std::string OSLinux::get_environment(const std::string& p_var) {
    if (p_var.empty()) return "";
    const char* val = std::getenv(p_var.c_str());
    return val ? std::string(val) : "";
}

bool OSLinux::has_environment(const std::string& p_var) {
    if (p_var.empty()) return false;
    return std::getenv(p_var.c_str()) != nullptr;
}

bool OSLinux::set_environment(const std::string& p_var, const std::string& p_value) {
    if (p_var.empty()) return false;
    return setenv(p_var.c_str(), p_value.c_str(), 1) == 0;
}

std::string OSLinux::get_executable_path() {
    std::vector<char> buf(4096, '\0');
    ssize_t len = readlink("/proc/self/exe", buf.data(), buf.size() - 1);
    if (len <= 0) return "";
    return std::string(buf.data(), static_cast<size_t>(len));
}

std::string OSLinux::get_data_dir() {
    std::string xdg = get_environment("XDG_DATA_HOME");
    if (!xdg.empty()) return xdg;
    return (fs::path(get_home_dir()) / ".local" / "share").generic_string();
}

std::string OSLinux::get_cache_dir() {
    std::string xdg = get_environment("XDG_CACHE_HOME");
    if (!xdg.empty()) return xdg;
    return (fs::path(get_home_dir()) / ".cache").generic_string();
}

std::string OSLinux::get_config_dir() {
    std::string xdg = get_environment("XDG_CONFIG_HOME");
    if (!xdg.empty()) return xdg;
    return (fs::path(get_home_dir()) / ".config").generic_string();
}

std::string OSLinux::get_home_dir() {
    std::string home = get_environment("HOME");
    if (!home.empty()) return home;
    return fs::current_path().generic_string();
}

std::string OSLinux::get_locale() {
    std::string lang = get_environment("LC_ALL");
    if (lang.empty()) lang = get_environment("LANG");
    if (lang.empty()) return "en_US";

    // recorta sufijos de codificacion como ".UTF-8"
    size_t dot = lang.find('.');
    if (dot != std::string::npos) {
        lang = lang.substr(0, dot);
    }
    return lang.empty() ? "en_US" : lang;
}

/*sesion grafica linux*/

bool OSLinux::is_wayland() {
    return get_environment("XDG_SESSION_TYPE") == "wayland" || has_environment("WAYLAND_DISPLAY");
}

std::string OSLinux::get_desktop_environment() {
    std::string de = get_environment("XDG_CURRENT_DESKTOP");
    if (!de.empty()) return de;
    return get_environment("DESKTOP_SESSION");
}

/*librerias dinamicas (.so)*/

void* OSLinux::open_dynamic_library(const std::string& p_path) {
    if (p_path.empty()) return nullptr;
    return dlopen(p_path.c_str(), RTLD_NOW);
}

bool OSLinux::close_dynamic_library(void* p_handle) {
    if (!p_handle) return false;
    return dlclose(p_handle) == 0;
}

void* OSLinux::get_dynamic_library_symbol(void* p_handle, const std::string& p_symbol) {
    if (!p_handle || p_symbol.empty()) return nullptr;
    return dlsym(p_handle, p_symbol.c_str());
}

#endif