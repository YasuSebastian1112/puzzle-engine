// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/docks/viewport_2d_dock.h"
#include "editor/editor_theme.h"
#include "classes/interface/box_container.h"
#include "classes/interface/button.h"
#include "classes/interface/label.h"
#include "classes/resources/font_resource.h"
#include "globals/input/input.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "core/class_db.h"
#include <filesystem>
#include <algorithm>
#include <cmath>

namespace fs = std::filesystem;

/*lienzo interactivo del viewport 2D*/

class Viewport2DCanvas : public Interface {
    CLASS_TYPE(Viewport2DCanvas, Interface);

public:
    EditorCamera2DController camera_ctrl;
    Viewport2DGuides::Settings* guides_ptr = nullptr;
    Node* scene_root = nullptr;
    Node* selected_node = nullptr;
    bool pan_tool_active = false;
    Vector2 cursor_world_pos = Vector2::ZERO;
    bool cursor_inside = false;

    Viewport2DCanvas(const String& p_name = "Viewport2DCanvas") : Interface(p_name) {
        set_focus_mode(FocusMode::Click);
    }

    virtual bool clips_children() const override { return true; }

    virtual Vector2 get_minimum_size() const override {
        Vector2 custom = get_custom_minimum_size();
        return Vector2(std::max(160.0f, custom.x), std::max(120.0f, custom.y));
    }

    virtual void _process(float p_delta) override {
        Interface::_process(p_delta);
        if (!is_visible_in_tree()) return;

        Rect2 rect = get_global_rect();
        Vector2 mouse_pos = Input::get_mouse_position();
        cursor_inside = rect.has_point(mouse_pos);

        if (camera_ctrl.process_input(rect, pan_tool_active, p_delta)) {
            queue_redraw();
        }

        if (cursor_inside) {
            cursor_world_pos = camera_ctrl.screen_to_world(mouse_pos, rect);
        }
    }

    // Recorre recursivamente la escena editada y dibuja todos los nodos visuales visibles
    void _draw_scene_recursive(Node* p_node, RenderingGeometry* p_geometry) const {
        if (!p_node || !p_geometry) return;

        if (Interface* ui = Object::cast_to<Interface>(p_node)) {
            if (!ui->is_visible()) return;
            ui->_draw(p_geometry);
        }

        for (size_t i = 0; i < p_node->get_child_count(); ++i) {
            _draw_scene_recursive(p_node->get_child(i), p_geometry);
        }
    }

    // Obtiene el tamano logico del viewport raiz del editor para restaurar la proyeccion al terminar
    Vector2 _get_root_logical_size() const {
        const Node* curr = this;
        const Interface* top_ui = this;
        while (curr->get_parent()) {
            curr = curr->get_parent();
            if (const Interface* ui = Object::cast_to<Interface>(curr)) {
                top_ui = ui;
            }
        }
        return top_ui ? top_ui->get_size() : Vector2(1280.0f, 720.0f);
    }

    virtual void _draw(RenderingGeometry* p_geometry) override {
        if (!p_geometry) return;

        Rect2 rect = get_global_rect();
        Color mod  = get_global_modulate();
        if (rect.size.x <= 1.0f || rect.size.y <= 1.0f) return;

        // Fondo oscuro del espacio de trabajo 2D y borde sutil
        p_geometry->draw_rect(rect, Color(0.065f, 0.078f, 0.102f, 1.0f) * mod, true);
        p_geometry->draw_rect(rect, EditorTheme::BORDER_SUBTLE * mod, false, 1.0f);

        Rect2 inner(rect.position.x + 1.0f, rect.position.y + 1.0f,
                    std::max(0.0f, rect.size.x - 2.0f), std::max(0.0f, rect.size.y - 2.0f));
        p_geometry->push_clip_rect(inner);

        if (guides_ptr) {
            Viewport2DGuides::draw(p_geometry, inner, camera_ctrl, *guides_ptr, mod);
        }

        // Proyecta la escena editada en espacio de mundo usando la camara 2D del editor
        if (scene_root) {
            RenderingDevice* dev = p_geometry->get_rendering_device();
            Vector2 root_sz = _get_root_logical_size();

            if (dev && root_sz.x > 1.0f && root_sz.y > 1.0f) {
                p_geometry->flush();

                Vector2 world_tl = camera_ctrl.screen_to_world(Vector2::ZERO, inner);
                Vector2 world_br = camera_ctrl.screen_to_world(root_sz, inner);
                dev->set_orthographic_projection(world_tl.x, world_br.x, world_br.y, world_tl.y);

                _draw_scene_recursive(scene_root, p_geometry);

                // Contorno de seleccion naranja alrededor del nodo activo en el arbol
                if (selected_node) {
                    if (Interface* sel_ui = Object::cast_to<Interface>(selected_node)) {
                        float border_w = std::max(1.0f, 1.5f / camera_ctrl.get_zoom_scalar());
                        p_geometry->draw_rect(sel_ui->get_global_rect(), Color(1.0f, 0.55f, 0.20f, 0.95f), false, border_w);
                    }
                }

                p_geometry->flush();
                dev->set_orthographic_projection(0.0f, root_sz.x, root_sz.y, 0.0f);
            }
        }

        p_geometry->pop_clip_rect();
    }
};

