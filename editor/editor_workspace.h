// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"

class MarginContainer;
class VBoxContainer;
class HBoxContainer;
class HSplitContainer;
class VSplitContainer;
class TabContainer;
class Button;
class Label;
class EditorDock;
class FileSystemDock;
class ScriptEditorDock;
class Viewport2DDock;
class SceneTreeDock;
class InspectorDock;

class EditorWorkspace : public Interface {
    CLASS_TYPE(EditorWorkspace, Interface);

public:
    /*tipos y enums*/

    // Espacios de trabajo centrales del editor (3D reservado internamente)
    enum class WorkspaceMode {
        Mode2D,
        Mode3D,
        Script
    };

    /*ciclo de vida*/
    EditorWorkspace(const String& p_name = "EditorWorkspace");
    virtual ~EditorWorkspace() override = default;

    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;
    virtual void _draw_overlay(RenderingGeometry* p_geometry) override;
    virtual bool has_overlay() const override;

    /*proyecto y navegacion de workspaces*/
    void open_active_project();
    void set_workspace_mode(WorkspaceMode p_mode);
    WorkspaceMode get_workspace_mode() const { return current_mode; }

    /*accesores de docks para integracion*/
    SceneTreeDock* get_scene_tree_dock() const  { return dock_scene_tree; }
    FileSystemDock* get_filesystem_dock() const { return dock_filesystem; }
    InspectorDock* get_inspector_dock() const      { return dock_inspector; }
    EditorDock* get_output_dock() const         { return dock_output; }
    Viewport2DDock* get_viewport_2d() const     { return workspace_2d; }
    EditorDock* get_viewport_3d() const         { return workspace_3d; }
    ScriptEditorDock* get_script_editor() const { return workspace_script; }

private:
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

    Button* btn_mode_2d = nullptr;
    Button* btn_mode_3d = nullptr; // Oculto y desactivado hasta la fase 3D
    Button* btn_mode_script = nullptr;

    Button* btn_play = nullptr;
    Button* btn_stop = nullptr;
    Button* btn_back_pm = nullptr;

    /*divisores de docks*/
    HSplitContainer* main_hsplit = nullptr;      // Izquierda | (Centro + Derecha)
    VSplitContainer* left_vsplit = nullptr;      // Escena | Sistema de Archivos
    HSplitContainer* right_hsplit = nullptr;     // (Centro + Inferior) | Inspector
    VSplitContainer* center_vsplit = nullptr;    // Viewport central | Panel inferior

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
    EditorDock* workspace_3d = nullptr; // Reservado internamente, no visible en la UI
    ScriptEditorDock* workspace_script = nullptr;

    InspectorDock* dock_inspector = nullptr;
    EditorDock* dock_signals = nullptr;

    EditorDock* dock_output = nullptr;
    EditorDock* dock_debugger = nullptr;

    /*estado interno*/
    WorkspaceMode current_mode = WorkspaceMode::Mode2D;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);

    // Dimensiones preservadas de los docks perifericos al redimensionar la ventana
    float right_dock_width   = 300.0f;
    float bottom_dock_height = 240.0f;
    float left_bottom_height = 240.0f;
    bool left_split_user_resized = false;
    bool updating_layout     = false;

    /*metodos internos*/
    void _build_topbar();
    void _build_dock_layout();
    void _connect_docks();
    void _update_responsive_layout();
    void _sync_dock_sizes_from_splits();
    void _apply_button_theme(Button* p_btn, bool p_accent = false, bool p_positive = false);
    void _refresh_mode_buttons();
};