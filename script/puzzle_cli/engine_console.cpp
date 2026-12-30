// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "engine_console.h"
#include <iostream>

#ifdef _WIN32
#include <windows.h>
#endif

/*colores ansi*/

#define ANSI_RESET      "\033[0m"
#define ANSI_GRAY       "\033[38;2;110;115;135m"
#define ANSI_DARK_GRAY  "\033[38;2;70;75;90m"
#define ANSI_YELLOW     "\033[38;2;250;197;28m"
#define ANSI_ORANGE     "\033[38;2;245;130;32m"
#define ANSI_GREEN      "\033[38;2;74;222;40m"
#define ANSI_BLUE       "\033[38;2;40;105;218m"
#define ANSI_PURPLE     "\033[38;2;130;53;245m"
#define ANSI_WHITE      "\033[38;2;230;235;245m"
#define ANSI_RED        "\033[38;2;245;70;70m"

/*ciclo de vida*/

EngineConsole::EngineConsole() {
    dispatcher.set_console(this);
    dispatcher.set_output_callback([this](const std::string& p_text, CommandDispatcher::LogLevel p_level) {
        record_output(p_text, p_level);
    });

#ifdef _WIN32
    // configura la consola de windows en utf-8 y habilita secuencias ansi
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut != INVALID_HANDLE_VALUE) {
        DWORD dwMode = 0;
        if (GetConsoleMode(hOut, &dwMode)) {
            dwMode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            SetConsoleMode(hOut, dwMode);
        }
    }
#endif
}

EngineConsole::~EngineConsole() {
    stop();
}

void EngineConsole::start(bool p_enable_std_input) {
    if (is_running) return;

    std_input_enabled = p_enable_std_input;
    is_running = true;

    // solo lanza hilo lector de std::cin cuando se utiliza la terminal del sistema
    if (std_input_enabled) {
        render_ui();
        input_thread = std::thread(&EngineConsole::read_input_loop, this);
        input_thread.detach();
    }
}

void EngineConsole::stop() {
    is_running = false;
}

CommandDispatcher& EngineConsole::get_dispatcher() {
    return dispatcher;
}

/*soporte para cli integrado*/

void EngineConsole::submit_command(const std::string& p_command) {
    if (p_command.empty()) return;
    std::lock_guard<std::mutex> lock(queue_mutex);
    pending_commands.push(p_command);
}

void EngineConsole::set_external_output_callback(CommandDispatcher::OutputCallback p_callback) {
    std::lock_guard<std::mutex> lock(log_mutex);
    external_output = std::move(p_callback);
}

void EngineConsole::set_on_clear_callback(std::function<void()> p_callback) {
    std::lock_guard<std::mutex> lock(log_mutex);
    on_clear_callback = std::move(p_callback);
}

void EngineConsole::record_output(const std::string& p_text, CommandDispatcher::LogLevel p_level) {
    CommandDispatcher::OutputCallback ext_cb;
    {
        std::lock_guard<std::mutex> lock(log_mutex);
        log_buffer.push_back({ p_text, p_level });
        if (log_buffer.size() > 512) {
            log_buffer.erase(log_buffer.begin());
        }
        ext_cb = external_output;
    }

    if (ext_cb) {
        ext_cb(p_text, p_level);
    }

    if (std_input_enabled) {
        const char* color = ANSI_WHITE;
        switch (p_level) {
            case CommandDispatcher::LogLevel::Info:    color = ANSI_YELLOW; break;
            case CommandDispatcher::LogLevel::Success: color = ANSI_GREEN;  break;
            case CommandDispatcher::LogLevel::Warning: color = ANSI_ORANGE; break;
            case CommandDispatcher::LogLevel::Error:   color = ANSI_RED;    break;
            default: break;
        }
        std::cout << color << p_text << ANSI_RESET << "\n";
    }
}

std::vector<ConsoleLogEntry> EngineConsole::get_log_entries() const {
    std::lock_guard<std::mutex> lock(log_mutex);
    return log_buffer;
}

std::vector<std::string> EngineConsole::get_history() const {
    std::lock_guard<std::mutex> lock(history_mutex);
    return command_history;
}

void EngineConsole::clear_log() {
    std::function<void()> clear_cb;
    {
        std::lock_guard<std::mutex> lock(log_mutex);
        log_buffer.clear();
        clear_cb = on_clear_callback;
    }
    if (clear_cb) {
        clear_cb();
    }
}

/*terminal nativa*/

