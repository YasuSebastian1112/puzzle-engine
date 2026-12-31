// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "rendering_device.h"
#include "globals/input/input.h"
#include <iostream>

#if defined(_WIN32)
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#include "platform/system_info.h"
#include "platform/windows/os_windows.h"
#endif

/*estado global de contextos glfw*/

static int s_glfw_window_count = 0;
static GLFWwindow* s_shared_context_window = nullptr;

/*shaders base*/

/*shaders base*/

#if defined(__EMSCRIPTEN__)
// shader de vertices compatible con WebGL 2 (OpenGL ES 3.0)
static const char* vertex_shader_src = R"(#version 300 es
precision mediump float;

layout (location = 0) in vec2 a_pos;
layout (location = 1) in vec4 a_color;
layout (location = 2) in vec2 a_uv;
layout (location = 3) in float a_tex_index;

out vec4 v_color;
out vec2 v_uv;
out float v_tex_index;

uniform mat4 u_projection;

void main() {
    v_color = a_color;
    v_uv = a_uv;
    v_tex_index = a_tex_index;
    gl_Position = u_projection * vec4(a_pos, 0.0, 1.0);
}
)";

// shader de fragmentos compatible con WebGL 2 (seleccion dinamica de hasta 16 samplers)
static const char* fragment_shader_src = R"(#version 300 es
precision mediump float;

in vec4 v_color;
in vec2 v_uv;
in float v_tex_index;

uniform sampler2D u_textures[16];

out vec4 FragColor;

void main() {
    vec4 tex_color = vec4(1.0);
    int idx = int(v_tex_index + 0.5);
    switch (idx) {
        case  0: tex_color = texture(u_textures[0],  v_uv); break;
        case  1: tex_color = texture(u_textures[1],  v_uv); break;
        case  2: tex_color = texture(u_textures[2],  v_uv); break;
        case  3: tex_color = texture(u_textures[3],  v_uv); break;
        case  4: tex_color = texture(u_textures[4],  v_uv); break;
        case  5: tex_color = texture(u_textures[5],  v_uv); break;
        case  6: tex_color = texture(u_textures[6],  v_uv); break;
        case  7: tex_color = texture(u_textures[7],  v_uv); break;
        case  8: tex_color = texture(u_textures[8],  v_uv); break;
        case  9: tex_color = texture(u_textures[9],  v_uv); break;
        case 10: tex_color = texture(u_textures[10], v_uv); break;
        case 11: tex_color = texture(u_textures[11], v_uv); break;
        case 12: tex_color = texture(u_textures[12], v_uv); break;
        case 13: tex_color = texture(u_textures[13], v_uv); break;
        case 14: tex_color = texture(u_textures[14], v_uv); break;
        case 15: tex_color = texture(u_textures[15], v_uv); break;
    }
    FragColor = tex_color * v_color;
}
)";
#else
// shader de vertices para transformacion ortografica 2d y paso de atributos por lote
static const char* vertex_shader_src = R"(
#version 330 core
layout (location = 0) in vec2 a_pos;
layout (location = 1) in vec4 a_color;
layout (location = 2) in vec2 a_uv;
layout (location = 3) in float a_tex_index;

out vec4 v_color;
out vec2 v_uv;
out float v_tex_index;

uniform mat4 u_projection;

void main() {
    v_color = a_color;
    v_uv = a_uv;
    v_tex_index = a_tex_index;
    gl_Position = u_projection * vec4(a_pos, 0.0, 1.0);
}
)";

// shader de fragmentos con seleccion dinamica de hasta 16 samplers activos
static const char* fragment_shader_src = R"(
#version 330 core
in vec4 v_color;
in vec2 v_uv;
in float v_tex_index;

uniform sampler2D u_textures[16];

out vec4 FragColor;

