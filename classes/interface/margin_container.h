// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/container.h"

class MarginContainer : public Container {
    CLASS_TYPE(MarginContainer, Container);

public:
    /*ciclo de vida*/
    MarginContainer(const String& p_name = "MarginContainer");
    virtual ~MarginContainer() override = default;

    /*margenes*/
    void set_margin_left(float p_val);
    float get_margin_left() const { return margin_left; }

    void set_margin_top(float p_val);
    float get_margin_top() const { return margin_top; }

    void set_margin_right(float p_val);
    float get_margin_right() const { return margin_right; }

    void set_margin_bottom(float p_val);
    float get_margin_bottom() const { return margin_bottom; }

    void set_margins(float p_all);
    void set_margins(float p_left, float p_top, float p_right, float p_bottom);

    /*layout*/
    virtual Vector2 get_minimum_size() const override;

protected:
    virtual void _sort_children() override;

private:
    /*estado interno*/
    float margin_left   = 0.0f;
    float margin_top    = 0.0f;
    float margin_right  = 0.0f;
    float margin_bottom = 0.0f;
};
