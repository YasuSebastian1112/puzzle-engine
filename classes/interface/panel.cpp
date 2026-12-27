// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/panel.h"
#include "core/class_db.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>

/*ciclo de vida*/

Panel::Panel(const String& p_name) : Interface(p_name) {
    set_size(Vector2(160.0f, 120.0f));
}

void Panel::_on_theme_changed() {
    _invalidate_global_rect();
    queue_redraw();
}

Ref<StyleBox> Panel::_resolve_panel_style() const {
    Ref<StyleBox> sb = get_theme_stylebox("panel");
    if (!sb.is_valid()) {
        // usa el estilo panel de panelcontainer como respaldo del tema por defecto
        sb = get_theme_stylebox("panel", "PanelContainer");
    }
    return sb;
}

/*atajos sobre theme overrides*/

void Panel::set_panel_style(const Ref<StyleBox>& p_style) {
    if (p_style.is_valid()) add_theme_stylebox_override("panel", p_style);
    else                    remove_theme_stylebox_override("panel");
}

Ref<StyleBox> Panel::get_panel_style() const {
    return _resolve_panel_style();
}

/*layout y render*/

Vector2 Panel::get_minimum_size() const {
    Ref<StyleBox> sb = _resolve_panel_style();
    Vector2 style_min = sb.is_valid() ? sb->get_minimum_size() : Vector2::ZERO;
    Vector2 custom = get_custom_minimum_size();
    return Vector2(std::max(style_min.x, custom.x), std::max(style_min.y, custom.y));
}

void Panel::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Ref<StyleBox> sb = _resolve_panel_style();
    if (sb.is_valid()) {
        sb->draw(p_geometry, get_global_rect(), get_global_modulate());
    }
}

/*registro de clase*/

void Panel::_bind_methods() {
    // elemento de tema equivalente a panel en godot
    ClassDB::bind_theme_stylebox<Panel>("panel");
}