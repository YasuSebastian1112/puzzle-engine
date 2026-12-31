// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/docks/cmake_dock.h"
#include "editor/editor_theme.h"
#include "editor/cmake_generator.h"
#include "core/project_settings.h"
#include "core/class_db.h"
#include "platform/os.h"
#include "classes/interface/box_container.h"
#include "classes/interface/button.h"
#include "classes/interface/label.h"
#include "classes/resources/font_resource.h"
#include "globals/input/input.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <filesystem>

namespace fs = std::filesystem;

/*visor virtualizado de lineas de log (solo dibuja filas visibles)*/

class CMakeLogView : public Interface {
    CLASS_TYPE(CMakeLogView, Interface);

public:
    bool auto_scroll = true;

    CMakeLogView(const String& p_name = "CMakeLogView") : Interface(p_name) {
        set_focus_mode(FocusMode::Click);
        set_clip_contents(true);
    }

    virtual bool clips_children() const override { return true; }

    virtual Vector2 get_minimum_size() const override {
        Vector2 custom = get_custom_minimum_size();
        return Vector2(std::max(120.0f, custom.x), std::max(48.0f, custom.y));
    }

    void append_entries(const std::vector<LogEntry>& p_new_entries) {
        if (p_new_entries.empty()) return;

        entries.insert(entries.end(), p_new_entries.begin(), p_new_entries.end());
        if (entries.size() > MAX_LINES) {
            entries.erase(entries.begin(), entries.begin() + static_cast<ptrdiff_t>(entries.size() - MAX_LINES));
        }

        _recompute_scroll_bounds();
        if (auto_scroll) {
            scroll_y = max_scroll_y;
        }
        queue_redraw();
    }

    void clear_entries() {
        entries.clear();
        scroll_y = 0.0f;
        max_scroll_y = 0.0f;
        queue_redraw();
    }

    virtual void _process(float p_delta) override {
        Interface::_process(p_delta);
        if (!is_visible_in_tree()) return;

        _recompute_scroll_bounds();

        Rect2 rect = get_global_rect();
        Vector2 mouse_pos = Input::get_mouse_position();
        if (rect.has_point(mouse_pos)) {
            float wheel = Input::get_mouse_scroll().y;
            if (wheel != 0.0f) {
                float next_y = std::clamp(scroll_y - wheel * ROW_HEIGHT * 3.0f, 0.0f, max_scroll_y);
                if (next_y != scroll_y) {
                    scroll_y = next_y;
                    queue_redraw();
                }
            }
        }
    }

