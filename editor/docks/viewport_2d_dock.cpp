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
#include <array>
#include <cmath>

namespace fs = std::filesystem;

/*lienzo interactivo del viewport 2D*/

class Viewport2DCanvas : public Interface {
    CLASS_TYPE(Viewport2DCanvas, Interface);

public:
    // los 8 puntos de agarre de redimensionado estilo godot (4 esquinas + 4 bordes)
    enum class ResizeHandle : int {
        None = -1,
        TopLeft = 0,
        Top,
        TopRight,
        Right,
        BottomRight,
        Bottom,
        BottomLeft,
        Left
    };

    EditorCamera2DController camera_ctrl;
    Viewport2DGuides::Settings* guides_ptr = nullptr;
    Node* scene_root = nullptr;
    Node* selected_node = nullptr;
    Viewport2DDock::ToolMode tool_mode = Viewport2DDock::ToolMode::Select;
    bool snap_enabled = false;
    Vector2 cursor_world_pos = Vector2::ZERO;
    bool cursor_inside = false;

    std::function<void(Node*)> on_node_selected_cb;
    std::function<void(Node*)> on_node_transformed_cb;

    Viewport2DCanvas(const String& p_name = "Viewport2DCanvas") : Interface(p_name) {
        set_focus_mode(FocusMode::Click);
        set_process_input(true);
    }

    virtual bool clips_children() const override { return true; }

    virtual Vector2 get_minimum_size() const override {
        Vector2 custom = get_custom_minimum_size();
        return Vector2(std::max(120.0f, custom.x), std::max(80.0f, custom.y));
    }

    // calcula las posiciones en mundo de los 8 puntos de agarre aplicando la rotacion global del nodo
    static std::array<Vector2, 8> _get_handle_positions(const Interface* p_ui) {
        Rect2 r = p_ui->get_global_rect();
        float x0 = r.position.x;
        float xm = r.position.x + r.size.x * 0.5f;
        float x1 = r.position.x + r.size.x;
        float y0 = r.position.y;
        float ym = r.position.y + r.size.y * 0.5f;
        float y1 = r.position.y + r.size.y;

        std::array<Vector2, 8> pts = {
            Vector2(x0, y0), Vector2(xm, y0), Vector2(x1, y0), Vector2(x1, ym),
            Vector2(x1, y1), Vector2(xm, y1), Vector2(x0, y1), Vector2(x0, ym)
        };

        float rot = p_ui->get_global_rotation();
        if (std::abs(rot) > 0.0001f) {
            for (Vector2& pt : pts) {
                pt = p_ui->rotate_point_around_pivot(pt, rot);
            }
        }
        return pts;
    }

    // detecta si el cursor cae sobre alguno de los 8 puntos de agarre rotados del nodo seleccionado
    ResizeHandle _hit_test_handle(const Vector2& p_world_pt) const {
        if (!selected_node || selected_node->is_editor_locked()) return ResizeHandle::None;
        Interface* sel_ui = Object::cast_to<Interface>(selected_node);
        if (!sel_ui) return ResizeHandle::None;

        auto handles = _get_handle_positions(sel_ui);
        float hit_r = 8.0f / std::max(0.05f, camera_ctrl.get_zoom_scalar());
        float hit_r_sq = hit_r * hit_r;

        for (int i = 0; i < 8; ++i) {
            if ((p_world_pt - handles[static_cast<size_t>(i)]).length_squared() <= hit_r_sq) {
                return static_cast<ResizeHandle>(i);
            }
        }
        return ResizeHandle::None;
    }

    // busca el nodo visible mas arriba (ultimo dibujado) respetando su rotacion via Interface::has_point
    Node* _pick_node_recursive(Node* p_node, const Vector2& p_world_pt) const {
        if (!p_node) return nullptr;

        for (int i = static_cast<int>(p_node->get_child_count()) - 1; i >= 0; --i) {
            if (Node* hit = _pick_node_recursive(p_node->get_child(static_cast<size_t>(i)), p_world_pt)) {
                return hit;
            }
        }

        if (!p_node->is_editor_selectable()) return nullptr;

        if (Interface* ui = Object::cast_to<Interface>(p_node)) {
            if (ui->is_visible() && ui->has_point(p_world_pt)) {
                return p_node;
            }
        }
        return nullptr;
    }

    static double _arg_to_double(const std::vector<String>& p_args, size_t p_idx, double p_def = 0.0) {
        if (p_idx >= p_args.size()) return p_def;
        try { return std::stod(p_args[p_idx]); } catch (...) { return p_def; }
    }

