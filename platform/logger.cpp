// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "platform/logger.h"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

#ifdef _WIN32
#include <windows.h>
#endif

/*ciclo de vida*/

Logger& Logger::get() {
    static Logger singleton;
    return singleton;
}

Logger::Logger() {
#ifdef _WIN32
    // habilita utf-8 y secuencias ansi en la terminal nativa de windows
    SetConsoleOutputCP(CP_UTF8);
    HANDLE h_out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (h_out != INVALID_HANDLE_VALUE) {
        DWORD mode = 0;
        if (GetConsoleMode(h_out, &mode)) {
            mode |= ENABLE_VIRTUAL_TERMINAL_PROCESSING;
            SetConsoleMode(h_out, mode);
        }
    }
#endif
}

Logger::~Logger() {
    close_log_file();
}

/*configuracion*/

void Logger::set_console_mirroring(bool p_enabled) {
    std::lock_guard<std::mutex> lock(mutex);
    console_mirroring = p_enabled;
}

bool Logger::is_console_mirroring_enabled() const {
    std::lock_guard<std::mutex> lock(mutex);
    return console_mirroring;
}

void Logger::set_min_level(LogLevel p_level) {
    std::lock_guard<std::mutex> lock(mutex);
    min_level = p_level;
}

LogLevel Logger::get_min_level() const {
    std::lock_guard<std::mutex> lock(mutex);
    return min_level;
}

void Logger::set_max_history(size_t p_max_entries) {
    std::lock_guard<std::mutex> lock(mutex);
    max_history = (p_max_entries < 64) ? 64 : p_max_entries;
    while (history.size() > max_history) {
        history.pop_front();
    }
}

bool Logger::set_log_file(const std::string& p_path, bool p_append) {
    std::lock_guard<std::mutex> lock(mutex);
    if (file_stream.is_open()) {
        file_stream.close();
    }
    if (p_path.empty()) return false;

    std::ios_base::openmode mode = std::ios::out | (p_append ? std::ios::app : std::ios::trunc);
    file_stream.open(p_path, mode);
    return file_stream.is_open();
}

void Logger::close_log_file() {
    std::lock_guard<std::mutex> lock(mutex);
    if (file_stream.is_open()) {
        file_stream.flush();
        file_stream.close();
    }
}

/*registro de mensajes*/

void Logger::log(
    LogLevel p_level,
    LogChannel p_channel,
    const std::string& p_message,
    const char* p_file,
    int p_line
) {
    LogEntry entry;
    std::vector<ListenerCallback> callbacks_snapshot;
    bool should_print = false;

    {
        std::lock_guard<std::mutex> lock(mutex);
        if (static_cast<uint8_t>(p_level) < static_cast<uint8_t>(min_level)) {
            return;
        }

        entry.id        = next_entry_id++;
        entry.timestamp = _current_timestamp();
        entry.level     = p_level;
        entry.channel   = p_channel;
        entry.message   = p_message;
        entry.file      = _extract_filename(p_file);
        entry.line      = p_line;

        history.push_back(entry);
        if (history.size() > max_history) {
            history.pop_front();
        }

        if (file_stream.is_open()) {
            file_stream << "[" << entry.timestamp << "] "
                        << "[" << channel_to_string(entry.channel) << "] "
                        << "[" << level_to_string(entry.level) << "] "
                        << entry.message;
            if (!entry.file.empty() && entry.line > 0) {
                file_stream << " (" << entry.file << ":" << entry.line << ")";
            }
            file_stream << '\n';
            file_stream.flush();
        }

        should_print = console_mirroring;

        // copia los callbacks para invocarlos fuera del mutex y evitar deadlocks
        callbacks_snapshot.reserve(listeners.size());
        for (const auto& [_, cb] : listeners) {
            if (cb) callbacks_snapshot.push_back(cb);
        }
    }

    if (should_print) {
        _print_to_stdout(entry);
    }

    for (const auto& cb : callbacks_snapshot) {
        cb(entry);
    }
}

void Logger::trace(const std::string& p_msg, LogChannel p_ch, const char* p_file, int p_line) {
    log(LogLevel::Trace, p_ch, p_msg, p_file, p_line);
}

void Logger::debug(const std::string& p_msg, LogChannel p_ch, const char* p_file, int p_line) {
    log(LogLevel::Debug, p_ch, p_msg, p_file, p_line);
}

void Logger::info(const std::string& p_msg, LogChannel p_ch, const char* p_file, int p_line) {
    log(LogLevel::Info, p_ch, p_msg, p_file, p_line);
}

