// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/node.h"
#include "core/mathematics/math_2d.h"
#include "core/color.h"
#include <array>
#include <cstdint>
#include <vector>

class RenderingGeometry;

class Interface : public Node {
    CLASS_TYPE(Interface, Node);

public:
    /*tipos y enums*/

    // Preajustes de anclaje rapido respecto al contenedor padre
    enum class LayoutPreset : uint8_t {
        TopLeft,
        TopRight,
        BottomLeft,
        BottomRight,
        CenterLeft,
        CenterTop,
        CenterRight,
        CenterBottom,
        Center,
        FullRect
    };

    // Lados cardinales utilizados en anclajes y vecinos de foco
    enum class Side : uint8_t {
        Left   = 0,
        Top    = 1,
        Right  = 2,
        Bottom = 3
    };

    // Politica de recepcion de foco por teclado y mouse
    enum class FocusMode : uint8_t {
        None,
        Click,
        All
    };

    // Comportamiento de intercepcion de eventos de puntero
    enum class MouseFilter : uint8_t {
        Stop,
        Pass,
        Ignore
    };

    /*ciclo de vida*/
    Interface(const String& p_name = "Interface");
    virtual ~Interface() override;

    virtual void _enter_tree() override;
    virtual void _process(float p_delta) override;

    /*geometria y layout*/
    void set_position(const Vector2& p_pos);
    Vector2 get_position() const { return position; }

    void set_size(const Vector2& p_size);
    Vector2 get_size() const { return size; }

    void set_rotation(float p_radians);
    float get_rotation() const { return is_rotation_locked() ? 0.0f : rotation; }
    float get_global_rotation() const;

    // Bloquea la rotacion local (usado por contenedores para heredar solo la rotacion del padre)
    void set_rotation_locked(bool p_locked);
    bool is_rotation_locked() const { return (ui_flags & FLAG_ROTATION_LOCKED) != 0; }

    void set_scale(const Vector2& p_scale);
    Vector2 get_scale() const { return scale; }

    void set_pivot_offset(const Vector2& p_pivot);
    Vector2 get_pivot_offset() const { return pivot_offset; }

    Rect2 get_rect() const { return Rect2(position, size); }
    Rect2 get_global_rect() const;
    Vector2 get_global_pivot() const;
    Vector2 rotate_point_around_pivot(const Vector2& p_point, float p_radians) const;

    void set_anchor(Side p_side, float p_ratio);
    void set_anchors_preset(LayoutPreset p_preset);

    void set_custom_minimum_size(const Vector2& p_size);
    Vector2 get_custom_minimum_size() const { return custom_minimum_size; }
    virtual Vector2 get_minimum_size() const { return custom_minimum_size; }

    /*visibilidad y render*/
    void set_visible(bool p_visible);
    bool is_visible() const { return (ui_flags & FLAG_VISIBLE) != 0; }
    bool is_visible_in_tree() const;

    void set_top_level(bool p_top_level);
    bool is_top_level() const { return (ui_flags & FLAG_TOP_LEVEL) != 0; }

    void set_modulate(const Color& p_color);
    Color get_modulate() const { return modulate; }
    Color get_global_modulate() const;

    // Indica si el control recorta visual e interactivamente a sus hijos dentro de su rectangulo
    virtual bool clips_children() const { return false; }

    virtual void _draw(RenderingGeometry* p_geometry) { (void)p_geometry; }
    virtual void _draw_overlay(RenderingGeometry* p_geometry) { (void)p_geometry; }
    virtual bool has_overlay() const { return false; }
    virtual bool has_overlay_point(const Vector2& p_point) const { (void)p_point; return false; }
    virtual void propagate_draw(RenderingGeometry* p_geometry);

    void queue_redraw();
    static bool has_redraw_pending() { return s_redraw_pending; }
    static bool consume_redraw_pending();

    /*foco e interaccion*/
    void set_focus_mode(FocusMode p_mode) { focus_mode = p_mode; }
    FocusMode get_focus_mode() const { return focus_mode; }
    bool has_focus() const { return (ui_flags & FLAG_FOCUSED) != 0; }
    void grab_focus();
    void release_focus();
    static Interface* get_focused_node() { return current_focused; }