    void _begin_transform(const Vector2& p_world_mouse, ResizeHandle p_handle) {
        if (!selected_node || selected_node->is_editor_locked()) return;

        const auto& db = ClassDB::get_singleton();
        String cls = selected_node->get_class_name();

        auto pos_args = db.get_property_args(selected_node, cls, "position");
        start_pos = Vector2(static_cast<float>(_arg_to_double(pos_args, 0, 0.0)),
                            static_cast<float>(_arg_to_double(pos_args, 1, 0.0)));

        auto sz_args = db.get_property_args(selected_node, cls, "size");
        has_size_prop = !sz_args.empty();
        start_size = Vector2(static_cast<float>(_arg_to_double(sz_args, 0, 100.0)),
                             static_cast<float>(_arg_to_double(sz_args, 1, 30.0)));

        auto sc_args = db.get_property_args(selected_node, cls, "scale");
        has_scale_prop = !sc_args.empty();
        start_scale = Vector2(static_cast<float>(_arg_to_double(sc_args, 0, 1.0)),
                              static_cast<float>(_arg_to_double(sc_args, 1, 1.0)));

        auto rot_args = db.get_property_args(selected_node, cls, "rotation");
        has_rot_prop = !rot_args.empty();
        start_rot = static_cast<float>(_arg_to_double(rot_args, 0, 0.0));

        active_handle = p_handle;
        drag_start_world = p_world_mouse;
        Vector2 pivot = start_pos + (has_size_prop ? start_size * 0.5f : Vector2::ZERO);
        drag_start_angle = std::atan2(p_world_mouse.y - pivot.y, p_world_mouse.x - pivot.x);
        transforming_node = true;
    }

    void _update_transform(const Vector2& p_world_mouse) {
        if (!transforming_node || !selected_node || selected_node->is_editor_locked()) return;

        auto& db = ClassDB::get_singleton();
        String cls = selected_node->get_class_name();
        Vector2 delta = p_world_mouse - drag_start_world;
        float step = (guides_ptr && guides_ptr->base_grid_step > 0.0f) ? guides_ptr->base_grid_step : 8.0f;
        auto snap_val = [&](float v) { return snap_enabled ? std::round(v / step) * step : v; };

        // 1. redimensionado directo desde cualquiera de los 8 puntos de agarre
        if (active_handle != ResizeHandle::None && has_size_prop) {
            // proyecta el desplazamiento al espacio local del nodo cuando esta rotado
            Vector2 local_delta = delta;
            if (std::abs(start_rot) > 0.0001f) {
                float c = std::cos(-start_rot);
                float s = std::sin(-start_rot);
                local_delta = Vector2(delta.x * c - delta.y * s, delta.x * s + delta.y * c);
            }

            float left   = start_pos.x;
            float top    = start_pos.y;
            float right  = start_pos.x + start_size.x;
            float bottom = start_pos.y + start_size.y;

            bool mod_left   = (active_handle == ResizeHandle::TopLeft || active_handle == ResizeHandle::Left || active_handle == ResizeHandle::BottomLeft);
            bool mod_right  = (active_handle == ResizeHandle::TopRight || active_handle == ResizeHandle::Right || active_handle == ResizeHandle::BottomRight);
            bool mod_top    = (active_handle == ResizeHandle::TopLeft || active_handle == ResizeHandle::Top || active_handle == ResizeHandle::TopRight);
            bool mod_bottom = (active_handle == ResizeHandle::BottomLeft || active_handle == ResizeHandle::Bottom || active_handle == ResizeHandle::BottomRight);

            constexpr float MIN_SZ = 8.0f;
            if (mod_left)   left   = std::min(right - MIN_SZ, snap_val(start_pos.x + local_delta.x));
            if (mod_right)  right  = std::max(left  + MIN_SZ, snap_val(start_pos.x + start_size.x + local_delta.x));
            if (mod_top)    top    = std::min(bottom - MIN_SZ, snap_val(start_pos.y + local_delta.y));
            if (mod_bottom) bottom = std::max(top    + MIN_SZ, snap_val(start_pos.y + start_size.y + local_delta.y));

            db.set_property(selected_node, cls, "position", { std::to_string(left), std::to_string(top) });
            db.set_property(selected_node, cls, "size",     { std::to_string(right - left), std::to_string(bottom - top) });
        } else if (tool_mode == Viewport2DDock::ToolMode::Select || tool_mode == Viewport2DDock::ToolMode::Move) {
            Vector2 next_pos(snap_val(start_pos.x + delta.x), snap_val(start_pos.y + delta.y));
            db.set_property(selected_node, cls, "position", { std::to_string(next_pos.x), std::to_string(next_pos.y) });
        } else if (tool_mode == Viewport2DDock::ToolMode::Rotate && has_rot_prop) {
            Vector2 pivot = start_pos + (has_size_prop ? start_size * 0.5f : Vector2::ZERO);
            float cur_angle = std::atan2(p_world_mouse.y - pivot.y, p_world_mouse.x - pivot.x);
            float next_rot = start_rot + (cur_angle - drag_start_angle);
            db.set_property(selected_node, cls, "rotation", { std::to_string(next_rot) });
        } else if (tool_mode == Viewport2DDock::ToolMode::Scale) {
            if (has_size_prop) {
                Vector2 next_sz(std::max(8.0f, snap_val(start_size.x + delta.x)),
                                std::max(8.0f, snap_val(start_size.y + delta.y)));
                db.set_property(selected_node, cls, "size", { std::to_string(next_sz.x), std::to_string(next_sz.y) });
            } else if (has_scale_prop) {
                Vector2 next_sc(std::max(0.05f, start_scale.x + delta.x * 0.01f),
                                std::max(0.05f, start_scale.y + delta.y * 0.01f));
                db.set_property(selected_node, cls, "scale", { std::to_string(next_sc.x), std::to_string(next_sc.y) });
            }
        }

        queue_redraw();
        if (on_node_transformed_cb) on_node_transformed_cb(selected_node);
    }