    virtual void _draw(RenderingGeometry* p_geometry) override {
        if (!p_geometry) return;

        Rect2 rect = get_global_rect();
        Color mod  = get_global_modulate();
        if (rect.size.x <= 2.0f || rect.size.y <= 2.0f) return;

        // fondo oscuro estilo terminal
        p_geometry->draw_rect(rect, EditorTheme::BG_DARKEST * mod, true);
        p_geometry->draw_rect(rect, EditorTheme::BORDER_SUBTLE * mod, false, 1.0f);

        Rect2 inner(rect.position.x + 1.0f, rect.position.y + 1.0f,
                    std::max(0.0f, rect.size.x - 2.0f), std::max(0.0f, rect.size.y - 2.0f));
        p_geometry->push_clip_rect(inner);

        Ref<FontResource> font = FontResource::get_default_font(12);
        if (font.is_valid()) {
            if (entries.empty()) {
                font->draw_text(
                    p_geometry,
                    Vector2(std::floor(inner.position.x + 8.0f), std::floor(inner.position.y + 8.0f)),
                    "Sin salida de compilacion. Usa 'Configurar', 'Compilar' o 'Ejecutar'.",
                    EditorTheme::TEXT_DISABLED * mod
                );
            } else {
                float line_h = font->get_line_height();
                float pad_top = 4.0f;
                size_t first_idx = static_cast<size_t>(std::max(0.0f, std::floor((scroll_y - pad_top) / ROW_HEIGHT)));
                size_t vis_count = static_cast<size_t>(std::ceil(inner.size.y / ROW_HEIGHT)) + 2;
                size_t last_idx  = std::min(entries.size(), first_idx + vis_count);

                for (size_t i = first_idx; i < last_idx; ++i) {
                    const LogEntry& e = entries[i];
                    float y = inner.position.y + pad_top + static_cast<float>(i) * ROW_HEIGHT - scroll_y;
                    float text_y = std::floor(y + (ROW_HEIGHT - line_h) * 0.5f);

                    // franja sutil para resaltar errores y advertencias
                    if (e.level == LogLevel::Error) {
                        p_geometry->draw_rect(Rect2(inner.position.x, y, inner.size.x, ROW_HEIGHT),
                                              Color(0.35f, 0.10f, 0.12f, 0.35f) * mod, true);
                    } else if (e.level == LogLevel::Warning) {
                        p_geometry->draw_rect(Rect2(inner.position.x, y, inner.size.x, ROW_HEIGHT),
                                              Color(0.35f, 0.28f, 0.08f, 0.28f) * mod, true);
                    }

                    std::string line_text = "[" + e.timestamp + "] " + e.message;
                    font->draw_text(
                        p_geometry,
                        Vector2(std::floor(inner.position.x + 8.0f), text_y),
                        line_text,
                        _color_for_level(e.level) * mod
                    );
                }
            }
        }

        // barra de desplazamiento vertical minimalista cuando el contenido excede el alto
        if (max_scroll_y > 0.5f && inner.size.y > 24.0f) {
            float total_h = static_cast<float>(entries.size()) * ROW_HEIGHT + 8.0f;
            float thumb_h = std::max(20.0f, inner.size.y * (inner.size.y / total_h));
            float ratio   = scroll_y / max_scroll_y;
            float thumb_y = inner.position.y + ratio * (inner.size.y - thumb_h);
            Rect2 thumb(inner.position.x + inner.size.x - 6.0f, std::floor(thumb_y), 4.0f, std::floor(thumb_h));
            p_geometry->draw_rect(thumb, EditorTheme::BORDER_MUTED * mod, true);
        }

        p_geometry->pop_clip_rect();
    }

private:
    static constexpr float ROW_HEIGHT = 18.0f;
    static constexpr size_t MAX_LINES = 2000;

    std::vector<LogEntry> entries;
    float scroll_y = 0.0f;
    float max_scroll_y = 0.0f;

    void _recompute_scroll_bounds() {
        float view_h = std::max(1.0f, get_size().y - 2.0f);
        float total_h = static_cast<float>(entries.size()) * ROW_HEIGHT + 8.0f;
        max_scroll_y = std::max(0.0f, total_h - view_h);
        scroll_y = std::clamp(scroll_y, 0.0f, max_scroll_y);
    }

    static Color _color_for_level(LogLevel p_level) {
        switch (p_level) {
            case LogLevel::Error:   return EditorTheme::DETAIL_RED;
            case LogLevel::Warning: return EditorTheme::DETAIL_YELLOW;
            case LogLevel::Success: return EditorTheme::DETAIL_GREEN;
            case LogLevel::Debug:
            case LogLevel::Trace:   return EditorTheme::TEXT_SECONDARY;
            default:                return EditorTheme::TEXT_MAIN;
        }
    }
};

void CMakeLogView::_bind_methods() {}

/*ciclo de vida del dock*/

CMakeDock::CMakeDock(const String& p_title)
    : EditorDock(p_title, "") {
    set_clip_contents(true);
    clear_placeholder();
    _build_ui();

    // carga historial previo del canal cmake y se suscribe a nuevas entradas
    auto existing = Logger::get().get_entries_by_channel(LogChannel::CMake);
    if (log_view && !existing.empty()) {
        log_view->append_entries(existing);
    }

    listener_id = Logger::get().add_listener([this](const LogEntry& p_entry) {
        if (p_entry.channel != LogChannel::CMake) return;
        std::lock_guard<std::mutex> lock(pending_mutex);
        pending_entries.push_back(p_entry);
    });
}

CMakeDock::~CMakeDock() {
    stop_running_process();
    if (listener_id != 0) {
        Logger::get().remove_listener(listener_id);
        listener_id = 0;
    }
    _join_worker_if_needed();
}

/*construccion de interfaz*/

