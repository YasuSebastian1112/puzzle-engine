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
    /*ciclo de vida*/
    CMakeDock(const String& p_title = "Salida");
    virtual ~CMakeDock() override;

    virtual void _process(float p_delta) override;

    /*acciones de compilacion y ejecucion*/
    void run_configure();
    void run_build();
    void run_clean();
    void run_build_and_run(const String& p_scene_res_path = "");
    void launch_project(const String& p_scene_res_path = "");
    void run_custom_command(const String& p_command, const String& p_task_label, LogChannel p_channel = LogChannel::CMake);
    void clear_output();

    /*consultas y callbacks*/
    bool is_running() const { return running.load(); }
    static String get_project_executable_path();
    void set_on_build_finished(std::function<void(bool)> p_cb) { on_build_finished_cb = std::move(p_cb); }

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

    // ejecucion encadenada tras una compilacion exitosa
    bool pending_launch_after_build = false;
    String pending_launch_scene;
    std::function<void(bool)> on_build_finished_cb;

    bool auto_scroll = true;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);

    /*metodos internos*/
    void _build_ui();
    void _update_responsive_layout();
    void _update_buttons_state();
    void _set_status(const String& p_text, const Color& p_color);
    void _join_worker_if_needed();

    static LogLevel _classify_cmake_line(const std::string& p_line);
    static void _apply_toolbar_btn(Button* p_btn, bool p_active = false, bool p_positive = false);
};