    virtual void _input(const Variant& p_event) override {
        (void)p_event;
        if (!is_visible_in_tree()) {
            transforming_node = false;
            active_handle = ResizeHandle::None;
            cursor_inside = false;
            return;
        }

        const Input::Event& ev = Input::get_current_event();
        Rect2 rect = get_global_rect();
        Vector2 mouse_pos = Input::get_mouse_position();
        cursor_inside = rect.has_point(mouse_pos);

        // actualiza coordenadas de mundo y transformacion activa al mover el cursor
        if (ev.type == Input::EventType::MouseMotion) {
            if (cursor_inside) {
                cursor_world_pos = camera_ctrl.screen_to_world(mouse_pos, rect);
            }
            if (transforming_node) {
                _update_transform(camera_ctrl.screen_to_world(mouse_pos, rect));
            }
            return;
        }

        // seleccion, agarre de puntos de escala y fin de transformacion con clic izquierdo
        if (ev.type == Input::EventType::MouseButton && ev.mouse_button == MouseButton::Left) {
            if (ev.pressed) {
                if (!Input::is_input_handled() && cursor_inside &&
                    !camera_ctrl.is_panning() && !Input::is_key_pressed(Key::Space)) {
                    cursor_world_pos = camera_ctrl.screen_to_world(mouse_pos, rect);
                    grab_focus();

                    // prioriza los 8 puntos de agarre si hay un nodo seleccionado
                    ResizeHandle hit_handle = _hit_test_handle(cursor_world_pos);
                    if (hit_handle != ResizeHandle::None) {
                        _begin_transform(cursor_world_pos, hit_handle);
                    } else {
                        if (tool_mode == Viewport2DDock::ToolMode::Select) {
                            Node* hit = _pick_node_recursive(scene_root, cursor_world_pos);
                            if (hit != selected_node) {
                                selected_node = hit;
                                if (on_node_selected_cb) on_node_selected_cb(selected_node);
                                queue_redraw();
                            }
                        }
                        if (selected_node) {
                            _begin_transform(cursor_world_pos, ResizeHandle::None);
                        }
                    }

                    Input::set_input_as_handled();
                }
            } else if (transforming_node) {
                transforming_node = false;
                active_handle = ResizeHandle::None;
                queue_redraw();
                Input::set_input_as_handled();
            }
        }
    }

    virtual void _process(float p_delta) override {
        Interface::_process(p_delta);
        if (!is_visible_in_tree()) return;

        Rect2 rect = get_global_rect();
        // el paneo y zoom de camara usan clic medio, derecho, rueda o espacio + izquierdo
        if (camera_ctrl.process_input(rect, false, p_delta)) {
            if (cursor_inside) {
                cursor_world_pos = camera_ctrl.screen_to_world(Input::get_mouse_position(), rect);
            }
            queue_redraw();
        }
    }

