// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#ifdef _WIN32

#include "os_windows.h"
#include <timeapi.h>
#include <psapi.h>
#include <shellapi.h>
#include <malloc.h>
#include <algorithm>
#include <cstdlib>
#include <filesystem>

namespace fs = std::filesystem;

/*utilidades internas*/

std::string OSWindows::_normalize_win_path(const std::string& p_path) {
    std::string out = p_path;
    std::replace(out.begin(), out.end(), '/', '\\');
    return out;
}

std::string OSWindows::_build_command_line(const std::string& p_path, const std::vector<std::string>& p_args) {
    auto quote = [](const std::string& s) -> std::string {
        if (s.empty()) return "\"\"";
        if (s.find_first_of(" \t\"") == std::string::npos) return s;
        std::string res = "\"";
        for (char c : s) {
            if (c == '"') res += "\\\"";
            else          res.push_back(c);
        }
        res.push_back('"');
        return res;
    };

    std::string cmd = quote(p_path);
    for (const std::string& arg : p_args) {
        cmd.push_back(' ');
        cmd += quote(arg);
    }
    return cmd;
}

/*ciclo de vida y temporizador*/

void OSWindows::initialize() {
    LARGE_INTEGER freq{}, counter{};
    QueryPerformanceFrequency(&freq);
    QueryPerformanceCounter(&counter);
    s_ticks_freq  = static_cast<uint64_t>(freq.QuadPart);
    s_ticks_start = static_cast<uint64_t>(counter.QuadPart);

    initialize_system_timer();
}

void OSWindows::cleanup() {
    restore_system_timer();
}

void OSWindows::initialize_system_timer() {
    // eleva la resolucion del reloj del sistema a 1 ms solo en la primera solicitud activa
    if (s_timer_ref_count == 0) {
        timeBeginPeriod(1);
    }
    s_timer_ref_count++;
}

void OSWindows::restore_system_timer() {
    // restaura la resolucion estandar del sistema al liberar la ultima referencia activa
    if (s_timer_ref_count > 0) {
        s_timer_ref_count--;
        if (s_timer_ref_count == 0) {
            timeEndPeriod(1);
        }
    }
}

void OSWindows::sleep_precise(uint32_t p_ms) {
    if (p_ms > 0) {
        Sleep(static_cast<DWORD>(p_ms));
    }
}

uint64_t OSWindows::get_ticks_usec() {
    if (s_ticks_freq == 0) {
        LARGE_INTEGER freq{}, counter{};
        QueryPerformanceFrequency(&freq);
        QueryPerformanceCounter(&counter);
        s_ticks_freq  = static_cast<uint64_t>(freq.QuadPart);
        s_ticks_start = static_cast<uint64_t>(counter.QuadPart);
    }
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    uint64_t elapsed = static_cast<uint64_t>(now.QuadPart) - s_ticks_start;
    return (elapsed * 1000000ULL) / (s_ticks_freq > 0 ? s_ticks_freq : 1ULL);
}

/*memoria*/

void OSWindows::trim_memory() {
    // compacta el heap del CRT y del proceso antes de purgar paginas del working set
    _heapmin();

    HANDLE heap = GetProcessHeap();
    if (heap) {
        HeapCompact(heap, 0);
    }

    // solicita al gestor de memoria de Windows devolver paginas inactivas al sistema
    HANDLE process = GetCurrentProcess();
    EmptyWorkingSet(process);
    SetProcessWorkingSetSize(process, static_cast<SIZE_T>(-1), static_cast<SIZE_T>(-1));
}

/*shell, navegador y gestor de archivos*/