void main() {
    vec4 tex_color = vec4(1.0);
    int idx = int(v_tex_index + 0.5);
    switch (idx) {
        case  0: tex_color = texture(u_textures[0],  v_uv); break;
        case  1: tex_color = texture(u_textures[1],  v_uv); break;
        case  2: tex_color = texture(u_textures[2],  v_uv); break;
        case  3: tex_color = texture(u_textures[3],  v_uv); break;
        case  4: tex_color = texture(u_textures[4],  v_uv); break;
        case  5: tex_color = texture(u_textures[5],  v_uv); break;
        case  6: tex_color = texture(u_textures[6],  v_uv); break;
        case  7: tex_color = texture(u_textures[7],  v_uv); break;
        case  8: tex_color = texture(u_textures[8],  v_uv); break;
        case  9: tex_color = texture(u_textures[9],  v_uv); break;
        case 10: tex_color = texture(u_textures[10], v_uv); break;
        case 11: tex_color = texture(u_textures[11], v_uv); break;
        case 12: tex_color = texture(u_textures[12], v_uv); break;
        case 13: tex_color = texture(u_textures[13], v_uv); break;
        case 14: tex_color = texture(u_textures[14], v_uv); break;
        case 15: tex_color = texture(u_textures[15], v_uv); break;
    }
    FragColor = tex_color * v_color;
}
)";
#endif

/*utilidades internas*/

GLuint RenderingDevice::compile_shader(GLenum p_type, const char* p_source) {
    GLuint shader = glCreateShader(p_type);
    glShaderSource(shader, 1, &p_source, nullptr);
    glCompileShader(shader);

    // verifica el estado de compilacion y reporta el log del driver en caso de fallo
    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[512];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::cerr << "[RenderingDevice] Error al compilar shader: " << log << std::endl;
    }
    return shader;
}

/*proyeccion*/

void RenderingDevice::update_orthographic_projection() {
    float right = static_cast<float>(current_screen_size.width);
    float bottom = static_cast<float>(current_screen_size.height);

    // evita division por cero cuando la ventana esta minimizada o sin dimensiones
    if (right <= 0.0f) right = 1.0f;
    if (bottom <= 0.0f) bottom = 1.0f;

    set_orthographic_projection(0.0f, right, bottom, 0.0f);
}

void RenderingDevice::set_orthographic_projection(float left, float right, float bottom, float top) {
    float width = right - left;
    float height = top - bottom;

    // descarta proyecciones degeneradas con ancho o alto nulo
    if (width == 0.0f || height == 0.0f) return;

    // construccion de matriz ortografica en orden column-major para opengl (origen superior izquierdo)
    m_cached_ortho_mat[0]  = 2.0f / width;
    m_cached_ortho_mat[1]  = 0.0f;
    m_cached_ortho_mat[2]  = 0.0f;
    m_cached_ortho_mat[3]  = 0.0f;

    m_cached_ortho_mat[4]  = 0.0f;
    m_cached_ortho_mat[5]  = 2.0f / height;
    m_cached_ortho_mat[6]  = 0.0f;
    m_cached_ortho_mat[7]  = 0.0f;

    m_cached_ortho_mat[8]  = 0.0f;
    m_cached_ortho_mat[9]  = 0.0f;
    m_cached_ortho_mat[10] = -1.0f;
    m_cached_ortho_mat[11] = 0.0f;

    m_cached_ortho_mat[12] = -(right + left) / width;
    m_cached_ortho_mat[13] = -(top + bottom) / height;
    m_cached_ortho_mat[14] = 0.0f;
    m_cached_ortho_mat[15] = 1.0f;

    // actualiza el uniform en el shader si el programa ya fue inicializado
    if (geom_shader != 0 && geom_proj_loc != -1) {
        glUseProgram(geom_shader);
        glUniformMatrix4fv(geom_proj_loc, 1, GL_FALSE, m_cached_ortho_mat);
    }

    m_proj_dirty = false;
}

/*ventana*/

RenderingDevice::~RenderingDevice() {
    destroy_window();
}

bool RenderingDevice::create_window(const String& p_title, const Size2i& p_size, const Point2i& p_pos) {
    // inicializa glfw solo al crear la primera ventana activa
    if (s_glfw_window_count == 0) {
        if (!glfwInit()) {
            std::cerr << "[RenderingDevice] Fallo critico al inicializar GLFW." << std::endl;
            return false;
        }
    }

    // guarda el contexto activo previo para restaurarlo tras inicializar ventanas secundarias
    GLFWwindow* prev_ctx = glfwGetCurrentContext();

    current_screen_size = p_size;
    windowed_size = p_size;
    windowed_pos = p_pos;
    m_proj_dirty = true;

#if defined(__EMSCRIPTEN__)
    // configuracion de contexto OpenGL ES 3.0 (WebGL 2) sobre el canvas del navegador
    glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_ES_API);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
