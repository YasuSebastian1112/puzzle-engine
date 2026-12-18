// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/button.h"
#include <functional>

class ColorPickerButton : public Button {
    CLASS_TYPE(ColorPickerButton, Button);

public:
    /*ciclo de vida*/
    ColorPickerButton(const String& p_name = "ColorPickerButton");
    virtual ~ColorPickerButton() override = default;

    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*propiedades*/
    void set_pick_color(const Color& p_color);
    Color get_pick_color() const { return color; }

    void set_edit_alpha(bool p_edit);
    bool is_editing_alpha() const { return edit_alpha; }

    bool is_popup_open() const { return popup_open; }
    void set_on_color_changed(std::function<void(Color)> p_cb) { on_color_changed_cb = std::move(p_cb); }

private:
    /*estado interno*/
    enum class DragTarget {
        None,
        SV,
        Hue,
        Alpha
    };

    Color color = Color::white();
    std::function<void(Color)> on_color_changed_cb;

    float hue = 0.0f;
    float sat = 0.0f;
    float val = 1.0f;

    DragTarget drag_target = DragTarget::None;
    bool edit_alpha = true;
    bool popup_open = false;

    void _sync_hsv_from_color();
    void _apply_hsv_to_color();
    String _format_hex() const;

    Rect2 _get_popup_rect(const Rect2& p_btn_rect) const;
    Rect2 _get_sv_rect(const Rect2& p_popup) const;
    Rect2 _get_hue_rect(const Rect2& p_popup) const;
    Rect2 _get_alpha_rect(const Rect2& p_popup) const;
};