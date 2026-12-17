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

/*ciclo de vida*/

Spatial2D::Spatial2D(const String& p_node_name)
    : Node(p_node_name) {
}

void Spatial2D::_process(float p_delta) {
    (void)p_delta;

    // Descarta deteccion de hover cuando el nodo no es interactivo o esta oculto
    if (!mouse_pickable || !is_visible_in_tree()) {
        if (mouse_hovered) {
            mouse_hovered = false;
            emit_signal("mouse_exited");
        }
        return;
    }

    bool now_hovered = has_point(Input::get_mouse_position());

    // Emite senales solo en transiciones de entrada o salida del cursor
    if (now_hovered && !mouse_hovered) {
        mouse_hovered = true;
        emit_signal("mouse_entered");
    } else if (!now_hovered && mouse_hovered) {
        mouse_hovered = false;
        emit_signal("mouse_exited");
    }
}

/*visibilidad y render*/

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

void Spatial2D::_propagate_draw_recursive(Node* p_node, RenderingGeometry* p_geometry) {
    for (size_t i = 0; i < p_node->get_child_count(); ++i) {
        Node* child = p_node->get_child(i);
        if (!child) continue;

        Spatial2D* child_spatial = Object::cast_to<Spatial2D>(child);
        if (child_spatial) {
            child_spatial->propagate_draw(p_geometry);
        } else {
            _propagate_draw_recursive(child, p_geometry);
        }
    }
}

void Spatial2D::propagate_draw(RenderingGeometry* p_geometry) {
    // Corta la rama completa si este nodo esta oculto sin re-escalar hacia la raiz
    if (!visible || !p_geometry) return;

    _draw(p_geometry);
    redraw_requested = false;
    emit_signal("draw");

    _propagate_draw_recursive(this, p_geometry);
}

/*interaccion y transformada*/

Transform2D Spatial2D::get_global_transform() const {
    Transform2D local = get_transform();

    const Spatial2D* parent_spatial = Object::cast_to<Spatial2D>(get_parent());
    if (parent_spatial) {
        return parent_spatial->get_global_transform() * local;
    }

    return local;
}

bool Spatial2D::has_point(const Vector2& p_global_point) const {
    if (!is_visible_in_tree()) return false;

    // Proyecta el punto global al espacio local aplicando la inversa afin de la transformada
    Vector2 local_point = get_global_transform().affine_inverse().xform(p_global_point);
    return get_editable_rect().has_point(local_point);
}

/*registro de clase*/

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