// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include "editor/editor_commands.h"
#include <cstdint>
#include <memory>

class MarginContainer;
class VBoxContainer;
class HBoxContainer;
class HSplitContainer;
class VSplitContainer;
class TabContainer;
class Button;
class Label;
class PopupMenu;
class EditorDock;
class FileSystemDock;
class ScriptEditorDock;
class Viewport2DDock;
class SceneTreeDock;
class InspectorDock;
class HistoryDock;
class CMakeDock;
class DebuggerDock;
class SettingsDialog;
class FileDialog;

class EditorWorkspace : public Interface {
    CLASS_TYPE(EditorWorkspace, Interface);

public:
    /*tipos y enums*/

    // espacios de trabajo centrales del editor (3D reservado internamente)
    enum class WorkspaceMode {
        Mode2D,
        Mode3D,
        Script
    };

    // plataforma seleccionada para Play y Escena
    enum class RunPlatform : uint8_t {
        System,
        Web
    };

    /*ciclo de vida*/
    EditorWorkspace(const String& p_name = "EditorWorkspace");
    virtual ~EditorWorkspace() override;

    virtual void _input(const Variant& p_event) override;
    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;
    virtual void _draw_overlay(RenderingGeometry* p_geometry) override;
    virtual bool has_overlay() const override;

    /*proyecto, ejecucion y navegacion de workspaces*/
    void open_active_project();
    bool load_step_prepare_sdk();
    bool load_step_refresh_filesystem();
    bool load_step_open_initial_scene();
    void run_project();
    void run_current_scene();
    void stop_execution();
    void set_run_platform(RunPlatform p_platform);
    RunPlatform get_run_platform() const { return current_run_platform; }

    void set_workspace_mode(WorkspaceMode p_mode);
    WorkspaceMode get_workspace_mode() const { return current_mode; }

    /*accesores de docks para integracion*/
    SceneTreeDock* get_scene_tree_dock() const  { return dock_scene_tree; }
    FileSystemDock* get_filesystem_dock() const { return dock_filesystem; }
    InspectorDock* get_inspector_dock() const   { return dock_inspector; }
    HistoryDock* get_history_dock() const       { return dock_history; }
    CMakeDock* get_output_dock() const          { return dock_output; }
    DebuggerDock* get_debugger_dock() const     { return dock_debugger; }
    Viewport2DDock* get_viewport_2d() const     { return workspace_2d; }
    EditorDock* get_viewport_3d() const         { return workspace_3d; }
    ScriptEditorDock* get_script_editor() const { return workspace_script; }

private:
    /*identificadores de opciones de los menus superiores*/
    enum SceneMenuAction : int64_t {
        SCENE_NEW = 1,
        SCENE_SAVE,
        SCENE_SAVE_AS,
        SCENE_SAVE_ALL,
        SCENE_RELOAD,
        SCENE_RETURN_TO_MANAGER,
        SCENE_QUIT
    };

    enum ProjectMenuAction : int64_t {
        PROJECT_SETTINGS = 100,
        PROJECT_RUN,
        PROJECT_RUN_CURRENT_SCENE,
        PROJECT_RELOAD,
        PROJECT_EXPORT,
        PROJECT_RETURN_TO_MANAGER
    };

    enum EditorMenuAction : int64_t {
        EDITOR_SETTINGS = 200,
        EDITOR_UNDO,
        EDITOR_REDO,
        EDITOR_QUIT
    };

    enum RunPlatformAction : int64_t {
        RUN_PLATFORM_SYSTEM = 300,
        RUN_PLATFORM_WEB
    };

    /*layout principal*/
    MarginContainer* root_margin = nullptr;
    VBoxContainer* root_vbox = nullptr;

    /*barra superior*/
    HBoxContainer* topbar_hbox = nullptr;
    HBoxContainer* menu_hbox = nullptr;
    HBoxContainer* mode_hbox = nullptr;
    HBoxContainer* play_hbox = nullptr;

    Button* btn_menu_scene = nullptr;
    Button* btn_menu_project = nullptr;
    Button* btn_menu_editor = nullptr;

    PopupMenu* popup_menu_scene = nullptr;
    PopupMenu* popup_menu_project = nullptr;
    PopupMenu* popup_menu_editor = nullptr;
    PopupMenu* popup_run_platform = nullptr;

    Button* btn_mode_2d = nullptr;
    Button* btn_mode_3d = nullptr; // oculto y desactivado hasta la fase 3D
    Button* btn_mode_script = nullptr;

    Button* btn_play = nullptr;
    Button* btn_play_scene = nullptr;
    Button* btn_run_platform = nullptr; // despliega: Ejecutar en Sistema / Ejecutar en Web
    Button* btn_stop = nullptr;

    /*divisores de docks*/
    HSplitContainer* main_hsplit = nullptr;      // izquierda | (centro + derecha)
    VSplitContainer* left_vsplit = nullptr;      // escena | sistema de archivos
    HSplitContainer* right_hsplit = nullptr;     // (centro + inferior) | inspector
    VSplitContainer* center_vsplit = nullptr;    // viewport central | panel inferior

    /*contenedores de pestanas por slot*/
    TabContainer* left_top_tabs = nullptr;
    TabContainer* left_bottom_tabs = nullptr;
    TabContainer* center_tabs = nullptr;
    TabContainer* right_tabs = nullptr;
    TabContainer* bottom_tabs = nullptr;

    /*docks acoplados*/
    SceneTreeDock* dock_scene_tree = nullptr;
    EditorDock* dock_import = nullptr;
    FileSystemDock* dock_filesystem = nullptr;

    Viewport2DDock* workspace_2d = nullptr;
    EditorDock* workspace_3d = nullptr; // reservado internamente, no visible en la ui
    ScriptEditorDock* workspace_script = nullptr;

    InspectorDock* dock_inspector = nullptr;
    EditorDock* dock_signals = nullptr;
    HistoryDock* dock_history = nullptr;

    CMakeDock* dock_output = nullptr;
    DebuggerDock* dock_debugger = nullptr;

    /*estado interno*/
    WorkspaceMode current_mode = WorkspaceMode::Mode2D;
    RunPlatform current_run_platform = RunPlatform::System;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);
    EditorCommands global_commands;
    std::shared_ptr<SettingsDialog> active_settings_dialog;
    std::shared_ptr<FileDialog> active_script_dialog;

    // dimensiones preservadas de los docks perifericos al redimensionar la ventana
    float right_dock_width   = 300.0f;
    float bottom_dock_height = 240.0f;
    float left_bottom_height = 240.0f;
    bool left_split_user_resized = false;
    bool updating_layout     = false;

    /*metodos internos*/
    void _build_topbar();
    void _build_topbar_menus();
    void _build_dock_layout();
    void _connect_docks();
    void _toggle_topbar_menu(PopupMenu* p_menu, Button* p_anchor_btn);
    void _close_topbar_menus();
    void _on_scene_menu_action(int64_t p_id);
    void _on_project_menu_action(int64_t p_id);
    void _on_editor_menu_action(int64_t p_id);
    void _on_run_platform_action(int64_t p_id);
    void _open_project_settings();
    void _open_editor_settings();
    void _close_settings_dialog();
    void _refresh_run_platform_button();
    void _update_responsive_layout();
    void _sync_dock_sizes_from_splits();
    void _apply_button_theme(Button* p_btn, bool p_accent = false, bool p_positive = false);
    void _apply_popup_theme(PopupMenu* p_menu);
    void _refresh_mode_buttons();
    void _open_script_in_editor(const String& p_res_path);
    void _open_new_script_dialog(const String& p_dir_res_path);
};