void CMakeDock::_build_ui() {
    if (!content_vbox) return;
    content_vbox->set_separation(4.0f);

    // barra envuelta en clip para no forzar ancho minimo en el splitcontainer
    toolbar_clip = new Interface("CMakeToolbarClip");
    toolbar_clip->set_clip_contents(true);
    toolbar_clip->set_h_size_flags(Interface::SizeFlags::ExpandFill);
    toolbar_clip->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    content_vbox->add_child(toolbar_clip);

    toolbar_hbox = new HBoxContainer("CMakeToolbar");
    toolbar_hbox->set_separation(4.0f);
    toolbar_clip->add_child(toolbar_hbox);

    auto make_btn = [this](const String& p_id, const String& p_text, float p_w) {
        Button* b = new Button(p_id);
        b->set_font(FontResource::get_default_font(12));
        b->set_text(p_text);
        b->set_custom_minimum_size(Vector2(p_w, 26.0f));
        toolbar_hbox->add_child(b);
        return b;
    };

    btn_configure  = make_btn("CMakeBtnConfigure",  "Configurar",  84.0f);
    btn_build      = make_btn("CMakeBtnBuild",      "Compilar",    76.0f);
    btn_run        = make_btn("CMakeBtnRun",        "Ejecutar",    74.0f);
    btn_clean      = make_btn("CMakeBtnClean",      "Limpiar",     68.0f);
    btn_autoscroll = make_btn("CMakeBtnAutoScroll", "Auto-scroll", 86.0f);
    btn_clear      = make_btn("CMakeBtnClear",      "Vaciar",      60.0f);

    lbl_status = new Label("CMakeStatusLabel");
    lbl_status->set_font(FontResource::get_default_font(12));
    lbl_status->set_font_color(EditorTheme::TEXT_SECONDARY);
    lbl_status->set_horizontal_alignment(Label::ALIGN_RIGHT);
    lbl_status->set_vertical_alignment(Label::VALIGN_CENTER);
    lbl_status->set_h_size_flags(Interface::SizeFlags::ExpandFill);
    lbl_status->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    lbl_status->set_text("Listo");
    toolbar_hbox->add_child(lbl_status);

    log_view = new CMakeLogView("CMakeLogView");
    log_view->auto_scroll = auto_scroll;
    log_view->set_h_size_flags(Interface::SizeFlags::ExpandFill);
    log_view->set_v_size_flags(Interface::SizeFlags::ExpandFill);
    content_vbox->add_child(log_view);

    /*eventos*/

    btn_configure->set_on_pressed([this]() { run_configure(); });
    btn_build->set_on_pressed([this]()     { run_build(); });
    btn_run->set_on_pressed([this]()       { run_build_and_run("", RunTarget::System); });
    btn_clean->set_on_pressed([this]()     { run_clean(); });
    btn_clear->set_on_pressed([this]()     { clear_output(); });

    btn_autoscroll->set_on_pressed([this]() {
        auto_scroll = !auto_scroll;
        if (log_view) log_view->auto_scroll = auto_scroll;
        _update_buttons_state();
    });

    _update_buttons_state();
}

/*acciones de compilacion y ejecucion*/

String CMakeDock::_get_parallel_flag() {
    uint32_t cores = std::max(1u, OS::get().get_processor_count());
    return " --parallel " + std::to_string(cores);
}

String CMakeDock::get_project_executable_path() {
    const auto& settings = ProjectSettings::get();
    const String& proj_dir = settings.get_project_dir();
    if (proj_dir.empty()) return "";

    String target = settings.get_string("build", "target_name", "PuzzleGame");
#ifdef _WIN32
    target += ".exe";
#endif

    // busca primero en build/bin/<target> y luego en subcarpetas multi-config (Debug/Release)
    fs::path base_bin = fs::path(proj_dir) / "build" / "bin";
    fs::path direct = base_bin / target;
    if (fs::exists(direct)) return direct.generic_string();

    fs::path debug_bin = base_bin / "Debug" / target;
    if (fs::exists(debug_bin)) return debug_bin.generic_string();

    fs::path release_bin = base_bin / "Release" / target;
    if (fs::exists(release_bin)) return release_bin.generic_string();

    return direct.generic_string();
}

