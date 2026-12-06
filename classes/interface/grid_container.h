// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/container.h"

class GridContainer : public Container {
    CLASS_TYPE(GridContainer, Container);

public:
    GridContainer(const String& p_name = "GridContainer");
    virtual ~GridContainer() override = default;

    void set_columns(int p_columns);
    int get_columns() const { return columns; }

    void set_h_separation(float p_sep);
    float get_h_separation() const { return h_separation; }

    void set_v_separation(float p_sep);
    float get_v_separation() const { return v_separation; }

    virtual Vector2 get_minimum_size() const override;

protected:
    virtual void _sort_children() override;

private:
    int columns = 2;
    float h_separation = 4.0f;
    float v_separation = 4.0f;
};