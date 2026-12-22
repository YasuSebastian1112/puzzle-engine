// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/spatial_2d.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "core/class_db.h"
#include "globals/input/input.h"
#include <algorithm>

/*ciclo de vida*/

Spatial2D::Spatial2D(const String& p_node_name)
    : Node(p_node_name) {
}

void Spatial2D::_process(float p_delta) {
    (void)p_delta;

    bool was_hovered = is_mouse_hovered();

    // Descarta deteccion de hover cuando el nodo no es interactivo o esta oculto
    if (!is_mouse_pickable() || !is_visible_in_tree()) {
        if (was_hovered) {
            spatial_flags &= static_cast<uint8_t>(~FLAG_MOUSE_HOVERED);
            emit_signal("mouse_exited");
        }
        return;
    }

    bool now_hovered = has_point(Input::get_mouse_position());

    // Emite senales solo en transiciones de entrada o salida del cursor
    if (now_hovered && !was_hovered) {
        spatial_flags |= FLAG_MOUSE_HOVERED;
        emit_signal("mouse_entered");
    } else if (!now_hovered && was_hovered) {
        spatial_flags &= static_cast<uint8_t>(~FLAG_MOUSE_HOVERED);
        emit_signal("mouse_exited");
    }
}

/*visibilidad y render*/

void Spatial2D::set_visible(bool p_visible) {
    if (is_visible() != p_visible) {
        if (p_visible) spatial_flags |= FLAG_VISIBLE;
        else           spatial_flags &= static_cast<uint8_t>(~FLAG_VISIBLE);
        queue_redraw();
        emit_signal("visibility_changed");
    }
}

bool Spatial2D::is_visible_in_tree() const {
    if (!is_visible()) return false;

    const Spatial2D* parent_spatial = Object::cast_to<Spatial2D>(get_parent());
    return parent_spatial ? parent_spatial->is_visible_in_tree() : true;
}

void Spatial2D::set_z_index(int p_z) {
    int16_t clamped = static_cast<int16_t>(std::clamp(p_z, -32768, 32767));
    if (z_index != clamped) {
        z_index = clamped;
        queue_redraw();
    }
}

void Spatial2D::set_modulate(const Color& p_color) {
    if (modulate != p_color) {
        modulate = p_color;
        queue_redraw();
    }
}

void Spatial2D::set_mouse_pickable(bool p_enabled) {
    if (is_mouse_pickable() != p_enabled) {
        if (p_enabled) spatial_flags |= FLAG_MOUSE_PICKABLE;
        else           spatial_flags &= static_cast<uint8_t>(~FLAG_MOUSE_PICKABLE);
    }
}

Color Spatial2D::get_global_modulate() const {
    const Spatial2D* parent_spatial = Object::cast_to<Spatial2D>(get_parent());
    return parent_spatial ? (parent_spatial->get_global_modulate() * modulate) : modulate;
}

void Spatial2D::_propagate_draw_recursive(Node* p_node, RenderingGeometry* p_geometry) {
    for (size_t i = 0; i < p_node->get_child_count(); ++i) {
        Node* child = p_node->get_child(i);
        if (!child) continue;

        if (Spatial2D* child_spatial = Object::cast_to<Spatial2D>(child)) {
            child_spatial->propagate_draw(p_geometry);
        } else {
            _propagate_draw_recursive(child, p_geometry);
        }
    }
}

void Spatial2D::propagate_draw(RenderingGeometry* p_geometry) {
    // Corta la rama completa si este nodo esta oculto sin re-escalar hacia la raiz
    if (!is_visible() || !p_geometry) return;

    _draw(p_geometry);
    spatial_flags &= static_cast<uint8_t>(~FLAG_REDRAW_REQUESTED);
    emit_signal("draw");

    _propagate_draw_recursive(this, p_geometry);
}

/*interaccion y transformada*/

Transform2D Spatial2D::get_global_transform() const {
    Transform2D local = get_transform();
    const Spatial2D* parent_spatial = Object::cast_to<Spatial2D>(get_parent());
    return parent_spatial ? (parent_spatial->get_global_transform() * local) : local;
}

bool Spatial2D::has_point(const Vector2& p_global_point) const {
    if (!is_visible_in_tree()) return false;

    // Proyecta el punto global al espacio local aplicando la inversa afin de la transformada
    Vector2 local_point = get_global_transform().affine_inverse().xform(p_global_point);
    return get_editable_rect().has_point(local_point);
}

/*registro de clase*/

void Spatial2D::_bind_methods() {
    ClassDB::add_property_group<Spatial2D>("Visibility");
    ClassDB::add_property("visible",        &Spatial2D::set_visible,        &Spatial2D::is_visible);
    ClassDB::add_property("modulate",       &Spatial2D::set_modulate,       &Spatial2D::get_modulate);

    ClassDB::add_property_group<Spatial2D>("Ordering");
    ClassDB::add_property("z_index",        &Spatial2D::set_z_index,        &Spatial2D::get_z_index);

    ClassDB::add_property_group<Spatial2D>("Input");
    ClassDB::add_property("mouse_pickable", &Spatial2D::set_mouse_pickable, &Spatial2D::is_mouse_pickable);

    ClassDB::bind_method("queue_redraw", &Spatial2D::queue_redraw, "Rendering");

    ClassDB::add_signal<Spatial2D>("visibility_changed", {}, "Visibility");
    ClassDB::add_signal<Spatial2D>("draw",               {}, "Rendering");
    ClassDB::add_signal<Spatial2D>("mouse_entered",      {}, "Input");
    ClassDB::add_signal<Spatial2D>("mouse_exited",       {}, "Input");
}