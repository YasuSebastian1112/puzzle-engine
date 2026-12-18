// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/container.h"

class SplitContainer : public Container {
    CLASS_TYPE(SplitContainer, Container);

public:
    /*tipos y enums*/

    // Visibilidad e interaccion del divisor central
    enum class DraggerVisibility {
        Visible,
        Hidden,
        HiddenCollapsed
    };

    /*ciclo de vida*/
    SplitContainer(const String& p_name = "SplitContainer", bool p_vertical = false);
    virtual ~SplitContainer() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*propiedades*/
    void set_split_offset(float p_offset);
    float get_split_offset() const { return split_offset; }
    float get_clamped_split_offset() const;

    void set_vertical(bool p_vertical);
    bool is_vertical() const { return vertical; }

    void set_collapsed(bool p_collapsed);
    bool is_collapsed() const { return collapsed; }

    void set_dragger_visibility(DraggerVisibility p_vis);
    DraggerVisibility get_dragger_visibility() const { return dragger_visibility; }

    void set_dragger_thickness(float p_thickness);
    float get_dragger_thickness() const { return dragger_thickness; }

protected:
    virtual void _sort_children() override;

private:
    /*estado interno*/
    DraggerVisibility dragger_visibility = DraggerVisibility::Visible;
    float split_offset = 240.0f;
    float dragger_thickness = 10.0f;
    float drag_start_coord = 0.0f;
    float drag_start_offset = 0.0f;

    bool vertical = false;
    bool collapsed = false;
    bool dragging = false;
    bool hovering_dragger = false;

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