void EngineConsole::print_logo() {
    std::cout << "\n";
    std::cout << ANSI_DARK_GRAY << "  ┌─────────────────────────────────────────────────────────────┐" << ANSI_RESET << "\n";
    std::cout << ANSI_DARK_GRAY << "  │  "
              << ANSI_YELLOW << "██████╗ "
              << ANSI_ORANGE << "██╗   ██╗"
              << ANSI_GREEN  << "███████╗"
              << ANSI_BLUE   << "███████╗"
              << ANSI_PURPLE << "██╗     "
              << ANSI_YELLOW << "███████╗"
              << ANSI_DARK_GRAY << "  │" << ANSI_RESET << "\n";

    std::cout << ANSI_DARK_GRAY << "  │  "
              << ANSI_YELLOW << "██╔══██╗"
              << ANSI_ORANGE << "██║   ██║"
              << ANSI_GREEN  << "╚══███╔╝"
              << ANSI_BLUE   << "╚══███╔╝"
              << ANSI_PURPLE << "██║     "
              << ANSI_YELLOW << "██╔════╝"
              << ANSI_DARK_GRAY << "  │" << ANSI_RESET << "\n";

    std::cout << ANSI_DARK_GRAY << "  │  "
              << ANSI_YELLOW << "██████╔╝"
              << ANSI_ORANGE << "██║   ██║"
              << ANSI_GREEN  << "  ███╔╝ "
              << ANSI_BLUE   << "  ███╔╝ "
              << ANSI_PURPLE << "██║     "
              << ANSI_YELLOW << "█████╗  "
              << ANSI_DARK_GRAY << "  │" << ANSI_RESET << "\n";

    std::cout << ANSI_DARK_GRAY << "  │  "
              << ANSI_YELLOW << "██╔═══╝ "
              << ANSI_ORANGE << "██║   ██║"
              << ANSI_GREEN  << " ███╔╝  "
              << ANSI_BLUE   << " ███╔╝  "
              << ANSI_PURPLE << "██║     "
              << ANSI_YELLOW << "██╔══╝  "
              << ANSI_DARK_GRAY << "  │" << ANSI_RESET << "\n";

    std::cout << ANSI_DARK_GRAY << "  │  "
              << ANSI_YELLOW << "██║     "
              << ANSI_ORANGE << "╚██████╔╝"
              << ANSI_GREEN  << "███████╗"
              << ANSI_BLUE   << "███████╗"
              << ANSI_PURPLE << "███████╗"
              << ANSI_YELLOW << "███████╗"
              << ANSI_DARK_GRAY << "  │" << ANSI_RESET << "\n";

    std::cout << ANSI_DARK_GRAY << "  │  "
              << ANSI_GRAY   << "╚═╝      ╚═════╝ ╚══════╝╚══════╝╚══════╝╚══════╝"
              << ANSI_DARK_GRAY << "  │" << ANSI_RESET << "\n";
    std::cout << ANSI_DARK_GRAY << "  └─────────────────────────────────────────────────────────────┘" << ANSI_RESET << "\n\n";

    std::cout << ANSI_GRAY << "  Tips para iniciar:\n"
              << "  - Modifica nodos en caliente con: " << ANSI_YELLOW << "$[Ruta/Nodo] [propiedad] [valor]" << ANSI_GRAY << "\n"
              << "  - Crea o borra nodos con: " << ANSI_GREEN << "/create" << ANSI_GRAY << " y " << ANSI_GREEN << "/delete" << ANSI_GRAY << "\n"
              << "  - Escribe " << ANSI_GREEN << "/help" << ANSI_GRAY << " para ver comandos auxiliares del CLI.\n\n" << ANSI_RESET;
}

void EngineConsole::print_prompt_box() {
    std::cout << ANSI_DARK_GRAY << "  ┌─────────────────────────────────────────────────────────────┐\n"
              << "  │ " << ANSI_GREEN << "> " << ANSI_WHITE;
    std::cout.flush();
}

void EngineConsole::render_ui() {
    std::cout << "\033[2J\033[H";
    print_logo();

    std::lock_guard<std::mutex> lock(history_mutex);
    if (!command_history.empty()) {
        std::cout << ANSI_GRAY << "  Historial reciente:\n";
        size_t start = (command_history.size() > 5) ? (command_history.size() - 5) : 0;
        for (size_t i = start; i < command_history.size(); ++i) {
            std::cout << ANSI_DARK_GRAY << "    " << (i + 1) << ". " << ANSI_YELLOW << command_history[i] << ANSI_RESET << "\n";
        }
        std::cout << "\n";
    }

    print_prompt_box();
}

void EngineConsole::print_history() {
    // copia el historial y lo emite via record_output para funcionar tambien en consola ui
    std::vector<std::string> snapshot;
    {
        std::lock_guard<std::mutex> lock(history_mutex);
        snapshot = command_history;
    }

    record_output("Historial completo de comandos (" + std::to_string(snapshot.size()) + "):", CommandDispatcher::LogLevel::Info);
    for (size_t i = 0; i < snapshot.size(); ++i) {
        record_output("  [" + std::to_string(i + 1) + "] " + snapshot[i], CommandDispatcher::LogLevel::Normal);
    }
}

void EngineConsole::clear_history() {
    std::lock_guard<std::mutex> lock(history_mutex);
    command_history.clear();
}

/*procesamiento de comandos*/

void EngineConsole::read_input_loop() {
    std::string line;
    while (is_running) {
        if (std::getline(std::cin, line)) {
            if (!line.empty()) {
                submit_command(line);
            } else {
                print_prompt_box();
            }
        }
    }
}

void EngineConsole::process_commands() {
    std::queue<std::string> local_queue;
    {
        std::lock_guard<std::mutex> lock(queue_mutex);
        std::swap(local_queue, pending_commands);
    }

    while (!local_queue.empty()) {
        std::string cmd = std::move(local_queue.front());
        local_queue.pop();

        if (std_input_enabled) {
            std::cout << ANSI_DARK_GRAY << "│\n"
                      << "  └─────────────────────────────────────────────────────────────┘\n" << ANSI_RESET;
        }

        if (cmd == "/clear") {
            {
                std::lock_guard<std::mutex> lock(history_mutex);
                command_history.push_back(cmd);
            }
            clear_log();
            if (std_input_enabled) render_ui();
            continue;
        }

        if (cmd == "/clearall") {
            clear_history();
            clear_log();
            if (std_input_enabled) render_ui();
            continue;
        }

        {
            std::lock_guard<std::mutex> lock(history_mutex);
            command_history.push_back(cmd);
        }

        if (std_input_enabled) {
            std::cout << ANSI_GRAY << "[cli] >> " << ANSI_WHITE << cmd << ANSI_RESET << "\n";
        }

        dispatcher.execute(cmd);

        if (std_input_enabled) {
            std::cout << "\n";
            print_prompt_box();
        }
    }
}