String CMakeDock::get_project_web_html_path() {
    const auto& settings = ProjectSettings::get();
    const String& proj_dir = settings.get_project_dir();
    if (proj_dir.empty()) return "";

    String target = settings.get_string("build", "target_name", "PuzzleGame") + ".html";
    return (fs::path(proj_dir) / "build-web" / "bin" / target).generic_string();
}

void CMakeDock::run_configure() {
    const String& proj_dir = ProjectSettings::get().get_project_dir();
    if (proj_dir.empty()) {
        PZ_LOG_CMAKE(LogLevel::Error, "No hay ningun proyecto activo cargado para configurar.");
        _set_status("Sin proyecto", EditorTheme::DETAIL_RED);
        return;
    }

    String sdk_err;
    if (!CMakeGenerator::ensure_sdk_files(proj_dir, sdk_err)) {
        PZ_LOG_CMAKE(LogLevel::Error, sdk_err);
        _set_status("Error SDK", EditorTheme::DETAIL_RED);
        return;
    }

    String build_dir = (fs::path(proj_dir) / "build").generic_string();
    String cmd = "cmake -S \"" + proj_dir + "\" -B \"" + build_dir + "\"";
    run_custom_command(cmd, "Configurando CMake...", LogChannel::CMake);
}

void CMakeDock::run_build() {
    const String& proj_dir = ProjectSettings::get().get_project_dir();
    if (proj_dir.empty()) {
        PZ_LOG_CMAKE(LogLevel::Error, "No hay ningun proyecto activo cargado para compilar.");
        _set_status("Sin proyecto", EditorTheme::DETAIL_RED);
        return;
    }

    String build_dir = (fs::path(proj_dir) / "build").generic_string();
    String cmd = "cmake --build \"" + build_dir + "\"" + _get_parallel_flag();
    run_custom_command(cmd, "Compilando proyecto...", LogChannel::CMake);
}

void CMakeDock::run_clean() {
    const String& proj_dir = ProjectSettings::get().get_project_dir();
    if (proj_dir.empty()) {
        PZ_LOG_CMAKE(LogLevel::Error, "No hay ningun proyecto activo cargado para limpiar.");
        _set_status("Sin proyecto", EditorTheme::DETAIL_RED);
        return;
    }

    String build_dir = (fs::path(proj_dir) / "build").generic_string();
    String cmd = "cmake --build \"" + build_dir + "\" --target clean";
    run_custom_command(cmd, "Limpiando build...", LogChannel::CMake);
}

void CMakeDock::run_build_and_run(const String& p_scene_res_path, RunTarget p_target) {
    const String& proj_dir = ProjectSettings::get().get_project_dir();
    if (proj_dir.empty()) {
        PZ_LOG_CMAKE(LogLevel::Error, "No hay ningun proyecto activo cargado.");
        _set_status("Sin proyecto", EditorTheme::DETAIL_RED);
        return;
    }

    String sdk_err;
    if (!CMakeGenerator::ensure_sdk_files(proj_dir, sdk_err)) {
        PZ_LOG_CMAKE(LogLevel::Error, sdk_err);
        _set_status("Error SDK", EditorTheme::DETAIL_RED);
        return;
    }

    pending_launch_after_build = true;
    pending_launch_target = p_target;
    pending_launch_scene  = p_scene_res_path;

    if (p_target == RunTarget::Web) {
        // verifica que emsdk este disponible en PATH (en Windows emcc/emcmake son .bat)
        String ver_out;
#if defined(_WIN32)
        int em_check = OS::get().execute("cmd.exe", { "/c", "emcc", "--version" }, &ver_out);
#else
        int em_check = OS::get().execute("emcc", { "--version" }, &ver_out);
#endif
        if (em_check != 0) {
            pending_launch_after_build = false;
            PZ_LOG_CMAKE(LogLevel::Error, "No se encontro 'emcc' (Emscripten SDK) en PATH. Activa emsdk antes de ejecutar en Web.");
            _set_status("Falta emsdk", EditorTheme::DETAIL_RED);
            return;
        }

        fs::path web_build_dir = fs::path(proj_dir) / "build-web";

        // fuerza a Emscripten a re-enlazar y regenerar .data con las escenas/assets actualizados
        std::error_code rm_ec;
        String html_out = get_project_web_html_path();
        if (!html_out.empty()) {
            fs::remove(fs::path(html_out), rm_ec);
        }

        String cmd;
        if (!fs::exists(web_build_dir / "CMakeCache.txt")) {
            cmd = "emcmake cmake -S \"" + proj_dir + "\" -B \"" + web_build_dir.generic_string() +
                  "\" && cmake --build \"" + web_build_dir.generic_string() + "\"" + _get_parallel_flag();
        } else {
            cmd = "cmake --build \"" + web_build_dir.generic_string() + "\"" + _get_parallel_flag();
        }
        run_custom_command(cmd, "Compilando para Web...", LogChannel::CMake);
        return;
    }

    fs::path build_dir = fs::path(proj_dir) / "build";
    String cmd;
    if (!fs::exists(build_dir / "CMakeCache.txt")) {
        cmd = "cmake -S \"" + proj_dir + "\" -B \"" + build_dir.generic_string() +
              "\" && cmake --build \"" + build_dir.generic_string() + "\"" + _get_parallel_flag();
    } else {
        cmd = "cmake --build \"" + build_dir.generic_string() + "\"" + _get_parallel_flag();
    }

    run_custom_command(cmd, "Compilando para Sistema...", LogChannel::CMake);
}

