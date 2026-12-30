// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "command_dispatcher.h"
#include <thread>
#include <mutex>
#include <queue>
#include <vector>
#include <atomic>
#include <string>
#include <functional>

/*estructuras*/

// entrada almacenada en el buffer de salida para renderizar en una consola ui interna
struct ConsoleLogEntry {
    std::string text;
    CommandDispatcher::LogLevel level = CommandDispatcher::LogLevel::Normal;
};

class EngineConsole {
public:
    /*ciclo de vida*/
    EngineConsole();
    ~EngineConsole();

    void start(bool p_enable_std_input = true);
    void stop();

    /*despacho y escena*/
    CommandDispatcher& get_dispatcher();
    void set_scene_root(Node* p_root) { dispatcher.set_scene_root(p_root); }
    void set_scene_root_provider(CommandDispatcher::SceneRootProvider p_provider) {
        dispatcher.set_scene_root_provider(std::move(p_provider));
    }
    void set_on_scene_modified(CommandDispatcher::SceneModifiedCallback p_cb) {
        dispatcher.set_on_scene_modified(std::move(p_cb));
    }
    void process_commands();

    /*soporte para cli integrado*/
    void submit_command(const std::string& p_command);
    void set_external_output_callback(CommandDispatcher::OutputCallback p_callback);
    void set_on_clear_callback(std::function<void()> p_callback);
    std::vector<std::string> get_completions(const std::string& p_input) const {
        return dispatcher.get_completions(p_input);
    }
    std::vector<ConsoleLogEntry> get_log_entries() const;
    std::vector<std::string> get_history() const;
    void clear_log();

    /*terminal nativa*/
    void render_ui();
    void print_history();
    void clear_history();

private:
    /*estado interno*/
    CommandDispatcher dispatcher;
    std::queue<std::string> pending_commands;
    std::vector<std::string> command_history;
    std::vector<ConsoleLogEntry> log_buffer;
    CommandDispatcher::OutputCallback external_output = nullptr;
    std::function<void()> on_clear_callback = nullptr;

    std::mutex queue_mutex;
    mutable std::mutex history_mutex;
    mutable std::mutex log_mutex;

    std::thread input_thread;
    std::atomic<bool> is_running{false};
    bool std_input_enabled = true;

    void read_input_loop();
    void record_output(const std::string& p_text, CommandDispatcher::LogLevel p_level);
    void print_logo();
    void print_prompt_box();
};