void Viewport2DCanvas::_bind_methods() {}

/*ciclo de vida del dock*/

Viewport2DDock::Viewport2DDock(const String& p_title)
    : EditorDock(p_title, "") {
    clear_placeholder();
    _build_ui();
    new_scene("EscenaPrincipal");
}

void Viewport2DDock::_build_ui() {
    if (!content_vbox) return;
    content_vbox->set_separation(4.0f);

    /*barra de pestanas de escenas activas*/

    scene_tabs_hbox = new HBoxContainer("VP2DSceneTabsBar");
    scene_tabs_hbox->set_separation(4.0f);
    content_vbox->add_child(scene_tabs_hbox);

    scene_tabs_list_hbox = new HBoxContainer("VP2DSceneTabsList");
    scene_tabs_list_hbox->set_separation(4.0f);
    scene_tabs_hbox->add_child(scene_tabs_list_hbox);

    btn_new_scene = new Button("VP2DBtnNewScene");
    btn_new_scene->set_text("+");
    btn_new_scene->set_custom_minimum_size(Vector2(28.0f, 24.0f));
    _apply_toolbar_btn(btn_new_scene, false);
    scene_tabs_hbox->add_child(btn_new_scene);

    /*barra superior de herramientas 2D*/

    toolbar_hbox = new HBoxContainer("VP2DToolbar");
    toolbar_hbox->set_separation(4.0f);
    content_vbox->add_child(toolbar_hbox);

    auto make_btn = [this](const String& p_id, const String& p_text, float p_w) {
        Button* b = new Button(p_id);
        b->set_font(FontResource::get_default_font(12));
        b->set_text(p_text);
        b->set_custom_minimum_size(Vector2(p_w, 26.0f));
        toolbar_hbox->add_child(b);
        return b;
    };

    btn_tool_select   = make_btn("VP2DToolSelect", "Sel",     44.0f);
    btn_tool_move     = make_btn("VP2DToolMove",   "Mover",   58.0f);
    btn_tool_rotate   = make_btn("VP2DToolRotate", "Rotar",   54.0f);
    btn_tool_scale    = make_btn("VP2DToolScale",  "Escalar", 64.0f);

    btn_toggle_grid   = make_btn("VP2DGrid",       "Grilla",  56.0f);
    btn_toggle_snap   = make_btn("VP2DSnap",       "Snap",    48.0f);
    btn_toggle_axes   = make_btn("VP2DAxes",       "Ejes",    46.0f);
    btn_toggle_bounds = make_btn("VP2DBounds",     "Ventana", 66.0f);

    btn_zoom_out      = make_btn("VP2DZoomOut",    "-",       26.0f);
    btn_zoom_reset    = make_btn("VP2DZoomReset",  "100%",    50.0f);
    btn_zoom_in       = make_btn("VP2DZoomIn",     "+",       26.0f);

    lbl_coords = new Label("VP2DCoordsLabel");
    lbl_coords->set_font(FontResource::get_default_font(12));
    lbl_coords->set_font_color(EditorTheme::TEXT_SECONDARY);
    lbl_coords->set_horizontal_alignment(Label::ALIGN_RIGHT);
    lbl_coords->set_vertical_alignment(Label::VALIGN_CENTER);
    lbl_coords->set_text("X: 0  Y: 0");
    toolbar_hbox->add_child(lbl_coords);

    /*lienzo central 2D*/

    canvas = new Viewport2DCanvas("VP2DCanvas");
    canvas->guides_ptr = &guide_settings;
    content_vbox->add_child(canvas);

    /*eventos*/

    btn_new_scene->set_on_pressed([this]() { new_scene(); });

    btn_tool_select->set_on_pressed([this]() { set_tool_mode(ToolMode::Select); });
    btn_tool_move->set_on_pressed([this]()   { set_tool_mode(ToolMode::Move); });
    btn_tool_rotate->set_on_pressed([this]() { set_tool_mode(ToolMode::Rotate); });
    btn_tool_scale->set_on_pressed([this]()  { set_tool_mode(ToolMode::Scale); });

    btn_toggle_grid->set_on_pressed([this]() {
        guide_settings.show_grid = !guide_settings.show_grid;
        _refresh_toolbar_styles();
        if (canvas) canvas->queue_redraw();
    });

    btn_toggle_snap->set_on_pressed([this]() {
        snap_enabled = !snap_enabled;
        _refresh_toolbar_styles();
    });

    btn_toggle_axes->set_on_pressed([this]() {
        guide_settings.show_axes = !guide_settings.show_axes;
        _refresh_toolbar_styles();
        if (canvas) canvas->queue_redraw();
    });

    btn_toggle_bounds->set_on_pressed([this]() {
        guide_settings.show_window_bounds = !guide_settings.show_window_bounds;
        _refresh_toolbar_styles();
        if (canvas) canvas->queue_redraw();
    });

    btn_zoom_out->set_on_pressed([this]() {
        if (canvas) {
            canvas->camera_ctrl.zoom_out(canvas->get_global_rect());
            canvas->queue_redraw();
        }
    });

    btn_zoom_reset->set_on_pressed([this]() {
        if (canvas) {
            canvas->camera_ctrl.reset_view(guide_settings.game_window_size);
            canvas->queue_redraw();
        }
    });

    btn_zoom_in->set_on_pressed([this]() {
        if (canvas) {
            canvas->camera_ctrl.zoom_in(canvas->get_global_rect());
            canvas->queue_redraw();
        }
    });

    _refresh_toolbar_styles();
}

