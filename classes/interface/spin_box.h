// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include "classes/resources/font_resource.h"
#include <cstdint>
#include <functional>

class SpinBox : public Interface {
    CLASS_TYPE(SpinBox, Interface);

public:
    /*ciclo de vida*/
    SpinBox(const String& p_name = "SpinBox");
    virtual ~SpinBox() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;
    virtual bool _consumes_focus_navigation(Side p_side) const override;

    /*propiedades*/
    void set_value(double p_value);
    double get_value() const { return value; }

    void set_min(double p_min);
    double get_min() const { return min_value; }

    void set_max(double p_max);
    double get_max() const { return max_value; }

    void set_step(double p_step);
    double get_step() const { return step; }

    void set_rounded(bool p_rounded);
    bool is_rounded() const { return (sb_flags & FLAG_ROUNDED) != 0; }

    void set_editable(bool p_editable);
    bool is_editable() const { return (sb_flags & FLAG_EDITABLE) != 0; }

    void set_text_input_enabled(bool p_enabled);
    bool is_text_input_enabled() const { return (sb_flags & FLAG_TEXT_INPUT) != 0; }

    void set_prefix(const String& p_prefix);
    const String& get_prefix() const { return prefix; }

    void set_suffix(const String& p_suffix);
    const String& get_suffix() const { return suffix; }

    void set_font(const Ref<FontResource>& p_font);
    const Ref<FontResource>& get_font() const { return font; }

    bool is_editing_text() const { return (sb_flags & FLAG_EDITING_TEXT) != 0; }
    void set_on_value_changed(std::function<void(double)> p_callback) { on_value_changed_callback = std::move(p_callback); }

private:
    /*banderas empaquetadas (1 byte)*/
    static constexpr uint8_t FLAG_ROUNDED       = 1u << 0;
    static constexpr uint8_t FLAG_EDITABLE      = 1u << 1;
    static constexpr uint8_t FLAG_TEXT_INPUT    = 1u << 2;
    static constexpr uint8_t FLAG_MOUSE_PRESSED = 1u << 3;
    static constexpr uint8_t FLAG_DRAGGING      = 1u << 4;
    static constexpr uint8_t FLAG_EDITING_TEXT  = 1u << 5;
    static constexpr uint8_t FLAG_CARET_VISIBLE = 1u << 6;
    static constexpr uint8_t FLAG_ALL_SELECTED  = 1u << 7;

    /*estado interno*/
    Ref<FontResource> font;
    String prefix;
    String suffix;
    String edit_buffer;
    std::function<void(double)> on_value_changed_callback;

    double value = 0.0;
    double min_value = -100000.0;
    double max_value = 100000.0;
    double step = 1.0;
    double drag_start_value = 0.0;

    size_t caret_column = 0;
    float drag_start_x = 0.0f;
    float caret_blink_timer = 0.0f;
    uint8_t sb_flags = FLAG_EDITABLE | FLAG_TEXT_INPUT | FLAG_CARET_VISIBLE;

    void _set_flag(uint8_t p_bit, bool p_val) {
        if (p_val) sb_flags |= p_bit;
        else       sb_flags &= static_cast<uint8_t>(~p_bit);
    }

    double _sanitize_value(double p_val) const;
    String _format_numeric_value() const;
    String _format_value() const;
    void _begin_text_edit();
    void _commit_text_edit();
    void _cancel_text_edit();

    Rect2 _get_up_button_rect(const Rect2& p_rect) const;
    Rect2 _get_down_button_rect(const Rect2& p_rect) const;
};