bool OSWindows::shell_open(const std::string& p_uri) {
    if (p_uri.empty()) return false;
    HINSTANCE res = ShellExecuteA(nullptr, "open", p_uri.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    return reinterpret_cast<intptr_t>(res) > 32;
}

bool OSWindows::shell_show_in_file_manager(const std::string& p_path, bool p_open_folder) {
    if (p_path.empty()) return false;

    std::error_code ec;
    fs::path abs_p = fs::weakly_canonical(fs::path(p_path), ec);
    std::string win_path = _normalize_win_path(ec ? p_path : abs_p.string());

    if (fs::is_directory(fs::path(win_path), ec) && p_open_folder) {
        return shell_open(win_path);
    }

    // abre el Explorador de Windows con el archivo o carpeta resaltado
    std::string params = "/select,\"" + win_path + "\"";
    HINSTANCE res = ShellExecuteA(nullptr, "open", "explorer.exe", params.c_str(), nullptr, SW_SHOWNORMAL);
    return reinterpret_cast<intptr_t>(res) > 32;
}

bool OSWindows::move_to_trash(const std::string& p_path) {
    if (p_path.empty()) return false;

    // SHFileOperationA requiere cadena terminada en doble nulo
    std::string win_path = _normalize_win_path(p_path);
    win_path.push_back('\0');
    win_path.push_back('\0');

    SHFILEOPSTRUCTA op{};
    op.wFunc  = FO_DELETE;
    op.pFrom  = win_path.c_str();
    op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_SILENT | FOF_NOERRORUI;

    return SHFileOperationA(&op) == 0 && !op.fAnyOperationsAborted;
}

void OSWindows::alert(const std::string& p_message, const std::string& p_title) {
    MessageBoxA(nullptr, p_message.c_str(), p_title.c_str(), MB_OK | MB_ICONINFORMATION);
}

/*gestion de procesos*/

int OSWindows::execute(
    const std::string& p_path,
    const std::vector<std::string>& p_args,
    std::string* r_output,
    bool p_read_stderr
) {
    if (p_path.empty()) return -1;

    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    HANDLE pipe_read = nullptr;
    HANDLE pipe_write = nullptr;
    if (r_output) {
        r_output->clear();
        if (!CreatePipe(&pipe_read, &pipe_write, &sa, 0)) {
            return -1;
        }
        SetHandleInformation(pipe_read, HANDLE_FLAG_INHERIT, 0);
    }

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    if (r_output) {
        si.dwFlags |= STARTF_USESTDHANDLES;
        si.hStdOutput = pipe_write;
        si.hStdError  = p_read_stderr ? pipe_write : GetStdHandle(STD_ERROR_HANDLE);
        si.hStdInput  = GetStdHandle(STD_INPUT_HANDLE);
    }

    PROCESS_INFORMATION pi{};
    std::string cmd = _build_command_line(p_path, p_args);
    std::vector<char> cmd_buf(cmd.begin(), cmd.end());
    cmd_buf.push_back('\0');

    BOOL ok = CreateProcessA(
        nullptr,
        cmd_buf.data(),
        nullptr,
        nullptr,
        r_output ? TRUE : FALSE,
        CREATE_NO_WINDOW,
        nullptr,
        nullptr,
        &si,
        &pi
    );

    if (pipe_write) CloseHandle(pipe_write);

    if (!ok) {
        if (pipe_read) CloseHandle(pipe_read);
        return -1;
    }

    if (r_output && pipe_read) {
        char buf[1024];
        DWORD read_bytes = 0;
        while (ReadFile(pipe_read, buf, sizeof(buf), &read_bytes, nullptr) && read_bytes > 0) {
            r_output->append(buf, static_cast<size_t>(read_bytes));
        }
        CloseHandle(pipe_read);
    }

    WaitForSingleObject(pi.hProcess, INFINITE);

    DWORD exit_code = 0;
    GetExitCodeProcess(pi.hProcess, &exit_code);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);

    return static_cast<int>(exit_code);
}

int64_t OSWindows::create_process(const std::string& p_path, const std::vector<std::string>& p_args) {
    if (p_path.empty()) return -1;

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};

    std::string cmd = _build_command_line(p_path, p_args);
    std::vector<char> cmd_buf(cmd.begin(), cmd.end());
    cmd_buf.push_back('\0');

    BOOL ok = CreateProcessA(
        nullptr,
        cmd_buf.data(),
        nullptr,
        nullptr,
        FALSE,
        CREATE_NO_WINDOW,
        nullptr,
        nullptr,
        &si,
        &pi
    );

    if (!ok) return -1;

    int64_t pid = static_cast<int64_t>(pi.dwProcessId);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return pid;
}

bool OSWindows::is_process_running(int64_t p_pid) {
    if (p_pid <= 0) return false;
    HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD>(p_pid));
    if (!proc) return false;

    DWORD exit_code = 0;
    bool running = (GetExitCodeProcess(proc, &exit_code) != 0) && (exit_code == STILL_ACTIVE);
    CloseHandle(proc);
    return running;
}

bool OSWindows::kill_process(int64_t p_pid) {
    if (p_pid <= 0) return false;
    HANDLE proc = OpenProcess(PROCESS_TERMINATE, FALSE, static_cast<DWORD>(p_pid));
    if (!proc) return false;

    BOOL ok = TerminateProcess(proc, 1);
    CloseHandle(proc);
    return ok != 0;
}

int64_t OSWindows::get_process_id() {
    return static_cast<int64_t>(GetCurrentProcessId());
}

/*entorno y rutas del sistema*/