#else
    // configuracion de perfil opengl 3.3 core sin bordes nativos del sistema operativo
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
#endif

    // comparte recursos de gpu (texturas, fuentes y shaders) con la ventana principal
    GLFWwindow* window = glfwCreateWindow(p_size.width, p_size.height, p_title.c_str(), nullptr, s_shared_context_window);
    if (!window) {
        std::cerr << "[RenderingDevice] Fallo al crear la instancia de GLFWwindow." << std::endl;
        if (s_glfw_window_count == 0) glfwTerminate();
        return false;
    }

    if (!s_shared_context_window) {
        s_shared_context_window = window;
    }

    s_glfw_window_count++;
    native_window = static_cast<WindowHandle>(window);
#if !defined(__EMSCRIPTEN__)
    glfwSetWindowPos(window, p_pos.x, p_pos.y);
#endif
    glfwMakeContextCurrent(window);

#if !defined(__EMSCRIPTEN__)
    // carga punteros de funciones de opengl mediante glad al crear el primer contexto
    if (s_glfw_window_count == 1 && !gladLoadGL()) {
        std::cerr << "[RenderingDevice] Fallo al inicializar los punteros de funciones con GLAD." << std::endl;
        if (s_shared_context_window == window) s_shared_context_window = nullptr;
        glfwDestroyWindow(window);
        native_window = nullptr;
        s_glfw_window_count--;
        if (s_glfw_window_count <= 0) {
            s_glfw_window_count = 0;
            glfwTerminate();
        }
        return false;
    }
#endif

    init_geometry_pipeline();
    set_viewport(Point2i(0, 0), p_size);
    set_blend_enabled(true);

    // registro de callbacks de teclado y mouse conectados al subsistema de entrada global
    glfwSetKeyCallback(window, [](GLFWwindow*, int key, int, int action, int) {
        Input::on_key_event(key, action);
    });

    glfwSetMouseButtonCallback(window, [](GLFWwindow*, int button, int action, int) {
        Input::on_mouse_button_event(button, action);
    });

    glfwSetCursorPosCallback(window, [](GLFWwindow*, double xpos, double ypos) {
        Input::on_mouse_moved_event(xpos, ypos);
    });

    glfwSetScrollCallback(window, [](GLFWwindow*, double xoffset, double yoffset) {
        Input::on_mouse_scrolled_event(xoffset, yoffset);
    });

#if defined(_WIN32)
    // instalacion de hooks win32 para permitir redibujado fluido durante arrastre y redimension modal
    HWND hwnd = glfwGetWin32Window(window);
    if (hwnd) {
        OSWindows::install_window_hooks(hwnd, [this]() {
            trigger_frame_update();
        });
    }

    // drenado de la cola de mensajes inicial de windows antes de liberar memoria de trabajo
    MSG msg;
    while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    SystemInfo::trim_memory();
#endif

    // restaura el contexto previo si se creo una ventana secundaria durante el bucle activo
    if (prev_ctx && prev_ctx != window) {
        glfwMakeContextCurrent(prev_ctx);
    }

    return true;
}

