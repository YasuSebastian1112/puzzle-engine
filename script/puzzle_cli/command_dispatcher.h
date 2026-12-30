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
class Interface;
class EngineConsole;

class CommandDispatcher {
public:
    /*tipos y enums*/

    // niveles de severidad para redirigir salida a terminal o consola ui integrada
    enum class LogLevel : uint8_t {
        Normal,
        Info,
        Success,
        Warning,
        Error
    };

    using CommandCallback      = std::function<void(const std::vector<std::string>&)>;
    using OutputCallback       = std::function<void(const std::string&, LogLevel)>;
    using SceneRootProvider    = std::function<Node*()>;
    using SceneModifiedCallback = std::function<void()>;

    /*ciclo de vida*/
    CommandDispatcher() = default;
    ~CommandDispatcher() = default;

    /*configuracion y enlace con el arbol de escena*/
    void set_scene_root(Node* p_root) { scene_root = p_root; }
    void set_scene_root_provider(SceneRootProvider p_provider) { scene_root_provider = std::move(p_provider); }
    Node* get_scene_root() const;

    void set_console(EngineConsole* p_console) { console = p_console; }
    void set_output_callback(OutputCallback p_callback) { output_callback = std::move(p_callback); }
    void set_on_scene_modified(SceneModifiedCallback p_callback) { on_scene_modified_cb = std::move(p_callback); }

    /*ejecucion y autocompletado para terminal integrada*/
    void register_command(const std::string& p_name, CommandCallback p_callback);
    void execute(const std::string& p_line);
    std::vector<std::string> get_completions(const std::string& p_input) const;

private:
    /*estado interno*/
    Node* scene_root = nullptr;
    SceneRootProvider scene_root_provider = nullptr;
    EngineConsole* console = nullptr;
    OutputCallback output_callback = nullptr;
    SceneModifiedCallback on_scene_modified_cb = nullptr;
    std::unordered_map<std::string, CommandCallback> commands;

    /*utilidades internas*/
    void emit_output(const std::string& p_text, LogLevel p_level = LogLevel::Normal) const;
    void notify_scene_modified() const;
    Node* resolve_node_path(const std::string& p_raw_path) const;

    std::vector<std::string> tokenize(const std::string& p_line) const;
    static std::vector<std::string> normalize_constructor_args(const std::vector<std::string>& p_args);
    static bool extract_resource_constructor(const std::vector<std::string>& p_args, std::string& r_class_name);
    bool apply_theme_override_cli(Interface* p_ui, const std::string& p_prop_name, const std::vector<std::string>& p_args);

    /*manejadores de comandos*/
    void handle_node_command(const std::vector<std::string>& p_tokens);
    void handle_props_command(const std::vector<std::string>& p_tokens);
    void handle_create_command(const std::vector<std::string>& p_tokens);
    void handle_delete_command(const std::vector<std::string>& p_tokens);
    void handle_call_command(const std::vector<std::string>& p_tokens);
    void handle_info_command(const std::vector<std::string>& p_tokens) const;
    void handle_classes_command(const std::vector<std::string>& p_tokens) const;
    void handle_theme_command(const std::vector<std::string>& p_tokens) const;
    void print_tree_recursive(const Node* p_node, const std::string& p_prefix, bool p_is_last) const;
    void collect_node_paths(const Node* p_node, const std::string& p_prefix, std::vector<std::string>& r_out) const;
};