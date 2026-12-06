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

Spatial2D::Spatial2D(const String& node_name)
    : Node(node_name), visible(true), z_index(0), modulate(1.0f, 1.0f, 1.0f, 1.0f) {
}

void Spatial2D::set_visible(bool p_visible) {
    if (visible != p_visible) {
        visible = p_visible;
        emit_signal("visibility_changed");
    }
}

bool Spatial2D::is_visible_in_tree() const {
    if (!visible) return false;
    const Spatial2D* parent_spatial = Object::cast_to<Spatial2D>(get_parent());
    if (parent_spatial) {
        return parent_spatial->is_visible_in_tree();
    }
    return true;
}

Color Spatial2D::get_global_modulate() const {
    const Spatial2D* parent_spatial = Object::cast_to<Spatial2D>(get_parent());
    if (parent_spatial) {
        return parent_spatial->get_global_modulate() * modulate;
    }
    return modulate;
}

Transform2D Spatial2D::get_global_transform() const {
    Transform2D local = get_transform();

    const Spatial2D* parent_spatial = Object::cast_to<Spatial2D>(get_parent());
    if (parent_spatial) {
        // Multiplicación afín 2D directa: mucho más rápida que glm::mat4
        return parent_spatial->get_global_transform() * local;
    }

    return local;
}

void Spatial2D::propagate_draw(RenderingGeometry* p_geometry) {
    if (!is_visible_in_tree() || !p_geometry) return;

    _draw(p_geometry);

    _draw(p_geometry);
    emit_signal("draw");

    for (size_t i = 0; i < get_child_count(); ++i) {
        Node* child = get_child(i);
        Spatial2D* child_spatial = Object::cast_to<Spatial2D>(child);
        
        if (child_spatial) {
            child_spatial->propagate_draw(p_geometry);
        } else {
            // Si es un Node simple, busca si tiene hijos Spatial2D más abajo
            for (size_t j = 0; j < child->get_child_count(); ++j) {
                Spatial2D* sub_spatial = Object::cast_to<Spatial2D>(child->get_child(j));
                if (sub_spatial) {
                    sub_spatial->propagate_draw(p_geometry);
                }
            }
        }
    }
}

bool Spatial2D::has_point(const Vector2& p_global_point) const {
    if (!is_visible_in_tree()) return false;

    // Convierte el punto del mouse al espacio local del Spatial2D (soporta rotación y escala)
    Vector2 local_point = get_global_transform().affine_inverse().xform(p_global_point);
    return get_editable_rect().has_point(local_point);
}

void Spatial2D::_process(float p_delta) {
    (void)p_delta;

    if (!mouse_pickable || !is_visible_in_tree()) {
        if (mouse_hovered) {
            mouse_hovered = false;
            emit_signal("mouse_exited");
        }
        return;
    }

    bool now_hovered = has_point(Input::get_mouse_position());
    if (now_hovered && !mouse_hovered) {
        mouse_hovered = true;
        emit_signal("mouse_entered");
    } else if (!now_hovered && mouse_hovered) {
        mouse_hovered = false;
        emit_signal("mouse_exited");
    }
}

// -----------------------------------------------------------------------------
// (ClassDB)
// -----------------------------------------------------------------------------

void Spatial2D::_bind_methods() {
    ClassDB::add_property("visible",        &Spatial2D::set_visible,        &Spatial2D::is_visible);
    ClassDB::add_property("z_index",        &Spatial2D::set_z_index,        &Spatial2D::get_z_index);
    ClassDB::add_property("modulate",       &Spatial2D::set_modulate,       &Spatial2D::get_modulate);
    ClassDB::add_property("mouse_pickable", &Spatial2D::set_mouse_pickable, &Spatial2D::is_mouse_pickable);

    ClassDB::add_signal<Spatial2D>("visibility_changed");
    ClassDB::add_signal<Spatial2D>("draw");
    ClassDB::add_signal<Spatial2D>("mouse_entered");
    ClassDB::add_signal<Spatial2D>("mouse_exited");
}