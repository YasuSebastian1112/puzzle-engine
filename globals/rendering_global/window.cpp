// =============================================================================
// PUZZLE ENGINE — 2D/3D GAME ENGINE
// -----------------------------------------------------------------------------
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// =============================================================================

#if defined(__linux__)
// Aislar tipos globales de Xlib para evitar colisiones con las clases del motor
#define Window X11Window
#define Time X11Time
#define GLFW_INCLUDE_NONE
#define GLFW_EXPOSE_NATIVE_X11
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#undef Window
#undef Time

/*soporte nativo x11*/

// Delega el arrastre o redimensionado al gestor de ventanas X11 mediante protocolo EWMH
static void x11_start_moveresize(GLFWwindow* p_win, int p_direction) {
    Display* display = glfwGetX11Display();
    X11Window x11_win = glfwGetX11Window(p_win);
    if (!display || !x11_win) return;

    X11Window root_ret, child_ret;
    int root_x = 0, root_y = 0, win_x = 0, win_y = 0;
    unsigned int mask = 0;
    XQueryPointer(display, DefaultRootWindow(display), &root_ret, &child_ret, &root_x, &root_y, &win_x, &win_y, &mask);

    XUngrabPointer(display, CurrentTime);

    Atom wm_moveresize = XInternAtom(display, "_NET_WM_MOVERESIZE", False);
    XEvent xev = {};
    xev.xclient.type = ClientMessage;
    xev.xclient.window = x11_win;
    xev.xclient.message_type = wm_moveresize;
    xev.xclient.format = 32;
    xev.xclient.data.l[0] = root_x;
    xev.xclient.data.l[1] = root_y;
    xev.xclient.data.l[2] = p_direction;
    xev.xclient.data.l[3] = Button1;
    xev.xclient.data.l[4] = 1;

    XSendEvent(display, DefaultRootWindow(display), False, SubstructureRedirectMask | SubstructureNotifyMask, &xev);
    XFlush(display);
}

#undef None
#undef Status
#undef Bool
#undef True
#undef False
#undef Button1
#undef Button2
#undef Button3
#undef Button4
#undef Button5
#endif

#include "window.h"
#include <GLFW/glfw3.h>
#include "globals/input/input.h"
#include "core/time/engine_time.h"
#include "licenses_generated/logo.h"
#include "licenses_generated/default_font.h"
#include "core/class_db.h"

#if defined(_WIN32)
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include <windows.h>
#include "platform/system_info.h"
#include "platform/windows/os_windows.h"
#endif

/*hooks de plataforma*/

void Window::enable_native_windows_snap(void* p_native_window_handle) {
#if defined(_WIN32)
    HWND hwnd = static_cast<HWND>(p_native_window_handle);
    OSWindows::enable_borderless_snap(hwnd);
#else
    (void)p_native_window_handle;
#endif
}

void Window::disable_native_windows_snap(void* p_native_window_handle) {
    (void)p_native_window_handle;
}

/*ciclo de vida*/

Window::Window() : m_geometry(&rendering_device) {}

Window::~Window() {
    rendering_device.set_render_callback(nullptr);

    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    // Libera cursores del sistema y hooks de plataforma mientras la ventana existe
    if (win) {
#if defined(_WIN32)
        HWND hwnd = glfwGetWin32Window(win);
        disable_native_windows_snap(hwnd);
#endif
        if (m_cursor_arrow)   glfwDestroyCursor(m_cursor_arrow);
        if (m_cursor_hresize) glfwDestroyCursor(m_cursor_hresize);
        if (m_cursor_vresize) glfwDestroyCursor(m_cursor_vresize);
        if (m_cursor_nesw)    glfwDestroyCursor(m_cursor_nesw);
        if (m_cursor_nwse)    glfwDestroyCursor(m_cursor_nwse);
    }

    // Libera la textura del icono antes de cerrar el contexto OpenGL
    if (m_icon_loaded) {
        m_title_bar_icon.release();
        m_icon_loaded = false;
    }

    m_title_bar_font = nullptr;
    rendering_device.destroy_window();
}

