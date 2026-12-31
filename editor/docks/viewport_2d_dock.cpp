// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/docks/viewport_2d_dock.h"
#include "editor/editor_theme.h"
#include "classes/spatial_2d.h"
#include "classes/2d/node_2d.h"
#include "classes/2d/camera_2d.h"
#include "classes/interface/box_container.h"
#include "classes/interface/button.h"
#include "classes/interface/label.h"
#include "classes/interface/line_edit.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/scene.h"
#include "globals/input/input.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "core/class_db.h"
#include <filesystem>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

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

    struct MultiMoveItem {
        Node* node = nullptr;
        String cls;
        Vector2 start_pos = Vector2::ZERO;
    };

    EditorCamera2DController camera_ctrl;
    Viewport2DGuides::Settings* guides_ptr = nullptr;
    EditorUndoRedo* undo_redo = nullptr;
    Node* scene_root = nullptr;
    Node* selected_node = nullptr;
    std::vector<Node*> selected_nodes;
    Viewport2DDock::ToolMode tool_mode = Viewport2DDock::ToolMode::Select;
    bool snap_enabled = false;
    Vector2 cursor_world_pos = Vector2::ZERO;
    bool cursor_inside = false;

    std::function<void(Node*)> on_node_selected_cb;
    std::function<void(const std::vector<Node*>&)> on_nodes_selected_cb;
    std::function<void(Node*)> on_node_transformed_cb;
    std::function<void()> on_transform_committed_cb;

    Viewport2DCanvas(const String& p_name = "Viewport2DCanvas") : Interface(p_name) {
        set_focus_mode(FocusMode::Click);
        set_process_input(true);
    }

    virtual bool clips_children() const override { return true; }

    virtual Vector2 get_minimum_size() const override {
        Vector2 custom = get_custom_minimum_size();
        return Vector2(std::max(120.0f, custom.x), std::max(80.0f, custom.y));
    }

    bool _is_node_selected(const Node* p_node) const {
        return p_node && std::find(selected_nodes.begin(), selected_nodes.end(), p_node) != selected_nodes.end();
    }

    static bool _is_ancestor_of(const Node* p_ancestor, const Node* p_node) {
        if (!p_ancestor || !p_node) return false;
        const Node* curr = p_node->get_parent();
        while (curr) {
            if (curr == p_ancestor) return true;
            curr = curr->get_parent();
        }
        return false;
    }

    void _notify_selection() {
        selected_node = selected_nodes.empty() ? nullptr : selected_nodes.back();
        if (on_nodes_selected_cb) on_nodes_selected_cb(selected_nodes);
        else if (on_node_selected_cb) on_node_selected_cb(selected_node);
        queue_redraw();
    }

    // calcula el rectangulo envolvente en mundo de un nodo (Interface o Spatial2D)
    static bool _get_node_world_aabb(const Node* p_node, Rect2& r_out) {
        if (!p_node) return false;
        if (const Interface* ui = Object::cast_to<Interface>(p_node)) {
            if (!ui->is_visible()) return false;
            r_out = ui->get_global_rect();
            return true;
        }
        if (const Spatial2D* sp = Object::cast_to<Spatial2D>(p_node)) {
            if (!sp->is_visible_in_tree()) return false;
            Rect2 lr = sp->get_editable_rect();
            Transform2D xf = sp->get_global_transform();
            Vector2 pts[4] = {
                xf.xform(lr.position),
                xf.xform(lr.position + Vector2(lr.size.x, 0.0f)),
                xf.xform(lr.position + lr.size),
                xf.xform(lr.position + Vector2(0.0f, lr.size.y))
            };
            float min_x = pts[0].x, max_x = pts[0].x;
            float min_y = pts[0].y, max_y = pts[0].y;
            for (int i = 1; i < 4; ++i) {
                min_x = std::min(min_x, pts[i].x);
                max_x = std::max(max_x, pts[i].x);
                min_y = std::min(min_y, pts[i].y);
                max_y = std::max(max_y, pts[i].y);
            }
            r_out = Rect2(min_x, min_y, std::max(1.0f, max_x - min_x), std::max(1.0f, max_y - min_y));
            return true;
        }
        return false;
    }

    static bool _rects_intersect(const Rect2& a, const Rect2& b) {
        return !(a.position.x + a.size.x < b.position.x ||
                 b.position.x + b.size.x < a.position.x ||
                 a.position.y + a.size.y < b.position.y ||
                 b.position.y + b.size.y < a.position.y);
    }

    void _collect_nodes_in_rect(Node* p_node, const Rect2& p_world_rect, std::vector<Node*>& r_out) const {
        if (!p_node) return;
        if (p_node->is_editor_selectable()) {
            Rect2 node_aabb;
            if (_get_node_world_aabb(p_node, node_aabb) && _rects_intersect(node_aabb, p_world_rect)) {
                r_out.push_back(p_node);
            }
        }
        for (size_t i = 0; i < p_node->get_child_count(); ++i) {
            _collect_nodes_in_rect(p_node->get_child(i), p_world_rect, r_out);
        }
    }

    // calcula las posiciones en mundo de los 8 puntos de agarre aplicando la rotacion global del nodo Interface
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

    // calcula las posiciones en mundo de los 8 puntos de agarre para Spatial2D usando su transformada afin
    static std::array<Vector2, 8> _get_spatial_handle_positions(const Spatial2D* p_sp) {
        Rect2 r = p_sp->get_editable_rect();
        Transform2D xf = p_sp->get_global_transform();
        float x0 = r.position.x;
        float xm = r.position.x + r.size.x * 0.5f;
        float x1 = r.position.x + r.size.x;
        float y0 = r.position.y;
        float ym = r.position.y + r.size.y * 0.5f;
        float y1 = r.position.y + r.size.y;

        return {
            xf.xform(Vector2(x0, y0)), xf.xform(Vector2(xm, y0)), xf.xform(Vector2(x1, y0)), xf.xform(Vector2(x1, ym)),
            xf.xform(Vector2(x1, y1)), xf.xform(Vector2(xm, y1)), xf.xform(Vector2(x0, y1)), xf.xform(Vector2(x0, ym))
        };
    }

    // detecta si el cursor cae sobre alguno de los 8 puntos de agarre (solo en seleccion unica)
    ResizeHandle _hit_test_handle(const Vector2& p_world_pt) const {
        if (selected_nodes.size() != 1 || !selected_node || selected_node->is_editor_locked()) return ResizeHandle::None;

        std::array<Vector2, 8> handles;
        if (Interface* sel_ui = Object::cast_to<Interface>(selected_node)) {
            handles = _get_handle_positions(sel_ui);
        } else if (Spatial2D* sel_sp = Object::cast_to<Spatial2D>(selected_node)) {
            handles = _get_spatial_handle_positions(sel_sp);
        } else {
            return ResizeHandle::None;
        }

        float hit_r = 8.0f / std::max(0.05f, camera_ctrl.get_zoom_scalar());
        float hit_r_sq = hit_r * hit_r;

        for (int i = 0; i < 8; ++i) {
            if ((p_world_pt - handles[static_cast<size_t>(i)]).length_squared() <= hit_r_sq) {
                return static_cast<ResizeHandle>(i);
            }
        }
        return ResizeHandle::None;
    }

    // busca el nodo visible mas arriba (ultimo dibujado) soportando tanto Interface como Spatial2D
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
        } else if (Spatial2D* sp = Object::cast_to<Spatial2D>(p_node)) {
            if (sp->is_visible_in_tree() && sp->has_point(p_world_pt)) {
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
        multi_move_items.clear();
        drag_start_world = p_world_mouse;

        // si hay multiples nodos seleccionados, prepara movimiento en grupo sin duplicar hijos
        if (selected_nodes.size() > 1 && p_handle == ResizeHandle::None &&
            (tool_mode == Viewport2DDock::ToolMode::Select || tool_mode == Viewport2DDock::ToolMode::Move)) {
            const auto& db = ClassDB::get_singleton();
            for (Node* n : selected_nodes) {
                if (!n || n->is_editor_locked()) continue;
                bool ancestor_selected = false;
                for (Node* other : selected_nodes) {
                    if (other != n && _is_ancestor_of(other, n)) {
                        ancestor_selected = true;
                        break;
                    }
                }
                if (ancestor_selected) continue;

                String cls = n->get_class_name();
                auto pos_args = db.get_property_args(n, cls, "position");
                if (pos_args.size() >= 2) {
                    Vector2 sp(static_cast<float>(_arg_to_double(pos_args, 0, 0.0)),
                               static_cast<float>(_arg_to_double(pos_args, 1, 0.0)));
                    multi_move_items.push_back({ n, cls, sp });
                }
            }
            transforming_node = !multi_move_items.empty();
            active_handle = ResizeHandle::None;
            return;
        }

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

        // calcula el pivote global y tamano editable inicial segun sea Node2D o Interface
        if (Node2D* n2d = Object::cast_to<Node2D>(selected_node)) {
            start_global_pivot  = n2d->get_global_position();
            start_editable_size = n2d->get_editable_rect().size;
        } else {
            start_global_pivot  = start_pos + (has_size_prop ? start_size * 0.5f : Vector2::ZERO);
            start_editable_size = start_size;
        }

        drag_start_angle = std::atan2(p_world_mouse.y - start_global_pivot.y, p_world_mouse.x - start_global_pivot.x);
        transforming_node = true;
    }

    void _update_transform(const Vector2& p_world_mouse) {
        if (!transforming_node) return;

        auto& db = ClassDB::get_singleton();
        Vector2 delta = p_world_mouse - drag_start_world;
        float step = (guides_ptr && guides_ptr->base_grid_step > 0.0f) ? guides_ptr->base_grid_step : 8.0f;
        auto snap_val = [&](float v) { return snap_enabled ? std::round(v / step) * step : v; };

        // movimiento en grupo para multiseleccion
        if (!multi_move_items.empty()) {
            for (const MultiMoveItem& item : multi_move_items) {
                Vector2 move_delta = delta;
                if (Node2D* n2d = Object::cast_to<Node2D>(item.node)) {
                    if (const Spatial2D* parent_sp = Object::cast_to<Spatial2D>(n2d->get_parent())) {
                        Transform2D inv = parent_sp->get_global_transform().affine_inverse();
                        move_delta = inv.xform(drag_start_world + delta) - inv.xform(drag_start_world);
                    }
                }
                Vector2 next_pos(snap_val(item.start_pos.x + move_delta.x), snap_val(item.start_pos.y + move_delta.y));
                db.set_property(item.node, item.cls, "position", { std::to_string(next_pos.x), std::to_string(next_pos.y) });
            }
            queue_redraw();
            if (on_node_transformed_cb) on_node_transformed_cb(selected_node);
            return;
        }

        if (!selected_node || selected_node->is_editor_locked()) return;
        String cls = selected_node->get_class_name();

        // 1. redimensionado directo desde cualquiera de los 8 puntos de agarre (Interface)
        if (active_handle != ResizeHandle::None && has_size_prop) {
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
        } else if (active_handle != ResizeHandle::None && has_scale_prop) {
            // 2. escalado desde los 8 puntos de agarre para Node2D / Sprite2D
            Vector2 local_delta = delta;
            if (std::abs(start_rot) > 0.0001f) {
                float c = std::cos(-start_rot);
                float s = std::sin(-start_rot);
                local_delta = Vector2(delta.x * c - delta.y * s, delta.x * s + delta.y * c);
            }

            bool mod_left   = (active_handle == ResizeHandle::TopLeft || active_handle == ResizeHandle::Left || active_handle == ResizeHandle::BottomLeft);
            bool mod_right  = (active_handle == ResizeHandle::TopRight || active_handle == ResizeHandle::Right || active_handle == ResizeHandle::BottomRight);
            bool mod_top    = (active_handle == ResizeHandle::TopLeft || active_handle == ResizeHandle::Top || active_handle == ResizeHandle::TopRight);
            bool mod_bottom = (active_handle == ResizeHandle::BottomLeft || active_handle == ResizeHandle::Bottom || active_handle == ResizeHandle::BottomRight);

            float ref_w = std::max(16.0f, start_editable_size.x);
            float ref_h = std::max(16.0f, start_editable_size.y);
            Vector2 next_sc = start_scale;

            if (mod_right)  next_sc.x = std::max(0.05f, start_scale.x + (local_delta.x * 2.0f) / ref_w);
            if (mod_left)   next_sc.x = std::max(0.05f, start_scale.x - (local_delta.x * 2.0f) / ref_w);
            if (mod_bottom) next_sc.y = std::max(0.05f, start_scale.y + (local_delta.y * 2.0f) / ref_h);
            if (mod_top)    next_sc.y = std::max(0.05f, start_scale.y - (local_delta.y * 2.0f) / ref_h);

            db.set_property(selected_node, cls, "scale", { std::to_string(next_sc.x), std::to_string(next_sc.y) });
        } else if (tool_mode == Viewport2DDock::ToolMode::Select || tool_mode == Viewport2DDock::ToolMode::Move) {
            Vector2 move_delta = delta;
            if (Node2D* n2d = Object::cast_to<Node2D>(selected_node)) {
                if (const Spatial2D* parent_sp = Object::cast_to<Spatial2D>(n2d->get_parent())) {
                    Transform2D inv = parent_sp->get_global_transform().affine_inverse();
                    move_delta = inv.xform(drag_start_world + delta) - inv.xform(drag_start_world);
                }
            }
            Vector2 next_pos(snap_val(start_pos.x + move_delta.x), snap_val(start_pos.y + move_delta.y));
            db.set_property(selected_node, cls, "position", { std::to_string(next_pos.x), std::to_string(next_pos.y) });
        } else if (tool_mode == Viewport2DDock::ToolMode::Rotate && has_rot_prop) {
            float cur_angle = std::atan2(p_world_mouse.y - start_global_pivot.y, p_world_mouse.x - start_global_pivot.x);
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

    // registra un unico paso reversible en el historial al soltar el arrastre de transformacion
    void _commit_transform_undo() {
        auto& db = ClassDB::get_singleton();

        // caso 1: movimiento de multiples nodos en una sola accion del historial
        if (!multi_move_items.empty()) {
            struct UndoMoveEntry {
                Node* node;
                String cls;
                std::vector<String> old_pos;
                std::vector<String> new_pos;
            };
            std::vector<UndoMoveEntry> entries;
            for (const MultiMoveItem& item : multi_move_items) {
                std::vector<String> old_p = { std::to_string(item.start_pos.x), std::to_string(item.start_pos.y) };
                std::vector<String> new_p = db.get_property_args(item.node, item.cls, "position");
                if (!new_p.empty() && old_p != new_p) {
                    entries.push_back({ item.node, item.cls, std::move(old_p), std::move(new_p) });
                }
            }
            multi_move_items.clear();
            if (entries.empty()) return;

            if (undo_redo) {
                String action_name = "Mover " + std::to_string(entries.size()) + " nodos";
                undo_redo->commit_action(
                    action_name,
                    [this, entries]() {
                        auto& db_ref = ClassDB::get_singleton();
                        for (const auto& e : entries) db_ref.set_property(e.node, e.cls, "position", e.new_pos);
                        queue_redraw();
                        if (on_node_transformed_cb) on_node_transformed_cb(selected_node);
                        if (on_transform_committed_cb) on_transform_committed_cb();
                    },
                    [this, entries]() {
                        auto& db_ref = ClassDB::get_singleton();
                        for (const auto& e : entries) db_ref.set_property(e.node, e.cls, "position", e.old_pos);
                        queue_redraw();
                        if (on_node_transformed_cb) on_node_transformed_cb(selected_node);
                        if (on_transform_committed_cb) on_transform_committed_cb();
                    },
                    false
                );
            }
            if (on_transform_committed_cb) on_transform_committed_cb();
            return;
        }

        // caso 2: transformacion de un solo nodo
        if (!selected_node) return;
        Node* target = selected_node;
        String cls = target->get_class_name();

        std::vector<String> old_pos = { std::to_string(start_pos.x), std::to_string(start_pos.y) };
        std::vector<String> new_pos = db.get_property_args(target, cls, "position");

        std::vector<String> old_sz = { std::to_string(start_size.x), std::to_string(start_size.y) };
        std::vector<String> new_sz = has_size_prop ? db.get_property_args(target, cls, "size") : std::vector<String>{};

        std::vector<String> old_sc = { std::to_string(start_scale.x), std::to_string(start_scale.y) };
        std::vector<String> new_sc = has_scale_prop ? db.get_property_args(target, cls, "scale") : std::vector<String>{};

        std::vector<String> old_rot = { std::to_string(start_rot) };
        std::vector<String> new_rot = has_rot_prop ? db.get_property_args(target, cls, "rotation") : std::vector<String>{};

        bool pos_changed = !new_pos.empty() && (old_pos != new_pos);
        bool sz_changed  = has_size_prop    && !new_sz.empty()  && (old_sz  != new_sz);
        bool sc_changed  = has_scale_prop   && !new_sc.empty()  && (old_sc  != new_sc);
        bool rot_changed = has_rot_prop     && !new_rot.empty() && (old_rot != new_rot);
        if (!pos_changed && !sz_changed && !sc_changed && !rot_changed) return;

        if (undo_redo) {
            String action_name = "Transformar " + target->get_name();
            if (sz_changed)       action_name = "Redimensionar " + target->get_name();
            else if (rot_changed) action_name = "Rotar " + target->get_name();
            else if (sc_changed)  action_name = "Escalar " + target->get_name();
            else if (pos_changed) action_name = "Mover " + target->get_name();

            auto apply_state = [this, target, cls](
                const std::vector<String>& p_pos,
                const std::vector<String>& p_sz,
                const std::vector<String>& p_sc,
                const std::vector<String>& p_rot
            ) {
                auto& db_ref = ClassDB::get_singleton();
                if (!p_pos.empty()) db_ref.set_property(target, cls, "position", p_pos);
                if (!p_sz.empty())  db_ref.set_property(target, cls, "size",     p_sz);
                if (!p_sc.empty())  db_ref.set_property(target, cls, "scale",    p_sc);
                if (!p_rot.empty()) db_ref.set_property(target, cls, "rotation", p_rot);
                queue_redraw();
                if (on_node_transformed_cb) on_node_transformed_cb(target);
                if (on_transform_committed_cb) on_transform_committed_cb();
            };

            undo_redo->commit_action(
                action_name,
                [=]() { apply_state(new_pos, new_sz, new_sc, new_rot); },
                [=]() { apply_state(old_pos, old_sz, old_sc, old_rot); },
                false
            );
        }

        if (on_transform_committed_cb) on_transform_committed_cb();
    }

    virtual void _input(const Variant& p_event) override {
        (void)p_event;
        if (!is_visible_in_tree()) {
            transforming_node = false;
            box_selecting = false;
            active_handle = ResizeHandle::None;
            cursor_inside = false;
            return;
        }

        const Input::Event& ev = Input::get_current_event();
        Rect2 rect = get_global_rect();
        Vector2 mouse_pos = Input::get_mouse_position();
        cursor_inside = rect.has_point(mouse_pos);

        // actualiza coordenadas de mundo, caja de seleccion o transformacion activa
        if (ev.type == Input::EventType::MouseMotion) {
            if (cursor_inside) {
                cursor_world_pos = camera_ctrl.screen_to_world(mouse_pos, rect);
            }
            if (box_selecting) {
                box_end_world = camera_ctrl.screen_to_world(mouse_pos, rect);
                queue_redraw();
            } else if (transforming_node) {
                _update_transform(camera_ctrl.screen_to_world(mouse_pos, rect));
            }
            return;
        }

        // seleccion simple/multiple, caja de seleccion, agarres y fin de transformacion
        if (ev.type == Input::EventType::MouseButton && ev.mouse_button == MouseButton::Left) {
            if (ev.pressed) {
                if (!Input::is_input_handled() && cursor_inside &&
                    !camera_ctrl.is_panning() && !Input::is_key_pressed(Key::Space)) {
                    cursor_world_pos = camera_ctrl.screen_to_world(mouse_pos, rect);
                    grab_focus();

                    // prioriza los 8 puntos de agarre si hay un unico nodo seleccionado
                    ResizeHandle hit_handle = _hit_test_handle(cursor_world_pos);
                    if (hit_handle != ResizeHandle::None) {
                        _begin_transform(cursor_world_pos, hit_handle);
                    } else if (tool_mode == Viewport2DDock::ToolMode::Select) {
                        Node* hit = _pick_node_recursive(scene_root, cursor_world_pos);
                        bool ctrl = Input::is_ctrl_pressed();

                        if (hit) {
                            if (ctrl) {
                                auto it = std::find(selected_nodes.begin(), selected_nodes.end(), hit);
                                if (it != selected_nodes.end()) selected_nodes.erase(it);
                                else                            selected_nodes.push_back(hit);
                                _notify_selection();
                            } else {
                                if (!_is_node_selected(hit)) {
                                    selected_nodes = { hit };
                                    _notify_selection();
                                }
                                _begin_transform(cursor_world_pos, ResizeHandle::None);
                            }
                        } else {
                            // clic en vacio: inicia caja de seleccion (marquee)
                            box_selecting = true;
                            box_additive  = ctrl;
                            box_start_world = cursor_world_pos;
                            box_end_world   = cursor_world_pos;
                            if (!ctrl && !selected_nodes.empty()) {
                                selected_nodes.clear();
                                _notify_selection();
                            }
                            queue_redraw();
                        }
                    } else if (!selected_nodes.empty()) {
                        _begin_transform(cursor_world_pos, ResizeHandle::None);
                    }

                    Input::set_input_as_handled();
                }
            } else {
                if (box_selecting) {
                    box_selecting = false;
                    float x0 = std::min(box_start_world.x, box_end_world.x);
                    float y0 = std::min(box_start_world.y, box_end_world.y);
                    float w  = std::abs(box_end_world.x - box_start_world.x);
                    float h  = std::abs(box_end_world.y - box_start_world.y);

                    if (w > 2.0f || h > 2.0f) {
                        std::vector<Node*> found;
                        _collect_nodes_in_rect(scene_root, Rect2(x0, y0, w, h), found);
                        if (!box_additive) {
                            selected_nodes = std::move(found);
                        } else {
                            for (Node* n : found) {
                                if (!_is_node_selected(n)) selected_nodes.push_back(n);
                            }
                        }
                        _notify_selection();
                    }
                    queue_redraw();
                    Input::set_input_as_handled();
                } else if (transforming_node) {
                    _commit_transform_undo();
                    transforming_node = false;
                    active_handle = ResizeHandle::None;
                    queue_redraw();
                    Input::set_input_as_handled();
                }
            }
        }
    }

    virtual void _process(float p_delta) override {
        Interface::_process(p_delta);
        if (!is_visible_in_tree()) return;

        Rect2 rect = get_global_rect();
        if (camera_ctrl.process_input(rect, false, p_delta)) {
            if (cursor_inside) {
                cursor_world_pos = camera_ctrl.screen_to_world(Input::get_mouse_position(), rect);
            }
            queue_redraw();
        }
    }

    // recolecta nodos Spatial2D visibles respetando ramas ocultas para ordenarlos por z_index
    void _collect_spatials(Node* p_node, std::vector<Spatial2D*>& r_out) const {
        if (!p_node) return;
        if (Spatial2D* sp = Object::cast_to<Spatial2D>(p_node)) {
            if (!sp->is_visible()) return;
            r_out.push_back(sp);
        }
        for (size_t i = 0; i < p_node->get_child_count(); ++i) {
            _collect_spatials(p_node->get_child(i), r_out);
        }
    }

    // dibuja el marco de vista de una Camera2D en el editor (estilo godot)
    void _draw_camera_gizmo(const Camera2D* p_cam, RenderingGeometry* p_geometry, float p_inv_z) const {
        if (!p_cam || !p_geometry || !guides_ptr) return;

        Size2i win_sz = guides_ptr->game_window_size;
        Vector2 zoom  = p_cam->get_zoom();
        float view_w  = static_cast<float>(win_sz.width)  / zoom.x;
        float view_h  = static_cast<float>(win_sz.height) / zoom.y;

        Vector2 origin = p_cam->get_global_position() + p_cam->get_offset();
        Rect2 cam_rect = (p_cam->get_anchor_mode() == Camera2D::AnchorMode::DragCenter)
            ? Rect2(origin.x - view_w * 0.5f, origin.y - view_h * 0.5f, view_w, view_h)
            : Rect2(origin.x, origin.y, view_w, view_h);

        float rot = p_cam->get_global_rotation();
        bool pushed_rot = (std::abs(rot) > 0.0001f);
        if (pushed_rot) {
            p_geometry->push_rotation_around(origin, rot);
        }

        Color cam_col = p_cam->is_enabled()
            ? Color(0.86f, 0.42f, 0.92f, 0.85f)
            : Color(0.55f, 0.55f, 0.60f, 0.45f);
        p_geometry->draw_rect(cam_rect, cam_col, false, std::max(1.0f, 1.5f * p_inv_z));

        if (pushed_rot) {
            p_geometry->pop_transform();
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

                float inv_z = 1.0f / std::max(0.05f, camera_ctrl.get_zoom_scalar());
                float border_w = std::max(1.0f, 1.5f * inv_z);

                // pase 1: nodos 2D (Spatial2D / Sprite2D) ordenados por z_index + gizmos de Camera2D
                std::vector<Spatial2D*> spatials;
                _collect_spatials(scene_root, spatials);
                std::stable_sort(spatials.begin(), spatials.end(),
                    [](const Spatial2D* a, const Spatial2D* b) {
                        return a->get_z_index() < b->get_z_index();
                    });

                for (Spatial2D* sp : spatials) {
                    sp->_draw(p_geometry);
                    if (const Camera2D* cam = Object::cast_to<Camera2D>(sp)) {
                        _draw_camera_gizmo(cam, p_geometry, inv_z);
                    }
                }

                // pase 2: nodos Interface
                _draw_scene_recursive(scene_root, p_geometry);

                // contornos de seleccion para todos los nodos seleccionados (primario naranja, secundarios celeste)
                bool single_sel = (selected_nodes.size() == 1);
                for (Node* sel : selected_nodes) {
                    if (!sel) continue;
                    bool is_primary = (sel == selected_node);
                    Color outline = sel->is_editor_locked()
                        ? Color(0.95f, 0.25f, 0.25f, 0.95f)
                        : (is_primary ? Color(1.0f, 0.55f, 0.20f, 0.95f) : Color(0.35f, 0.72f, 1.0f, 0.90f));

                    if (Interface* sel_ui = Object::cast_to<Interface>(sel)) {
                        Rect2 sel_r   = sel_ui->get_global_rect();
                        float rot     = sel_ui->get_global_rotation();
                        Vector2 pivot = sel_ui->get_global_pivot();

                        bool pushed_rot = (std::abs(rot) > 0.0001f);
                        if (pushed_rot) p_geometry->push_rotation_around(pivot, rot);
                        p_geometry->draw_rect(sel_r, outline, false, border_w);
                        if (pushed_rot) p_geometry->pop_transform();

                        if (single_sel && transforming_node && tool_mode == Viewport2DDock::ToolMode::Rotate) {
                            p_geometry->draw_line(pivot, cursor_world_pos, Color(0.95f, 0.85f, 0.25f, 0.9f), border_w);
                            p_geometry->draw_circle(pivot, 3.5f * inv_z, Color(0.95f, 0.85f, 0.25f, 0.95f), true, 12);
                        }

                        if (single_sel && !sel->is_editor_locked()) {
                            auto handles = _get_handle_positions(sel_ui);
                            float outer_r = 4.6f * inv_z;
                            float inner_r = 3.0f * inv_z;
                            for (const Vector2& hp : handles) {
                                p_geometry->draw_circle(hp, outer_r, Color::white(), true, 14);
                                p_geometry->draw_circle(hp, inner_r, Color(0.92f, 0.20f, 0.20f, 1.0f), true, 14);
                            }
                        }
                    } else if (Spatial2D* sel_sp = Object::cast_to<Spatial2D>(sel)) {
                        Rect2 local_r  = sel_sp->get_editable_rect();
                        Transform2D xf = sel_sp->get_global_transform();
                        Vector2 pivot  = xf.get_origin();

                        Vector2 c0 = xf.xform(local_r.position);
                        Vector2 c1 = xf.xform(local_r.position + Vector2(local_r.size.x, 0.0f));
                        Vector2 c2 = xf.xform(local_r.position + local_r.size);
                        Vector2 c3 = xf.xform(local_r.position + Vector2(0.0f, local_r.size.y));
                        p_geometry->draw_line(c0, c1, outline, border_w);
                        p_geometry->draw_line(c1, c2, outline, border_w);
                        p_geometry->draw_line(c2, c3, outline, border_w);
                        p_geometry->draw_line(c3, c0, outline, border_w);

                        float cross = 6.0f * inv_z;
                        p_geometry->draw_line(pivot - Vector2(cross, 0.0f), pivot + Vector2(cross, 0.0f), Color(0.95f, 0.85f, 0.25f, 0.95f), border_w);
                        p_geometry->draw_line(pivot - Vector2(0.0f, cross), pivot + Vector2(0.0f, cross), Color(0.95f, 0.85f, 0.25f, 0.95f), border_w);

                        if (single_sel && transforming_node && tool_mode == Viewport2DDock::ToolMode::Rotate) {
                            p_geometry->draw_line(pivot, cursor_world_pos, Color(0.95f, 0.85f, 0.25f, 0.9f), border_w);
                        }

                        if (single_sel && !sel->is_editor_locked()) {
                            auto handles = _get_spatial_handle_positions(sel_sp);
                            float outer_r = 4.6f * inv_z;
                            float inner_r = 3.0f * inv_z;
                            for (const Vector2& hp : handles) {
                                p_geometry->draw_circle(hp, outer_r, Color::white(), true, 14);
                                p_geometry->draw_circle(hp, inner_r, Color(0.92f, 0.20f, 0.20f, 1.0f), true, 14);
                            }
                        }
                    }
                }

                // caja de seleccion (marquee) en espacio de mundo
                if (box_selecting) {
                    float bx = std::min(box_start_world.x, box_end_world.x);
                    float by = std::min(box_start_world.y, box_end_world.y);
                    float bw = std::abs(box_end_world.x - box_start_world.x);
                    float bh = std::abs(box_end_world.y - box_start_world.y);
                    Rect2 box_r(bx, by, bw, bh);
                    p_geometry->draw_rect(box_r, Color(0.24f, 0.58f, 0.96f, 0.18f), true);
                    p_geometry->draw_rect(box_r, Color(0.35f, 0.72f, 1.0f, 0.92f), false, border_w);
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
    bool box_selecting = false;
    bool box_additive = false;
    bool has_size_prop = false;
    bool has_scale_prop = false;
    bool has_rot_prop = false;
    Vector2 box_start_world = Vector2::ZERO;
    Vector2 box_end_world = Vector2::ZERO;
    Vector2 drag_start_world = Vector2::ZERO;
    Vector2 start_pos = Vector2::ZERO;
    Vector2 start_size = Vector2::ZERO;
    Vector2 start_scale = Vector2::ONE;
    Vector2 start_global_pivot = Vector2::ZERO;
    Vector2 start_editable_size = Vector2(32.0f, 32.0f);
    float start_rot = 0.0f;
    float drag_start_angle = 0.0f;
    std::vector<MultiMoveItem> multi_move_items;
};

void Viewport2DCanvas::_bind_methods() {}

/*ciclo de vida del dock*/

Viewport2DDock::Viewport2DDock(const String& p_title)
    : EditorDock(p_title, "") {
    set_clip_contents(true);
    set_process_input(true);
    clear_placeholder();
    _build_ui();
}

Viewport2DDock::~Viewport2DDock() {
    clear_all_scenes();
}

void Viewport2DDock::_build_ui() {
    if (!content_vbox) return;
    content_vbox->set_separation(4.0f);

    /*barra de pestanas de escenas activas*/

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

void Viewport2DDock::clear_all_scenes() {
    if (canvas) {
        canvas->scene_root = nullptr;
        canvas->selected_node = nullptr;
        canvas->selected_nodes.clear();
        canvas->undo_redo = nullptr;
    }

    if (on_active_scene_changed_cb) {
        on_active_scene_changed_cb(nullptr, nullptr, "", false);
    }

    for (SceneTab& tab : scene_tabs) {
        tab.undo_redo.reset();
        delete tab.root;
        tab.root = nullptr;
        tab.selected_node = nullptr;
        tab.selected_nodes.clear();
    }

    scene_tabs.clear();
    active_scene_index = -1;
    _rebuild_scene_tabs();
}

void Viewport2DDock::new_scene(const String& p_name) {
    SceneTab tab;
    tab.title = p_name.empty() ? "[vacio]" : p_name;
    tab.undo_redo = std::make_unique<EditorUndoRedo>();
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

    String abs_path = resolve_res_path(p_res_path);
    Ref<Scene> scene = Scene::load(abs_path);
    if (!scene.is_valid()) return false;

    Node* inst = scene->instantiate();
    if (!inst) return false;

    SceneTab tab;
    tab.res_path       = p_res_path;
    tab.title          = fs::path(p_res_path).filename().generic_string();
    tab.root           = inst;
    tab.selected_node  = inst;
    tab.selected_nodes = { inst };
    tab.undo_redo      = std::make_unique<EditorUndoRedo>();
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

    if (canvas && active_scene_index >= 0 && active_scene_index < static_cast<int>(scene_tabs.size())) {
        SceneTab& prev = scene_tabs[static_cast<size_t>(active_scene_index)];
        prev.camera_state   = canvas->camera_ctrl.save_state();
        prev.selected_node  = canvas->selected_node;
        prev.selected_nodes = canvas->selected_nodes;
    }

    active_scene_index = p_index;
    SceneTab& active_tab = scene_tabs[static_cast<size_t>(active_scene_index)];

    if (canvas) {
        canvas->scene_root     = active_tab.root;
        canvas->selected_node  = active_tab.selected_node;
        canvas->selected_nodes = active_tab.selected_nodes;
        canvas->undo_redo      = active_tab.undo_redo.get();
        canvas->camera_ctrl.restore_state(active_tab.camera_state);
        canvas->queue_redraw();
    }

    _rebuild_scene_tabs();
    if (on_active_scene_changed_cb) {
        on_active_scene_changed_cb(active_tab.root, active_tab.selected_node, active_tab.res_path, active_tab.dirty);
    }
}

void Viewport2DDock::close_scene(int p_index) {
    if (p_index < 0 || p_index >= static_cast<int>(scene_tabs.size())) return;

    const SceneTab& target = scene_tabs[static_cast<size_t>(p_index)];
    if (scene_tabs.size() == 1 && target.root == nullptr && target.res_path.empty()) {
        return;
    }

    Node* root_to_delete = target.root;
    bool closing_active  = (p_index == active_scene_index);

    if (closing_active && canvas) {
        canvas->scene_root = nullptr;
        canvas->selected_node = nullptr;
        canvas->selected_nodes.clear();
        canvas->undo_redo = nullptr;
    }
    if (closing_active && on_active_scene_changed_cb) {
        on_active_scene_changed_cb(nullptr, nullptr, "", false);
    }

    scene_tabs.erase(scene_tabs.begin() + p_index);
    delete root_to_delete;

    if (scene_tabs.empty()) {
        active_scene_index = -1;
        new_scene();
        return;
    }

    int next = std::min(p_index, static_cast<int>(scene_tabs.size()) - 1);
    active_scene_index = -1;
    select_scene(next);
}

void Viewport2DDock::sync_active_scene_state(Node* p_root, Node* p_selected, const String& p_res_path, bool p_dirty) {
    if (active_scene_index < 0 || active_scene_index >= static_cast<int>(scene_tabs.size())) return;

    SceneTab& tab = scene_tabs[static_cast<size_t>(active_scene_index)];
    String next_title = !p_res_path.empty()
        ? fs::path(p_res_path).filename().generic_string()
        : (p_root ? "[sin guardar]" : "[vacio]");

    bool tab_visual_changed = (tab.dirty != p_dirty || tab.res_path != p_res_path || tab.title != next_title);

    tab.root          = p_root;
    tab.selected_node = p_selected;
    if (tab.selected_nodes.empty() && p_selected) {
        tab.selected_nodes = { p_selected };
    } else if (!p_selected) {
        tab.selected_nodes.clear();
    }
    tab.res_path = p_res_path;
    tab.dirty    = p_dirty;
    tab.title    = next_title;

    if (canvas) {
        canvas->scene_root     = p_root;
        canvas->selected_node  = p_selected;
        canvas->selected_nodes = tab.selected_nodes;
        canvas->queue_redraw();
    }

    if (tab_visual_changed) {
        _rebuild_scene_tabs();
    }
}

EditorUndoRedo* Viewport2DDock::get_active_undo_redo() const {
    if (active_scene_index < 0 || active_scene_index >= static_cast<int>(scene_tabs.size())) {
        return nullptr;
    }
    return scene_tabs[static_cast<size_t>(active_scene_index)].undo_redo.get();
}

void Viewport2DDock::_rebuild_scene_tabs() {
    clear_container_children(scene_tabs_list_hbox);
    if (!scene_tabs_list_hbox) return;

    for (size_t i = 0; i < scene_tabs.size(); ++i) {
        const auto& tab = scene_tabs[i];
        bool is_active = (static_cast<int>(i) == active_scene_index);
        bool can_close = (scene_tabs.size() > 1) || (tab.root != nullptr) || !tab.res_path.empty();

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

        if (can_close) {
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
    if (active_scene_index >= 0 && active_scene_index < static_cast<int>(scene_tabs.size())) {
        scene_tabs[static_cast<size_t>(active_scene_index)].root = p_root;
    }
    if (canvas) {
        canvas->scene_root = p_root;
        canvas->queue_redraw();
    }
}

void Viewport2DDock::set_selected_node(Node* p_node) {
    std::vector<Node*> list;
    if (p_node) list.push_back(p_node);
    set_selected_nodes(list);
}

void Viewport2DDock::set_selected_nodes(const std::vector<Node*>& p_nodes) {
    Node* primary = p_nodes.empty() ? nullptr : p_nodes.back();
    if (active_scene_index >= 0 && active_scene_index < static_cast<int>(scene_tabs.size())) {
        scene_tabs[static_cast<size_t>(active_scene_index)].selected_node  = primary;
        scene_tabs[static_cast<size_t>(active_scene_index)].selected_nodes = p_nodes;
    }
    if (canvas) {
        canvas->selected_node  = primary;
        canvas->selected_nodes = p_nodes;
        canvas->queue_redraw();
    }
}

void Viewport2DDock::focus_selected_nodes() {
    if (!canvas || canvas->selected_nodes.empty()) return;

    Vector2 sum = Vector2::ZERO;
    int count = 0;
    for (Node* n : canvas->selected_nodes) {
        Rect2 aabb;
        if (Viewport2DCanvas::_get_node_world_aabb(n, aabb)) {
            sum = sum + (aabb.position + aabb.size * 0.5f);
            count++;
        }
    }
    if (count > 0) {
        auto state = canvas->camera_ctrl.save_state();
        state.position = sum * (1.0f / static_cast<float>(count));
        canvas->camera_ctrl.restore_state(state);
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

void Viewport2DDock::set_on_nodes_selected(std::function<void(const std::vector<Node*>&)> p_cb) {
    if (canvas) canvas->on_nodes_selected_cb = std::move(p_cb);
}

void Viewport2DDock::set_on_node_transformed(std::function<void(Node*)> p_cb) {
    if (canvas) canvas->on_node_transformed_cb = std::move(p_cb);
}

void Viewport2DDock::set_on_transform_committed(std::function<void()> p_cb) {
    if (canvas) canvas->on_transform_committed_cb = std::move(p_cb);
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

    int pct = static_cast<int>(std::round(canvas->camera_ctrl.get_zoom_scalar() * 100.0f));
    if (btn_zoom_reset && pct != last_zoom_pct) {
        last_zoom_pct = pct;
        btn_zoom_reset->set_text(std::to_string(pct) + "%");
    }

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

/*entrada, layout adaptable y procesamiento*/

void Viewport2DDock::_input(const Variant& p_event) {
    (void)p_event;
    if (!is_visible_in_tree()) return;

    const Input::Event& ev = Input::get_current_event();

    // atajos rapidos de herramientas 2D (Q/W/E/R) y enfocar seleccion (F) cuando no se escribe texto
    if (ev.type == Input::EventType::Key && ev.pressed && !Input::is_ctrl_pressed() && !Input::is_alt_pressed()) {
        Interface* focused = Interface::get_focused_node();
        bool typing = (focused && Object::cast_to<LineEdit>(focused) != nullptr);
        if (!typing && canvas && (canvas->has_focus() || canvas->cursor_inside)) {
            if (ev.key == Key::Q)      { set_tool_mode(ToolMode::Select); Input::set_input_as_handled(); return; }
            else if (ev.key == Key::W) { set_tool_mode(ToolMode::Move);   Input::set_input_as_handled(); return; }
            else if (ev.key == Key::E) { set_tool_mode(ToolMode::Rotate); Input::set_input_as_handled(); return; }
            else if (ev.key == Key::R) { set_tool_mode(ToolMode::Scale);  Input::set_input_as_handled(); return; }
            else if (ev.key == Key::F) { focus_selected_nodes();          Input::set_input_as_handled(); return; }
        }
    }

    // permite cerrar cualquier pestana de escena con el boton central del mouse
    if (scene_tabs_clip && scene_tabs_list_hbox &&
        ev.type == Input::EventType::MouseButton &&
        ev.mouse_button == MouseButton::Middle &&
        ev.pressed && !Input::is_input_handled()) {
        Vector2 mouse_pos = Input::get_mouse_position();
        if (scene_tabs_clip->get_global_rect().has_point(mouse_pos)) {
            size_t count = scene_tabs_list_hbox->get_child_count();
            for (size_t i = 0; i < count; ++i) {
                if (Interface* chip = Object::cast_to<Interface>(scene_tabs_list_hbox->get_child(i))) {
                    if (chip->get_global_rect().has_point(mouse_pos)) {
                        close_scene(static_cast<int>(i));
                        Input::set_input_as_handled();
                        return;
                    }
                }
            }
        }
    }
}

void Viewport2DDock::_update_responsive_layout() {
    if (!scene_tabs_clip || !scene_tabs_hbox || !toolbar_clip || !toolbar_hbox || !canvas) return;

    Vector2 sz = get_size();
    if (sz.x <= 1.0f || sz.y <= 1.0f || sz == last_layout_size) return;
    last_layout_size = sz;

    constexpr float PAD_X  = 16.0f;
    constexpr float TABS_H = 24.0f;
    constexpr float BAR_H  = 26.0f;

    float inner_w = std::floor(std::max(120.0f, sz.x - PAD_X));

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