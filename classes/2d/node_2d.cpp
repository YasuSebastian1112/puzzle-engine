// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/2d/node_2d.h"
#include "core/mathematics/math_functions.h"
#include "core/class_db.h"

/*ciclo de vida*/

Node2D::Node2D(const String& p_node_name)
    : Spatial2D(p_node_name) {
}

void Node2D::_enter_tree() {
    n2d_flags |= FLAG_GLOBAL_DIRTY;
    _propagate_transform_changed();
}

/*transformacion local*/

void Node2D::set_position(const Vector2& p_pos) {
    if (position != p_pos) {
        position = p_pos;
        n2d_flags |= (FLAG_LOCAL_DIRTY | FLAG_GLOBAL_DIRTY);
        _propagate_transform_changed();
        queue_redraw();
    }
}

void Node2D::set_rotation(float p_radians) {
    if (rotation != p_radians) {
        rotation = p_radians;
        n2d_flags |= (FLAG_LOCAL_DIRTY | FLAG_GLOBAL_DIRTY);
        _propagate_transform_changed();
        queue_redraw();
    }
}

void Node2D::set_rotation_degrees(float p_degrees) {
    set_rotation(static_cast<float>(p_degrees * MathDefs::DEG_TO_RAD));
}

float Node2D::get_rotation_degrees() const {
    return static_cast<float>(rotation * MathDefs::RAD_TO_DEG);
}

void Node2D::set_scale(const Vector2& p_scale) {
    if (scale != p_scale) {
        scale = p_scale;
        n2d_flags |= (FLAG_LOCAL_DIRTY | FLAG_GLOBAL_DIRTY);
        _propagate_transform_changed();
        queue_redraw();
    }
}

void Node2D::translate(const Vector2& p_offset) {
    set_position(position + p_offset);
}

void Node2D::rotate(float p_radians) {
    set_rotation(rotation + p_radians);
}

/*cache de matrices*/

void Node2D::_update_transform() const {
    local_transform.set_rotation_and_scale(rotation, scale);
    local_transform.set_origin(position);
    n2d_flags &= static_cast<uint8_t>(~FLAG_LOCAL_DIRTY);
}

void Node2D::_propagate_transform_changed() {
    // Invalida unicamente la cache global de los descendientes sin recalcular sus matrices locales
    for (size_t i = 0; i < get_child_count(); ++i) {
        Node2D* child_node = Object::cast_to<Node2D>(get_child(i));
        if (child_node && !(child_node->n2d_flags & FLAG_GLOBAL_DIRTY)) {
            child_node->n2d_flags |= FLAG_GLOBAL_DIRTY;
            child_node->_propagate_transform_changed();
        }
    }
}

Transform2D Node2D::get_transform() const {
    if (n2d_flags & FLAG_LOCAL_DIRTY) {
        _update_transform();
    }
    return local_transform;
}

Transform2D Node2D::get_global_transform() const {
    // Recalcula la composicion afin global solo cuando el nodo o un ancestro fue modificado
    if (n2d_flags & FLAG_GLOBAL_DIRTY) {
        Transform2D local = get_transform();
        const Spatial2D* parent_spatial = Object::cast_to<Spatial2D>(get_parent());
        global_transform = parent_spatial ? (parent_spatial->get_global_transform() * local) : local;
        n2d_flags &= static_cast<uint8_t>(~FLAG_GLOBAL_DIRTY);
    }
    return global_transform;
}

/*transformacion global y espacios*/

Vector2 Node2D::get_global_position() const {
    return get_global_transform().get_origin();
}

void Node2D::set_global_position(const Vector2& p_global_pos) {
    const Spatial2D* parent_spatial = Object::cast_to<Spatial2D>(get_parent());
    if (parent_spatial) {
        // Proyecta la posicion global al espacio local mediante la inversa afin del padre
        set_position(parent_spatial->get_global_transform().affine_inverse().xform(p_global_pos));
    } else {
        set_position(p_global_pos);
    }
}

float Node2D::get_global_rotation() const {
    return get_global_transform().get_rotation();
}

void Node2D::set_global_rotation(float p_radians) {
    const Spatial2D* parent_spatial = Object::cast_to<Spatial2D>(get_parent());
    if (parent_spatial) {
        set_rotation(p_radians - parent_spatial->get_global_transform().get_rotation());
    } else {
        set_rotation(p_radians);
    }
}

Vector2 Node2D::get_global_scale() const {
    return get_global_transform().get_scale();
}

Vector2 Node2D::to_local(const Vector2& p_global_point) const {
    return get_global_transform().affine_inverse().xform(p_global_point);
}

Vector2 Node2D::to_global(const Vector2& p_local_point) const {
    return get_global_transform().xform(p_local_point);
}

void Node2D::look_at(const Vector2& p_target) {
    Vector2 diff = p_target - get_global_position();
    set_global_rotation(static_cast<float>(Math::atan2(diff.y, diff.x)));
}

/*registro de clase*/

void Node2D::_bind_methods() {
    ClassDB::add_property_group<Node2D>("Transform");
    ClassDB::add_property("position",         &Node2D::set_position,         &Node2D::get_position);
    ClassDB::add_property("rotation",         &Node2D::set_rotation,         &Node2D::get_rotation);
    ClassDB::add_property("rotation_degrees", &Node2D::set_rotation_degrees, &Node2D::get_rotation_degrees, PropertyHint::None, "", PropertyUsage::Editor);
    ClassDB::add_property("scale",            &Node2D::set_scale,            &Node2D::get_scale);

    ClassDB::add_property_subgroup<Node2D>("Global");
    ClassDB::add_property("global_position",  &Node2D::set_global_position,  &Node2D::get_global_position,  PropertyHint::None, "", PropertyUsage::Editor);
    ClassDB::add_property("global_rotation",  &Node2D::set_global_rotation,  &Node2D::get_global_rotation,  PropertyHint::None, "", PropertyUsage::Editor);
}