std::string OSWindows::get_environment(const std::string& p_var) {
    if (p_var.empty()) return "";
    DWORD len = GetEnvironmentVariableA(p_var.c_str(), nullptr, 0);
    if (len == 0) return "";

    std::string out(len - 1, '\0');
    GetEnvironmentVariableA(p_var.c_str(), out.data(), len);
    return out;
}

bool OSWindows::has_environment(const std::string& p_var) {
    if (p_var.empty()) return false;
    return GetEnvironmentVariableA(p_var.c_str(), nullptr, 0) > 0;
}

bool OSWindows::set_environment(const std::string& p_var, const std::string& p_value) {
    if (p_var.empty()) return false;
    return SetEnvironmentVariableA(p_var.c_str(), p_value.c_str()) != 0;
}

std::string OSWindows::get_executable_path() {
    std::vector<char> buf(MAX_PATH, '\0');
    while (true) {
        DWORD len = GetModuleFileNameA(nullptr, buf.data(), static_cast<DWORD>(buf.size()));
        if (len == 0) return "";
        if (len < buf.size() - 1) {
            return fs::path(std::string(buf.data(), len)).generic_string();
        }
        buf.resize(buf.size() * 2, '\0');
    }
}

std::string OSWindows::get_data_dir() {
    std::string appdata = get_environment("APPDATA");
    if (!appdata.empty()) return fs::path(appdata).generic_string();
    return get_home_dir();
}

std::string OSWindows::get_cache_dir() {
    std::string local = get_environment("LOCALAPPDATA");
    if (!local.empty()) return fs::path(local).generic_string();
    return get_data_dir();
}

std::string OSWindows::get_config_dir() {
    return get_data_dir();
}

std::string OSWindows::get_home_dir() {
    std::string profile = get_environment("USERPROFILE");
    if (!profile.empty()) return fs::path(profile).generic_string();
    return fs::current_path().generic_string();
}

std::string OSWindows::get_locale() {
    wchar_t wloc[LOCALE_NAME_MAX_LENGTH] = {};
    if (GetUserDefaultLocaleName(wloc, LOCALE_NAME_MAX_LENGTH) > 0) {
        std::string out;
        for (size_t i = 0; wloc[i] != L'\0'; ++i) {
            char c = static_cast<char>(wloc[i]);
            out.push_back(c == '-' ? '_' : c);
        }
        return out;
    }
    return "en_US";
}

/*librerias dinamicas (.dll)*/

void* OSWindows::open_dynamic_library(const std::string& p_path) {
    if (p_path.empty()) return nullptr;
    return reinterpret_cast<void*>(LoadLibraryA(p_path.c_str()));
}

bool OSWindows::close_dynamic_library(void* p_handle) {
    if (!p_handle) return false;
    return FreeLibrary(reinterpret_cast<HMODULE>(p_handle)) != 0;
}

void* OSWindows::get_dynamic_library_symbol(void* p_handle, const std::string& p_symbol) {
    if (!p_handle || p_symbol.empty()) return nullptr;
    return reinterpret_cast<void*>(GetProcAddress(reinterpret_cast<HMODULE>(p_handle), p_symbol.c_str()));
}

/*hooks de ventana*/