/*gestion de escenas activas*/

void Viewport2DDock::new_scene(const String& p_name) {
    SceneTab tab;
    tab.title = p_name.empty() ? ("Escena " + std::to_string(untitled_counter++)) : p_name;
    tab.camera_state.position = Vector2(
        static_cast<float>(guide_settings.game_window_size.width) * 0.5f,
        static_cast<float>(guide_settings.game_window_size.height) * 0.5f
    );
    tab.camera_state.zoom = 1.0f;

    scene_tabs.push_back(std::move(tab));
    select_scene(static_cast<int>(scene_tabs.size()) - 1);
}

bool Viewport2DDock::open_scene(const String& p_res_path) {
    if (p_res_path.empty()) return false;

    for (size_t i = 0; i < scene_tabs.size(); ++i) {
        if (scene_tabs[i].res_path == p_res_path) {
            select_scene(static_cast<int>(i));
            return true;
        }
    }

    SceneTab tab;
    tab.res_path = p_res_path;
    tab.title    = fs::path(p_res_path).filename().generic_string();
    tab.camera_state.position = Vector2(
        static_cast<float>(guide_settings.game_window_size.width) * 0.5f,
        static_cast<float>(guide_settings.game_window_size.height) * 0.5f
    );
    tab.camera_state.zoom = 1.0f;

    scene_tabs.push_back(std::move(tab));
    select_scene(static_cast<int>(scene_tabs.size()) - 1);
    return true;
}

void Viewport2DDock::select_scene(int p_index) {
    if (p_index < 0 || p_index >= static_cast<int>(scene_tabs.size())) return;

    // Guarda el estado de camara de la escena anterior antes de cambiar
    if (canvas && active_scene_index >= 0 && active_scene_index < static_cast<int>(scene_tabs.size())) {
        scene_tabs[static_cast<size_t>(active_scene_index)].camera_state = canvas->camera_ctrl.save_state();
    }

    active_scene_index = p_index;
    const SceneTab& active_tab = scene_tabs[static_cast<size_t>(active_scene_index)];

    if (canvas) {
        canvas->camera_ctrl.restore_state(active_tab.camera_state);
        canvas->queue_redraw();
    }

    _rebuild_scene_tabs();
    if (on_scene_tab_selected_cb && !active_tab.res_path.empty()) {
        on_scene_tab_selected_cb(active_tab.res_path);
    }
}

