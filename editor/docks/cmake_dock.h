// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "editor/docks/editor_dock.h"
#include "platform/logger.h"
#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
#include <thread>
#include <vector>

class HBoxContainer;
class Button;
class Label;
class CMakeLogView;

class CMakeDock : public EditorDock {
    CLASS_TYPE(CMakeDock, EditorDock);

public:
    /*plataforma destino de ejecucion*/
    enum class RunTarget : uint8_t {
        System,
        Web
    };

    /*ciclo de vida*/
    CMakeDock(const String& p_title = "Salida");
    virtual ~CMakeDock() override;

    virtual void _process(float p_delta) override;

    /*acciones de compilacion y ejecucion*/
    void run_configure();
    void run_build();
    void run_clean();
    void run_build_and_run(const String& p_scene_res_path = "", RunTarget p_target = RunTarget::System);
    void launch_project(const String& p_scene_res_path = "");
    void launch_web_project(const String& p_scene_res_path = "");
    void stop_running_process();
    void run_custom_command(const String& p_command, const String& p_task_label, LogChannel p_channel = LogChannel::CMake);
    void clear_output();

    /*consultas y callbacks*/
    bool is_running() const { return running.load(); }
    bool has_active_session() const { return active_game_pid > 0 || web_server_pid > 0; }
    static String get_project_executable_path();
    static String get_project_web_html_path();
    void set_on_build_finished(std::function<void(bool)> p_cb) { on_build_finished_cb = std::move(p_cb); }
    void set_on_session_state_changed(std::function<void(bool)> p_cb) { on_session_state_changed_cb = std::move(p_cb); }

private:
    /*nodos de interfaz*/
    Interface* toolbar_clip = nullptr;
    HBoxContainer* toolbar_hbox = nullptr;
    Button* btn_configure = nullptr;
    Button* btn_build = nullptr;
    Button* btn_run = nullptr;
    Button* btn_clean = nullptr;
    Button* btn_autoscroll = nullptr;
    Button* btn_clear = nullptr;
    Label* lbl_status = nullptr;

    CMakeLogView* log_view = nullptr;

    /*estado de ejecucion y sincronizacion con logger*/
    Logger::ListenerId listener_id = 0;
    std::mutex pending_mutex;
    std::vector<LogEntry> pending_entries;

    std::thread worker_thread;
    std::atomic<bool> running{false};
    std::atomic<bool> task_finished_flag{false};
    std::atomic<int> last_exit_code{0};

    // ejecucion encadenada tras una compilacion exitosa (nativa o web)
    bool pending_launch_after_build = false;
    RunTarget pending_launch_target = RunTarget::System;
    String pending_launch_scene;

    // seguimiento de procesos lanzados por OS para soportar Stop y servidor web local
    int64_t active_game_pid = -1;
    int64_t web_server_pid  = -1;
    float process_poll_timer = 0.0f;

    std::function<void(bool)> on_build_finished_cb;
    std::function<void(bool)> on_session_state_changed_cb;

    bool auto_scroll = true;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);

    /*metodos internos*/
    void _build_ui();
    void _update_responsive_layout();
    void _update_buttons_state();
    void _poll_active_processes(float p_delta);
    void _notify_session_state();
    void _set_status(const String& p_text, const Color& p_color);
    void _join_worker_if_needed();

    static String _get_parallel_flag();
    static LogLevel _classify_cmake_line(const std::string& p_line);
    static void _apply_toolbar_btn(Button* p_btn, bool p_active = false, bool p_positive = false);
};