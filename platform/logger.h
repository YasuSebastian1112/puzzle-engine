// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include <cstdint>
#include <deque>
#include <fstream>
#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

/*tipos y enums*/

// severidad del mensaje para coloreado en consola y filtrado en el depurador
enum class LogLevel : uint8_t {
    Trace = 0,
    Debug,
    Info,
    Success,
    Warning,
    Error
};

// canal de origen para enrutar mensajes hacia el dock correspondiente
enum class LogChannel : uint8_t {
    Engine = 0,
    CMake,
    Debugger,
    CLI,
    Script
};

// registro inmutable de un evento de log
struct LogEntry {
    uint64_t id = 0;
    std::string timestamp;
    LogLevel level = LogLevel::Info;
    LogChannel channel = LogChannel::Engine;
    std::string message;
    std::string file;
    int line = 0;
};

class Logger {
public:
    using ListenerId = uint32_t;
    using ListenerCallback = std::function<void(const LogEntry&)>;

    /*ciclo de vida*/
    static Logger& get();

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    /*configuracion*/
    void set_console_mirroring(bool p_enabled);
    bool is_console_mirroring_enabled() const;

    void set_min_level(LogLevel p_level);
    LogLevel get_min_level() const;

    void set_max_history(size_t p_max_entries);
    bool set_log_file(const std::string& p_path, bool p_append = false);
    void close_log_file();

    /*registro de mensajes*/
    void log(
        LogLevel p_level,
        LogChannel p_channel,
        const std::string& p_message,
        const char* p_file = nullptr,
        int p_line = 0
    );

    void trace(const std::string& p_msg, LogChannel p_ch = LogChannel::Engine, const char* p_file = nullptr, int p_line = 0);
    void debug(const std::string& p_msg, LogChannel p_ch = LogChannel::Debugger, const char* p_file = nullptr, int p_line = 0);
    void info(const std::string& p_msg, LogChannel p_ch = LogChannel::Engine, const char* p_file = nullptr, int p_line = 0);
    void success(const std::string& p_msg, LogChannel p_ch = LogChannel::Engine, const char* p_file = nullptr, int p_line = 0);
    void warn(const std::string& p_msg, LogChannel p_ch = LogChannel::Engine, const char* p_file = nullptr, int p_line = 0);
    void error(const std::string& p_msg, LogChannel p_ch = LogChannel::Engine, const char* p_file = nullptr, int p_line = 0);

    /*suscriptores en tiempo real (docks y herramientas)*/
    ListenerId add_listener(ListenerCallback p_callback);
    void remove_listener(ListenerId p_id);

    /*consultas y limpieza*/
    std::vector<LogEntry> get_entries() const;
    std::vector<LogEntry> get_entries_by_channel(LogChannel p_channel) const;
    void clear();
    void clear_channel(LogChannel p_channel);

    /*utilidades de formato*/
    static const char* level_to_string(LogLevel p_level);
    static const char* channel_to_string(LogChannel p_channel);

private:
    /*estado interno*/
    Logger();
    ~Logger();

    mutable std::mutex mutex;
    std::deque<LogEntry> history;
    std::unordered_map<ListenerId, ListenerCallback> listeners;
    std::ofstream file_stream;

    uint64_t next_entry_id = 1;
    ListenerId next_listener_id = 1;
    size_t max_history = 2048;
    LogLevel min_level = LogLevel::Trace;
    bool console_mirroring = true;

    static std::string _current_timestamp();
    static std::string _extract_filename(const char* p_path);
    static void _print_to_stdout(const LogEntry& p_entry);
};

/*macros de acceso rapido*/

#define PZ_LOG_TRACE(msg)   Logger::get().trace((msg),   LogChannel::Engine,   __FILE__, __LINE__)
#define PZ_LOG_DEBUG(msg)   Logger::get().debug((msg),   LogChannel::Debugger, __FILE__, __LINE__)
#define PZ_LOG_INFO(msg)    Logger::get().info((msg),    LogChannel::Engine,   __FILE__, __LINE__)
#define PZ_LOG_SUCCESS(msg) Logger::get().success((msg), LogChannel::Engine,   __FILE__, __LINE__)
#define PZ_LOG_WARN(msg)    Logger::get().warn((msg),    LogChannel::Engine,   __FILE__, __LINE__)
#define PZ_LOG_ERROR(msg)   Logger::get().error((msg),   LogChannel::Engine,   __FILE__, __LINE__)

#define PZ_LOG_CMAKE(level, msg) Logger::get().log((level), LogChannel::CMake,    (msg), __FILE__, __LINE__)
#define PZ_LOG_CLI(level, msg)   Logger::get().log((level), LogChannel::CLI,      (msg), __FILE__, __LINE__)
#define PZ_LOG_DBG(level, msg)   Logger::get().log((level), LogChannel::Debugger, (msg), __FILE__, __LINE__)