void RenderingDevice::destroy_window() {
    render_callback = nullptr;

    // libera hooks nativos, recursos de opengl y el contexto glfw si la ventana sigue activa
    if (native_window) {
        GLFWwindow* win = static_cast<GLFWwindow*>(native_window);
        GLFWwindow* prev_ctx = glfwGetCurrentContext();

#if defined(_WIN32)
        HWND hwnd = glfwGetWin32Window(win);
        OSWindows::remove_window_hooks(hwnd);
#endif

        // activa el contexto propietario antes de destruir objetos de gpu vinculados a esta ventana
        glfwMakeContextCurrent(win);

        if (geom_vao)    { glDeleteVertexArrays(1, &geom_vao); geom_vao = 0; }
        if (geom_vbo)    { glDeleteBuffers(1, &geom_vbo); geom_vbo = 0; }
        if (geom_ebo)    { glDeleteBuffers(1, &geom_ebo); geom_ebo = 0; }
        if (geom_shader) { glDeleteProgram(geom_shader); geom_shader = 0; }

        if (m_default_white_texture) {
            glDeleteTextures(1, &m_default_white_texture);
            m_default_white_texture = 0;
        }

        if (s_shared_context_window == win) {
            s_shared_context_window = nullptr;
        }

        glfwDestroyWindow(win);
        native_window = nullptr;
        s_glfw_window_count--;

        // restaura el contexto anterior si pertenece a otra ventana que sigue activa
        if (prev_ctx && prev_ctx != win && s_glfw_window_count > 0) {
            glfwMakeContextCurrent(prev_ctx);
        }

        // finaliza glfw unicamente cuando se cierra la ultima ventana del proceso
        if (s_glfw_window_count <= 0) {
            s_glfw_window_count = 0;
            s_shared_context_window = nullptr;
            glfwTerminate();
        }
    }
}

void RenderingDevice::set_window_mode(WindowMode p_mode) {
    if (!native_window) return;
    GLFWwindow* win = static_cast<GLFWwindow*>(native_window);

    // transicion a pantalla completa guardando posicion y dimensiones en modo ventana
    if (p_mode == WindowMode::Fullscreen) {
        glfwGetWindowPos(win, &windowed_pos.x, &windowed_pos.y);
        glfwGetWindowSize(win, &windowed_size.width, &windowed_size.height);

        GLFWmonitor* monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode* vid = glfwGetVideoMode(monitor);
        if (monitor && vid) {
            glfwSetWindowMonitor(win, monitor, 0, 0, vid->width, vid->height, vid->refreshRate);
        }
    } else if (p_mode == WindowMode::Maximized) {
        // sale de pantalla completa si aplica antes de maximizar
        if (glfwGetWindowMonitor(win) != nullptr) {
            glfwSetWindowMonitor(win, nullptr, windowed_pos.x, windowed_pos.y, windowed_size.width, windowed_size.height, 0);
        }
        glfwMaximizeWindow(win);
    } else {
        // restaura la ventana al modo flotante con sus metricas guardadas
        if (glfwGetWindowMonitor(win) != nullptr) {
            glfwSetWindowMonitor(win, nullptr, windowed_pos.x, windowed_pos.y, windowed_size.width, windowed_size.height, 0);
        } else {
            glfwRestoreWindow(win);
        }
    }
}

void RenderingDevice::trigger_frame_update() {
    if (!native_window) return;

    GLFWwindow* win = static_cast<GLFWwindow*>(native_window);
#if defined(_WIN32)
    // omite actualizaciones si la ventana se encuentra minimizada en la barra de tareas
    HWND hwnd = glfwGetWin32Window(win);
    if (hwnd && IsIconic(hwnd) != 0) {
        return;
    }
#endif

    int fb_w = 0, fb_h = 0;
    glfwGetFramebufferSize(win, &fb_w, &fb_h);
    // evita renderizar con framebuffer invalido
    if (fb_w <= 0 || fb_h <= 0) {
        return;
    }

    make_current();

    // reajusta viewport y marca la proyeccion cuando cambia el framebuffer
    if (fb_w != current_screen_size.width || fb_h != current_screen_size.height) {
        current_screen_size = Size2i(fb_w, fb_h);
        m_proj_dirty = true;
        set_viewport(Point2i(0, 0), current_screen_size);
    }

    // dispara el callback de dibujo e intercambia buffers durante eventos modales
    if (render_callback) {
        render_callback();
        swap_buffers();
    }
}

Size2i RenderingDevice::get_window_size() const {
    if (native_window) {
        int w = 0, h = 0;
        glfwGetWindowSize(static_cast<GLFWwindow*>(native_window), &w, &h);
        return Size2i(w, h);
    }
    return current_screen_size;
}

Size2i RenderingDevice::get_framebuffer_size() const {
    if (native_window) {
        int w = 0, h = 0;
        glfwGetFramebufferSize(static_cast<GLFWwindow*>(native_window), &w, &h);
        return Size2i(w, h);
    }
    return current_screen_size;
}