bool Window::initialize(const String& p_title, const Size2i& p_size, const Point2i& p_pos, Type p_type) {
    title = p_title;
    type = p_type;
    position = p_pos;

    m_game_viewport.set_base_size(p_size);

    int title_padding = (type == Type::Editor) ? TITLE_BAR_HEIGHT : 0;
    Size2i physical_window_size(p_size.width, p_size.height + title_padding);

    size = physical_window_size;
    m_saved_windowed_pos = p_pos;
    m_saved_windowed_size = physical_window_size;

    if (!rendering_device.create_window(p_title, physical_window_size, p_pos)) {
        return false;
    }

    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (win) {
        set_min_size(min_size);
        rendering_device.set_vsync(vsync);

        m_cursor_arrow   = glfwCreateStandardCursor(GLFW_ARROW_CURSOR);
        m_cursor_hresize = glfwCreateStandardCursor(GLFW_HRESIZE_CURSOR);
        m_cursor_vresize = glfwCreateStandardCursor(GLFW_VRESIZE_CURSOR);
        m_cursor_nesw    = glfwCreateStandardCursor(GLFW_RESIZE_NESW_CURSOR);
        m_cursor_nwse    = glfwCreateStandardCursor(GLFW_RESIZE_NWSE_CURSOR);

        glfwSetWindowUserPointer(win, this);

        // Sincroniza framebuffer y viewports cuando el sistema operativo cambia el tamano
        glfwSetFramebufferSizeCallback(win, [](GLFWwindow* p_win, int width, int height) {
            Window* self = static_cast<Window*>(glfwGetWindowUserPointer(p_win));
            if (!self || width <= 0 || height <= 0) return;

            self->size = Size2i(width, height);
            self->rendering_device.set_screen_size(Size2i(width, height));
            self->rendering_device.set_viewport(Point2i(0, 0), Size2i(width, height));
            self->update_viewports(width, height);
        });

        // Dispara repintado continuo durante eventos modales de ventana
        glfwSetWindowRefreshCallback(win, [](GLFWwindow* p_win) {
            Window* self = static_cast<Window*>(glfwGetWindowUserPointer(p_win));
            if (!self) return;

            self->rendering_device.trigger_frame_update();
        });

        // Sincroniza el modo de ventana al minimizar o restaurar desde el sistema operativo
        glfwSetWindowIconifyCallback(win, [](GLFWwindow* p_win, int p_iconified) {
            Window* self = static_cast<Window*>(glfwGetWindowUserPointer(p_win));
            if (!self) return;

            if (p_iconified) {
                self->current_mode = Mode::Minimized;
            } else {
                int is_max = glfwGetWindowAttrib(p_win, GLFW_MAXIMIZED);
                self->current_mode = is_max ? Mode::Maximized : Mode::Windowed;
            }
        });

        // Sincroniza el modo de ventana al maximizar mediante atajos del sistema operativo
        glfwSetWindowMaximizeCallback(win, [](GLFWwindow* p_win, int p_maximized) {
            Window* self = static_cast<Window*>(glfwGetWindowUserPointer(p_win));
            if (!self) return;

            self->current_mode = p_maximized ? Mode::Maximized : Mode::Windowed;
        });

        // Transforma coordenadas fisicas del cursor al espacio logico del viewport de juego
        glfwSetCursorPosCallback(win, [](GLFWwindow* p_win, double xpos, double ypos) {
            Window* self = static_cast<Window*>(glfwGetWindowUserPointer(p_win));
            if (!self) return;

            Vector2 local = self->m_game_viewport.to_local(Vector2(static_cast<float>(xpos), static_cast<float>(ypos)));
            Input::on_mouse_moved_event(static_cast<double>(local.x), static_cast<double>(local.y));
        });

        glfwSetMouseButtonCallback(win, [](GLFWwindow*, int button, int action, int) {
            Input::on_mouse_button_event(button, action);
        });

        glfwSetScrollCallback(win, [](GLFWwindow*, double xoffset, double yoffset) {
            Input::on_mouse_scrolled_event(xoffset, yoffset);
        });

        glfwSetKeyCallback(win, [](GLFWwindow*, int key, int, int action, int) {
            Input::on_key_event(key, action);
        });

        glfwSetCharCallback(win, [](GLFWwindow*, unsigned int codepoint) {
            Input::on_char_event(codepoint);
        });

#if defined(_WIN32)
        HWND hwnd = glfwGetWin32Window(win);
        enable_native_windows_snap(hwnd);
#endif
    }

    // Carga los recursos visuales de la barra de titulo en modo Editor
    if (type == Type::Editor) {
        set_icon_from_memory(EmbeddedAssets::PUZZLE_LOGO_PNG, EmbeddedAssets::PUZZLE_LOGO_PNG_SIZE);
        m_title_bar_font = FontResource::get_default_font(14);
    }

    update_viewports(physical_window_size.width, physical_window_size.height);
    return true;
}