    void _draw_scene_recursive(Node* p_node, RenderingGeometry* p_geometry) const {
        if (!p_node || !p_geometry) return;

        Interface* ui = Object::cast_to<Interface>(p_node);
        bool pushed_rot = false;
        if (ui) {
            if (!ui->is_visible()) return;
            float rot = ui->get_rotation();
            if (std::abs(rot) > 0.0001f) {
                p_geometry->push_rotation_around(ui->get_global_pivot(), rot);
                pushed_rot = true;
            }
            ui->_draw(p_geometry);
        }

        for (size_t i = 0; i < p_node->get_child_count(); ++i) {
            _draw_scene_recursive(p_node->get_child(i), p_geometry);
        }

        if (pushed_rot) {
            p_geometry->pop_transform();
        }
    }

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

        p_geometry->draw_rect(rect, Color(0.065f, 0.078f, 0.102f, 1.0f) * mod, true);
        p_geometry->draw_rect(rect, EditorTheme::BORDER_SUBTLE * mod, false, 1.0f);

        Rect2 inner(rect.position.x + 1.0f, rect.position.y + 1.0f,
                    std::max(0.0f, rect.size.x - 2.0f), std::max(0.0f, rect.size.y - 2.0f));
        p_geometry->push_clip_rect(inner);

        if (guides_ptr) {
            Viewport2DGuides::draw(p_geometry, inner, camera_ctrl, *guides_ptr, mod);
        }

        if (scene_root) {
            RenderingDevice* dev = p_geometry->get_rendering_device();
            Vector2 root_sz = _get_root_logical_size();

            if (dev && root_sz.x > 1.0f && root_sz.y > 1.0f) {
                p_geometry->flush();

                Vector2 world_tl = camera_ctrl.screen_to_world(Vector2::ZERO, inner);
                Vector2 world_br = camera_ctrl.screen_to_world(root_sz, inner);
                dev->set_orthographic_projection(world_tl.x, world_br.x, world_br.y, world_tl.y);

                _draw_scene_recursive(scene_root, p_geometry);

                // contorno de seleccion, rotacion y 8 puntos de agarre rotados estilo godot
                if (selected_node) {
                    if (Interface* sel_ui = Object::cast_to<Interface>(selected_node)) {
                        Rect2 sel_r    = sel_ui->get_global_rect();
                        float rot      = sel_ui->get_global_rotation();
                        Vector2 pivot  = sel_ui->get_global_pivot();
                        float inv_z    = 1.0f / std::max(0.05f, camera_ctrl.get_zoom_scalar());
                        float border_w = std::max(1.0f, 1.5f * inv_z);
                        Color outline  = selected_node->is_editor_locked()
                            ? Color(0.95f, 0.25f, 0.25f, 0.95f)
                            : Color(1.0f, 0.55f, 0.20f, 0.95f);

                        // dibuja el contorno usando la pila de rotacion para que coincida exactamente con el nodo
                        bool pushed_rot = (std::abs(rot) > 0.0001f);
                        if (pushed_rot) {
                            p_geometry->push_rotation_around(pivot, rot);
                        }
                        p_geometry->draw_rect(sel_r, outline, false, border_w);
                        if (pushed_rot) {
                            p_geometry->pop_transform();
                        }

                        // linea guia desde el pivote hacia el cursor durante la rotacion activa
                        if (transforming_node && tool_mode == Viewport2DDock::ToolMode::Rotate) {
                            p_geometry->draw_line(pivot, cursor_world_pos, Color(0.95f, 0.85f, 0.25f, 0.9f), border_w);
                            p_geometry->draw_circle(pivot, 3.5f * inv_z, Color(0.95f, 0.85f, 0.25f, 0.95f), true, 12);
                        }

                        // 8 puntos de agarre rojo/blanco sobre las esquinas y bordes rotados
                        if (!selected_node->is_editor_locked()) {
                            auto handles = _get_handle_positions(sel_ui);
                            float outer_r = 4.6f * inv_z;
                            float inner_r = 3.0f * inv_z;
                            for (const Vector2& hp : handles) {
                                p_geometry->draw_circle(hp, outer_r, Color::white(), true, 14);
                                p_geometry->draw_circle(hp, inner_r, Color(0.92f, 0.20f, 0.20f, 1.0f), true, 14);
                            }
                        }
                    }
                }

                p_geometry->flush();
                dev->set_orthographic_projection(0.0f, root_sz.x, root_sz.y, 0.0f);
            }
        }

