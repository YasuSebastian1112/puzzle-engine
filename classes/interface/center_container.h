// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/container.h"

class CenterContainer : public Container {
    CLASS_TYPE(CenterContainer, Container);

public:
    /*ciclo de vida*/
    CenterContainer(const String& p_name = "CenterContainer");
    virtual ~CenterContainer() override = default;

    /*layout*/
    virtual Vector2 get_minimum_size() const override;

protected:
    virtual void _sort_children() override;
};