void Window::set_frame_callback(FrameCallback p_callback) {
    m_frame_callback = std::move(p_callback);

    // Vincula el callback modal de RenderingDevice para repintar al arrastrar o redimensionar
    if (m_frame_callback) {
        rendering_device.set_render_callback([this]() {
            int fb_w = 0, fb_h = 0;
            if (!sync_framebuffer_and_viewports(fb_w, fb_h)) return;
            if (is_minimized_native()) return;

            render_frame_passes(m_frame_callback, Time::get_process_delta(), fb_w, fb_h);
        });
    } else {
        rendering_device.set_render_callback(nullptr);
    }
}

/*propiedades de ventana*/

void Window::set_title(const String& p_title) {
    title = p_title;
    rendering_device.set_window_title(p_title);
}

void Window::set_vsync(bool p_enabled) {
    vsync = p_enabled;
    rendering_device.set_vsync(p_enabled);
}

bool Window::set_icon(const String& p_filepath) {
    clear_icon();
    if (m_title_bar_icon.load_from_file(p_filepath.c_str(), false)) {
        m_icon_loaded = true;
        return true;
    }
    return false;
}

bool Window::set_icon_from_memory(const uint8_t* p_buffer, size_t p_size) {
    clear_icon();
    if (m_title_bar_icon.load_from_memory(p_buffer, p_size, false)) {
        m_icon_loaded = true;
        return true;
    }
    return false;
}

void Window::clear_icon() {
    if (m_icon_loaded) {
        m_title_bar_icon.release();
        m_icon_loaded = false;
    }
}

void Window::close() {
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (win) {
        glfwSetWindowShouldClose(win, GLFW_TRUE);
    }
}

bool Window::should_close() const {
    return rendering_device.window_should_close();
}

void Window::poll_events() {
    rendering_device.poll_events();
}

void Window::swap_buffers() {
    rendering_device.swap_buffers();
}

void Window::clear(const Color& p_color) {
    rendering_device.set_scissor_enabled(false);
    rendering_device.set_clear_color(p_color);
    rendering_device.clear_buffers(true, true, true);
}

void Window::set_position(const Point2i& p_pos) {
    position = p_pos;
    rendering_device.set_window_position(p_pos);
}

Point2i Window::get_position() const {
    return rendering_device.get_window_position();
}

void Window::set_size(const Size2i& p_size) {
    int clamped_w = (p_size.width < min_size.width) ? min_size.width : p_size.width;
    int clamped_h = (p_size.height < min_size.height) ? min_size.height : p_size.height;

    int title_padding = (type == Type::Editor) ? TITLE_BAR_HEIGHT : 0;
    Size2i physical_size(clamped_w, clamped_h + title_padding);

    size = physical_size;
    rendering_device.set_window_size(physical_size);
    update_viewports(physical_size.width, physical_size.height);
}

Size2i Window::get_size() const {
    Size2i physical_size = rendering_device.get_window_size();
    int title_padding = (type == Type::Editor) ? TITLE_BAR_HEIGHT : 0;
    int game_h = physical_size.height - title_padding;
    return Size2i(physical_size.width, game_h > 0 ? game_h : 0);
}

void Window::set_min_size(const Size2i& p_size) {
    min_size.width  = (p_size.width > 1) ? p_size.width : 1;
    min_size.height = (p_size.height > 1) ? p_size.height : 1;

    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (win) {
        int title_padding = (type == Type::Editor) ? TITLE_BAR_HEIGHT : 0;
        glfwSetWindowSizeLimits(
            win,
            min_size.width,
            min_size.height + title_padding,
            GLFW_DONT_CARE,
            GLFW_DONT_CARE
        );
    }
}

Size2i Window::get_os_window_size() const {
    return rendering_device.get_window_size();
}

/*modos de ventana*/

