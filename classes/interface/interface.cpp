// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/interface.h"
#include "core/class_db.h"
#include "globals/input/input.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cmath>

/*estado estatico*/

Interface* Interface::current_hovered = nullptr;
Interface* Interface::current_focused = nullptr;
bool Interface::s_redraw_pending = true;
bool Interface::s_hover_dirty = true;
Vector2 Interface::s_last_mouse_pos = Vector2(-1.0f, -1.0f);

/*ciclo de vida*/

Interface::Interface(const String& p_name)
    : Node(p_name) {
}

Interface::~Interface() {
    if (current_hovered == this) current_hovered = nullptr;
    if (current_focused == this) current_focused = nullptr;
    s_hover_dirty = true;
    s_redraw_pending = true;
}

void Interface::_enter_tree() {
    _invalidate_global_rect();
    _invalidate_global_rotation();
}

/*geometria y layout*/

void Interface::_invalidate_global_rect() {
    s_hover_dirty = true;
    if (ui_flags & FLAG_GLOBAL_RECT_DIRTY) return;
    ui_flags |= FLAG_GLOBAL_RECT_DIRTY;

    // Propaga la invalidacion hacia los hijos Interface para refrescar sus anclajes
    for (size_t i = 0; i < get_child_count(); ++i) {
        if (Interface* child_ui = Object::cast_to<Interface>(get_child(i))) {
            child_ui->_invalidate_global_rect();
        }
    }
}

void Interface::_invalidate_global_rotation() {
    if (ui_flags & FLAG_GLOBAL_ROT_DIRTY) return;
    ui_flags |= FLAG_GLOBAL_ROT_DIRTY;

    // Propaga el cambio de rotacion a toda la subjerarquia de hijos
    for (size_t i = 0; i < get_child_count(); ++i) {
        if (Interface* child_ui = Object::cast_to<Interface>(get_child(i))) {
            child_ui->_invalidate_global_rotation();
        }
    }
}