    void set_focus_neighbor(Side p_side, Interface* p_neighbor);
    Interface* get_focus_neighbor(Side p_side) const;
    void set_focus_next(Interface* p_next) { focus_next = p_next; }
    Interface* get_focus_next() const { return focus_next; }
    void set_focus_previous(Interface* p_prev) { focus_previous = p_prev; }
    Interface* get_focus_previous() const { return focus_previous; }
    virtual bool _consumes_focus_navigation(Side p_side) const { (void)p_side; return false; }

    void set_shortcut_context(Node* p_node) { shortcut_context = p_node; }
    Node* get_shortcut_context() const { return shortcut_context; }
    bool is_shortcut_in_context() const;

    void set_mouse_filter(MouseFilter p_filter) { mouse_filter = p_filter; }
    MouseFilter get_mouse_filter() const { return mouse_filter; }
    bool is_mouse_hovered() const { return (ui_flags & FLAG_MOUSE_HOVERED) != 0; }

    virtual bool has_point(const Vector2& p_point) const;

protected:
    /*utilidades protegidas de layout y render*/
    void _invalidate_global_rect();
    void _invalidate_global_rotation();

    // Pase recursivo interno sobrescribible por contenedores con recorte o renderizado especial
    virtual void _propagate_draw_internal(
        RenderingGeometry* p_geometry,
        std::vector<Interface*>& r_overlays,
        bool p_bypass_top_level
    );

    // Despacha el pase de dibujo hacia un hijo Interface respetando encapsulamiento protegido
    static void _propagate_child_draw(
        Interface* p_child,
        RenderingGeometry* p_geometry,
        std::vector<Interface*>& r_overlays,
        bool p_bypass_top_level = false
    );

private:
    /*banderas empaquetadas (1 byte en total)*/
    static constexpr uint8_t FLAG_VISIBLE           = 1u << 0;
    static constexpr uint8_t FLAG_TOP_LEVEL         = 1u << 1;
    static constexpr uint8_t FLAG_REDRAW_REQUESTED  = 1u << 2;
    static constexpr uint8_t FLAG_MOUSE_HOVERED     = 1u << 3;
    static constexpr uint8_t FLAG_FOCUSED           = 1u << 4;
    static constexpr uint8_t FLAG_GLOBAL_RECT_DIRTY = 1u << 5;
    static constexpr uint8_t FLAG_ROTATION_LOCKED   = 1u << 6;
    static constexpr uint8_t FLAG_GLOBAL_ROT_DIRTY  = 1u << 7;

    /*estado interno*/
    std::array<Interface*, 4> focus_neighbors = { nullptr, nullptr, nullptr, nullptr };
    Interface* focus_next = nullptr;
    Interface* focus_previous = nullptr;
    Node* shortcut_context = nullptr;

    mutable Rect2 cached_global_rect;
    Color modulate = Color(1.0f, 1.0f, 1.0f, 1.0f);
    Vector2 position = Vector2(0.0f, 0.0f);
    Vector2 size = Vector2(40.0f, 40.0f);
    Vector2 scale = Vector2(1.0f, 1.0f);
    Vector2 pivot_offset = Vector2(0.0f, 0.0f);
    Vector2 custom_minimum_size = Vector2(0.0f, 0.0f);

    float rotation = 0.0f;
    mutable float cached_global_rotation = 0.0f;
    float anchor_left   = 0.0f;
    float anchor_top    = 0.0f;
    float anchor_right  = 0.0f;
    float anchor_bottom = 0.0f;

    FocusMode focus_mode = FocusMode::None;
    MouseFilter mouse_filter = MouseFilter::Stop;
    mutable uint8_t ui_flags = FLAG_VISIBLE | FLAG_REDRAW_REQUESTED | FLAG_GLOBAL_RECT_DIRTY | FLAG_GLOBAL_ROT_DIRTY;

    static Interface* current_hovered;
    static Interface* current_focused;
    static bool s_redraw_pending;
    static bool s_hover_dirty;
    static Vector2 s_last_mouse_pos;

    static Interface* _pick_top_overlay(Interface* p_node, const Vector2& p_point);
    static Interface* _pick_top_hovered(Interface* p_node, const Vector2& p_point, bool p_skip_top_level = true);
    static void _collect_focusable_nodes(Interface* p_node, std::vector<Interface*>& r_list);
    static Interface* _find_auto_neighbor(Interface* p_root, Interface* p_current, int p_step);
    static void _handle_focus_navigation(Interface* p_root);
    static bool _is_descendant_of(const Node* p_node, const Node* p_ancestor);
};