void CMakeDock::launch_project(const String& p_scene_res_path) {
    const String& proj_dir = ProjectSettings::get().get_project_dir();
    String exe_path = get_project_executable_path();

    if (exe_path.empty() || !fs::exists(fs::path(exe_path))) {
        PZ_LOG_CMAKE(LogLevel::Error, "Ejecutable no encontrado: " + exe_path);
        _set_status("Sin ejecutable", EditorTheme::DETAIL_RED);
        return;
    }

    stop_running_process();

    std::vector<String> args = { "--project", proj_dir };
    if (!p_scene_res_path.empty()) {
        args.push_back("--scene");
        args.push_back(p_scene_res_path);
    }

    // lanza el binario nativo mediante OS::create_process para poder detenerlo con el boton Stop
    active_game_pid = OS::get().create_process(exe_path, args);
    if (active_game_pid > 0) {
        PZ_LOG_DBG(LogLevel::Info, "Juego iniciado en Sistema (PID " + std::to_string(active_game_pid) + ").");
        _set_status("Ejecutando (Sistema)", EditorTheme::DETAIL_GREEN);
    } else {
        PZ_LOG_DBG(LogLevel::Error, "No se pudo lanzar el ejecutable: " + exe_path);
        _set_status("Error al lanzar", EditorTheme::DETAIL_RED);
    }

    _notify_session_state();
}

void CMakeDock::launch_web_project(const String& p_scene_res_path) {
    String html_path = get_project_web_html_path();

    if (html_path.empty() || !fs::exists(fs::path(html_path))) {
        PZ_LOG_CMAKE(LogLevel::Error, "Salida WebAssembly no encontrada: " + html_path);
        _set_status("Sin build Web", EditorTheme::DETAIL_RED);
        return;
    }

    stop_running_process();

    String web_bin_dir = fs::path(html_path).parent_path().generic_string();
    String html_file   = fs::path(html_path).filename().generic_string();
    constexpr const char* k_port = "8060";

    // detecta un interprete real de Python (evita el stub python3.exe de Microsoft Store en Windows)
    String python_cmd;
    String py_out;
#if defined(_WIN32)
    if (OS::get().execute("python", { "--version" }, &py_out) == 0 && py_out.find("Python") != String::npos) {
        python_cmd = "python";
    } else if (OS::get().execute("py", { "-3", "--version" }, &py_out) == 0 && py_out.find("Python") != String::npos) {
        python_cmd = "py";
    }
#else
    if (OS::get().execute("python3", { "--version" }, &py_out) == 0) {
        python_cmd = "python3";
    } else if (OS::get().execute("python", { "--version" }, &py_out) == 0) {
        python_cmd = "python";
    }
#endif

    if (!python_cmd.empty()) {
        std::vector<String> args = (python_cmd == "py")
            ? std::vector<String>{ "-3", "-m", "http.server", k_port, "--bind", "127.0.0.1", "-d", web_bin_dir }
            : std::vector<String>{ "-m", "http.server", k_port, "--bind", "127.0.0.1", "-d", web_bin_dir };
        web_server_pid = OS::get().create_process(python_cmd, args);
    }

    if (web_server_pid <= 0) {
        PZ_LOG_DBG(LogLevel::Error, "No se pudo iniciar el servidor HTTP local (requiere Python en PATH).");
        _set_status("Error servidor Web", EditorTheme::DETAIL_RED);
        return;
    }

    // pequena pausa para que http.server enlace el puerto antes de abrir el navegador
    OS::get().delay_msec(350);

    String url = String("http://127.0.0.1:") + k_port + "/" + html_file;
    if (!p_scene_res_path.empty()) {
        url += "?scene=" + p_scene_res_path;
    }

    OS::get().shell_open(url);
    PZ_LOG_DBG(LogLevel::Success, "Servidor Web activo en " + url + " (PID " + std::to_string(web_server_pid) + ").");
    _set_status("Ejecutando (Web)", EditorTheme::DETAIL_GREEN);
    _notify_session_state();
}