void Window::set_mode(Mode p_mode) {
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (!win || current_mode == p_mode) return;

    m_is_dragging = false;
    m_resize_direction = ResizeDirection::None;

    // Guarda posicion y tamano previos antes de abandonar el modo flotante
    if (current_mode == Mode::Windowed) {
        glfwGetWindowPos(win, &m_saved_windowed_pos.x, &m_saved_windowed_pos.y);
        glfwGetWindowSize(win, &m_saved_windowed_size.width, &m_saved_windowed_size.height);
    }

    current_mode = p_mode;

    switch (p_mode) {
        // Restaura geometria flotante guardada
        case Mode::Windowed: {
            glfwSetWindowMonitor(win, nullptr, m_saved_windowed_pos.x, m_saved_windowed_pos.y,
                                 m_saved_windowed_size.width, m_saved_windowed_size.height, 0);
            update_viewports(m_saved_windowed_size.width, m_saved_windowed_size.height);
            break;
        }
        // Minimiza mediante Win32 o GLFW segun la plataforma
        case Mode::Minimized: {
#if defined(_WIN32)
            HWND hwnd = glfwGetWin32Window(win);
            if (hwnd) {
                ShowWindow(hwnd, SW_MINIMIZE);
            } else {
                glfwIconifyWindow(win);
            }
#else
            glfwIconifyWindow(win);
#endif
            break;
        }
        // Ajusta la ventana al area util del monitor primario respetando la barra de tareas
        case Mode::Maximized: {
            GLFWmonitor* monitor = glfwGetPrimaryMonitor();
            if (monitor) {
                int mx, my, mw, mh;
                glfwGetMonitorWorkarea(monitor, &mx, &my, &mw, &mh);
                glfwSetWindowMonitor(win, nullptr, mx, my, mw, mh, 0);
                update_viewports(mw, mh);
            }
            break;
        }
        // Pantalla completa sin bordes cubriendo la resolucion total del monitor
        case Mode::Fullscreen: {
            GLFWmonitor* monitor = glfwGetPrimaryMonitor();
            if (monitor) {
                const GLFWvidmode* vm = glfwGetVideoMode(monitor);
                if (vm) {
                    glfwSetWindowMonitor(win, nullptr, 0, 0, vm->width, vm->height, 0);
                    update_viewports(vm->width, vm->height);
                }
            }
            break;
        }
        // Pantalla completa exclusiva con control directo de tasa de refresco
        case Mode::ExclusiveFullscreen: {
            GLFWmonitor* monitor = glfwGetPrimaryMonitor();
            if (monitor) {
                const GLFWvidmode* vm = glfwGetVideoMode(monitor);
                if (vm) {
                    glfwSetWindowMonitor(win, monitor, 0, 0, vm->width, vm->height, vm->refreshRate);
                    update_viewports(vm->width, vm->height);
                }
            }
            break;
        }
    }

#if defined(_WIN32)
    OSWindows::trim_memory();
#endif
}

void Window::minimize() { set_mode(Mode::Minimized); }
void Window::maximize() { set_mode(Mode::Maximized); }
void Window::restore()  { set_mode(Mode::Windowed); }

void Window::toggle_maximize() {
    if (current_mode == Mode::Maximized) {
        restore();
    } else {
        maximize();
    }
}

/*arrastre y redimensionado*/

void Window::start_dragging() {
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (!win || current_mode != Mode::Windowed) return;

#if defined(__linux__)
    // Delega el arrastre al compositor X11 (_NET_WM_MOVERESIZE_MOVE = 8)
    x11_start_moveresize(win, 8);
    return;
#endif

    m_is_dragging = true;
    double cx, cy;
    glfwGetCursorPos(win, &cx, &cy);
    glfwGetWindowPos(win, &m_drag_win_start_x, &m_drag_win_start_y);

    m_drag_screen_start_x = m_drag_win_start_x + cx;
    m_drag_screen_start_y = m_drag_win_start_y + cy;
}

void Window::update_dragging() {
    if (!m_is_dragging) return;
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (!win || current_mode != Mode::Windowed) {
        m_is_dragging = false;
        return;
    }

    double cx, cy;
    glfwGetCursorPos(win, &cx, &cy);

    int cur_win_x, cur_win_y;
    glfwGetWindowPos(win, &cur_win_x, &cur_win_y);

    int new_win_x = m_drag_win_start_x + static_cast<int>((cur_win_x + cx) - m_drag_screen_start_x);
    int new_win_y = m_drag_win_start_y + static_cast<int>((cur_win_y + cy) - m_drag_screen_start_y);

    glfwSetWindowPos(win, new_win_x, new_win_y);
}

void Window::stop_dragging() {
    if (m_is_dragging) {
        m_is_dragging = false;
#if defined(_WIN32)
        OSWindows::trim_memory();
#endif
    }
}

Window::ResizeDirection Window::hit_test_resize_borders(const Point2i& p_cursor_pos, int p_border_thickness) const {
    if (current_mode != Mode::Windowed) return ResizeDirection::None;

    Size2i sz = get_os_window_size();
    int dir = static_cast<int>(ResizeDirection::None);

    // Evalua cercania a los bordes horizontales
    if (p_cursor_pos.x >= 0 && p_cursor_pos.x <= p_border_thickness) {
        dir |= static_cast<int>(ResizeDirection::Left);
    } else if (p_cursor_pos.x >= sz.width - p_border_thickness && p_cursor_pos.x <= sz.width) {
        dir |= static_cast<int>(ResizeDirection::Right);
    }

    // Evalua cercania a los bordes verticales
    if (p_cursor_pos.y >= 0 && p_cursor_pos.y <= p_border_thickness) {
        dir |= static_cast<int>(ResizeDirection::Top);
    } else if (p_cursor_pos.y >= sz.height - p_border_thickness && p_cursor_pos.y <= sz.height) {
        dir |= static_cast<int>(ResizeDirection::Bottom);
    }

    return static_cast<ResizeDirection>(dir);
}