Point2i RenderingDevice::get_window_position() const {
    if (native_window) {
        int x = 0, y = 0;
        glfwGetWindowPos(static_cast<GLFWwindow*>(native_window), &x, &y);
        return Point2i(x, y);
    }
    return windowed_pos;
}

bool RenderingDevice::is_window_maximized() const {
    if (native_window) {
        return glfwGetWindowAttrib(static_cast<GLFWwindow*>(native_window), GLFW_MAXIMIZED) == GLFW_TRUE;
    }
    return false;
}

void RenderingDevice::make_current() {
    if (native_window) {
        glfwMakeContextCurrent(static_cast<GLFWwindow*>(native_window));
    }
}

void RenderingDevice::poll_events() {
    glfwPollEvents();
}

void RenderingDevice::wait_events_timeout(double p_timeout_seconds) {
    glfwWaitEventsTimeout(p_timeout_seconds);
}

void RenderingDevice::post_empty_event() {
    glfwPostEmptyEvent();
}

void RenderingDevice::swap_buffers() {
    if (native_window) {
        glfwSwapBuffers(static_cast<GLFWwindow*>(native_window));
    }
}

bool RenderingDevice::window_should_close() const {
    return native_window ? glfwWindowShouldClose(static_cast<GLFWwindow*>(native_window)) : true;
}

void RenderingDevice::set_window_size(const Size2i& p_size) {
    if (native_window) {
        glfwSetWindowSize(static_cast<GLFWwindow*>(native_window), p_size.width, p_size.height);
    }
}

void RenderingDevice::set_window_position(const Point2i& p_pos) {
    if (native_window) {
        glfwSetWindowPos(static_cast<GLFWwindow*>(native_window), p_pos.x, p_pos.y);
    }
}

void RenderingDevice::set_window_title(const String& p_title) {
    if (native_window) {
        glfwSetWindowTitle(static_cast<GLFWwindow*>(native_window), p_title.c_str());
    }
}

void RenderingDevice::set_vsync(bool p_enabled) {
    glfwSwapInterval(p_enabled ? 1 : 0);
}

/*estado de renderizado*/

void RenderingDevice::set_viewport(const Point2i& p_position, const Size2i& p_size) {
    if (p_size.width <= 0 || p_size.height <= 0) return;

    m_viewport_pos  = p_position;
    m_viewport_size = p_size;

    glViewport(
        static_cast<GLint>(p_position.x),
        static_cast<GLint>(p_position.y),
        static_cast<GLsizei>(p_size.width),
        static_cast<GLsizei>(p_size.height)
    );
}

void RenderingDevice::set_clear_color(const Color& p_color) {
    glClearColor(p_color.r, p_color.g, p_color.b, p_color.a);
}

void RenderingDevice::clear_buffers(bool p_color, bool p_depth, bool p_stencil) {
    GLbitfield mask = 0;

    // compone la mascara de bits segun los buffers solicitados
    if (p_color)   mask |= GL_COLOR_BUFFER_BIT;
    if (p_depth)   mask |= GL_DEPTH_BUFFER_BIT;
    if (p_stencil) mask |= GL_STENCIL_BUFFER_BIT;
    glClear(mask);
}

void RenderingDevice::set_scissor(const Point2i& p_position, const Size2i& p_size) {
    if (p_size.width <= 0 || p_size.height <= 0) return;

    glScissor(
        static_cast<GLint>(p_position.x),
        static_cast<GLint>(p_position.y),
        static_cast<GLsizei>(p_size.width),
        static_cast<GLsizei>(p_size.height)
    );
}

void RenderingDevice::set_scissor_enabled(bool p_enabled) {
    if (p_enabled) {
        glEnable(GL_SCISSOR_TEST);
    } else {
        glDisable(GL_SCISSOR_TEST);
    }
}

void RenderingDevice::set_blend_enabled(bool p_enabled) {
    if (p_enabled) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    } else {
        glDisable(GL_BLEND);
    }
}

/*pipeline geometrico*/

