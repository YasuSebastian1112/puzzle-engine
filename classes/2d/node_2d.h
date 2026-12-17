// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/spatial_2d.h"
#include "core/mathematics/math_2d.h"
#include "core/mathematics/transform_2d.h"

class Node2D : public Spatial2D {
    CLASS_TYPE(Node2D, Spatial2D);

public:
    /*ciclo de vida*/
    Node2D(const String& p_node_name = "Node2D");
    virtual ~Node2D() override = default;

    virtual void _enter_tree() override;

    /*transformacion local*/
    void set_position(const Vector2& p_pos);
    Vector2 get_position() const { return position; }

    void set_rotation(float p_radians);
    float get_rotation() const { return rotation; }

    void set_rotation_degrees(float p_degrees);
    float get_rotation_degrees() const;

    void set_scale(const Vector2& p_scale);
    Vector2 get_scale() const { return scale; }

    void translate(const Vector2& p_offset);
    void rotate(float p_radians);

    /*transformacion global y espacios*/
    virtual Transform2D get_transform() const override;
    virtual Transform2D get_global_transform() const override;

    Vector2 get_global_position() const;
    void set_global_position(const Vector2& p_global_pos);

    float get_global_rotation() const;
    void set_global_rotation(float p_radians);

    Vector2 get_global_scale() const;

    Vector2 to_local(const Vector2& p_global_point) const;
    Vector2 to_global(const Vector2& p_local_point) const;
    void look_at(const Vector2& p_target);

private:
    /*estado interno*/
    void _update_transform() const;
    void _propagate_transform_changed();

    mutable Transform2D local_transform;
    mutable Transform2D global_transform;
    Vector2 position = Vector2(0.0f, 0.0f);
    Vector2 scale = Vector2(1.0f, 1.0f);
    float rotation = 0.0f;
    mutable bool transform_dirty = true;
    mutable bool global_transform_dirty = true;
};