void Window::update_cursor_icon(ResizeDirection p_dir) {
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (!win) return;

    // Selecciona el cursor del sistema segun la orientacion del borde bajo el puntero
    if (p_dir == ResizeDirection::Left || p_dir == ResizeDirection::Right) {
        glfwSetCursor(win, m_cursor_hresize);
    } else if (p_dir == ResizeDirection::Top || p_dir == ResizeDirection::Bottom) {
        glfwSetCursor(win, m_cursor_vresize);
    } else if (p_dir == ResizeDirection::TopLeft || p_dir == ResizeDirection::BottomRight) {
        glfwSetCursor(win, m_cursor_nwse);
    } else if (p_dir == ResizeDirection::TopRight || p_dir == ResizeDirection::BottomLeft) {
        glfwSetCursor(win, m_cursor_nesw);
    } else {
        glfwSetCursor(win, m_cursor_arrow);
    }
}

void Window::start_resizing(ResizeDirection p_dir) {
    if (p_dir == ResizeDirection::None || current_mode != Mode::Windowed) return;
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (!win) return;

#if defined(__linux__)
    // Mapeo de direcciones a constantes EWMH _NET_WM_MOVERESIZE en X11
    int ewmh_dir = -1;
    switch (p_dir) {
        case ResizeDirection::TopLeft:     ewmh_dir = 0; break;
        case ResizeDirection::Top:         ewmh_dir = 1; break;
        case ResizeDirection::TopRight:    ewmh_dir = 2; break;
        case ResizeDirection::Right:       ewmh_dir = 3; break;
        case ResizeDirection::BottomRight: ewmh_dir = 4; break;
        case ResizeDirection::Bottom:      ewmh_dir = 5; break;
        case ResizeDirection::BottomLeft:  ewmh_dir = 6; break;
        case ResizeDirection::Left:        ewmh_dir = 7; break;
        default: break;
    }

    if (ewmh_dir != -1) {
        x11_start_moveresize(win, ewmh_dir);
        return;
    }
#endif

    m_resize_direction = p_dir;
    double cx, cy;
    glfwGetCursorPos(win, &cx, &cy);
    glfwGetWindowPos(win, &m_resize_win_start_x, &m_resize_win_start_y);
    glfwGetWindowSize(win, &m_resize_win_start_w, &m_resize_win_start_h);

    m_resize_screen_start_x = m_resize_win_start_x + cx;
    m_resize_screen_start_y = m_resize_win_start_y + cy;
}

void Window::update_resizing() {
    if (m_resize_direction == ResizeDirection::None) return;
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (!win || current_mode != Mode::Windowed) {
        m_resize_direction = ResizeDirection::None;
        return;
    }

    double cx, cy;
    glfwGetCursorPos(win, &cx, &cy);

    int cur_win_x, cur_win_y;
    glfwGetWindowPos(win, &cur_win_x, &cur_win_y);

    int delta_x = static_cast<int>((cur_win_x + cx) - m_resize_screen_start_x);
    int delta_y = static_cast<int>((cur_win_y + cy) - m_resize_screen_start_y);

    int new_x = m_resize_win_start_x;
    int new_y = m_resize_win_start_y;
    int new_w = m_resize_win_start_w;
    int new_h = m_resize_win_start_h;

    int title_padding = (type == Type::Editor) ? TITLE_BAR_HEIGHT : 0;
    const int min_w = min_size.width;
    const int min_h = min_size.height + title_padding;

    int dir = static_cast<int>(m_resize_direction);

    // Expande o contrae el borde derecho respetando el ancho minimo
    if (dir & static_cast<int>(ResizeDirection::Right)) {
        new_w = m_resize_win_start_w + delta_x;
        if (new_w < min_w) new_w = min_w;
    }

    // Expande o contrae el borde inferior respetando el alto minimo
    if (dir & static_cast<int>(ResizeDirection::Bottom)) {
        new_h = m_resize_win_start_h + delta_y;
        if (new_h < min_h) new_h = min_h;
    }

    // Desplaza el origen X al redimensionar desde el borde izquierdo
    if (dir & static_cast<int>(ResizeDirection::Left)) {
        int target_w = m_resize_win_start_w - delta_x;
        if (target_w >= min_w) {
            new_w = target_w;
            new_x = m_resize_win_start_x + delta_x;
        } else {
            new_w = min_w;
            new_x = m_resize_win_start_x + (m_resize_win_start_w - min_w);
        }
    }

    // Desplaza el origen Y al redimensionar desde el borde superior
    if (dir & static_cast<int>(ResizeDirection::Top)) {
        int target_h = m_resize_win_start_h - delta_y;
        if (target_h >= min_h) {
            new_h = target_h;
            new_y = m_resize_win_start_y + delta_y;
        } else {
            new_h = min_h;
            new_y = m_resize_win_start_y + (m_resize_win_start_h - min_h);
        }
    }

    glfwSetWindowPos(win, new_x, new_y);
    glfwSetWindowSize(win, new_w, new_h);
    update_viewports(new_w, new_h);
}