void Interface::set_position(const Vector2& p_pos) {
    if (position != p_pos) {
        position = p_pos;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Interface::set_size(const Vector2& p_size) {
    if (size != p_size) {
        size = p_size;
        _invalidate_global_rect();
        queue_redraw();
        emit_signal("resized");
    }
}

void Interface::set_rotation(float p_radians) {
    // Ignora rotaciones locales cuando el control esta bloqueado por un contenedor
    if (is_rotation_locked()) return;

    if (rotation != p_radians) {
        rotation = p_radians;
        _invalidate_global_rotation();
        queue_redraw();
    }
}

void Interface::set_rotation_locked(bool p_locked) {
    if (is_rotation_locked() == p_locked) return;

    if (p_locked) {
        ui_flags |= FLAG_ROTATION_LOCKED;
        rotation = 0.0f;
    } else {
        ui_flags &= static_cast<uint8_t>(~FLAG_ROTATION_LOCKED);
    }

    _invalidate_global_rotation();
    queue_redraw();
}

float Interface::get_global_rotation() const {
    if (!(ui_flags & FLAG_GLOBAL_ROT_DIRTY)) {
        return cached_global_rotation;
    }

    float local_rot = is_rotation_locked() ? 0.0f : rotation;
    const Interface* parent_ui = Object::cast_to<Interface>(get_parent());
    cached_global_rotation = (parent_ui && !is_top_level())
        ? (parent_ui->get_global_rotation() + local_rot)
        : local_rot;

    ui_flags &= static_cast<uint8_t>(~FLAG_GLOBAL_ROT_DIRTY);
    return cached_global_rotation;
}

void Interface::set_scale(const Vector2& p_scale) {
    if (scale != p_scale) {
        scale = p_scale;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Interface::set_pivot_offset(const Vector2& p_pivot) {
    if (pivot_offset != p_pivot) {
        pivot_offset = p_pivot;
        queue_redraw();
    }
}

void Interface::set_custom_minimum_size(const Vector2& p_size) {
    if (custom_minimum_size != p_size) {
        custom_minimum_size = p_size;
        _invalidate_global_rect();
        queue_redraw();
    }
}

Rect2 Interface::get_global_rect() const {
    if (!(ui_flags & FLAG_GLOBAL_RECT_DIRTY)) {
        return cached_global_rect;
    }

    Vector2 min_sz = get_minimum_size();
    Vector2 final_size(
        std::max(size.x, min_sz.x) * scale.x,
        std::max(size.y, min_sz.y) * scale.y
    );

    const Interface* parent_ui = Object::cast_to<Interface>(get_parent());
    if (!parent_ui || is_top_level()) {
        cached_global_rect = Rect2(position, final_size);
        ui_flags &= static_cast<uint8_t>(~FLAG_GLOBAL_RECT_DIRTY);
        return cached_global_rect;
    }

    Rect2 parent_rect = parent_ui->get_global_rect();
    Vector2 global_pos = parent_rect.position;

    // Resuelve eje horizontal: estiramiento entre anclas o posicionamiento relativo
    if (anchor_right > anchor_left) {
        global_pos.x += parent_rect.size.x * anchor_left + position.x;
        final_size.x = parent_rect.size.x * (anchor_right - anchor_left) - (position.x * 2.0f);
        if (final_size.x < min_sz.x) final_size.x = min_sz.x;
    } else {
        global_pos.x += (parent_rect.size.x - final_size.x) * anchor_left + position.x;
    }

    // Resuelve eje vertical: estiramiento entre anclas o posicionamiento relativo
    if (anchor_bottom > anchor_top) {
        global_pos.y += parent_rect.size.y * anchor_top + position.y;
        final_size.y = parent_rect.size.y * (anchor_bottom - anchor_top) - (position.y * 2.0f);
        if (final_size.y < min_sz.y) final_size.y = min_sz.y;
    } else {
        global_pos.y += (parent_rect.size.y - final_size.y) * anchor_top + position.y;
    }

    cached_global_rect = Rect2(global_pos, final_size);
    ui_flags &= static_cast<uint8_t>(~FLAG_GLOBAL_RECT_DIRTY);
    return cached_global_rect;
}

Vector2 Interface::get_global_pivot() const {
    Rect2 r = get_global_rect();
    // Si pivot_offset es (0,0) rota sobre el centro del control (coherente con el gizmo del editor)
    if (pivot_offset.x == 0.0f && pivot_offset.y == 0.0f) {
        return r.position + r.size * 0.5f;
    }
    return r.position + pivot_offset;
}

Vector2 Interface::rotate_point_around_pivot(const Vector2& p_point, float p_radians) const {
    if (std::abs(p_radians) <= 0.0001f) return p_point;
    Vector2 pivot = get_global_pivot();
    Vector2 d = p_point - pivot;
    float c = std::cos(p_radians);
    float s = std::sin(p_radians);
    return Vector2(pivot.x + d.x * c - d.y * s, pivot.y + d.x * s + d.y * c);
}

void Interface::set_anchor(Side p_side, float p_ratio) {
    float r = std::clamp(p_ratio, 0.0f, 1.0f);
    switch (p_side) {
        case Side::Left:   anchor_left = r;   break;
        case Side::Top:    anchor_top = r;    break;
        case Side::Right:  anchor_right = r;  break;
        case Side::Bottom: anchor_bottom = r; break;
    }
    _invalidate_global_rect();
    queue_redraw();
}

void Interface::set_anchors_preset(LayoutPreset p_preset) {
    switch (p_preset) {
        case LayoutPreset::TopLeft:
            anchor_left = 0.0f; anchor_top = 0.0f; anchor_right = 0.0f; anchor_bottom = 0.0f; break;
        case LayoutPreset::TopRight:
            anchor_left = 1.0f; anchor_top = 0.0f; anchor_right = 1.0f; anchor_bottom = 0.0f; break;
        case LayoutPreset::BottomLeft:
            anchor_left = 0.0f; anchor_top = 1.0f; anchor_right = 0.0f; anchor_bottom = 1.0f; break;
        case LayoutPreset::BottomRight:
            anchor_left = 1.0f; anchor_top = 1.0f; anchor_right = 1.0f; anchor_bottom = 1.0f; break;
        case LayoutPreset::CenterLeft:
            anchor_left = 0.0f; anchor_top = 0.5f; anchor_right = 0.0f; anchor_bottom = 0.5f; break;
        case LayoutPreset::CenterTop:
            anchor_left = 0.5f; anchor_top = 0.0f; anchor_right = 0.5f; anchor_bottom = 0.0f; break;
        case LayoutPreset::CenterRight:
            anchor_left = 1.0f; anchor_top = 0.5f; anchor_right = 1.0f; anchor_bottom = 0.5f; break;
        case LayoutPreset::CenterBottom:
            anchor_left = 0.5f; anchor_top = 1.0f; anchor_right = 0.5f; anchor_bottom = 1.0f; break;
        case LayoutPreset::Center:
            anchor_left = 0.5f; anchor_top = 0.5f; anchor_right = 0.5f; anchor_bottom = 0.5f; break;
        case LayoutPreset::FullRect:
            anchor_left = 0.0f; anchor_top = 0.0f; anchor_right = 1.0f; anchor_bottom = 1.0f; break;
    }
    _invalidate_global_rect();
    queue_redraw();
}

/*visibilidad y render*/

void Interface::set_visible(bool p_visible) {
    if (is_visible() != p_visible) {
        if (p_visible) ui_flags |= FLAG_VISIBLE;
        else           ui_flags &= static_cast<uint8_t>(~FLAG_VISIBLE);

        if (!p_visible && has_focus()) {
            release_focus();
        }
        s_hover_dirty = true;
        queue_redraw();
        emit_signal("visibility_changed");
    }
}

bool Interface::is_visible_in_tree() const {
    if (!is_visible()) return false;
    const Interface* parent_ui = Object::cast_to<Interface>(get_parent());
    return parent_ui ? parent_ui->is_visible_in_tree() : true;
}

void Interface::set_top_level(bool p_top_level) {
    if (is_top_level() != p_top_level) {
        if (p_top_level) ui_flags |= FLAG_TOP_LEVEL;
        else             ui_flags &= static_cast<uint8_t>(~FLAG_TOP_LEVEL);
        _invalidate_global_rect();
        _invalidate_global_rotation();
        s_hover_dirty = true;
        queue_redraw();
    }
}

void Interface::set_modulate(const Color& p_color) {
    if (modulate != p_color) {
        modulate = p_color;
        queue_redraw();
    }
}

Color Interface::get_global_modulate() const {
    const Interface* parent_ui = Object::cast_to<Interface>(get_parent());
    return parent_ui ? (parent_ui->get_global_modulate() * modulate) : modulate;
}

void Interface::queue_redraw() {
    ui_flags |= FLAG_REDRAW_REQUESTED;
    s_redraw_pending = true;
}

bool Interface::consume_redraw_pending() {
    bool pending = s_redraw_pending;
    s_redraw_pending = false;
    return pending;
}

void Interface::_propagate_child_draw(
    Interface* p_child,
    RenderingGeometry* p_geometry,
    std::vector<Interface*>& r_overlays,
    bool p_bypass_top_level
) {
    if (p_child) {
        p_child->_propagate_draw_internal(p_geometry, r_overlays, p_bypass_top_level);
    }
}

void Interface::_propagate_draw_internal(RenderingGeometry* p_geometry, std::vector<Interface*>& r_overlays, bool p_bypass_top_level) {
    // Corta la rama completa si este nodo esta oculto sin recorrer hacia la raiz
    if (!is_visible() || !p_geometry) return;

    // Difiere los nodos top_level para dibujarlos encima de todo el arbol principal
    if (is_top_level() && !p_bypass_top_level) {
        r_overlays.push_back(this);
        return;
    }

    // Aplica la rotacion local del nodo a toda su geometria y a la de sus hijos
    float local_rot = get_rotation();
    bool pushed_rot = (std::abs(local_rot) > 0.0001f);
    if (pushed_rot) {
        p_geometry->push_rotation_around(get_global_pivot(), local_rot);
    }

    _draw(p_geometry);
    ui_flags &= static_cast<uint8_t>(~FLAG_REDRAW_REQUESTED);
    emit_signal("draw");

    if (has_overlay()) {
        r_overlays.push_back(this);
    }

    for (size_t i = 0; i < get_child_count(); ++i) {
        if (Interface* child_ui = Object::cast_to<Interface>(get_child(i))) {
            child_ui->_propagate_draw_internal(p_geometry, r_overlays, false);
        }
    }

    if (pushed_rot) {
        p_geometry->pop_transform();
    }
}

void Interface::propagate_draw(RenderingGeometry* p_geometry) {
    if (!is_visible() || !p_geometry) return;

    std::vector<Interface*> overlays;
    _propagate_draw_internal(p_geometry, overlays, true);

    // Dibuja los menus flotantes y overlays al final del pase para garantizar Z-Order superior
    for (Interface* ov : overlays) {
        if (!ov || !ov->is_visible_in_tree()) continue;

        if (ov->is_top_level()) {
            std::vector<Interface*> nested_overlays;
            ov->_propagate_draw_internal(p_geometry, nested_overlays, true);
            for (Interface* nested : nested_overlays) {
                if (nested && nested->has_overlay()) {
                    nested->_draw_overlay(p_geometry);
                }
            }
        } else if (ov->has_overlay()) {
            ov->_draw_overlay(p_geometry);
        }
    }
}

/*foco e interaccion*/

void Interface::grab_focus() {
    if (focus_mode == FocusMode::None || has_focus() || !is_visible_in_tree()) return;

    // Libera el foco del control activo anterior antes de transferirlo
    if (current_focused && current_focused != this) {
        current_focused->release_focus();
    }

    ui_flags |= FLAG_FOCUSED;
    current_focused = this;
    queue_redraw();
    emit_signal("focus_entered");
}

void Interface::release_focus() {
    if (!has_focus()) return;
    ui_flags &= static_cast<uint8_t>(~FLAG_FOCUSED);
    if (current_focused == this) {
        current_focused = nullptr;
    }
    queue_redraw();
    emit_signal("focus_exited");
}

void Interface::set_focus_neighbor(Side p_side, Interface* p_neighbor) {
    focus_neighbors[static_cast<size_t>(p_side)] = p_neighbor;
}

Interface* Interface::get_focus_neighbor(Side p_side) const {
    return focus_neighbors[static_cast<size_t>(p_side)];
}

bool Interface::_is_descendant_of(const Node* p_node, const Node* p_ancestor) {
    const Node* curr = p_node;
    while (curr) {
        if (curr == p_ancestor) return true;
        curr = curr->get_parent();
    }
    return false;
}

bool Interface::is_shortcut_in_context() const {
    if (!shortcut_context) return true;
    if (!current_focused) return false;
    return _is_descendant_of(current_focused, shortcut_context);
}

bool Interface::has_point(const Vector2& p_point) const {
    float rot = get_global_rotation();
    if (std::abs(rot) <= 0.0001f) {
        return get_global_rect().has_point(p_point);
    }
    // Transforma el punto al espacio local sin rotacion para hit-testing preciso
    Vector2 local_pt = rotate_point_around_pivot(p_point, -rot);
    return get_global_rect().has_point(local_pt);
}

Interface* Interface::_pick_top_overlay(Interface* p_node, const Vector2& p_point) {
    if (!p_node || !p_node->is_visible()) return nullptr;

    const size_t count = p_node->get_child_count();
    for (size_t i = count; i > 0; --i) {
        Interface* child_ui = Object::cast_to<Interface>(p_node->get_child(i - 1));
        if (!child_ui) continue;

        if (Interface* hit = _pick_top_overlay(child_ui, p_point)) {
            return hit;
        }
    }

    if (p_node->is_top_level()) {
        if (Interface* hit = _pick_top_hovered(p_node, p_point, false)) {
            return hit;
        }
    }

    if (p_node->has_overlay() && p_node->has_overlay_point(p_point)) {
        return p_node;
    }

    return nullptr;
}

Interface* Interface::_pick_top_hovered(Interface* p_node, const Vector2& p_point, bool p_skip_top_level) {
    if (!p_node || !p_node->is_visible()) return nullptr;
    if (p_skip_top_level && p_node->is_top_level()) return nullptr;

    // Ignora los hijos si el contenedor recorta su contenido y el puntero esta fuera de su area
    if (p_node->clips_children() && !p_node->has_point(p_point)) {
        return nullptr;
    }

    // Recorrido inverso de hijos para priorizar elementos dibujados encima en Z-Order
    const size_t count = p_node->get_child_count();
    for (size_t i = count; i > 0; --i) {
        Interface* child_ui = Object::cast_to<Interface>(p_node->get_child(i - 1));
        if (!child_ui) continue;

        if (Interface* hit = _pick_top_hovered(child_ui, p_point, p_skip_top_level)) {
            return hit;
        }
    }

    if (p_node->mouse_filter != MouseFilter::Ignore && p_node->has_point(p_point)) {
        return p_node;
    }

    return nullptr;
}

void Interface::_handle_focus_navigation(Interface* p_root) {
    if (!current_focused || !current_focused->is_visible_in_tree()) return;

    Interface* next_target = nullptr;
    int auto_step = 0;

    // Evalua acciones direccionales respetando controles que consumen la tecla
    if (Input::is_action_just_pressed("ui_left")) {
        if (current_focused->_consumes_focus_navigation(Side::Left)) return;
        next_target = current_focused->get_focus_neighbor(Side::Left);
        auto_step = -1;
    } else if (Input::is_action_just_pressed("ui_right")) {
        if (current_focused->_consumes_focus_navigation(Side::Right)) return;
        next_target = current_focused->get_focus_neighbor(Side::Right);
        auto_step = 1;
    } else if (Input::is_action_just_pressed("ui_up")) {
        if (current_focused->_consumes_focus_navigation(Side::Top)) return;
        next_target = current_focused->get_focus_neighbor(Side::Top);
        auto_step = -1;
    } else if (Input::is_action_just_pressed("ui_down")) {
        if (current_focused->_consumes_focus_navigation(Side::Bottom)) return;
        next_target = current_focused->get_focus_neighbor(Side::Bottom);
        auto_step = 1;
    } else if (Input::is_action_just_pressed("ui_focus_prev")) {
        next_target = current_focused->get_focus_previous();
        auto_step = -1;
    } else if (Input::is_action_just_pressed("ui_focus_next")) {
        next_target = current_focused->get_focus_next();
        auto_step = 1;
    }

    // Resuelve el vecino automaticamente por orden de arbol si no hay vecino explicito
    if (!next_target && auto_step != 0) {
        next_target = _find_auto_neighbor(p_root, current_focused, auto_step);
    }

    if (next_target && next_target->is_visible_in_tree() && next_target->get_focus_mode() == FocusMode::All) {
        next_target->grab_focus();
    }
}

Interface* Interface::_find_auto_neighbor(Interface* p_root, Interface* p_current, int p_step) {
    if (!p_root || !p_current || p_step == 0) return nullptr;

    std::vector<Interface*> focusables;
    focusables.reserve(32);
    _collect_focusable_nodes(p_root, focusables);

    const size_t count = focusables.size();
    if (count <= 1) return nullptr;

    for (size_t i = 0; i < count; ++i) {
        if (focusables[i] == p_current) {
            size_t next_idx = (i + count + static_cast<size_t>(p_step > 0 ? 1 : -1)) % count;
            return focusables[next_idx];
        }
    }

    return nullptr;
}

void Interface::_collect_focusable_nodes(Interface* p_node, std::vector<Interface*>& r_list) {
    if (!p_node || !p_node->is_visible()) return;

    if (p_node->get_focus_mode() == FocusMode::All) {
        r_list.push_back(p_node);
    }

    const size_t count = p_node->get_child_count();
    for (size_t i = 0; i < count; ++i) {
        if (Interface* child_ui = Object::cast_to<Interface>(p_node->get_child(i))) {
            _collect_focusable_nodes(child_ui, r_list);
        }
    }
}

void Interface::_process(float p_delta) {
    (void)p_delta;

    // El nodo Interface raiz resuelve hover solo cuando el mouse se mueve o cambia el layout
    if (!Object::cast_to<Interface>(get_parent())) {
        Vector2 mouse_pos = Input::get_mouse_position();
        if (s_hover_dirty || mouse_pos != s_last_mouse_pos) {
            s_last_mouse_pos = mouse_pos;
            s_hover_dirty = false;

            current_hovered = _pick_top_overlay(this, mouse_pos);
            if (!current_hovered) {
                current_hovered = _pick_top_hovered(this, mouse_pos, true);
            }
        }
        _handle_focus_navigation(this);
    }

    bool was_hovered = is_mouse_hovered();
    if (!is_visible_in_tree()) {
        if (was_hovered) {
            ui_flags &= static_cast<uint8_t>(~FLAG_MOUSE_HOVERED);
            queue_redraw();
            emit_signal("mouse_exited");
        }
        return;
    }

    bool now_hovered = (current_hovered == this);
    if (now_hovered && !was_hovered) {
        ui_flags |= FLAG_MOUSE_HOVERED;
        queue_redraw();
        emit_signal("mouse_entered");
    } else if (!now_hovered && was_hovered) {
        ui_flags &= static_cast<uint8_t>(~FLAG_MOUSE_HOVERED);
        queue_redraw();
        emit_signal("mouse_exited");
    }
}

/*registro de clase*/

void Interface::_bind_methods() {
    ClassDB::add_property_group<Interface>("Layout");
    ClassDB::add_property("custom_minimum_size", &Interface::set_custom_minimum_size, &Interface::get_custom_minimum_size);

    ClassDB::add_property_subgroup<Interface>("Transform");
    ClassDB::add_property("position",            &Interface::set_position,            &Interface::get_position);
    ClassDB::add_property("size",                &Interface::set_size,                &Interface::get_size);
    ClassDB::add_property("scale",               &Interface::set_scale,               &Interface::get_scale);
    ClassDB::add_property("rotation",            &Interface::set_rotation,            &Interface::get_rotation);
    ClassDB::add_property("rotation_locked",     &Interface::set_rotation_locked,     &Interface::is_rotation_locked);
    ClassDB::add_property("pivot_offset",        &Interface::set_pivot_offset,        &Interface::get_pivot_offset);

    ClassDB::add_property_group<Interface>("Visibility");
    ClassDB::add_property("visible",             &Interface::set_visible,             &Interface::is_visible);
    ClassDB::add_property("modulate",            &Interface::set_modulate,            &Interface::get_modulate);
    ClassDB::add_property("top_level",           &Interface::set_top_level,           &Interface::is_top_level);

    ClassDB::add_property_group<Interface>("Focus");
    ClassDB::add_property("focus_mode",          &Interface::set_focus_mode,          &Interface::get_focus_mode,   PropertyHint::Enum, "FocusMode");

    ClassDB::add_property_group<Interface>("Mouse");
    ClassDB::add_property("mouse_filter",        &Interface::set_mouse_filter,        &Interface::get_mouse_filter, PropertyHint::Enum, "MouseFilter");

    ClassDB::bind_method("grab_focus",    &Interface::grab_focus,    "Focus");
    ClassDB::bind_method("release_focus", &Interface::release_focus, "Focus");
    ClassDB::bind_method("queue_redraw",  &Interface::queue_redraw,  "Rendering");

    ClassDB::bind_enum_constant<Interface>("FocusMode", "None",  FocusMode::None);
    ClassDB::bind_enum_constant<Interface>("FocusMode", "Click", FocusMode::Click);
    ClassDB::bind_enum_constant<Interface>("FocusMode", "All",   FocusMode::All);

    ClassDB::bind_enum_constant<Interface>("MouseFilter", "Stop",   MouseFilter::Stop);
    ClassDB::bind_enum_constant<Interface>("MouseFilter", "Pass",   MouseFilter::Pass);
    ClassDB::bind_enum_constant<Interface>("MouseFilter", "Ignore", MouseFilter::Ignore);

    ClassDB::add_signal<Interface>("resized",            {}, "Layout");
    ClassDB::add_signal<Interface>("visibility_changed", {}, "Visibility");
    ClassDB::add_signal<Interface>("mouse_entered",      {}, "Mouse");
    ClassDB::add_signal<Interface>("mouse_exited",       {}, "Mouse");
    ClassDB::add_signal<Interface>("focus_entered",      {}, "Focus");
    ClassDB::add_signal<Interface>("focus_exited",       {}, "Focus");
    ClassDB::add_signal<Interface>("draw",               {}, "Rendering");
}