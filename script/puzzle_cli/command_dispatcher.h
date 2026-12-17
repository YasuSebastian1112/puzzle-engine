// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>
#include <functional>

class Node;
class EngineConsole;

class CommandDispatcher {
public:
    /*tipos y enums*/

    // Niveles de severidad para redirigir salida a terminal o consola UI integrada
    enum class LogLevel : uint8_t {
        Normal,
        Info,
        Success,
        Warning,
        Error
    };

    using CommandCallback = std::function<void(const std::vector<std::string>&)>;
    using OutputCallback  = std::function<void(const std::string&, LogLevel)>;

    /*ciclo de vida*/
    CommandDispatcher() = default;
    ~CommandDispatcher() = default;

    /*configuracion*/
    void set_scene_root(Node* p_root) { scene_root = p_root; }
    Node* get_scene_root() const { return scene_root; }
    void set_console(EngineConsole* p_console) { console = p_console; }
    void set_output_callback(OutputCallback p_callback) { output_callback = std::move(p_callback); }

    /*ejecucion*/
    void register_command(const std::string& p_name, CommandCallback p_callback);
    void execute(const std::string& p_line);

private:
    /*estado interno*/
    Node* scene_root = nullptr;
    EngineConsole* console = nullptr;
    OutputCallback output_callback = nullptr;
    std::unordered_map<std::string, CommandCallback> commands;

    void emit_output(const std::string& p_text, LogLevel p_level = LogLevel::Normal) const;
    std::vector<std::string> tokenize(const std::string& p_line) const;
    void handle_node_command(const std::vector<std::string>& p_tokens);
    void handle_props_command(const std::vector<std::string>& p_tokens);
    void handle_create_command(const std::vector<std::string>& p_tokens);
    void handle_delete_command(const std::vector<std::string>& p_tokens);
    void handle_classes_command() const;
    void print_tree_recursive(const Node* p_node, const std::string& p_prefix, bool p_is_last) const;
};