void Window::stop_resizing() {
    if (m_resize_direction != ResizeDirection::None) {
        m_resize_direction = ResizeDirection::None;
#if defined(_WIN32)
        OSWindows::trim_memory();
#endif
    }
}

/*interaccion y barra de titulo*/

void Window::process_window_interaction() {
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (!win) return;

    Size2i win_sz = get_os_window_size();
    if (win_sz.width <= 0 || win_sz.height <= 0) return;

    constexpr float BAR_HEIGHT = static_cast<float>(TITLE_BAR_HEIGHT);
    constexpr float BTN_WIDTH = 34.0f;
    constexpr int RESIZE_MARGIN = 6;

    double mx, my;
    glfwGetCursorPos(win, &mx, &my);
    Point2i cursor_pos(static_cast<int>(mx), static_cast<int>(my));

    int mouse_left = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT);
    bool just_pressed = (mouse_left == GLFW_PRESS && m_prev_mouse_left == GLFW_RELEASE);
    m_prev_mouse_left = mouse_left;

    float w = static_cast<float>(win_sz.width);
    bool in_bar = (my >= 0.0 && my <= BAR_HEIGHT);

    // Cachea el estado hover de los controles para reutilizarlo en draw_title_bar
    m_hover_close = in_bar && (mx >= w - BTN_WIDTH && mx <= w);
    m_hover_max   = in_bar && (mx >= w - BTN_WIDTH * 2.0f && mx < w - BTN_WIDTH);
    m_hover_min   = in_bar && (mx >= w - BTN_WIDTH * 3.0f && mx < w - BTN_WIDTH * 2.0f);

    ResizeDirection hover_dir = hit_test_resize_borders(cursor_pos, RESIZE_MARGIN);

    // Actualiza el icono del cursor cuando no hay arrastre ni redimensionado activo
    if (m_resize_direction == ResizeDirection::None && !m_is_dragging) {
        if (!m_hover_close && !m_hover_max && !m_hover_min) {
            update_cursor_icon(hover_dir);
        } else {
            update_cursor_icon(ResizeDirection::None);
        }
    }

    // Despacha acciones de barra de titulo, bordes y doble clic al presionar el boton izquierdo
    if (just_pressed) {
        if (!m_is_dragging && m_resize_direction == ResizeDirection::None) {
            if (type == Type::Editor && m_hover_close) {
                close();
            } else if (type == Type::Editor && m_hover_max) {
                toggle_maximize();
            } else if (type == Type::Editor && m_hover_min) {
                minimize();
            } else if (hover_dir != ResizeDirection::None) {
                start_resizing(hover_dir);
            } else if (type == Type::Editor && my <= BAR_HEIGHT) {
                double current_time = glfwGetTime();
                if (current_time - m_last_titlebar_click_time <= 0.28) {
                    toggle_maximize();
                    m_last_titlebar_click_time = 0.0;
                } else {
                    m_last_titlebar_click_time = current_time;
                    start_dragging();
                }
            }
        }
    } else if (mouse_left == GLFW_RELEASE) {
        stop_dragging();
        stop_resizing();
    }
}

