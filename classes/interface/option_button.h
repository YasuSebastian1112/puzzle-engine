// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/button.h"
#include <vector>
#include <functional>
#include <cstdint>

struct OptionItem {
    String text;
    int64_t id = 0;
    bool disabled = false;
};

class OptionButton : public Button {
    CLASS_TYPE(OptionButton, Button);

public:
    /*ciclo de vida*/
    OptionButton(const String& p_name = "OptionButton");
    virtual ~OptionButton() override = default;

    virtual void _input(const Variant& p_event) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;
    virtual void _draw_overlay(RenderingGeometry* p_geometry) override;
    virtual bool has_overlay() const override { return popup_open && !items.empty(); }
    virtual bool has_overlay_point(const Vector2& p_point) const override;
    virtual bool _consumes_focus_navigation(Side p_side) const override;

    /*gestion de elementos*/
    void add_item(const String& p_label, int64_t p_id = -1);
    void clear();
    void populate_from_enum(const String& p_class_name, const String& p_enum_name);

    int get_item_count() const { return static_cast<int>(items.size()); }
    String get_item_text(int p_idx) const;
    int64_t get_item_id(int p_idx) const;

    /*seleccion*/
    void select(int p_idx);
    int get_selected() const { return selected_index; }
    int64_t get_selected_id() const;

    bool is_popup_open() const { return popup_open; }
    void set_on_item_selected(std::function<void(int)> p_callback) { on_item_selected_callback = std::move(p_callback); }

protected:
    virtual void _on_pressed() override;

private:
    /*estado interno*/
    std::vector<OptionItem> items;
    std::function<void(int)> on_item_selected_callback;

    int selected_index = -1;
    int hovered_item = -1;
    float item_height = 28.0f;
    bool popup_open = false;

    Rect2 _get_popup_rect(const Rect2& p_btn_rect) const;
};