void Viewport2DDock::close_scene(int p_index) {
    if (p_index < 0 || p_index >= static_cast<int>(scene_tabs.size())) return;
    if (scene_tabs.size() <= 1) return; // Mantiene al menos una escena activa

    scene_tabs.erase(scene_tabs.begin() + p_index);
    int next = std::min(p_index, static_cast<int>(scene_tabs.size()) - 1);
    active_scene_index = -1;
    select_scene(next);
}

void Viewport2DDock::_rebuild_scene_tabs() {
    clear_container_children(scene_tabs_list_hbox);
    if (!scene_tabs_list_hbox) return;

    for (size_t i = 0; i < scene_tabs.size(); ++i) {
        const auto& tab = scene_tabs[i];
        bool is_active = (static_cast<int>(i) == active_scene_index);

        HBoxContainer* chip = new HBoxContainer("VP2DTabChip_" + std::to_string(i));
        chip->set_separation(2.0f);

        Button* btn_tab = new Button("VP2DTabBtn_" + std::to_string(i));
        btn_tab->set_font(FontResource::get_default_font(12));
        btn_tab->set_text(tab.dirty ? (tab.title + " *") : tab.title);
        btn_tab->set_custom_minimum_size(Vector2(108.0f, 24.0f));
        _apply_toolbar_btn(btn_tab, is_active);

        int idx = static_cast<int>(i);
        btn_tab->set_on_pressed([this, idx]() { select_scene(idx); });
        chip->add_child(btn_tab);

        if (scene_tabs.size() > 1) {
            Button* btn_x = new Button("VP2DTabClose_" + std::to_string(i));
            btn_x->set_font(FontResource::get_default_font(11));
            btn_x->set_text("x");
            btn_x->set_custom_minimum_size(Vector2(20.0f, 24.0f));
            _apply_toolbar_btn(btn_x, false);
            btn_x->set_on_pressed([this, idx]() { close_scene(idx); });
            chip->add_child(btn_x);
        }

        scene_tabs_list_hbox->add_child(chip);
    }

    scene_tabs_list_hbox->queue_sort();
    scene_tabs_hbox->queue_sort();
    queue_redraw();
}

/*enlace con el arbol de escena*/

void Viewport2DDock::set_scene_root(Node* p_root) {
    if (canvas) {
        canvas->scene_root = p_root;
        canvas->queue_redraw();
    }
}

void Viewport2DDock::set_selected_node(Node* p_node) {
    if (canvas) {
        canvas->selected_node = p_node;
        canvas->queue_redraw();
    }
}

void Viewport2DDock::refresh_canvas() {
    if (canvas) {
        canvas->queue_redraw();
    }
}

/*herramientas y estado*/

void Viewport2DDock::set_tool_mode(ToolMode p_mode) {
    current_tool = p_mode;
    if (canvas) {
        canvas->pan_tool_active = (current_tool == ToolMode::Move);
    }
    _refresh_toolbar_styles();
}

EditorCamera2DController* Viewport2DDock::get_camera_controller() const {
    return canvas ? &canvas->camera_ctrl : nullptr;
}

void Viewport2DDock::_refresh_toolbar_styles() {
    _apply_toolbar_btn(btn_tool_select,   current_tool == ToolMode::Select);
    _apply_toolbar_btn(btn_tool_move,     current_tool == ToolMode::Move);
    _apply_toolbar_btn(btn_tool_rotate,   current_tool == ToolMode::Rotate);
    _apply_toolbar_btn(btn_tool_scale,    current_tool == ToolMode::Scale);

    _apply_toolbar_btn(btn_toggle_grid,   guide_settings.show_grid);
    _apply_toolbar_btn(btn_toggle_snap,   snap_enabled);
    _apply_toolbar_btn(btn_toggle_axes,   guide_settings.show_axes);
    _apply_toolbar_btn(btn_toggle_bounds, guide_settings.show_window_bounds);

    _apply_toolbar_btn(btn_zoom_out,   false);
    _apply_toolbar_btn(btn_zoom_reset, false);
    _apply_toolbar_btn(btn_zoom_in,    false);
}