void CMakeDock::stop_running_process() {
    bool stopped_any = false;

    if (active_game_pid > 0) {
        OS::get().kill_process(active_game_pid);
        active_game_pid = -1;
        stopped_any = true;
    }

    if (web_server_pid > 0) {
        OS::get().kill_process(web_server_pid);
        web_server_pid = -1;
        stopped_any = true;
    }

    if (stopped_any) {
        PZ_LOG_DBG(LogLevel::Info, "Ejecucion detenida por el usuario.");
        _set_status("Detenido", EditorTheme::TEXT_SECONDARY);
        _notify_session_state();
    }
}

void CMakeDock::run_custom_command(const String& p_command, const String& p_task_label, LogChannel p_channel) {
    if (running.load()) {
        Logger::get().log(LogLevel::Warning, p_channel, "Ya hay un proceso en ejecucion.");
        return;
    }

    _join_worker_if_needed();
    running.store(true);
    task_finished_flag.store(false);
    last_exit_code.store(0);

    _set_status(p_task_label, EditorTheme::DETAIL_YELLOW);
    _update_buttons_state();

    Logger::get().log(LogLevel::Info, p_channel, ">> " + p_command);

#ifdef _WIN32
    // cmd.exe /c elimina la primera y ultima comilla si hay varios argumentos entrecomillados
    std::string full_cmd = "\"" + p_command + " 2>&1\"";
#else
    std::string full_cmd = p_command + " 2>&1";
#endif

    worker_thread = std::thread([this, full_cmd, p_channel]() {
#ifdef _WIN32
        FILE* pipe = _popen(full_cmd.c_str(), "r");
#else
        FILE* pipe = popen(full_cmd.c_str(), "r");
#endif
        if (!pipe) {
            Logger::get().log(LogLevel::Error, p_channel, "No se pudo iniciar el proceso externo.");
            last_exit_code.store(-1);
            running.store(false);
            task_finished_flag.store(true);
            return;
        }

        char buffer[512];
        std::string line_acc;
        while (std::fgets(buffer, sizeof(buffer), pipe) != nullptr) {
            line_acc += buffer;
            size_t nl = std::string::npos;
            while ((nl = line_acc.find('\n')) != std::string::npos) {
                std::string line = line_acc.substr(0, nl);
                if (!line.empty() && line.back() == '\r') line.pop_back();
                line_acc.erase(0, nl + 1);
                if (!line.empty()) {
                    LogLevel lvl = (p_channel == LogChannel::CMake) ? _classify_cmake_line(line) : LogLevel::Info;
                    Logger::get().log(lvl, p_channel, line);
                }
            }
        }
        if (!line_acc.empty()) {
            if (line_acc.back() == '\r') line_acc.pop_back();
            if (!line_acc.empty()) {
                LogLevel lvl = (p_channel == LogChannel::CMake) ? _classify_cmake_line(line_acc) : LogLevel::Info;
                Logger::get().log(lvl, p_channel, line_acc);
            }
        }

#ifdef _WIN32
        int exit_code = _pclose(pipe);
#else
        int exit_code = pclose(pipe);
#endif
        last_exit_code.store(exit_code);
        if (exit_code == 0) {
            Logger::get().log(LogLevel::Success, p_channel, "Proceso finalizado correctamente (codigo 0).");
        } else {
            Logger::get().log(LogLevel::Error, p_channel, "Proceso finalizado con error (codigo " + std::to_string(exit_code) + ").");
        }

        running.store(false);
        task_finished_flag.store(true);
    });
}