void RenderingDevice::init_geometry_pipeline() {
    // compilacion y enlace del programa de shaders base para geometria 2d
    GLuint vs = compile_shader(GL_VERTEX_SHADER, vertex_shader_src);
    GLuint fs = compile_shader(GL_FRAGMENT_SHADER, fragment_shader_src);

    geom_shader = glCreateProgram();
    glAttachShader(geom_shader, vs);
    glAttachShader(geom_shader, fs);
    glLinkProgram(geom_shader);

    GLint linked = GL_FALSE;
    glGetProgramiv(geom_shader, GL_LINK_STATUS, &linked);
    if (!linked) {
        char log[512];
        glGetProgramInfoLog(geom_shader, sizeof(log), nullptr, log);
        std::cerr << "[RenderingDevice] Error al enlazar programa de shaders: " << log << std::endl;
    }

    glDeleteShader(vs);
    glDeleteShader(fs);

    geom_proj_loc = glGetUniformLocation(geom_shader, "u_projection");

    // reserva inicial de vao, vbo y ebo con memoria dinamica en gpu
    glGenVertexArrays(1, &geom_vao);
    glGenBuffers(1, &geom_vbo);
    glGenBuffers(1, &geom_ebo);

    glBindVertexArray(geom_vao);

    glBindBuffer(GL_ARRAY_BUFFER, geom_vbo);
    glBufferData(GL_ARRAY_BUFFER, current_max_vertex_bytes, nullptr, GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, geom_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, current_max_index_bytes, nullptr, GL_DYNAMIC_DRAW);

    // configuracion de layout intercalado: pos(2), color(4), uv(2) y tex_index(1)
    constexpr GLsizei STRIDE = sizeof(float) * 9;

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, STRIDE, reinterpret_cast<void*>(0));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, STRIDE, reinterpret_cast<void*>(sizeof(float) * 2));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, STRIDE, reinterpret_cast<void*>(sizeof(float) * 6));

    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, STRIDE, reinterpret_cast<void*>(sizeof(float) * 8));

    glBindVertexArray(0);

    // creacion de textura blanca 1x1 en el slot 0 para primitivas de color solido
    uint32_t white_pixel = 0xFFFFFFFF;
    glGenTextures(1, &m_default_white_texture);
    glBindTexture(GL_TEXTURE_2D, m_default_white_texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, &white_pixel);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_default_white_texture);

    // vinculacion del arreglo de samplers u_textures a las unidades gl_texture0..15
    GLint samplers[16];
    for (int i = 0; i < 16; ++i) {
        samplers[i] = i;
    }

    GLint tex_loc = glGetUniformLocation(geom_shader, "u_textures");
    if (tex_loc != -1) {
        glUseProgram(geom_shader);
        glUniform1iv(tex_loc, 16, samplers);
    }
}

void RenderingDevice::render_geometry(const void* p_vertices, size_t p_vertex_bytes, const uint32_t* p_indices, size_t p_index_count) {
    // omite la llamada de dibujo si no existen datos validos
    if (!p_vertices || p_index_count == 0) return;

    size_t index_bytes = p_index_count * sizeof(uint32_t);

    glUseProgram(geom_shader);

    // recalcula y sube la matriz ortografica solo cuando el viewport fue modificado
    if (m_proj_dirty) {
        update_orthographic_projection();
    }

    glBindVertexArray(geom_vao);

    // subida de vertices mediante buffer orphaning para evitar stalls de sincronizacion en el driver
    glBindBuffer(GL_ARRAY_BUFFER, geom_vbo);
    if (p_vertex_bytes > current_max_vertex_bytes) {
        current_max_vertex_bytes = p_vertex_bytes * 2;
    }
    glBufferData(GL_ARRAY_BUFFER, current_max_vertex_bytes, nullptr, GL_DYNAMIC_DRAW);
    glBufferSubData(GL_ARRAY_BUFFER, 0, p_vertex_bytes, p_vertices);

    // subida de indices mediante buffer orphaning con crecimiento dinamico
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, geom_ebo);
    if (index_bytes > current_max_index_bytes) {
        current_max_index_bytes = index_bytes * 2;
    }
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, current_max_index_bytes, nullptr, GL_DYNAMIC_DRAW);
    glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, 0, index_bytes, p_indices);

    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(p_index_count), GL_UNSIGNED_INT, nullptr);

    glBindVertexArray(0);
}