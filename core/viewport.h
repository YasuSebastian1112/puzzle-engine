// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/node.h"
#include "core/mathematics/math_2d.h"
#include "color.h"
#include <cstdint>

class RenderingDevice;
class Camera2D;

class Viewport : public Node {
    CLASS_TYPE(Viewport, Node);

public:
    /*tipos y enums*/

    // Estrategias de escalado logico sobre el area fisica
    enum class StretchMode : uint8_t {
        Disabled,
        CanvasItems,
        Viewport
    };

    // Comportamiento de la relacion de aspecto al redimensionar
    enum class StretchAspect : uint8_t {
        Ignore,
        Keep,
        KeepWidth,
        KeepHeight,
        Expand
    };

    // Modo de redondeo del factor de escala
    enum class StretchScaleMode : uint8_t {
        Fractional,
        Integer
    };

    /*ciclo de vida*/
    Viewport(const String& p_name = "Viewport");
    explicit Viewport(const Rect2& p_screen_rect, const String& p_name = "Viewport");
    virtual ~Viewport() override = default;

    /*configuracion de layout*/
    void set_screen_rect(const Rect2& p_rect);
    const Rect2& get_screen_rect() const { return m_screen_rect; }

    const Rect2& get_render_rect() const { return m_render_rect; }

    void set_base_size(const Size2i& p_size);
    Size2i get_base_size() const { return m_base_size; }

    void set_stretch_mode(StretchMode p_mode);
    StretchMode get_stretch_mode() const { return m_stretch_mode; }

    void set_stretch_aspect(StretchAspect p_aspect);
    StretchAspect get_stretch_aspect() const { return m_stretch_aspect; }

    void set_stretch_scale(float p_scale);
    float get_stretch_scale() const { return m_stretch_scale; }

    void set_stretch_scale_mode(StretchScaleMode p_mode);
    StretchScaleMode get_stretch_scale_mode() const { return m_stretch_scale_mode; }

    /*metricas y camara*/
    float get_width() const { return m_logical_size.x; }
    float get_height() const { return m_logical_size.y; }
    Vector2 get_logical_size() const { return m_logical_size; }
    Size2i get_size() const {
        return Size2i(static_cast<int>(m_logical_size.x), static_cast<int>(m_logical_size.y));
    }

    void set_current_camera(Camera2D* p_camera) { m_current_camera = p_camera; }
    Camera2D* get_current_camera() const        { return m_current_camera; }

    /*enlace y transformaciones*/
    void bind(RenderingDevice* p_device, int p_total_window_height);
    void unbind(RenderingDevice* p_device = nullptr);

    Vector2 to_local(const Vector2& p_screen_pos) const;
    Vector2 to_world_coordinates(const Vector2& p_local_pos) const;
    Vector2 to_local_coordinates(const Vector2& p_world_pos) const;

    bool contains_screen_point(const Vector2& p_screen_pos) const {
        return m_render_rect.has_point(p_screen_pos);
    }

private:
    /*estado interno*/
    void _recalculate_layout();

    Camera2D* m_current_camera = nullptr;
    Rect2 m_screen_rect;
    Rect2 m_render_rect;
    Size2i m_base_size = Size2i(0, 0);
    Vector2 m_logical_size = Vector2(0.0f, 0.0f);
    float m_stretch_scale = 1.0f;

    StretchMode m_stretch_mode = StretchMode::Disabled;
    StretchAspect m_stretch_aspect = StretchAspect::Keep;
    StretchScaleMode m_stretch_scale_mode = StretchScaleMode::Fractional;
};