void Window::draw_title_bar(RenderingGeometry& p_geometry) {
    Size2i win_sz = get_os_window_size();
    if (win_sz.width < 150 || win_sz.height < TITLE_BAR_HEIGHT) return;

    constexpr float BAR_HEIGHT = static_cast<float>(TITLE_BAR_HEIGHT);
    constexpr float BTN_WIDTH = 34.0f;

    Rect2 rect_close(static_cast<float>(win_sz.width) - BTN_WIDTH, 0.0f, BTN_WIDTH, BAR_HEIGHT);
    Rect2 rect_max(static_cast<float>(win_sz.width) - (BTN_WIDTH * 2.0f), 0.0f, BTN_WIDTH, BAR_HEIGHT);
    Rect2 rect_min(static_cast<float>(win_sz.width) - (BTN_WIDTH * 3.0f), 0.0f, BTN_WIDTH, BAR_HEIGHT);

    p_geometry.draw_rect(Rect2(0, 0, static_cast<float>(win_sz.width), BAR_HEIGHT), Color(0.10f, 0.10f, 0.13f, 1.0f), true);

    float icon_offset_x = 8.0f;
    // Dibuja el icono del motor si fue cargado en GPU
    if (m_icon_loaded) {
        constexpr float ICON_SIZE = 18.0f;
        float icon_y = (BAR_HEIGHT - ICON_SIZE) * 0.5f;
        m_title_bar_icon.draw(&p_geometry, Rect2(icon_offset_x, icon_y, ICON_SIZE, ICON_SIZE));
        icon_offset_x += ICON_SIZE + 8.0f;
    }

    // Dibuja el titulo centrado verticalmente en la barra
    if (m_title_bar_font.is_valid()) {
        float text_y = (BAR_HEIGHT - m_title_bar_font->get_line_height()) * 0.5f;
        m_title_bar_font->draw_text(&p_geometry, Vector2(icon_offset_x, text_y), title, Color(0.85f, 0.85f, 0.90f, 1.0f));
    }

    Color bg_close = m_hover_close ? Color(0.88f, 0.18f, 0.18f, 1.0f) : Color(0.10f, 0.10f, 0.13f, 0.0f);
    Color bg_max   = m_hover_max   ? Color(0.25f, 0.25f, 0.32f, 1.0f) : Color(0.10f, 0.10f, 0.13f, 0.0f);
    Color bg_min   = m_hover_min   ? Color(0.25f, 0.25f, 0.32f, 1.0f) : Color(0.10f, 0.10f, 0.13f, 0.0f);

    p_geometry.draw_rect(rect_close, bg_close, true);
    p_geometry.draw_rect(rect_max, bg_max, true);
    p_geometry.draw_rect(rect_min, bg_min, true);

    Color icon_color(0.85f, 0.85f, 0.88f, 1.0f);
    float cy = BAR_HEIGHT * 0.5f;

    float min_cx = rect_min.position.x + (BTN_WIDTH * 0.5f);
    p_geometry.draw_line(Vector2(min_cx - 4.5f, cy), Vector2(min_cx + 4.5f, cy), icon_color, 1.2f);

    float max_cx = rect_max.position.x + (BTN_WIDTH * 0.5f);
    // Alterna entre glifo de maximizar y glifo de restaurar
    if (current_mode != Mode::Maximized) {
        p_geometry.draw_rect(Rect2(max_cx - 4.5f, cy - 4.5f, 9.0f, 9.0f), icon_color, false);
    } else {
        p_geometry.draw_rect(Rect2(max_cx - 2.5f, cy - 5.5f, 7.0f, 7.0f), icon_color, false);
        p_geometry.draw_rect(Rect2(max_cx - 5.5f, cy - 2.5f, 7.0f, 7.0f), icon_color, false);
    }

    float close_cx = rect_close.position.x + (BTN_WIDTH * 0.5f);
    p_geometry.draw_line(Vector2(close_cx - 4.0f, cy - 4.0f), Vector2(close_cx + 4.0f, cy + 4.0f), icon_color, 1.2f);
    p_geometry.draw_line(Vector2(close_cx + 4.0f, cy - 4.0f), Vector2(close_cx - 4.0f, cy + 4.0f), icon_color, 1.2f);
}

/*viewports y bucle de renderizado*/

bool Window::is_minimized_native() const {
    if (current_mode == Mode::Minimized) return true;

    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (!win) return true;

#if defined(_WIN32)
    HWND hwnd = glfwGetWin32Window(win);
    return hwnd && IsIconic(hwnd) != 0;
#else
    return glfwGetWindowAttrib(win, GLFW_ICONIFIED) != 0;
#endif
}

bool Window::sync_framebuffer_and_viewports(int& r_fb_w, int& r_fb_h) {
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (win) {
        glfwGetFramebufferSize(win, &r_fb_w, &r_fb_h);
    } else {
        r_fb_w = size.width;
        r_fb_h = size.height;
    }

    int min_required_h = (type == Type::Editor) ? TITLE_BAR_HEIGHT : 0;
    if (r_fb_w <= 0 || r_fb_h <= min_required_h) {
        return false;
    }

    // Actualiza metricas y viewports solo si el framebuffer cambio respecto al frame previo
    if (r_fb_w != size.width || r_fb_h != size.height) {
        size = Size2i(r_fb_w, r_fb_h);
        rendering_device.set_screen_size(size);
        update_viewports(r_fb_w, r_fb_h);
    }

    return true;
}

