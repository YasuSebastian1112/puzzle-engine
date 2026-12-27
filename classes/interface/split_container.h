// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/container.h"
#include <cstdint>

class SplitContainer : public Container {
    CLASS_TYPE(SplitContainer, Container);

public:
    /*tipos y enums*/

    // visibilidad e interaccion del divisor central
    enum class DraggerVisibility : uint8_t {
        Visible,
        Hidden,
        HiddenCollapsed
    };

    /*ciclo de vida*/
    SplitContainer(const String& p_name = "SplitContainer", bool p_vertical = false);
    virtual ~SplitContainer() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _input(const Variant& p_event) override;
    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*propiedades*/
    void set_split_offset(float p_offset);
    float get_split_offset() const { return split_offset; }
    float get_clamped_split_offset() const;

    void set_vertical(bool p_vertical);
    bool is_vertical() const { return (split_flags & FLAG_VERTICAL) != 0; }

    void set_collapsed(bool p_collapsed);
    bool is_collapsed() const { return (split_flags & FLAG_COLLAPSED) != 0; }

    void set_dragger_visibility(DraggerVisibility p_vis);
    DraggerVisibility get_dragger_visibility() const { return dragger_visibility; }

    void set_dragger_thickness(float p_thickness);
    float get_dragger_thickness() const { return dragger_thickness; }

protected:
    virtual void _sort_children() override;

private:
    /*banderas empaquetadas (1 byte)*/
    static constexpr uint8_t FLAG_VERTICAL     = 1u << 0;
    static constexpr uint8_t FLAG_COLLAPSED    = 1u << 1;
    static constexpr uint8_t FLAG_DRAGGING     = 1u << 2;
    static constexpr uint8_t FLAG_HOVERING     = 1u << 3;
    static constexpr uint8_t FLAG_PENDING_DRAG = 1u << 4;

    /*estado interno*/
    float split_offset = 240.0f;
    float cached_clamped_offset = 240.0f;
    float dragger_thickness = 10.0f;
    float drag_start_coord = 0.0f;
    float drag_start_offset = 0.0f;

    // limites cacheados al iniciar el arrastre y offset pendiente para aplicar 1 vez por frame
    float drag_min_first = 0.0f;
    float drag_min_second = 0.0f;
    float pending_drag_offset = 0.0f;

    DraggerVisibility dragger_visibility = DraggerVisibility::Visible;
    uint8_t split_flags = 0;

    void _get_split_children(Interface*& r_first, Interface*& r_second) const;
    Rect2 _get_dragger_rect(const Rect2& p_rect) const;
    float _get_clamped_offset(const Rect2& p_rect, Interface* p_first, Interface* p_second) const;
};

/*especializaciones horizontal y vertical*/

class HSplitContainer : public SplitContainer {
    CLASS_TYPE(HSplitContainer, SplitContainer);

public:
    HSplitContainer(const String& p_name = "HSplitContainer")
        : SplitContainer(p_name, false) {}
};

class VSplitContainer : public SplitContainer {
    CLASS_TYPE(VSplitContainer, SplitContainer);

public:
    VSplitContainer(const String& p_name = "VSplitContainer")
        : SplitContainer(p_name, true) {}
};