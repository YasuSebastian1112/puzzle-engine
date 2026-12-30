// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "editor/docks/editor_dock.h"
#include "editor/viewport/editor_camera_2d_controller.h"
#include "editor/viewport/viewport_2d_guides.h"
#include <cstdint>
#include <functional>
#include <vector>

class HBoxContainer;
class Button;
class Label;
class Viewport2DCanvas;

class Viewport2DDock : public EditorDock {
    CLASS_TYPE(Viewport2DDock, EditorDock);

public:
    /*tipos y enums*/
    enum class ToolMode : uint8_t {
        Select,
        Move,
        Rotate,
        Scale
    };

    /*ciclo de vida*/
    Viewport2DDock(const String& p_title = "2D");
    virtual ~Viewport2DDock() override = default;

    virtual void _process(float p_delta) override;

    /*gestion de escenas activas*/
    void new_scene(const String& p_name = "");
    bool open_scene(const String& p_res_path);
    void close_scene(int p_index);
    void select_scene(int p_index);

    /*enlace con el arbol de escena*/
    void set_scene_root(Node* p_root);
    void set_selected_node(Node* p_node);
    void refresh_canvas();

    /*herramientas y vista*/
    void set_tool_mode(ToolMode p_mode);
    ToolMode get_tool_mode() const { return current_tool; }

    EditorCamera2DController* get_camera_controller() const;

    /*callbacks*/
    void set_on_scene_tab_selected(std::function<void(const String&)> p_cb) { on_scene_tab_selected_cb = std::move(p_cb); }
    void set_on_node_selected(std::function<void(Node*)> p_cb);
    void set_on_node_transformed(std::function<void(Node*)> p_cb);

private:
    /*datos de cada pestana de escena abierta*/
    struct SceneTab {
        String title;
        String res_path;
        bool dirty = false;
        EditorCamera2DController::CameraState camera_state;
    };

    /*barra de pestanas de escenas (envuelta en clip para no forzar ancho minimo)*/
    Interface* scene_tabs_clip = nullptr;
    HBoxContainer* scene_tabs_hbox = nullptr;
    HBoxContainer* scene_tabs_list_hbox = nullptr;
    Button* btn_new_scene = nullptr;

    /*barra superior de herramientas (envuelta en clip para no desbordar el dock)*/
    Interface* toolbar_clip = nullptr;
    HBoxContainer* toolbar_hbox = nullptr;
    Button* btn_tool_select = nullptr;
    Button* btn_tool_move = nullptr;
    Button* btn_tool_rotate = nullptr;
    Button* btn_tool_scale = nullptr;

    Button* btn_toggle_grid = nullptr;
    Button* btn_toggle_snap = nullptr;
    Button* btn_toggle_axes = nullptr;
    Button* btn_toggle_bounds = nullptr;

    Button* btn_zoom_out = nullptr;
    Button* btn_zoom_reset = nullptr;
    Button* btn_zoom_in = nullptr;
    Label* lbl_coords = nullptr;

    /*lienzo 2D*/
    Viewport2DCanvas* canvas = nullptr;

    /*estado interno*/
    std::vector<SceneTab> scene_tabs;
    int active_scene_index = -1;
    int untitled_counter = 1;

    ToolMode current_tool = ToolMode::Select;
    bool snap_enabled = false;
    Viewport2DGuides::Settings guide_settings;

    // cache de coordenadas y zoom para evitar formatear texto y redibujar sin cambios
    int last_zoom_pct = -1;
    int last_coord_x = 0;
    int last_coord_y = 0;
    bool has_cached_coords = false;
    float coords_update_timer = 0.0f;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);

    std::function<void(const String&)> on_scene_tab_selected_cb;

    /*metodos internos*/
    void _build_ui();
    void _rebuild_scene_tabs();
    void _refresh_toolbar_styles();
    void _update_responsive_layout();
    void _update_status_labels(float p_delta);

    static void _apply_toolbar_btn(Button* p_btn, bool p_active);
};