LRESULT CALLBACK OSWindows::custom_wndproc(HWND p_hwnd, UINT p_msg, WPARAM p_wparam, LPARAM p_lparam) {
    auto it = s_hooks.find(p_hwnd);
    if (it == s_hooks.end() || !it->second.original_wndproc) {
        return DefWindowProc(p_hwnd, p_msg, p_wparam, p_lparam);
    }

    WNDPROC orig_proc = it->second.original_wndproc;

    switch (p_msg) {
        // elimina el marco nativo preservando animaciones de DWM y Snap Assist
        case WM_NCCALCSIZE: {
            if (p_wparam == TRUE) {
                return 0;
            }
            break;
        }

        // ejecuta un trim inmediato al mostrar la ventana y programa uno diferido tras estabilizarse DWM y OpenGL
        case WM_SHOWWINDOW: {
            LRESULT res = CallWindowProc(orig_proc, p_hwnd, p_msg, p_wparam, p_lparam);
            auto cur = s_hooks.find(p_hwnd);
            if (p_wparam == TRUE && cur != s_hooks.end() && !cur->second.initial_trim_done) {
                trim_memory();
                SetTimer(p_hwnd, INITIAL_TRIM_TIMER_ID, INITIAL_TRIM_DELAY_MS, nullptr);
                cur->second.initial_trim_done = true;
            }
            return res;
        }

        // dispara el trim diferido una sola vez y destruye el temporizador de arranque
        case WM_TIMER: {
            if (p_wparam == INITIAL_TRIM_TIMER_ID) {
                KillTimer(p_hwnd, INITIAL_TRIM_TIMER_ID);
                trim_memory();
                return 0;
            }
            break;
        }

        // libera memoria temporal acumulada al finalizar arrastre o redimensionado de bordes
        case WM_EXITSIZEMOVE: {
            LRESULT res = CallWindowProc(orig_proc, p_hwnd, p_msg, p_wparam, p_lparam);
            trim_memory();
            return res;
        }

        // purga el working set tras cambios de estado mediante atajos del sistema o barra de tareas
        case WM_SYSCOMMAND: {
            LRESULT res = CallWindowProc(orig_proc, p_hwnd, p_msg, p_wparam, p_lparam);
            WPARAM cmd = p_wparam & 0xFFF0;
            if (cmd == SC_MAXIMIZE || cmd == SC_RESTORE || cmd == SC_MINIMIZE) {
                trim_memory();
            }
            return res;
        }

        // invoca el callback de repintado durante el bucle modal de movimiento o redimensionado
        case WM_SIZING:
        case WM_MOVING: {
            LRESULT res = CallWindowProc(orig_proc, p_hwnd, p_msg, p_wparam, p_lparam);
            auto cur = s_hooks.find(p_hwnd);
            if (cur != s_hooks.end() && cur->second.frame_callback && !cur->second.in_callback && !IsIconic(p_hwnd)) {
                cur->second.in_callback = true;
                cur->second.frame_callback();
                auto after = s_hooks.find(p_hwnd);
                if (after != s_hooks.end()) {
                    after->second.in_callback = false;
                }
            }
            return res;
        }
    }

    return CallWindowProc(orig_proc, p_hwnd, p_msg, p_wparam, p_lparam);
}

void OSWindows::enable_borderless_snap(HWND p_hwnd) {
    if (!p_hwnd) return;

    // configura banderas Win32 necesarias para habilitar Snap Assist sin barra de titulo nativa
    LONG_PTR style = GetWindowLongPtr(p_hwnd, GWL_STYLE);
    style |= (WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_POPUP);
    style &= ~WS_CAPTION;
    SetWindowLongPtr(p_hwnd, GWL_STYLE, style);

    SetWindowPos(p_hwnd, nullptr, 0, 0, 0, 0,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void OSWindows::install_window_hooks(HWND p_hwnd, FramePumpCallback p_callback) {
    if (!p_hwnd) return;

    // carga iconos compartidos desde los recursos del ejecutable para evitar fugas de handles GDI
    HINSTANCE hInstance = GetModuleHandle(nullptr);
    HICON hIconBig = static_cast<HICON>(LoadImage(
        hInstance, MAKEINTRESOURCE(1), IMAGE_ICON,
        GetSystemMetrics(SM_CXICON), GetSystemMetrics(SM_CYICON),
        LR_DEFAULTCOLOR | LR_SHARED
    ));
    HICON hIconSmall = static_cast<HICON>(LoadImage(
        hInstance, MAKEINTRESOURCE(1), IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON),
        LR_DEFAULTCOLOR | LR_SHARED
    ));

    if (hIconBig) {
        SendMessage(p_hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(hIconBig));
    }
    if (hIconSmall) {
        SendMessage(p_hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(hIconSmall));
    }

    WindowHookData& data = s_hooks[p_hwnd];
    data.frame_callback = std::move(p_callback);
    data.initial_trim_done = false;
    data.in_callback = false;

    // subclasea el procedimiento de ventana de GLFW una unica vez por HWND
    WNDPROC current_proc = reinterpret_cast<WNDPROC>(GetWindowLongPtr(p_hwnd, GWLP_WNDPROC));
    if (current_proc != custom_wndproc) {
        data.original_wndproc = reinterpret_cast<WNDPROC>(
            SetWindowLongPtr(p_hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(custom_wndproc))
        );
    }

    // programa el trim inicial diferido en caso de que la ventana ya estuviera visible
    SetTimer(p_hwnd, INITIAL_TRIM_TIMER_ID, INITIAL_TRIM_DELAY_MS, nullptr);
}

void OSWindows::remove_window_hooks(HWND p_hwnd) {
    if (!p_hwnd) return;

    KillTimer(p_hwnd, INITIAL_TRIM_TIMER_ID);

    auto it = s_hooks.find(p_hwnd);
    if (it != s_hooks.end()) {
        if (it->second.original_wndproc) {
            SetWindowLongPtr(p_hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(it->second.original_wndproc));
        }
        s_hooks.erase(it);
    }
}

#endif