// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include "classes/ref_counted.h"
#include "classes/resources/style_box.h"

class Panel : public Interface {
    CLASS_TYPE(Panel, Interface);

public:
    /*ciclo de vida*/
    Panel(const String& p_name = "Panel");
    virtual ~Panel() override = default;

    /*atajos sobre theme overrides*/
    void set_panel_style(const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_panel_style() const;

    /*layout y render*/
    virtual Vector2 get_minimum_size() const override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

protected:
    virtual void _on_theme_changed() override;

private:
    Ref<StyleBox> _resolve_panel_style() const;
};