// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/panel_container.h"
#include "core/class_db.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>

/*ciclo de vida*/

PanelContainer::PanelContainer(const String& p_name)
    : Container(p_name) {
}

/*estilo y layout*/

void PanelContainer::set_panel_style(const Ref<StyleBox>& p_style) {
    // delega al sistema de sobreescrituras de tema para mantener compatibilidad con codigo existente
    if (p_style.is_valid()) {
        add_theme_stylebox_override("panel", p_style);
    } else {
        remove_theme_stylebox_override("panel");
    }
}

Ref<StyleBox> PanelContainer::get_panel_style() const {
    return get_theme_stylebox("panel");
}

void PanelContainer::_on_theme_changed() {
    queue_sort();
}

Vector2 PanelContainer::get_minimum_size() const {
    Vector2 max_sz(0.0f, 0.0f);
    const size_t count = get_child_count();
    for (size_t i = 0; i < count; ++i) {
        const Interface* child = Object::cast_to<Interface>(get_child(i));
        if (!child || !child->is_visible() || child->is_top_level()) continue;

        Vector2 min_sz = child->get_minimum_size();
        max_sz.x = std::max(max_sz.x, min_sz.x);
        max_sz.y = std::max(max_sz.y, min_sz.y);
    }

    Ref<StyleBox> style = get_theme_stylebox("panel");
    if (style.is_valid()) {
        max_sz += style->get_minimum_size();
    }

    Vector2 custom = get_custom_minimum_size();
    return Vector2(std::max(max_sz.x, custom.x), std::max(max_sz.y, custom.y));
}

void PanelContainer::_sort_children() {
    Vector2 container_size = get_global_rect().size;
    Ref<StyleBox> style = get_theme_stylebox("panel");

    float ml = style.is_valid() ? style->get_content_margin_left()   : 0.0f;
    float mt = style.is_valid() ? style->get_content_margin_top()    : 0.0f;
    float mr = style.is_valid() ? style->get_content_margin_right()  : 0.0f;
    float mb = style.is_valid() ? style->get_content_margin_bottom() : 0.0f;

    float inner_w = std::max(0.0f, container_size.x - ml - mr);
    float inner_h = std::max(0.0f, container_size.y - mt - mb);
    Rect2 inner_rect(ml, mt, inner_w, inner_h);

    const size_t count = get_child_count();
    for (size_t i = 0; i < count; ++i) {
        Interface* child = Object::cast_to<Interface>(get_child(i));
        if (child && child->is_visible() && !child->is_top_level()) {
            fit_child_in_rect(child, inner_rect);
        }
    }
}

void PanelContainer::_draw(RenderingGeometry* p_geometry) {
    Container::_draw(p_geometry);
    if (!p_geometry) return;

    Ref<StyleBox> style = get_theme_stylebox("panel");
    if (style.is_valid()) {
        style->draw(p_geometry, get_global_rect(), get_global_modulate());
    }
}

/*registro de clase*/

void PanelContainer::_bind_methods() {
    ClassDB::bind_theme_stylebox<PanelContainer>("panel");
}