void Window::update_viewports(int p_fb_w, int p_fb_h) {
    if (p_fb_w <= 0 || p_fb_h <= 0) return;

    float title_h = (type == Type::Editor) ? static_cast<float>(TITLE_BAR_HEIGHT) : 0.0f;
    float client_h = static_cast<float>(p_fb_h) - title_h;
    if (client_h < 1.0f) client_h = 1.0f;
    float width = static_cast<float>(p_fb_w);

    m_title_bar_viewport.set_screen_rect(Rect2(Vector2(0.0f, 0.0f), Vector2(width, title_h)));
    m_game_viewport.set_screen_rect(Rect2(Vector2(0.0f, title_h), Vector2(width, client_h)));
}

void Window::render_frame_passes(const FrameCallback& p_frame_callback, double p_delta, int p_fb_w, int p_fb_h) {
    int min_required_h = (type == Type::Editor) ? TITLE_BAR_HEIGHT : 0;
    if (m_is_rendering || p_fb_w <= 0 || p_fb_h <= min_required_h) return;

    m_is_rendering = true;
    clear(Color(0.08f, 0.08f, 0.10f, 1.0f));

    // Pase principal del lienzo de juego o escena
    m_game_viewport.bind(&rendering_device, p_fb_h);
    m_geometry.begin();
    if (p_frame_callback) {
        p_frame_callback(p_delta);
    }
    m_geometry.flush();
    m_game_viewport.unbind(&rendering_device);

    // Pase secundario para la barra de titulo personalizada en modo Editor
    if (type == Type::Editor) {
        m_title_bar_viewport.bind(&rendering_device, p_fb_h);
        m_geometry.begin();
        draw_title_bar(m_geometry);
        m_geometry.flush();
        m_title_bar_viewport.unbind(&rendering_device);
    }

    m_is_rendering = false;
}

void Window::process_frame(double p_delta) {
    if (!rendering_device.get_native_handle() || should_close()) return;

    rendering_device.make_current();

    int fb_w = 0, fb_h = 0;
    if (is_minimized_native() || !sync_framebuffer_and_viewports(fb_w, fb_h)) {
        return;
    }

    process_window_interaction();

    // Aplica desplazamiento o redimensionado manual cuando corresponde
    if (m_is_dragging) {
        update_dragging();
    } else if (m_resize_direction != ResizeDirection::None) {
        update_resizing();
    }

    if (should_close() || is_minimized_native()) return;

    if (sync_framebuffer_and_viewports(fb_w, fb_h)) {
        render_frame_passes(m_frame_callback, p_delta, fb_w, fb_h);
        swap_buffers();
    }
}

void Window::run(FrameCallback p_frame_callback) {
#if defined(_WIN32)
    OSWindows::initialize_system_timer();
    uint32_t startup_warmup_frames = 0;
#endif

    Time::init();
    set_frame_callback(std::move(p_frame_callback));

    while (!should_close()) {
        Time::update();
        Input::update();
        poll_events();

        if (should_close()) break;

        process_frame(Time::get_process_delta());

#if defined(_WIN32)
        // Purga el working set tras los primeros frames de arranque
        if (startup_warmup_frames < 3) {
            startup_warmup_frames++;
            if (startup_warmup_frames == 3) {
                OSWindows::trim_memory();
            }
        }
#endif

        Time::delay_to_target_fps();
    }

    set_frame_callback(nullptr);

#if defined(_WIN32)
    OSWindows::restore_system_timer();
#endif
}

/*registro de clase*/

void Window::_bind_methods() {
    ClassDB::add_property("title", &Window::set_title, &Window::get_title);
    ClassDB::add_property("position", &Window::set_position, &Window::get_position);
    ClassDB::add_property("size", &Window::set_size, &Window::get_size);
    ClassDB::add_property("min_size", &Window::set_min_size, &Window::get_min_size);
    ClassDB::add_property("vsync", &Window::set_vsync, &Window::is_vsync_enabled);
    ClassDB::add_property("content_scale_size", &Window::set_content_scale_size, &Window::get_content_scale_size);
    ClassDB::add_property("content_scale_factor", &Window::set_content_scale_factor, &Window::get_content_scale_factor);
}