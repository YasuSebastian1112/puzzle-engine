// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/node.h"
#include "core/color.h"
#include <cstdint>

class RenderingGeometry;

class Spatial2D : public Node {
    CLASS_TYPE(Spatial2D, Node);

public:
    /*ciclo de vida*/
    Spatial2D(const String& p_node_name = "Spatial2D");
    virtual ~Spatial2D() override = default;

    virtual void _process(float p_delta) override;

    /*visibilidad y render*/
    bool is_visible() const { return (spatial_flags & FLAG_VISIBLE) != 0; }
    void set_visible(bool p_visible);
    bool is_visible_in_tree() const;

    int get_z_index() const { return static_cast<int>(z_index); }
    void set_z_index(int p_z);

    Color get_modulate() const { return modulate; }
    void set_modulate(const Color& p_color);
    Color get_global_modulate() const;

    virtual void _draw(RenderingGeometry* p_geometry) { (void)p_geometry; }
    void propagate_draw(RenderingGeometry* p_geometry);
    void queue_redraw() { spatial_flags |= FLAG_REDRAW_REQUESTED; }
    bool is_redraw_requested() const { return (spatial_flags & FLAG_REDRAW_REQUESTED) != 0; }

    /*interaccion y zona editable*/
    void set_editable_rect(const Rect2& p_rect) { editable_rect = p_rect; }
    virtual Rect2 get_editable_rect() const { return editable_rect; }

    void set_mouse_pickable(bool p_enabled);
    bool is_mouse_pickable() const { return (spatial_flags & FLAG_MOUSE_PICKABLE) != 0; }
    bool is_mouse_hovered() const  { return (spatial_flags & FLAG_MOUSE_HOVERED) != 0; }

    virtual bool has_point(const Vector2& p_global_point) const;

    /*transformada*/
    virtual Transform2D get_transform() const = 0;
    virtual Transform2D get_global_transform() const;

protected:
    /*banderas empaquetadas (1 byte)*/
    static constexpr uint8_t FLAG_VISIBLE          = 1u << 0;
    static constexpr uint8_t FLAG_REDRAW_REQUESTED = 1u << 1;
    static constexpr uint8_t FLAG_MOUSE_PICKABLE   = 1u << 2;
    static constexpr uint8_t FLAG_MOUSE_HOVERED    = 1u << 3;

    /*estado interno*/
    Rect2 editable_rect = Rect2(-16.0f, -16.0f, 32.0f, 32.0f);
    Color modulate = Color(1.0f, 1.0f, 1.0f, 1.0f);
    int16_t z_index = 0;
    uint8_t spatial_flags = FLAG_VISIBLE | FLAG_REDRAW_REQUESTED | FLAG_MOUSE_PICKABLE;

private:
    void _propagate_draw_recursive(Node* p_node, RenderingGeometry* p_geometry);
};