        p_geometry->pop_clip_rect();
    }

private:
    ResizeHandle active_handle = ResizeHandle::None;
    bool transforming_node = false;
    bool has_size_prop = false;
    bool has_scale_prop = false;
    bool has_rot_prop = false;
    Vector2 drag_start_world = Vector2::ZERO;
    Vector2 start_pos = Vector2::ZERO;
    Vector2 start_size = Vector2::ZERO;
    Vector2 start_scale = Vector2::ONE;
    float start_rot = 0.0f;
    float drag_start_angle = 0.0f;
};

void Viewport2DCanvas::_bind_methods() {}

/*ciclo de vida del dock*/

Viewport2DDock::Viewport2DDock(const String& p_title)
    : EditorDock(p_title, "") {
    set_clip_contents(true);
    clear_placeholder();
    _build_ui();
    new_scene("EscenaPrincipal");
}

void Viewport2DDock::_build_ui() {
    if (!content_vbox) return;
    content_vbox->set_separation(4.0f);

    /*barra de pestanas de escenas activas*/

    // contenedor de recorte con ancho minimo 0 para permitir encoger el dock sin empujar el splitter
    scene_tabs_clip = new Interface("VP2DSceneTabsClip");
    scene_tabs_clip->set_clip_contents(true);
    scene_tabs_clip->set_h_size_flags(Interface::SizeFlags::ExpandFill);
    scene_tabs_clip->set_custom_minimum_size(Vector2(0.0f, 24.0f));
    content_vbox->add_child(scene_tabs_clip);

    scene_tabs_hbox = new HBoxContainer("VP2DSceneTabsBar");
    scene_tabs_hbox->set_separation(4.0f);
    scene_tabs_clip->add_child(scene_tabs_hbox);

    scene_tabs_list_hbox = new HBoxContainer("VP2DSceneTabsList");
    scene_tabs_list_hbox->set_separation(4.0f);
    scene_tabs_hbox->add_child(scene_tabs_list_hbox);

    btn_new_scene = new Button("VP2DBtnNewScene");
    btn_new_scene->set_text("+");
    btn_new_scene->set_custom_minimum_size(Vector2(28.0f, 24.0f));
    _apply_toolbar_btn(btn_new_scene, false);
    scene_tabs_hbox->add_child(btn_new_scene);

    /*barra superior de herramientas 2D*/

    toolbar_clip = new Interface("VP2DToolbarClip");
    toolbar_clip->set_clip_contents(true);
    toolbar_clip->set_h_size_flags(Interface::SizeFlags::ExpandFill);
    toolbar_clip->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    content_vbox->add_child(toolbar_clip);

    toolbar_hbox = new HBoxContainer("VP2DToolbar");
    toolbar_hbox->set_separation(4.0f);
    toolbar_clip->add_child(toolbar_hbox);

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

    // ocupa automaticamente el espacio sobrante a la derecha de la barra mediante ExpandFill
    lbl_coords = new Label("VP2DCoordsLabel");
    lbl_coords->set_font(FontResource::get_default_font(12));
    lbl_coords->set_font_color(EditorTheme::TEXT_SECONDARY);
    lbl_coords->set_horizontal_alignment(Label::ALIGN_RIGHT);
    lbl_coords->set_vertical_alignment(Label::VALIGN_CENTER);
    lbl_coords->set_h_size_flags(Interface::SizeFlags::ExpandFill);
    lbl_coords->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    lbl_coords->set_text("X: 0  Y: 0");
    toolbar_hbox->add_child(lbl_coords);

    /*lienzo central 2D*/

    canvas = new Viewport2DCanvas("VP2DCanvas");
    canvas->guides_ptr = &guide_settings;
    canvas->set_h_size_flags(Interface::SizeFlags::ExpandFill);
    canvas->set_v_size_flags(Interface::SizeFlags::ExpandFill);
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
        if (canvas) canvas->snap_enabled = snap_enabled;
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

    // guarda el estado de camara de la escena anterior antes de cambiar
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
    if (scene_tabs.size() <= 1) return; // mantiene al menos una escena activa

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
        canvas->tool_mode = current_tool;
    }
    _refresh_toolbar_styles();
}

void Viewport2DDock::set_on_node_selected(std::function<void(Node*)> p_cb) {
    if (canvas) canvas->on_node_selected_cb = std::move(p_cb);
}