void Logger::success(const std::string& p_msg, LogChannel p_ch, const char* p_file, int p_line) {
    log(LogLevel::Success, p_ch, p_msg, p_file, p_line);
}

void Logger::warn(const std::string& p_msg, LogChannel p_ch, const char* p_file, int p_line) {
    log(LogLevel::Warning, p_ch, p_msg, p_file, p_line);
}

void Logger::error(const std::string& p_msg, LogChannel p_ch, const char* p_file, int p_line) {
    log(LogLevel::Error, p_ch, p_msg, p_file, p_line);
}

/*suscriptores en tiempo real*/

Logger::ListenerId Logger::add_listener(ListenerCallback p_callback) {
    std::lock_guard<std::mutex> lock(mutex);
    ListenerId id = next_listener_id++;
    listeners[id] = std::move(p_callback);
    return id;
}

void Logger::remove_listener(ListenerId p_id) {
    std::lock_guard<std::mutex> lock(mutex);
    listeners.erase(p_id);
}

/*consultas y limpieza*/

std::vector<LogEntry> Logger::get_entries() const {
    std::lock_guard<std::mutex> lock(mutex);
    return std::vector<LogEntry>(history.begin(), history.end());
}

std::vector<LogEntry> Logger::get_entries_by_channel(LogChannel p_channel) const {
    std::lock_guard<std::mutex> lock(mutex);
    std::vector<LogEntry> out;
    out.reserve(history.size());
    for (const LogEntry& e : history) {
        if (e.channel == p_channel) {
            out.push_back(e);
        }
    }
    return out;
}

void Logger::clear() {
    std::lock_guard<std::mutex> lock(mutex);
    history.clear();
}

void Logger::clear_channel(LogChannel p_channel) {
    std::lock_guard<std::mutex> lock(mutex);
    for (auto it = history.begin(); it != history.end(); ) {
        if (it->channel == p_channel) {
            it = history.erase(it);
        } else {
            ++it;
        }
    }
}

/*utilidades de formato*/

const char* Logger::level_to_string(LogLevel p_level) {
    switch (p_level) {
        case LogLevel::Trace:   return "TRACE";
        case LogLevel::Debug:   return "DEBUG";
        case LogLevel::Info:    return "INFO";
        case LogLevel::Success: return "OK";
        case LogLevel::Warning: return "WARN";
        case LogLevel::Error:   return "ERROR";
        default:                return "LOG";
    }
}

const char* Logger::channel_to_string(LogChannel p_channel) {
    switch (p_channel) {
        case LogChannel::Engine:   return "Engine";
        case LogChannel::CMake:    return "CMake";
        case LogChannel::Debugger: return "Debugger";
        case LogChannel::CLI:      return "CLI";
        case LogChannel::Script:   return "Script";
        default:                   return "General";
    }
}

std::string Logger::_current_timestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm_buf{};

#ifdef _WIN32
    localtime_s(&tm_buf, &t);
#else
    localtime_r(&t, &tm_buf);
#endif

    std::ostringstream ss;
    ss << std::put_time(&tm_buf, "%H:%M:%S");
    return ss.str();
}

std::string Logger::_extract_filename(const char* p_path) {
    if (!p_path || p_path[0] == '\0') return "";
    std::string full(p_path);
    size_t slash = full.find_last_of("/\\");
    return (slash == std::string::npos) ? full : full.substr(slash + 1);
}

void Logger::_print_to_stdout(const LogEntry& p_entry) {
    const char* color = "\033[0m";
    switch (p_entry.level) {
        case LogLevel::Trace:   color = "\033[38;2;120;130;145m"; break;
        case LogLevel::Debug:   color = "\033[38;2;158;176;196m"; break;
        case LogLevel::Info:    color = "\033[38;2;242;245;248m"; break;
        case LogLevel::Success: color = "\033[38;2;63;185;120m";  break;
        case LogLevel::Warning: color = "\033[38;2;229;184;75m";  break;
        case LogLevel::Error:   color = "\033[38;2;217;83;95m";   break;
    }

    std::ostream& out = (p_entry.level == LogLevel::Error) ? std::cerr : std::cout;
    out << color
        << "[" << p_entry.timestamp << "] "
        << "[" << channel_to_string(p_entry.channel) << "] "
        << "[" << level_to_string(p_entry.level) << "] "
        << p_entry.message
        << "\033[0m\n"
        << std::flush;
}