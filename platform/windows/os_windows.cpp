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
#include <malloc.h>

/*ciclo de vida y temporizador*/

void OSWindows::initialize() {
    initialize_system_timer();
}

void OSWindows::cleanup() {
    restore_system_timer();
}

void OSWindows::initialize_system_timer() {
    // Eleva la resolucion del reloj del sistema a 1 ms solo en la primera solicitud activa
    if (s_timer_ref_count == 0) {
        timeBeginPeriod(1);
    }
    s_timer_ref_count++;
}

void OSWindows::restore_system_timer() {
    // Restaura la resolucion estandar del sistema al liberar la ultima referencia activa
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

/*memoria*/

void OSWindows::trim_memory() {
    // Compacta el heap del CRT y del proceso antes de purgar paginas del working set
    _heapmin();

    HANDLE heap = GetProcessHeap();
    if (heap) {
        HeapCompact(heap, 0);
    }

    // Solicita al gestor de memoria de Windows devolver paginas inactivas al sistema
    HANDLE process = GetCurrentProcess();
    EmptyWorkingSet(process);
    SetProcessWorkingSetSize(process, static_cast<SIZE_T>(-1), static_cast<SIZE_T>(-1));
}

/*hooks de ventana*/

LRESULT CALLBACK OSWindows::custom_wndproc(HWND p_hwnd, UINT p_msg, WPARAM p_wparam, LPARAM p_lparam) {
    auto it = s_hooks.find(p_hwnd);
    if (it == s_hooks.end() || !it->second.original_wndproc) {
        return DefWindowProc(p_hwnd, p_msg, p_wparam, p_lparam);
    }

    WNDPROC orig_proc = it->second.original_wndproc;

    switch (p_msg) {
        // Elimina el marco nativo preservando animaciones de DWM y Snap Assist
        case WM_NCCALCSIZE: {
            if (p_wparam == TRUE) {
                return 0;
            }
            break;
        }

        // Ejecuta un trim inmediato al mostrar la ventana y programa uno diferido tras estabilizarse DWM y OpenGL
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

        // Dispara el trim diferido una sola vez y destruye el temporizador de arranque
        case WM_TIMER: {
            if (p_wparam == INITIAL_TRIM_TIMER_ID) {
                KillTimer(p_hwnd, INITIAL_TRIM_TIMER_ID);
                trim_memory();
                return 0;
            }
            break;
        }

        // Libera memoria temporal acumulada al finalizar arrastre o redimensionado de bordes
        case WM_EXITSIZEMOVE: {
            LRESULT res = CallWindowProc(orig_proc, p_hwnd, p_msg, p_wparam, p_lparam);
            trim_memory();
            return res;
        }

        // Purga el working set tras cambios de estado mediante atajos del sistema o barra de tareas
        case WM_SYSCOMMAND: {
            LRESULT res = CallWindowProc(orig_proc, p_hwnd, p_msg, p_wparam, p_lparam);
            WPARAM cmd = p_wparam & 0xFFF0;
            if (cmd == SC_MAXIMIZE || cmd == SC_RESTORE || cmd == SC_MINIMIZE) {
                trim_memory();
            }
            return res;
        }

        // Invoca el callback de repintado durante el bucle modal de movimiento o redimensionado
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

    // Configura banderas Win32 necesarias para habilitar Snap Assist sin barra de titulo nativa
    LONG_PTR style = GetWindowLongPtr(p_hwnd, GWL_STYLE);
    style |= (WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_POPUP);
    style &= ~WS_CAPTION;
    SetWindowLongPtr(p_hwnd, GWL_STYLE, style);

    SetWindowPos(p_hwnd, nullptr, 0, 0, 0, 0,
                 SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void OSWindows::install_window_hooks(HWND p_hwnd, FramePumpCallback p_callback) {
    if (!p_hwnd) return;

    // Carga iconos compartidos desde los recursos del ejecutable para evitar fugas de handles GDI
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

    // Subclasea el procedimiento de ventana de GLFW una unica vez por HWND
    WNDPROC current_proc = reinterpret_cast<WNDPROC>(GetWindowLongPtr(p_hwnd, GWLP_WNDPROC));
    if (current_proc != custom_wndproc) {
        data.original_wndproc = reinterpret_cast<WNDPROC>(
            SetWindowLongPtr(p_hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(custom_wndproc))
        );
    }

    // Programa el trim inicial diferido en caso de que la ventana ya estuviera visible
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