void Viewport2DDock::set_on_node_transformed(std::function<void(Node*)> p_cb) {
    if (canvas) canvas->on_node_transformed_cb = std::move(p_cb);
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

void Viewport2DDock::_update_status_labels(float p_delta) {
    if (!canvas) return;

    // actualiza el boton de porcentaje solo cuando el zoom entero cambia
    int pct = static_cast<int>(std::round(canvas->camera_ctrl.get_zoom_scalar() * 100.0f));
    if (btn_zoom_reset && pct != last_zoom_pct) {
        last_zoom_pct = pct;
        btn_zoom_reset->set_text(std::to_string(pct) + "%");
    }

    // limita el refresco de coordenadas a ~12 hz para no disparar opengl a 60 fps al pasear el cursor
    if (lbl_coords && canvas->cursor_inside) {
        coords_update_timer += p_delta;
        if (coords_update_timer >= 0.08f) {
            int wx = static_cast<int>(std::round(canvas->cursor_world_pos.x));
            int wy = static_cast<int>(std::round(canvas->cursor_world_pos.y));
            if (!has_cached_coords || wx != last_coord_x || wy != last_coord_y) {
                last_coord_x = wx;
                last_coord_y = wy;
                has_cached_coords = true;
                coords_update_timer = 0.0f;
                lbl_coords->set_text("X: " + std::to_string(wx) + "  Y: " + std::to_string(wy));
            }
        }
    }
}

/*layout adaptable y procesamiento*/

void Viewport2DDock::_update_responsive_layout() {
    if (!scene_tabs_clip || !scene_tabs_hbox || !toolbar_clip || !toolbar_hbox || !canvas) return;

    Vector2 sz = get_size();
    if (sz.x <= 1.0f || sz.y <= 1.0f || sz == last_layout_size) return;
    last_layout_size = sz;

    constexpr float PAD_X  = 16.0f;
    constexpr float TABS_H = 24.0f;
    constexpr float BAR_H  = 26.0f;

    float inner_w = std::floor(std::max(120.0f, sz.x - PAD_X));

    // ajusta los contenedores internos al ancho visible; ExpandFill resuelve alto y coordenadas
    scene_tabs_hbox->set_size(Vector2(inner_w, TABS_H));
    scene_tabs_hbox->queue_sort();

    toolbar_hbox->set_size(Vector2(inner_w, BAR_H));
    toolbar_hbox->queue_sort();

    content_vbox->queue_sort();
    queue_redraw();
}

void Viewport2DDock::_process(float p_delta) {
    EditorDock::_process(p_delta);
    _update_responsive_layout();
    _update_status_labels(p_delta);
}

void Viewport2DDock::_apply_toolbar_btn(Button* p_btn, bool p_active) {
    if (!p_btn) return;

    // reutiliza instancias compartidas de stylebox para evitar asignaciones al alternar herramientas
    static Ref<StyleBox> active_normal   = EditorTheme::make_flat(EditorTheme::ACCENT_DARK, EditorTheme::ACCENT_MID, 1.0f, 4.0f);
    static Ref<StyleBox> active_hover    = EditorTheme::make_flat(EditorTheme::ACCENT_MID, EditorTheme::ACCENT_LIGHT, 1.0f, 4.0f);
    static Ref<StyleBox> active_pressed  = EditorTheme::make_flat(EditorTheme::ACCENT_LIGHT, EditorTheme::TEXT_MAIN, 1.0f, 4.0f);

    static Ref<StyleBox> idle_normal     = EditorTheme::make_flat(Color(0.11f, 0.13f, 0.17f, 1.0f), EditorTheme::BORDER_SUBTLE, 1.0f, 4.0f);
    static Ref<StyleBox> idle_hover      = EditorTheme::make_flat(EditorTheme::SURFACE_HOVER, EditorTheme::ACCENT_MID, 1.0f, 4.0f);
    static Ref<StyleBox> idle_pressed    = EditorTheme::make_flat(EditorTheme::SURFACE_ACTIVE, EditorTheme::ACCENT_LIGHT, 1.0f, 4.0f);

    if (p_active) {
        p_btn->set_style_normal(active_normal);
        p_btn->set_style_hover(active_hover);
        p_btn->set_style_pressed(active_pressed);
    } else {
        p_btn->set_style_normal(idle_normal);
        p_btn->set_style_hover(idle_hover);
        p_btn->set_style_pressed(idle_pressed);
    }
    p_btn->set_style_focus(EditorTheme::button_focus());
}

/*registro de clase*/

void Viewport2DDock::_bind_methods() {}