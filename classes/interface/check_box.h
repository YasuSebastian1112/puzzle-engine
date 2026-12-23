// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/button.h"
#include <functional>

class CheckBox : public Button {
    CLASS_TYPE(CheckBox, Button);

public:
    /*ciclo de vida*/
    CheckBox(const String& p_name = "CheckBox");
    virtual ~CheckBox() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*propiedades*/
    void set_button_pressed(bool p_pressed);
    bool is_button_pressed() const { return button_pressed; }

    void set_box_size(float p_size);
    float get_box_size() const { return box_size; }

    void set_separation(float p_sep);
    float get_separation() const { return separation; }

    void set_on_toggled(std::function<void(bool)> p_callback) { on_toggled_callback = std::move(p_callback); }

protected:
    // Alterna el estado al recibir una pulsacion valida desde Button::_input()
    virtual void _on_pressed() override;

private:
    /*estado interno*/
    std::function<void(bool)> on_toggled_callback;
    float box_size = 18.0f;
    float separation = 8.0f;
    bool button_pressed = false;
};