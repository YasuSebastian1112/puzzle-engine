// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/container.h"
#include <cstdint>

class BoxContainer : public Container {
    CLASS_TYPE(BoxContainer, Container);

public:
    /*tipos y enums*/

    // Alineacion del bloque de hijos a lo largo del eje principal
    enum class AlignmentMode : uint8_t {
        Begin,
        Center,
        End
    };

    /*ciclo de vida*/
    BoxContainer(const String& p_name = "BoxContainer", bool p_vertical = false);
    virtual ~BoxContainer() override = default;

    /*propiedades*/
    void set_vertical(bool p_vertical);
    bool is_vertical() const { return vertical; }

    void set_separation(float p_separation);
    float get_separation() const { return separation; }

    void set_alignment(AlignmentMode p_alignment);
    AlignmentMode get_alignment() const { return alignment; }

    /*layout*/
    virtual Vector2 get_minimum_size() const override;

protected:
    virtual void _sort_children() override;

private:
    /*estado interno*/
    float separation = 4.0f;
    AlignmentMode alignment = AlignmentMode::Begin;
    bool vertical = false;
};

class VBoxContainer : public BoxContainer {
    CLASS_TYPE(VBoxContainer, BoxContainer);

public:
    /*ciclo de vida*/
    VBoxContainer(const String& p_name = "VBoxContainer")
        : BoxContainer(p_name, true) {}
    virtual ~VBoxContainer() override = default;
};

class HBoxContainer : public BoxContainer {
    CLASS_TYPE(HBoxContainer, BoxContainer);

public:
    /*ciclo de vida*/
    HBoxContainer(const String& p_name = "HBoxContainer")
        : BoxContainer(p_name, false) {}
    virtual ~HBoxContainer() override = default;
};