void CMakeDock::clear_output() {
    Logger::get().clear_channel(LogChannel::CMake);
    {
        std::lock_guard<std::mutex> lock(pending_mutex);
        pending_entries.clear();
    }
    if (log_view) {
        log_view->clear_entries();
    }
}

/*procesamiento y layout*/

void CMakeDock::_poll_active_processes(float p_delta) {
    if (!has_active_session()) return;

    process_poll_timer += p_delta;
    if (process_poll_timer < 0.5f) return;
    process_poll_timer = 0.0f;

    bool changed = false;
    if (active_game_pid > 0 && !OS::get().is_process_running(active_game_pid)) {
        active_game_pid = -1;
        changed = true;
    }
    if (web_server_pid > 0 && !OS::get().is_process_running(web_server_pid)) {
        web_server_pid = -1;
        changed = true;
    }

    if (changed && !has_active_session()) {
        _set_status("Listo", EditorTheme::TEXT_SECONDARY);
        _notify_session_state();
    }
}

void CMakeDock::_notify_session_state() {
    if (on_session_state_changed_cb) {
        on_session_state_changed_cb(has_active_session());
    }
}

void CMakeDock::_process(float p_delta) {
    EditorDock::_process(p_delta);
    _update_responsive_layout();
    _poll_active_processes(p_delta);

    // drena entradas llegadas desde el hilo de compilacion en el hilo principal
    std::vector<LogEntry> batch;
    {
        std::lock_guard<std::mutex> lock(pending_mutex);
        if (!pending_entries.empty()) {
            batch.swap(pending_entries);
        }
    }
    if (!batch.empty() && log_view) {
        log_view->append_entries(batch);
    }

    if (task_finished_flag.exchange(false)) {
        _join_worker_if_needed();
        bool ok = (last_exit_code.load() == 0);

        if (ok) {
            _set_status("Proceso OK", EditorTheme::DETAIL_GREEN);
        } else {
            _set_status("Error (" + std::to_string(last_exit_code.load()) + ")", EditorTheme::DETAIL_RED);
        }
        _update_buttons_state();

        if (on_build_finished_cb) {
            on_build_finished_cb(ok);
        }

        // si venia de "Play" o "Escena", lanza en Sistema o en Web segun lo seleccionado
        if (pending_launch_after_build) {
            pending_launch_after_build = false;
            RunTarget target_to_run = pending_launch_target;
            String scene_to_run = std::move(pending_launch_scene);
            pending_launch_scene.clear();
            if (ok) {
                if (target_to_run == RunTarget::Web) launch_web_project(scene_to_run);
                else                                 launch_project(scene_to_run);
            }
        }
    }
}

void CMakeDock::_update_responsive_layout() {
    if (!toolbar_clip || !toolbar_hbox) return;

    Vector2 sz = get_size();
    if (sz.x <= 1.0f || sz.y <= 1.0f || sz == last_layout_size) return;
    last_layout_size = sz;

    constexpr float PAD_X = 16.0f;
    constexpr float BAR_H = 26.0f;
    float inner_w = std::floor(std::max(120.0f, sz.x - PAD_X));

    toolbar_hbox->set_size(Vector2(inner_w, BAR_H));
    toolbar_hbox->queue_sort();

    content_vbox->queue_sort();
    queue_redraw();
}

void CMakeDock::_update_buttons_state() {
    bool busy = running.load();
    if (btn_configure)  { btn_configure->set_disabled(busy);  _apply_toolbar_btn(btn_configure, false, false); }
    if (btn_build)      { btn_build->set_disabled(busy);      _apply_toolbar_btn(btn_build, false, true); }
    if (btn_run)        { btn_run->set_disabled(busy);        _apply_toolbar_btn(btn_run, false, true); }
    if (btn_clean)      { btn_clean->set_disabled(busy);      _apply_toolbar_btn(btn_clean, false, false); }
    if (btn_autoscroll) { _apply_toolbar_btn(btn_autoscroll, auto_scroll, false); }
    if (btn_clear)      { _apply_toolbar_btn(btn_clear, false, false); }
}

