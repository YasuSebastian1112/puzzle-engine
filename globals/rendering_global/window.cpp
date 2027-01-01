// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "window.h"

#if defined(__linux__) && !defined(__EMSCRIPTEN__)
// aisla tipos globales de xlib para evitar colisiones con las clases del motor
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

// delega el arrastre o redimensionado al gestor de ventanas x11 mediante protocolo ewmh
static bool x11_start_moveresize(GLFWwindow* p_win, int p_direction) {
    Display* display = glfwGetX11Display();
    if (!display) return false; // respaldo automatico en sesiones Wayland

    X11Window x11_win = glfwGetX11Window(p_win);
    if (!x11_win) return false;

    X11Window root_ret, child_ret;
    int root_x = 0, root_y = 0, win_x = 0, win_y = 0;
    unsigned int mask = 0;
    XQueryPointer(display, DefaultRootWindow(display), &root_ret, &child_ret, &root_x, &root_y, &win_x, &win_y, &mask);

    // libera el agarre del puntero antes de ceder el control al compositor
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
    return true;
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
#include "platform/linux/os_linux.h"
#endif

#include <GLFW/glfw3.h>
#include "classes/interface/interface.h"
#include "classes/spatial_2d.h"
#include "classes/2d/camera_2d.h"
#include "globals/input/input.h"
#include "core/time/engine_time.h"
#include "licenses_generated/logo.h"
#include "core/scene_tree.h"
#include "core/class_db.h"
#include <algorithm>
#include <cmath>
#include <vector>

#if defined(_WIN32)
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include <windows.h>
#include "platform/windows/os_windows.h"
#endif

/*utilidades internas de renderizado de escenas*/

// busca la primera Camera2D habilitada y visible dentro del arbol de escena
static Camera2D* find_active_camera_2d(Node* p_node) {
    if (!p_node) return nullptr;

    if (Camera2D* cam = Object::cast_to<Camera2D>(p_node)) {
        if (cam->is_enabled() && cam->is_visible_in_tree()) {
            return cam;
        }
    }

    for (Node* child : p_node->get_children()) {
        if (Camera2D* found = find_active_camera_2d(child)) {
            return found;
        }
    }
    return nullptr;
}

// recolecta nodos Spatial2D visibles respetando ramas ocultas para ordenarlos por z_index
static void collect_spatial_2d_nodes(Node* p_node, std::vector<Spatial2D*>& r_out) {
    if (!p_node) return;

    if (Spatial2D* sp = Object::cast_to<Spatial2D>(p_node)) {
        if (!sp->is_visible()) return;
        r_out.push_back(sp);
    }

    for (Node* child : p_node->get_children()) {
        collect_spatial_2d_nodes(child, r_out);
    }
}

// recorre el arbol para dibujar interfaces aunque el nodo raiz sea un Node o Node2D
static void draw_scene_interfaces(Node* p_node, RenderingGeometry* p_geometry) {
    if (!p_node || !p_geometry) return;

    if (Interface* ui = Object::cast_to<Interface>(p_node)) {
        ui->propagate_draw(p_geometry);
        return;
    }

    for (Node* child : p_node->get_children()) {
        draw_scene_interfaces(child, p_geometry);
    }
}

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
    // libera cursores nativos, estado de entrada y hooks mientras el handle sigue vigente
    if (win) {
        Input::on_window_hovered(win, false);
        Input::on_window_focused(win, false);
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

    // libera textura del icono antes de destruir el contexto opengl
    if (m_icon_loaded) {
        m_title_bar_icon.release();
        m_icon_loaded = false;
    }

    m_title_bar_font  = nullptr;
    m_title_bar_style = nullptr;
    m_icon_close      = nullptr;
    m_icon_maximize   = nullptr;
    m_icon_restore    = nullptr;
    m_icon_minimize   = nullptr;
    rendering_device.destroy_window();
}

bool Window::initialize(const String& p_title, const Size2i& p_size, const Point2i& p_pos, Type p_type) {
    title    = p_title;
    type     = p_type;
    position = p_pos;

    // activa modo de bajo consumo por defecto en ventanas de tipo editor
    m_low_processor_mode = (type == Type::Editor);
    m_needs_redraw       = true;
    m_needs_update       = true;

    m_game_viewport.set_base_size(p_size);

    int title_padding = has_custom_title_bar() ? TITLE_BAR_HEIGHT : 0;
    Size2i physical_window_size(p_size.width, p_size.height + title_padding);

    size                  = physical_window_size;
    m_saved_windowed_pos  = p_pos;
    m_saved_windowed_size = physical_window_size;

    if (!rendering_device.create_window(p_title, physical_window_size, p_pos)) {
        return false;
    }

    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (win) {
#if !defined(__EMSCRIPTEN__)
        set_min_size(min_size);
        rendering_device.set_vsync(vsync);

        // crea los cursores estandar del sistema para redimensionado en bordes
        m_cursor_arrow   = glfwCreateStandardCursor(GLFW_ARROW_CURSOR);
        m_cursor_hresize = glfwCreateStandardCursor(GLFW_HRESIZE_CURSOR);
        m_cursor_vresize = glfwCreateStandardCursor(GLFW_VRESIZE_CURSOR);
        m_cursor_nesw    = glfwCreateStandardCursor(GLFW_RESIZE_NESW_CURSOR);
        m_cursor_nwse    = glfwCreateStandardCursor(GLFW_RESIZE_NWSE_CURSOR);
        m_current_cursor = m_cursor_arrow;
#endif

        glfwSetWindowUserPointer(win, this);

        // sincroniza framebuffer y viewports cuando el sistema operativo cambia el tamano
        glfwSetFramebufferSizeCallback(win, [](GLFWwindow* p_win, int width, int height) {
            Window* self = static_cast<Window*>(glfwGetWindowUserPointer(p_win));
            if (!self || width <= 0 || height <= 0) return;

            self->size = Size2i(width, height);
            self->rendering_device.set_screen_size(Size2i(width, height));
            self->rendering_device.set_viewport(Point2i(0, 0), Size2i(width, height));
            self->update_viewports(width, height);
            self->request_redraw();
        });

        // dispara repintado inmediato durante eventos modales de ventana
        glfwSetWindowRefreshCallback(win, [](GLFWwindow* p_win) {
            Window* self = static_cast<Window*>(glfwGetWindowUserPointer(p_win));
            if (!self) return;

            self->request_redraw();
            self->rendering_device.trigger_frame_update();
        });

        // sincroniza el modo de ventana al minimizar o restaurar desde el sistema operativo
        glfwSetWindowIconifyCallback(win, [](GLFWwindow* p_win, int p_iconified) {
            Window* self = static_cast<Window*>(glfwGetWindowUserPointer(p_win));
            if (!self) return;

            if (p_iconified) {
                self->current_mode = Mode::Minimized;
            } else {
                int is_max = glfwGetWindowAttrib(p_win, GLFW_MAXIMIZED);
                self->current_mode = is_max ? Mode::Maximized : Mode::Windowed;
                self->request_redraw();
            }
        });

        // sincroniza el modo de ventana al maximizar mediante atajos del sistema operativo
        glfwSetWindowMaximizeCallback(win, [](GLFWwindow* p_win, int p_maximized) {
            Window* self = static_cast<Window*>(glfwGetWindowUserPointer(p_win));
            if (!self) return;

            self->current_mode = p_maximized ? Mode::Maximized : Mode::Windowed;
            self->request_redraw();
        });

        // movimiento de cursor: solicita pase de logica y transforma a coordenadas locales del viewport
        glfwSetCursorPosCallback(win, [](GLFWwindow* p_win, double xpos, double ypos) {
            Window* self = static_cast<Window*>(glfwGetWindowUserPointer(p_win));
            if (!self) return;

            self->request_update();
            Input::on_window_hovered(p_win, true);
            Vector2 local = self->m_game_viewport.to_local(Vector2(static_cast<float>(xpos), static_cast<float>(ypos)));
            Input::on_mouse_moved_event(static_cast<double>(local.x), static_cast<double>(local.y));
        });

        // entrada y salida del cursor: solo pase de logica (un cambio visual pedira queue_redraw)
        glfwSetCursorEnterCallback(win, [](GLFWwindow* p_win, int p_entered) {
            if (Window* self = static_cast<Window*>(glfwGetWindowUserPointer(p_win))) {
                self->request_update();
            }
            Input::on_window_hovered(p_win, p_entered != 0);
        });

        // registra cambios de foco por ventana y repinta indicadores de foco
        glfwSetWindowFocusCallback(win, [](GLFWwindow* p_win, int p_focused) {
            if (Window* self = static_cast<Window*>(glfwGetWindowUserPointer(p_win))) {
                self->request_redraw();
            }
            Input::on_window_focused(p_win, p_focused != 0);
        });

        if (glfwGetWindowAttrib(win, GLFW_FOCUSED) == GLFW_TRUE) {
            Input::on_window_focused(win, true);
        }

        // eventos de mouse y teclado: despiertan la logica; el render ocurre solo si hay cambio visual
        glfwSetMouseButtonCallback(win, [](GLFWwindow* p_win, int button, int action, int) {
            if (Window* self = static_cast<Window*>(glfwGetWindowUserPointer(p_win))) {
                self->request_update();
            }
            Input::on_mouse_button_event(button, action);
        });

        glfwSetScrollCallback(win, [](GLFWwindow* p_win, double xoffset, double yoffset) {
            if (Window* self = static_cast<Window*>(glfwGetWindowUserPointer(p_win))) {
                self->request_update();
            }
            Input::on_mouse_scrolled_event(xoffset, yoffset);
        });

        glfwSetKeyCallback(win, [](GLFWwindow* p_win, int key, int, int action, int mods) {
            if (Window* self = static_cast<Window*>(glfwGetWindowUserPointer(p_win))) {
                self->request_update();
                if (self->_handle_platform_key_shortcut(key, action, mods)) {
                    return;
                }
            }
            Input::on_key_event(key, action);
        });

        glfwSetCharCallback(win, [](GLFWwindow* p_win, unsigned int codepoint) {
            if (Window* self = static_cast<Window*>(glfwGetWindowUserPointer(p_win))) {
                self->request_update();
            }
            Input::on_char_event(codepoint);
        });

#if defined(_WIN32)
        HWND hwnd = glfwGetWin32Window(win);
        enable_native_windows_snap(hwnd);
#endif
    }

#if !defined(__EMSCRIPTEN__)
    // carga los recursos visuales por defecto de la barra de titulo en modo editor y juego
    if (type == Type::Editor || type == Type::Game) {
        set_icon_from_memory(EmbeddedAssets::PUZZLE_LOGO_PNG, EmbeddedAssets::PUZZLE_LOGO_PNG_SIZE);
        m_title_bar_font = FontResource::get_default_font(14);
    }
#endif

    update_viewports(physical_window_size.width, physical_window_size.height);
    return true;
}

void Window::close() {
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (win) {
        glfwSetWindowShouldClose(win, GLFW_TRUE);
#if !defined(__EMSCRIPTEN__)
        glfwHideWindow(win);
        glfwPostEmptyEvent();
#endif
    }
}

bool Window::should_close() const {
    return rendering_device.window_should_close();
}

void Window::poll_events() {
    rendering_device.poll_events();
}

void Window::wait_events_timeout(double p_timeout_seconds) {
    rendering_device.wait_events_timeout(p_timeout_seconds);
}

void Window::swap_buffers() {
    rendering_device.swap_buffers();
}

void Window::clear(const Color& p_color) {
    rendering_device.set_scissor_enabled(false);
    rendering_device.set_clear_color(p_color);
    rendering_device.clear_buffers(true, true, true);
}

/*propiedades de ventana*/

void Window::set_title(const String& p_title) {
    if (title != p_title) {
        title = p_title;
        rendering_device.set_window_title(p_title);
        request_redraw();
    }
}

void Window::set_vsync(bool p_enabled) {
    vsync = p_enabled;
    rendering_device.set_vsync(p_enabled);
}

bool Window::set_icon(const String& p_filepath) {
    clear_icon();
    if (m_title_bar_icon.load_from_file(p_filepath.c_str(), false)) {
        m_icon_loaded = true;
        request_redraw();
        return true;
    }
    return false;
}

bool Window::set_icon_from_memory(const uint8_t* p_buffer, size_t p_size) {
    clear_icon();
    if (m_title_bar_icon.load_from_memory(p_buffer, p_size, false)) {
        m_icon_loaded = true;
        request_redraw();
        return true;
    }
    return false;
}

void Window::clear_icon() {
    if (m_icon_loaded) {
        m_title_bar_icon.release();
        m_icon_loaded = false;
        request_redraw();
    }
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

    int title_padding = has_custom_title_bar() ? TITLE_BAR_HEIGHT : 0;
    Size2i physical_size(clamped_w, clamped_h + title_padding);

    size = physical_size;
    rendering_device.set_window_size(physical_size);
    update_viewports(physical_size.width, physical_size.height);
    request_redraw();
}

Size2i Window::get_size() const {
    Size2i physical_size = rendering_device.get_window_size();
    int title_padding = has_custom_title_bar() ? TITLE_BAR_HEIGHT : 0;
    int game_h = physical_size.height - title_padding;
    return Size2i(physical_size.width, game_h > 0 ? game_h : 0);
}

void Window::set_min_size(const Size2i& p_size) {
    min_size.width  = (p_size.width > 1) ? p_size.width : 1;
    min_size.height = (p_size.height > 1) ? p_size.height : 1;

    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (win) {
        int title_padding = has_custom_title_bar() ? TITLE_BAR_HEIGHT : 0;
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

/*personalizacion de barra de titulo*/

void Window::set_title_bar_color(const Color& p_color) {
    m_title_bar_bg_color = p_color;
    m_title_bar_bg_mode = TitleBarBackgroundMode::Solid;
    request_redraw();
}

void Window::set_title_bar_gradient(const Color& p_start, const Color& p_end, bool p_vertical) {
    m_title_bar_bg_color = p_start;
    m_title_bar_bg_color_end = p_end;
    m_title_bar_bg_mode = p_vertical
        ? TitleBarBackgroundMode::GradientVertical
        : TitleBarBackgroundMode::GradientHorizontal;
    request_redraw();
}

void Window::set_title_bar_style(const Ref<StyleBox>& p_style) {
    m_title_bar_style = p_style;
    m_title_bar_bg_mode = m_title_bar_style.is_valid()
        ? TitleBarBackgroundMode::StyleBox
        : TitleBarBackgroundMode::Solid;
    request_redraw();
}

void Window::reset_title_bar_theme() {
    m_title_alignment             = TitleAlignment::Left;
    m_title_bar_bg_mode           = TitleBarBackgroundMode::Solid;
    m_title_bar_bg_color          = Color(0.10f, 0.10f, 0.13f, 1.0f);
    m_title_bar_bg_color_end      = Color(0.10f, 0.10f, 0.13f, 1.0f);
    m_title_bar_border_color      = Color(0.0f, 0.0f, 0.0f, 0.0f);
    m_title_bar_text_color        = Color(0.85f, 0.85f, 0.90f, 1.0f);
    m_title_bar_icon_color        = Color(0.85f, 0.85f, 0.88f, 1.0f);
    m_title_bar_btn_hover_color   = Color(0.25f, 0.25f, 0.32f, 1.0f);
    m_title_bar_close_hover_color = Color(0.88f, 0.18f, 0.18f, 1.0f);
    m_title_bar_style             = nullptr;
    m_title_bar_font              = FontResource::get_default_font(14);
    m_icon_close                  = nullptr;
    m_icon_maximize               = nullptr;
    m_icon_restore                = nullptr;
    m_icon_minimize               = nullptr;
    m_show_icon                   = true;
    request_redraw();
}

/*modos de ventana y atajos de plataforma*/

bool Window::_handle_platform_key_shortcut(int p_key, int p_action, int p_mods) {
#if defined(__EMSCRIPTEN__)
    (void)p_key; (void)p_action; (void)p_mods;
    return false;
#else
    if (p_action != GLFW_PRESS) return false;

    const bool alt   = (p_mods & GLFW_MOD_ALT) != 0;
    const bool super = (p_mods & GLFW_MOD_SUPER) != 0;
    const bool ctrl  = (p_mods & GLFW_MOD_CONTROL) != 0;

    // Alt + F4: cerrar ventana sin bordes
    if (alt && p_key == GLFW_KEY_F4) {
        close();
        return true;
    }

    // F11 o Alt + Enter (en modo juego): alternar pantalla completa
    if (p_key == GLFW_KEY_F11 || (alt && p_key == GLFW_KEY_ENTER && type == Type::Game)) {
        toggle_fullscreen();
        return true;
    }

    // Super + Arriba o Alt + F10: alternar maximizado
    if ((super && !ctrl && !alt && p_key == GLFW_KEY_UP) || (alt && p_key == GLFW_KEY_F10)) {
        toggle_maximize();
        return true;
    }

    // Super + Abajo o Alt + F9: restaurar si estaba maximizada/fullscreen, o minimizar
    if ((super && !ctrl && !alt && p_key == GLFW_KEY_DOWN) || (alt && p_key == GLFW_KEY_F9)) {
        if (current_mode == Mode::Maximized || is_fullscreen()) {
            restore();
        } else {
            minimize();
        }
        return true;
    }

    // Super + Izquierda / Derecha: acoplar a mitad del monitor (estilo Snap Assist / XFCE)
    if (super && !ctrl && !alt && p_key == GLFW_KEY_LEFT) {
        snap_left();
        return true;
    }
    if (super && !ctrl && !alt && p_key == GLFW_KEY_RIGHT) {
        snap_right();
        return true;
    }

    return false;
#endif
}

void Window::set_mode(Mode p_mode) {
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (!win || current_mode == p_mode) return;

    m_is_dragging = false;
    m_resize_direction = ResizeDirection::None;

    // guarda posicion y tamano previos antes de abandonar el modo flotante
    if (current_mode == Mode::Windowed) {
        glfwGetWindowPos(win, &m_saved_windowed_pos.x, &m_saved_windowed_pos.y);
        glfwGetWindowSize(win, &m_saved_windowed_size.width, &m_saved_windowed_size.height);
    }

    current_mode = p_mode;

    switch (p_mode) {
        case Mode::Windowed: {
            glfwSetWindowMonitor(win, nullptr, m_saved_windowed_pos.x, m_saved_windowed_pos.y,
                                 m_saved_windowed_size.width, m_saved_windowed_size.height, 0);
            update_viewports(m_saved_windowed_size.width, m_saved_windowed_size.height);
            break;
        }
        case Mode::Minimized: {
#if defined(_WIN32)
            HWND hwnd = glfwGetWin32Window(win);
            if (hwnd) ShowWindow(hwnd, SW_MINIMIZE);
            else      glfwIconifyWindow(win);
#else
            glfwIconifyWindow(win);
#endif
            break;
        }
        case Mode::Maximized: {
            // ajusta la ventana al area util del monitor primario respetando la barra de tareas
            GLFWmonitor* monitor = glfwGetPrimaryMonitor();
            if (monitor) {
                int mx = 0, my = 0, mw = 0, mh = 0;
                glfwGetMonitorWorkarea(monitor, &mx, &my, &mw, &mh);
                glfwSetWindowMonitor(win, nullptr, mx, my, mw, mh, 0);
                update_viewports(mw, mh);
            }
            break;
        }
        case Mode::Fullscreen: {
            // pantalla completa sin bordes cubriendo la resolucion total del monitor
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
        case Mode::ExclusiveFullscreen: {
            // pantalla completa exclusiva con control directo de tasa de refresco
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

    request_redraw();

#if defined(_WIN32)
    OSWindows::trim_memory();
#elif defined(__linux__) && !defined(__EMSCRIPTEN__)
    OSLinux::trim_memory();
#endif
}

void Window::minimize() { set_mode(Mode::Minimized); }
void Window::maximize() { set_mode(Mode::Maximized); }
void Window::restore()  { set_mode(Mode::Windowed); }

void Window::toggle_maximize() {
    if (current_mode == Mode::Maximized) restore();
    else                                 maximize();
}

void Window::toggle_fullscreen() {
    if (is_fullscreen()) restore();
    else                 set_mode(Mode::Fullscreen);
}

void Window::snap_left() {
#if !defined(__EMSCRIPTEN__)
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    if (!win || !monitor) return;

    if (current_mode == Mode::Windowed) {
        glfwGetWindowPos(win, &m_saved_windowed_pos.x, &m_saved_windowed_pos.y);
        glfwGetWindowSize(win, &m_saved_windowed_size.width, &m_saved_windowed_size.height);
    }

    int mx = 0, my = 0, mw = 0, mh = 0;
    glfwGetMonitorWorkarea(monitor, &mx, &my, &mw, &mh);
    int half_w = std::max(min_size.width, mw / 2);

    current_mode = Mode::Windowed;
    glfwSetWindowMonitor(win, nullptr, mx, my, half_w, mh, 0);
    update_viewports(half_w, mh);
    request_redraw();
#endif
}

void Window::snap_right() {
#if !defined(__EMSCRIPTEN__)
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    if (!win || !monitor) return;

    if (current_mode == Mode::Windowed) {
        glfwGetWindowPos(win, &m_saved_windowed_pos.x, &m_saved_windowed_pos.y);
        glfwGetWindowSize(win, &m_saved_windowed_size.width, &m_saved_windowed_size.height);
    }

    int mx = 0, my = 0, mw = 0, mh = 0;
    glfwGetMonitorWorkarea(monitor, &mx, &my, &mw, &mh);
    int half_w = std::max(min_size.width, mw / 2);

    current_mode = Mode::Windowed;
    glfwSetWindowMonitor(win, nullptr, mx + (mw - half_w), my, half_w, mh, 0);
    update_viewports(half_w, mh);
    request_redraw();
#endif
}

/*arrastre y redimensionado*/

void Window::start_dragging() {
#if defined(__EMSCRIPTEN__)
    return;
#else
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (!win) return;

    // si se arrastra desde la barra estando maximizada, restaura bajo el cursor primero
    if (current_mode == Mode::Maximized) {
        double cx = 0.0, cy = 0.0;
        glfwGetCursorPos(win, &cx, &cy);
        int cur_w = std::max(1, get_os_window_size().width);
        double ratio_x = std::clamp(cx / static_cast<double>(cur_w), 0.1, 0.9);

        int restored_w = std::max(min_size.width, m_saved_windowed_size.width);
        int restored_h = std::max(min_size.height, m_saved_windowed_size.height);
        int win_x = 0, win_y = 0;
        glfwGetWindowPos(win, &win_x, &win_y);

        int target_x = static_cast<int>((win_x + cx) - ratio_x * restored_w);
        int target_y = static_cast<int>(win_y + cy - (TITLE_BAR_HEIGHT * 0.5));

        current_mode = Mode::Windowed;
        glfwSetWindowMonitor(win, nullptr, target_x, target_y, restored_w, restored_h, 0);
        update_viewports(restored_w, restored_h);
    }

    if (current_mode != Mode::Windowed) return;

#if defined(__linux__)
    // delega el arrastre al compositor x11 (_net_wm_moveresize_move = 8); en Wayland cae al arrastre manual
    if (x11_start_moveresize(win, 8)) {
        return;
    }
#endif

    m_is_dragging = true;
    double cx = 0.0, cy = 0.0;
    glfwGetCursorPos(win, &cx, &cy);
    glfwGetWindowPos(win, &m_drag_win_start_x, &m_drag_win_start_y);

    m_drag_screen_start_x = m_drag_win_start_x + cx;
    m_drag_screen_start_y = m_drag_win_start_y + cy;
#endif
}

bool Window::update_dragging() {
    if (!m_is_dragging) return false;
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (!win || current_mode != Mode::Windowed) {
        m_is_dragging = false;
        return false;
    }

    double cx = 0.0, cy = 0.0;
    glfwGetCursorPos(win, &cx, &cy);

    int cur_win_x = 0, cur_win_y = 0;
    glfwGetWindowPos(win, &cur_win_x, &cur_win_y);

    int new_win_x = m_drag_win_start_x + static_cast<int>((cur_win_x + cx) - m_drag_screen_start_x);
    int new_win_y = m_drag_win_start_y + static_cast<int>((cur_win_y + cy) - m_drag_screen_start_y);

    if (new_win_x == cur_win_x && new_win_y == cur_win_y) {
        return false;
    }

    glfwSetWindowPos(win, new_win_x, new_win_y);
    return true;
}

void Window::_apply_edge_snap_on_drop() {
#if !defined(__EMSCRIPTEN__)
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    if (!win || !monitor || current_mode != Mode::Windowed) return;

    double cx = 0.0, cy = 0.0;
    int wx = 0, wy = 0;
    glfwGetCursorPos(win, &cx, &cy);
    glfwGetWindowPos(win, &wx, &wy);

    int sx = wx + static_cast<int>(cx);
    int sy = wy + static_cast<int>(cy);

    int mx = 0, my = 0, mw = 0, mh = 0;
    glfwGetMonitorWorkarea(monitor, &mx, &my, &mw, &mh);
    constexpr int EDGE_MARGIN = 6;

    // toque en borde superior -> maximiza; izquierdo/derecho -> acopla a media pantalla
    if (sy <= my + EDGE_MARGIN) {
        maximize();
    } else if (sx <= mx + EDGE_MARGIN) {
        snap_left();
    } else if (sx >= mx + mw - EDGE_MARGIN) {
        snap_right();
    }
#endif
}

void Window::stop_dragging() {
    if (m_is_dragging) {
        m_is_dragging = false;
        _apply_edge_snap_on_drop();
#if defined(_WIN32)
        OSWindows::trim_memory();
#elif defined(__linux__) && !defined(__EMSCRIPTEN__)
        OSLinux::trim_memory();
#endif
    }
}

Window::ResizeDirection Window::hit_test_resize_borders(const Point2i& p_cursor_pos, int p_border_thickness) const {
    if (current_mode != Mode::Windowed) return ResizeDirection::None;

    Size2i sz = get_os_window_size();
    int dir = static_cast<int>(ResizeDirection::None);

    // evalua cercania a los bordes horizontales
    if (p_cursor_pos.x >= 0 && p_cursor_pos.x <= p_border_thickness) {
        dir |= static_cast<int>(ResizeDirection::Left);
    } else if (p_cursor_pos.x >= sz.width - p_border_thickness && p_cursor_pos.x <= sz.width) {
        dir |= static_cast<int>(ResizeDirection::Right);
    }

    // evalua cercania a los bordes verticales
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

    GLFWcursor* target = m_cursor_arrow;
    if (p_dir == ResizeDirection::Left || p_dir == ResizeDirection::Right) {
        target = m_cursor_hresize;
    } else if (p_dir == ResizeDirection::Top || p_dir == ResizeDirection::Bottom) {
        target = m_cursor_vresize;
    } else if (p_dir == ResizeDirection::TopLeft || p_dir == ResizeDirection::BottomRight) {
        target = m_cursor_nwse;
    } else if (p_dir == ResizeDirection::TopRight || p_dir == ResizeDirection::BottomLeft) {
        target = m_cursor_nesw;
    }

    if (target != m_current_cursor) {
        m_current_cursor = target;
        glfwSetCursor(win, target);
    }
}

void Window::start_resizing(ResizeDirection p_dir) {
#if defined(__EMSCRIPTEN__)
    (void)p_dir;
    return;
#else
    if (p_dir == ResizeDirection::None || current_mode != Mode::Windowed) return;
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (!win) return;

#if defined(__linux__)
    // mapeo de direcciones a constantes ewmh _net_wm_moveresize en x11; en Wayland cae al redimensionado manual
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

    if (ewmh_dir != -1 && x11_start_moveresize(win, ewmh_dir)) {
        return;
    }
#endif

    m_resize_direction = p_dir;
    double cx = 0.0, cy = 0.0;
    glfwGetCursorPos(win, &cx, &cy);
    glfwGetWindowPos(win, &m_resize_win_start_x, &m_resize_win_start_y);
    glfwGetWindowSize(win, &m_resize_win_start_w, &m_resize_win_start_h);

    m_resize_screen_start_x = m_resize_win_start_x + cx;
    m_resize_screen_start_y = m_resize_win_start_y + cy;
#endif
}

bool Window::update_resizing() {
    if (m_resize_direction == ResizeDirection::None) return false;
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (!win || current_mode != Mode::Windowed) {
        m_resize_direction = ResizeDirection::None;
        return false;
    }

    double cx = 0.0, cy = 0.0;
    glfwGetCursorPos(win, &cx, &cy);

    int cur_win_x = 0, cur_win_y = 0, cur_win_w = 0, cur_win_h = 0;
    glfwGetWindowPos(win, &cur_win_x, &cur_win_y);
    glfwGetWindowSize(win, &cur_win_w, &cur_win_h);

    int delta_x = static_cast<int>((cur_win_x + cx) - m_resize_screen_start_x);
    int delta_y = static_cast<int>((cur_win_y + cy) - m_resize_screen_start_y);

    int new_x = m_resize_win_start_x;
    int new_y = m_resize_win_start_y;
    int new_w = m_resize_win_start_w;
    int new_h = m_resize_win_start_h;

    int title_padding = has_custom_title_bar() ? TITLE_BAR_HEIGHT : 0;
    const int min_w = min_size.width;
    const int min_h = min_size.height + title_padding;

    int dir = static_cast<int>(m_resize_direction);

    if (dir & static_cast<int>(ResizeDirection::Right)) {
        new_w = std::max(min_w, m_resize_win_start_w + delta_x);
    }
    if (dir & static_cast<int>(ResizeDirection::Bottom)) {
        new_h = std::max(min_h, m_resize_win_start_h + delta_y);
    }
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

    const bool pos_changed  = (new_x != cur_win_x || new_y != cur_win_y);
    const bool size_changed = (new_w != cur_win_w || new_h != cur_win_h);
    if (!pos_changed && !size_changed) {
        return false;
    }

#if defined(_WIN32)
    // aplica posicion y tamano en una sola llamada atomica win32 para evitar doble redibujo de dwm
    HWND hwnd = glfwGetWin32Window(win);
    if (hwnd) {
        UINT flags = SWP_NOZORDER | SWP_NOACTIVATE;
        if (!pos_changed)  flags |= SWP_NOMOVE;
        if (!size_changed) flags |= SWP_NOSIZE;
        SetWindowPos(hwnd, nullptr, new_x, new_y, new_w, new_h, flags);
        return true;
    }
#endif

    if (pos_changed)  glfwSetWindowPos(win, new_x, new_y);
    if (size_changed) glfwSetWindowSize(win, new_w, new_h);
    return true;
}

void Window::stop_resizing() {
    if (m_resize_direction != ResizeDirection::None) {
        m_resize_direction = ResizeDirection::None;
#if defined(_WIN32)
        OSWindows::trim_memory();
#elif defined(__linux__) && !defined(__EMSCRIPTEN__)
        OSLinux::trim_memory();
#endif
    }
}

/*interaccion y renderizado de barra de titulo*/

void Window::process_window_interaction() {
#if defined(__EMSCRIPTEN__)
    return;
#endif
    GLFWwindow* win = static_cast<GLFWwindow*>(rendering_device.get_native_handle());
    if (!win) return;

    Size2i win_sz = get_os_window_size();
    if (win_sz.width <= 0 || win_sz.height <= 0) return;

    const bool prev_close = m_hover_close;
    const bool prev_max   = m_hover_max;
    const bool prev_min   = m_hover_min;

    // descarta interaccion de barra de titulo cuando el cursor esta sobre otra ventana
    bool is_hovered = (glfwGetWindowAttrib(win, GLFW_HOVERED) == GLFW_TRUE);
    if (!is_hovered && !m_is_dragging && m_resize_direction == ResizeDirection::None) {
        m_hover_close = false;
        m_hover_max   = false;
        m_hover_min   = false;
        if (prev_close || prev_max || prev_min) {
            request_redraw();
        }
        m_prev_mouse_left = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT);
        return;
    }

    constexpr float BAR_HEIGHT  = static_cast<float>(TITLE_BAR_HEIGHT);
    constexpr float BTN_WIDTH   = 34.0f;
    constexpr int RESIZE_MARGIN = 6;

    double mx = 0.0, my = 0.0;
    glfwGetCursorPos(win, &mx, &my);
    Point2i cursor_pos(static_cast<int>(mx), static_cast<int>(my));

    int mouse_left    = glfwGetMouseButton(win, GLFW_MOUSE_BUTTON_LEFT);
    bool just_pressed = (mouse_left == GLFW_PRESS && m_prev_mouse_left == GLFW_RELEASE);
    m_prev_mouse_left = mouse_left;

    bool has_bar = has_custom_title_bar();
    float w      = static_cast<float>(win_sz.width);
    bool in_bar  = has_bar && is_hovered && (my >= 0.0 && my <= BAR_HEIGHT);

    // cachea el estado hover de los controles y solicita redibujo solo si cambio visualmente
    m_hover_close = in_bar && (mx >= w - BTN_WIDTH && mx <= w);
    m_hover_max   = in_bar && (mx >= w - BTN_WIDTH * 2.0f && mx < w - BTN_WIDTH);
    m_hover_min   = in_bar && (mx >= w - BTN_WIDTH * 3.0f && mx < w - BTN_WIDTH * 2.0f);

    if (m_hover_close != prev_close || m_hover_max != prev_max || m_hover_min != prev_min) {
        request_redraw();
    }

    ResizeDirection hover_dir = is_hovered ? hit_test_resize_borders(cursor_pos, RESIZE_MARGIN) : ResizeDirection::None;

    // actualiza el icono del cursor cuando no hay arrastre ni redimensionado activo
    if (m_resize_direction == ResizeDirection::None && !m_is_dragging) {
        bool over_ctrl_btn = m_hover_close || m_hover_max || m_hover_min;
        update_cursor_icon(over_ctrl_btn ? ResizeDirection::None : hover_dir);
    }

    // despacha acciones de barra de titulo, bordes y doble clic al presionar el boton izquierdo
    if (just_pressed) {
        if (!m_is_dragging && m_resize_direction == ResizeDirection::None) {
            if (has_bar && m_hover_close) {
                close();
            } else if (has_bar && m_hover_max) {
                toggle_maximize();
            } else if (has_bar && m_hover_min) {
                minimize();
            } else if (hover_dir != ResizeDirection::None) {
                start_resizing(hover_dir);
            } else if (in_bar) {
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

void Window::draw_button_texture(RenderingGeometry& p_geometry, const Ref<Texture>& p_tex, const Rect2& p_btn_rect, const Color& p_tint) {
    if (!p_tex.is_valid() || !p_tex->is_valid()) return;

    constexpr float ICON_SZ = 14.0f;
    float x0 = std::floor(p_btn_rect.position.x + (p_btn_rect.size.x - ICON_SZ) * 0.5f);
    float y0 = std::floor(p_btn_rect.position.y + (p_btn_rect.size.y - ICON_SZ) * 0.5f);

    p_geometry.push_quad(
        Vector2(x0, y0),
        Vector2(x0 + ICON_SZ, y0),
        Vector2(x0 + ICON_SZ, y0 + ICON_SZ),
        Vector2(x0, y0 + ICON_SZ),
        Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(1.0f, 1.0f), Vector2(0.0f, 1.0f),
        p_tint,
        p_tex->get_rid()
    );
}

void Window::draw_title_bar(RenderingGeometry& p_geometry) {
    Size2i win_sz = get_os_window_size();
    if (win_sz.width < 150 || win_sz.height < TITLE_BAR_HEIGHT) return;

    constexpr float BAR_HEIGHT = static_cast<float>(TITLE_BAR_HEIGHT);
    constexpr float BTN_WIDTH  = 34.0f;
    float bar_w = static_cast<float>(win_sz.width);
    Rect2 bar_rect(0.0f, 0.0f, bar_w, BAR_HEIGHT);

    // dibuja el fondo segun el modo configurado (solido, degradado o stylebox)
    if (m_title_bar_bg_mode == TitleBarBackgroundMode::StyleBox && m_title_bar_style.is_valid()) {
        m_title_bar_style->draw(&p_geometry, bar_rect, Color::white());
    } else if (m_title_bar_bg_mode == TitleBarBackgroundMode::GradientVertical) {
        constexpr int BANDS = 16;
        float band_h = BAR_HEIGHT / static_cast<float>(BANDS);
        for (int i = 0; i < BANDS; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(BANDS - 1);
            Color c = m_title_bar_bg_color.lerp(m_title_bar_bg_color_end, t);
            p_geometry.draw_rect(Rect2(0.0f, i * band_h, bar_w, band_h + 1.0f), c, true);
        }
    } else if (m_title_bar_bg_mode == TitleBarBackgroundMode::GradientHorizontal) {
        constexpr int BANDS = 32;
        float band_w = bar_w / static_cast<float>(BANDS);
        for (int i = 0; i < BANDS; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(BANDS - 1);
            Color c = m_title_bar_bg_color.lerp(m_title_bar_bg_color_end, t);
            p_geometry.draw_rect(Rect2(i * band_w, 0.0f, band_w + 1.0f, BAR_HEIGHT), c, true);
        }
    } else {
        p_geometry.draw_rect(bar_rect, m_title_bar_bg_color, true);
    }

    if (m_title_bar_border_color.a > 0.0f) {
        p_geometry.draw_line(Vector2(0.0f, BAR_HEIGHT - 0.5f), Vector2(bar_w, BAR_HEIGHT - 0.5f), m_title_bar_border_color, 1.0f);
    }

    Rect2 rect_close(bar_w - BTN_WIDTH, 0.0f, BTN_WIDTH, BAR_HEIGHT);
    Rect2 rect_max(bar_w - (BTN_WIDTH * 2.0f), 0.0f, BTN_WIDTH, BAR_HEIGHT);
    Rect2 rect_min(bar_w - (BTN_WIDTH * 3.0f), 0.0f, BTN_WIDTH, BAR_HEIGHT);

    float icon_offset_x = 8.0f;
    // dibuja el icono de la ventana si esta cargado y visible
    if (m_icon_loaded && m_show_icon) {
        constexpr float ICON_SIZE = 18.0f;
        float icon_y = (BAR_HEIGHT - ICON_SIZE) * 0.5f;
        m_title_bar_icon.draw(&p_geometry, Rect2(icon_offset_x, icon_y, ICON_SIZE, ICON_SIZE));
        icon_offset_x += ICON_SIZE + 8.0f;
    }

    // dibuja el titulo respetando la alineacion configurada
    Ref<FontResource> active_font = m_title_bar_font.is_valid() ? m_title_bar_font : FontResource::get_default_font(14);
    if (active_font.is_valid()) {
        Vector2 text_sz   = active_font->get_string_size(title);
        float text_y      = std::floor((BAR_HEIGHT - active_font->get_line_height()) * 0.5f);
        float right_limit = rect_min.position.x - 10.0f;
        float text_x      = icon_offset_x;

        if (m_title_alignment == TitleAlignment::Center) {
            text_x = (bar_w - text_sz.x) * 0.5f;
            text_x = std::clamp(text_x, icon_offset_x, std::max(icon_offset_x, right_limit - text_sz.x));
        } else if (m_title_alignment == TitleAlignment::Right) {
            text_x = std::max(icon_offset_x, right_limit - text_sz.x);
        }

        active_font->draw_text(&p_geometry, Vector2(std::floor(text_x), text_y), title, m_title_bar_text_color);
    }

    // fondos de estado hover para los botones de control
    if (m_hover_close) p_geometry.draw_rect(rect_close, m_title_bar_close_hover_color, true);
    if (m_hover_max)   p_geometry.draw_rect(rect_max,   m_title_bar_btn_hover_color,   true);
    if (m_hover_min)   p_geometry.draw_rect(rect_min,   m_title_bar_btn_hover_color,   true);

    float cy = BAR_HEIGHT * 0.5f;

    // boton minimizar: usa icono personalizado o glifo vectorial por defecto
    if (m_icon_minimize.is_valid() && m_icon_minimize->is_valid()) {
        draw_button_texture(p_geometry, m_icon_minimize, rect_min, m_title_bar_icon_color);
    } else {
        float min_cx = rect_min.position.x + (BTN_WIDTH * 0.5f);
        p_geometry.draw_line(Vector2(min_cx - 4.5f, cy), Vector2(min_cx + 4.5f, cy), m_title_bar_icon_color, 1.2f);
    }

    // boton maximizar o restaurar
    const Ref<Texture>& max_tex = (current_mode == Mode::Maximized && m_icon_restore.is_valid()) ? m_icon_restore : m_icon_maximize;
    if (max_tex.is_valid() && max_tex->is_valid()) {
        draw_button_texture(p_geometry, max_tex, rect_max, m_title_bar_icon_color);
    } else {
        float max_cx = rect_max.position.x + (BTN_WIDTH * 0.5f);
        if (current_mode != Mode::Maximized) {
            p_geometry.draw_rect(Rect2(max_cx - 4.5f, cy - 4.5f, 9.0f, 9.0f), m_title_bar_icon_color, false);
        } else {
            p_geometry.draw_rect(Rect2(max_cx - 2.5f, cy - 5.5f, 7.0f, 7.0f), m_title_bar_icon_color, false);
            p_geometry.draw_rect(Rect2(max_cx - 5.5f, cy - 2.5f, 7.0f, 7.0f), m_title_bar_icon_color, false);
        }
    }

    // boton cerrar
    if (m_icon_close.is_valid() && m_icon_close->is_valid()) {
        draw_button_texture(p_geometry, m_icon_close, rect_close, m_title_bar_icon_color);
    } else {
        float close_cx = rect_close.position.x + (BTN_WIDTH * 0.5f);
        p_geometry.draw_line(Vector2(close_cx - 4.0f, cy - 4.0f), Vector2(close_cx + 4.0f, cy + 4.0f), m_title_bar_icon_color, 1.2f);
        p_geometry.draw_line(Vector2(close_cx + 4.0f, cy - 4.0f), Vector2(close_cx - 4.0f, cy + 4.0f), m_title_bar_icon_color, 1.2f);
    }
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

    int min_required_h = has_custom_title_bar() ? TITLE_BAR_HEIGHT : 0;
    if (r_fb_w <= 0 || r_fb_h <= min_required_h) {
        return false;
    }

    // actualiza metricas y viewports solo si el framebuffer cambio respecto al frame previo
    if (r_fb_w != size.width || r_fb_h != size.height) {
        size = Size2i(r_fb_w, r_fb_h);
        rendering_device.set_screen_size(size);
        update_viewports(r_fb_w, r_fb_h);
        m_needs_redraw = true;
    }

    return true;
}

void Window::update_viewports(int p_fb_w, int p_fb_h) {
    if (p_fb_w <= 0 || p_fb_h <= 0) return;

    float title_h  = has_custom_title_bar() ? static_cast<float>(TITLE_BAR_HEIGHT) : 0.0f;
    float client_h = std::max(1.0f, static_cast<float>(p_fb_h) - title_h);
    float width    = static_cast<float>(p_fb_w);

    m_title_bar_viewport.set_screen_rect(Rect2(Vector2(0.0f, 0.0f), Vector2(width, title_h)));
    m_game_viewport.set_screen_rect(Rect2(Vector2(0.0f, title_h), Vector2(width, client_h)));
}

void Window::render_frame_passes(const FrameCallback& p_frame_callback, double p_delta, int p_fb_w, int p_fb_h) {
    int min_required_h = has_custom_title_bar() ? TITLE_BAR_HEIGHT : 0;
    if (m_is_rendering || p_fb_w <= 0 || p_fb_h <= min_required_h) return;

    m_is_rendering = true;
    clear(m_clear_color);

    // pase principal del lienzo de juego o escena
    m_game_viewport.bind(&rendering_device, p_fb_h);
    m_geometry.set_logical_viewport_size(get_viewport_size());
    m_geometry.begin();

    if (m_render_callback) {
        m_render_callback();
    } else if (p_frame_callback) {
        p_frame_callback(p_delta);
    } else if (Node* root_node = SceneTree::get().get_root()) {
        Vector2 vp_sz = get_viewport_size();
        Size2i vp_sz_i(static_cast<int>(vp_sz.x), static_cast<int>(vp_sz.y));

        // pase 1: mundo 2D (Spatial2D / Sprite2D) ordenado por z_index y con Camera2D activa
        std::vector<Spatial2D*> spatial_nodes;
        collect_spatial_2d_nodes(root_node, spatial_nodes);

        if (!spatial_nodes.empty()) {
            std::stable_sort(spatial_nodes.begin(), spatial_nodes.end(),
                [](const Spatial2D* a, const Spatial2D* b) {
                    return a->get_z_index() < b->get_z_index();
                });

            Camera2D* active_cam = m_game_viewport.get_current_camera();
            if (!active_cam || !active_cam->is_enabled()) {
                active_cam = find_active_camera_2d(root_node);
            }

            bool custom_cam_proj = false;
            bool pushed_cam_rot  = false;

            if (active_cam && vp_sz.x > 1.0f && vp_sz.y > 1.0f) {
                active_cam->update_camera(p_delta, vp_sz_i);
                Vector2 center = active_cam->get_camera_screen_center(vp_sz_i);
                Vector2 zoom   = active_cam->get_zoom();
                float view_w   = vp_sz.x / zoom.x;
                float view_h   = vp_sz.y / zoom.y;

                float left = 0.0f, right = 0.0f, top = 0.0f, bottom = 0.0f;
                if (active_cam->get_anchor_mode() == Camera2D::AnchorMode::DragCenter) {
                    left   = center.x - view_w * 0.5f;
                    right  = center.x + view_w * 0.5f;
                    top    = center.y - view_h * 0.5f;
                    bottom = center.y + view_h * 0.5f;
                } else {
                    left   = center.x;
                    right  = center.x + view_w;
                    top    = center.y;
                    bottom = center.y + view_h;
                }

                rendering_device.set_orthographic_projection(left, right, bottom, top);
                custom_cam_proj = true;

                float cam_rot = active_cam->get_global_rotation();
                if (std::abs(cam_rot) > 0.0001f) {
                    m_geometry.push_rotation_around(center, -cam_rot);
                    pushed_cam_rot = true;
                }
            }

            for (Spatial2D* sp : spatial_nodes) {
                sp->_draw(&m_geometry);
            }

            if (pushed_cam_rot) {
                m_geometry.pop_transform();
            }
            if (custom_cam_proj) {
                m_geometry.flush();
                rendering_device.set_orthographic_projection(0.0f, vp_sz.x, vp_sz.y, 0.0f);
            }
        }

        // pase 2: capa de interfaz (UI) siempre en coordenadas de pantalla encima del mundo 2D
        draw_scene_interfaces(root_node, &m_geometry);
    }

    m_geometry.flush();
    m_game_viewport.unbind(&rendering_device);

    // pase secundario para la barra de titulo personalizada (editor o juego en modo ventana)
    if (has_custom_title_bar()) {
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

    // captura y limpia las banderas del ciclo; cambios nuevos durante el update las reactivaran
    bool visual_redraw_requested = m_needs_redraw;
    m_needs_redraw = false;
    m_needs_update = false;

    int fb_w = 0, fb_h = 0;
    if (is_minimized_native() || !sync_framebuffer_and_viewports(fb_w, fb_h)) {
        return;
    }

    process_window_interaction();

    // aplica desplazamiento o redimensionado manual solo si hubo cambio real
    if (m_is_dragging && update_dragging()) {
        visual_redraw_requested = true;
    } else if (m_resize_direction != ResizeDirection::None && update_resizing()) {
        visual_redraw_requested = true;
    }

    if (should_close() || is_minimized_native()) return;
    if (!sync_framebuffer_and_viewports(fb_w, fb_h)) return;

    visual_redraw_requested = visual_redraw_requested || m_needs_redraw;

    Input::set_processing_window(rendering_device.get_native_handle());

    const bool use_legacy_callback = static_cast<bool>(m_frame_callback)
                                  && !m_update_callback
                                  && !m_render_callback;

    if (!use_legacy_callback) {
        // fase 1: logica e input (SceneTree::iteration despacha Input::dispatch_pending_events)
        if (m_update_callback) {
            m_update_callback(p_delta);
        } else {
            if (Interface* root_ui = Object::cast_to<Interface>(SceneTree::get().get_root())) {
                Vector2 vp_size = get_viewport_size();
                if (root_ui->get_size() != vp_size) {
                    root_ui->set_size(vp_size);
                }
            }
            float dt = static_cast<float>(p_delta);
            SceneTree::get().physics_iteration(dt);
            SceneTree::get().iteration(dt);

            // respeta peticiones de salida originadas desde SceneTree::quit()
            if (SceneTree::get().is_quit_requested()) {
                close();
            }
        }

        // fase 2: render opengl solo si hubo cambios visuales reales
        bool should_render = !m_low_processor_mode
                          || visual_redraw_requested
                          || m_needs_redraw
                          || Interface::has_redraw_pending();

        if (should_render && !should_close()) {
            m_needs_redraw = false;
            rendering_device.make_current();
            render_frame_passes(m_frame_callback, p_delta, fb_w, fb_h);
            swap_buffers();
        }
    } else {
        // modo legado con un solo callback unificado
        m_needs_redraw = false;
        rendering_device.make_current();
        render_frame_passes(m_frame_callback, p_delta, fb_w, fb_h);
        swap_buffers();
    }

    Input::set_processing_window(nullptr);
}

void Window::run(FrameCallback p_frame_callback) {
#if defined(_WIN32)
    OSWindows::initialize_system_timer();
    uint32_t startup_warmup_frames = 0;
#endif

    Time::init();
    set_frame_callback(std::move(p_frame_callback));

    while (!should_close()) {
        // limpia el estado del frame previo ANTES de recibir los nuevos eventos del sistema
        Input::update();

        // en modo bajo consumo duerme el hilo cuando no hay eventos ni arrastre activo
        if (m_low_processor_mode && !needs_redraw() && !m_is_dragging && m_resize_direction == ResizeDirection::None) {
            wait_events_timeout(m_idle_sleep_seconds);
        } else {
            poll_events();
        }

        if (should_close()) break;

        Time::update();
        process_frame(Time::get_process_delta());

#if defined(_WIN32)
        // purga el working set tras los primeros frames de arranque
        if (startup_warmup_frames < 3) {
            startup_warmup_frames++;
            if (startup_warmup_frames == 3) {
                OSWindows::trim_memory();
            }
        }
#endif

        if (!m_low_processor_mode) {
            Time::delay_to_target_fps();
        }
    }

    set_frame_callback(nullptr);

#if defined(_WIN32)
    OSWindows::restore_system_timer();
#endif
}

void Window::_refresh_modal_render_hook() {
    const bool has_any_callback = static_cast<bool>(m_frame_callback)
                               || static_cast<bool>(m_update_callback)
                               || static_cast<bool>(m_render_callback);

    // vincula el callback modal de renderingdevice para repintar al arrastrar o redimensionar
    if (has_any_callback) {
        rendering_device.set_render_callback([this]() {
            int fb_w = 0, fb_h = 0;
            if (!sync_framebuffer_and_viewports(fb_w, fb_h)) return;
            if (is_minimized_native()) return;

            rendering_device.make_current();
            Input::set_processing_window(rendering_device.get_native_handle());
            if (m_update_callback) {
                m_update_callback(Time::get_process_delta());
            }
            render_frame_passes(m_frame_callback, Time::get_process_delta(), fb_w, fb_h);
            Input::set_processing_window(nullptr);
        });
    } else {
        rendering_device.set_render_callback(nullptr);
    }
}

void Window::set_frame_callback(FrameCallback p_callback) {
    m_frame_callback = std::move(p_callback);
    _refresh_modal_render_hook();
}

void Window::set_update_callback(UpdateCallback p_callback) {
    m_update_callback = std::move(p_callback);
    _refresh_modal_render_hook();
}

void Window::set_render_callback(RenderCallback p_callback) {
    m_render_callback = std::move(p_callback);
    _refresh_modal_render_hook();
}

/*registro de clase*/

void Window::_bind_methods() {
    ClassDB::add_property("title",                &Window::set_title,                &Window::get_title);
    ClassDB::add_property("clear_color",          &Window::set_clear_color,          &Window::get_clear_color);
    ClassDB::add_property("position",             &Window::set_position,             &Window::get_position);
    ClassDB::add_property("size",                 &Window::set_size,                 &Window::get_size);
    ClassDB::add_property("min_size",             &Window::set_min_size,             &Window::get_min_size);
    ClassDB::add_property("vsync",                &Window::set_vsync,                &Window::is_vsync_enabled);
    ClassDB::add_property("content_scale_size",   &Window::set_content_scale_size,   &Window::get_content_scale_size);
    ClassDB::add_property("content_scale_factor", &Window::set_content_scale_factor, &Window::get_content_scale_factor);
    ClassDB::add_property("title_alignment",      &Window::set_title_alignment,      &Window::get_title_alignment);
    ClassDB::add_property("title_bar_color",      &Window::set_title_bar_color,      &Window::get_title_bar_color);
    ClassDB::add_property("title_bar_text_color", &Window::set_title_bar_text_color, &Window::get_title_bar_text_color);
    ClassDB::add_property("title_bar_font",       &Window::set_title_bar_font,       &Window::get_title_bar_font);
    ClassDB::add_property("title_bar_style",      &Window::set_title_bar_style,      &Window::get_title_bar_style);
}