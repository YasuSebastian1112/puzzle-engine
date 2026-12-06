// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/panel.h"
#include "core/class_db.h"
#include "globals/rendering_global/device/rendering_geometry.h"

Panel::Panel(const String& p_name) : Interface(p_name) {
    set_size(Vector2(160.0f, 120.0f));
}

void Panel::_ensure_default_style() const {
    if (!panel_style.is_valid()) {
        StyleBoxFlat* sb = new StyleBoxFlat();
        sb->set_bg_color(Color(0.11f, 0.13f, 0.18f, 0.94f));
        sb->set_border_color(Color(0.26f, 0.30f, 0.38f, 1.0f));
        sb->set_border_width(1.0f);
        sb->set_content_margins_all(8.0f);
        const_cast<Panel*>(this)->panel_style = Ref<StyleBox>(sb);
    }
}

void Panel::set_panel_style(const Ref<StyleBox>& p_style) {
    panel_style = p_style;
    queue_redraw();
}

Vector2 Panel::get_minimum_size() const {
    _ensure_default_style();
    return panel_style.is_valid() ? panel_style->get_minimum_size() : Vector2(0.0f, 0.0f);
}

void Panel::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry || !is_visible_in_tree()) return;

    _ensure_default_style();
    if (panel_style.is_valid()) {
        panel_style->draw(p_geometry, get_global_rect(), get_global_modulate());
    }
}

void Panel::_bind_methods() {
    ClassDB::add_property("panel_style", &Panel::set_panel_style, &Panel::get_panel_style);
}