void CMakeDock::_set_status(const String& p_text, const Color& p_color) {
    if (!lbl_status) return;
    lbl_status->set_text(p_text);
    lbl_status->set_font_color(p_color);
}

void CMakeDock::_join_worker_if_needed() {
    if (worker_thread.joinable()) {
        worker_thread.join();
    }
}

LogLevel CMakeDock::_classify_cmake_line(const std::string& p_line) {
    std::string lower = p_line;
    for (char& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

    if (lower.find("error:") != std::string::npos ||
        lower.find("fatal error") != std::string::npos ||
        lower.find("cmake error") != std::string::npos ||
        lower.find("failed:") != std::string::npos) {
        return LogLevel::Error;
    }
    if (lower.find("warning:") != std::string::npos ||
        lower.find("cmake warning") != std::string::npos) {
        return LogLevel::Warning;
    }
    if (lower.find("built target") != std::string::npos ||
        lower.find("configuring done") != std::string::npos ||
        lower.find("generating done") != std::string::npos) {
        return LogLevel::Success;
    }
    return LogLevel::Info;
}

void CMakeDock::_apply_toolbar_btn(Button* p_btn, bool p_active, bool p_positive) {
    if (!p_btn) return;

    static Ref<StyleBox> pos_normal   = EditorTheme::make_flat(EditorTheme::DETAIL_GREEN_DIM, EditorTheme::DETAIL_GREEN, 1.0f, 4.0f);
    static Ref<StyleBox> pos_hover    = EditorTheme::make_flat(EditorTheme::DETAIL_GREEN_DIM.lightened(0.12f), EditorTheme::DETAIL_GREEN, 1.0f, 4.0f);
    static Ref<StyleBox> pos_pressed  = EditorTheme::make_flat(EditorTheme::DETAIL_GREEN, EditorTheme::TEXT_MAIN, 1.0f, 4.0f);

    static Ref<StyleBox> act_normal   = EditorTheme::make_flat(EditorTheme::ACCENT_DARK, EditorTheme::ACCENT_MID, 1.0f, 4.0f);
    static Ref<StyleBox> act_hover    = EditorTheme::make_flat(EditorTheme::ACCENT_MID, EditorTheme::ACCENT_LIGHT, 1.0f, 4.0f);
    static Ref<StyleBox> act_pressed  = EditorTheme::make_flat(EditorTheme::ACCENT_LIGHT, EditorTheme::TEXT_MAIN, 1.0f, 4.0f);

    static Ref<StyleBox> idle_normal  = EditorTheme::make_flat(Color(0.11f, 0.13f, 0.17f, 1.0f), EditorTheme::BORDER_SUBTLE, 1.0f, 4.0f);
    static Ref<StyleBox> idle_hover   = EditorTheme::make_flat(EditorTheme::SURFACE_HOVER, EditorTheme::ACCENT_MID, 1.0f, 4.0f);
    static Ref<StyleBox> idle_pressed = EditorTheme::make_flat(EditorTheme::SURFACE_ACTIVE, EditorTheme::ACCENT_LIGHT, 1.0f, 4.0f);

    if (p_positive) {
        p_btn->set_style_normal(pos_normal);
        p_btn->set_style_hover(pos_hover);
        p_btn->set_style_pressed(pos_pressed);
    } else if (p_active) {
        p_btn->set_style_normal(act_normal);
        p_btn->set_style_hover(act_hover);
        p_btn->set_style_pressed(act_pressed);
    } else {
        p_btn->set_style_normal(idle_normal);
        p_btn->set_style_hover(idle_hover);
        p_btn->set_style_pressed(idle_pressed);
    }
    p_btn->set_style_disabled(EditorTheme::button_disabled());
    p_btn->set_style_focus(EditorTheme::button_focus());
}

/*registro de clase*/

void CMakeDock::_bind_methods() {}