void Viewport2DDock::_update_status_labels() {
    if (!canvas) return;

    int pct = static_cast<int>(std::round(canvas->camera_ctrl.get_zoom_scalar() * 100.0f));
    String zoom_txt = std::to_string(pct) + "%";
    if (btn_zoom_reset && btn_zoom_reset->get_text() != zoom_txt) {
        btn_zoom_reset->set_text(zoom_txt);
    }

    // Actualiza el texto de coordenadas solo cuando cambia la posicion entera del cursor
    if (lbl_coords && canvas->cursor_inside) {
        int wx = static_cast<int>(std::round(canvas->cursor_world_pos.x));
        int wy = static_cast<int>(std::round(canvas->cursor_world_pos.y));
        if (!has_cached_coords || wx != last_coord_x || wy != last_coord_y) {
            last_coord_x = wx;
            last_coord_y = wy;
            has_cached_coords = true;
            lbl_coords->set_text("X: " + std::to_string(wx) + "  Y: " + std::to_string(wy));
        }
    }
}

/*layout adaptable y procesamiento*/

void Viewport2DDock::_update_responsive_layout() {
    if (!scene_tabs_hbox || !toolbar_hbox || !canvas) return;

    Vector2 sz = get_size();
    if (sz.x <= 1.0f || sz.y <= 1.0f || sz == last_layout_size) return;
    last_layout_size = sz;

    constexpr float PAD_X   = 16.0f;
    constexpr float PAD_Y   = 16.0f;
    constexpr float TABS_H  = 24.0f;
    constexpr float BAR_H   = 26.0f;
    constexpr float V_SEPS  = 8.0f;

    float inner_w  = std::floor(std::max(200.0f, sz.x - PAD_X));
    float inner_h  = std::floor(std::max(140.0f, sz.y - PAD_Y));
    float canvas_h = std::floor(std::max(80.0f, inner_h - TABS_H - BAR_H - V_SEPS));

    scene_tabs_hbox->set_custom_minimum_size(Vector2(0.0f, TABS_H));
    scene_tabs_hbox->set_size(Vector2(inner_w, TABS_H));

    toolbar_hbox->set_custom_minimum_size(Vector2(0.0f, BAR_H));
    toolbar_hbox->set_size(Vector2(inner_w, BAR_H));

    // Espacio restante de la toolbar para las coordenadas del cursor
    float tools_w = 44.0f + 58.0f + 54.0f + 64.0f + 56.0f + 48.0f + 46.0f + 66.0f + 26.0f + 50.0f + 26.0f + (4.0f * 11.0f);
    float coords_w = std::floor(std::max(60.0f, inner_w - tools_w));
    lbl_coords->set_custom_minimum_size(Vector2(0.0f, BAR_H));
    lbl_coords->set_size(Vector2(coords_w, BAR_H));

    canvas->set_custom_minimum_size(Vector2(0.0f, canvas_h));
    canvas->set_size(Vector2(inner_w, canvas_h));

    content_vbox->queue_sort();
    queue_redraw();
}

void Viewport2DDock::_process(float p_delta) {
    EditorDock::_process(p_delta);
    _update_responsive_layout();
    _update_status_labels();
}

void Viewport2DDock::_apply_toolbar_btn(Button* p_btn, bool p_active) {
    if (!p_btn) return;
    if (p_active) {
        p_btn->set_style_normal(EditorTheme::make_flat(EditorTheme::ACCENT_DARK, EditorTheme::ACCENT_MID, 1.0f, 4.0f));
        p_btn->set_style_hover(EditorTheme::make_flat(EditorTheme::ACCENT_MID, EditorTheme::ACCENT_LIGHT, 1.0f, 4.0f));
        p_btn->set_style_pressed(EditorTheme::make_flat(EditorTheme::ACCENT_LIGHT, EditorTheme::TEXT_MAIN, 1.0f, 4.0f));
    } else {
        p_btn->set_style_normal(EditorTheme::make_flat(Color(0.11f, 0.13f, 0.17f, 1.0f), EditorTheme::BORDER_SUBTLE, 1.0f, 4.0f));
        p_btn->set_style_hover(EditorTheme::make_flat(EditorTheme::SURFACE_HOVER, EditorTheme::ACCENT_MID, 1.0f, 4.0f));
        p_btn->set_style_pressed(EditorTheme::make_flat(EditorTheme::SURFACE_ACTIVE, EditorTheme::ACCENT_LIGHT, 1.0f, 4.0f));
    }
    p_btn->set_style_focus(EditorTheme::button_focus());
}

/*registro de clase*/

void Viewport2DDock::_bind_methods() {}