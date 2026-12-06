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

PanelContainer::PanelContainer(const String& p_name) : Container(p_name) {
}

void PanelContainer::_ensure_default_style() const {
    if (!panel_style.is_valid()) {
        StyleBoxFlat* sb = new StyleBoxFlat();
        sb->set_bg_color(Color(0.11f, 0.13f, 0.18f, 0.94f));
        sb->set_border_color(Color(0.26f, 0.30f, 0.38f, 1.0f));
        sb->set_border_width(1.0f);
        sb->set_content_margins_all(10.0f);
        const_cast<PanelContainer*>(this)->panel_style = Ref<StyleBox>(sb);
    }
}

void PanelContainer::set_panel_style(const Ref<StyleBox>& p_style) {
    panel_style = p_style;
    queue_sort();
}

Vector2 PanelContainer::get_minimum_size() const {
    _ensure_default_style();

    auto children = get_visible_children();
    Vector2 max_sz(0.0f, 0.0f);
    for (Interface* child : children) {
        Vector2 min_sz = child->get_minimum_size();
        max_sz.x = std::max(max_sz.x, min_sz.x);
        max_sz.y = std::max(max_sz.y, min_sz.y);
    }

    if (panel_style.is_valid()) {
        max_sz = max_sz + panel_style->get_minimum_size();
    }
    return max_sz;
}

void PanelContainer::_sort_children() {
    _ensure_default_style();

    auto children = get_visible_children();
    Vector2 container_size = get_global_rect().size;

    float ml = panel_style.is_valid() ? panel_style->get_content_margin_left()   : 0.0f;
    float mt = panel_style.is_valid() ? panel_style->get_content_margin_top()    : 0.0f;
    float mr = panel_style.is_valid() ? panel_style->get_content_margin_right()  : 0.0f;
    float mb = panel_style.is_valid() ? panel_style->get_content_margin_bottom() : 0.0f;

    float inner_w = std::max(0.0f, container_size.x - ml - mr);
    float inner_h = std::max(0.0f, container_size.y - mt - mb);
    Rect2 inner_rect(ml, mt, inner_w, inner_h);

    for (Interface* child : children) {
        fit_child_in_rect(child, inner_rect);
    }
}

void PanelContainer::_draw(RenderingGeometry* p_geometry) {
    Container::_draw(p_geometry);

    if (!p_geometry || !is_visible_in_tree()) return;

    _ensure_default_style();
    if (panel_style.is_valid()) {
        panel_style->draw(p_geometry, get_global_rect(), get_global_modulate());
    }
}

void PanelContainer::_bind_methods() {
    ClassDB::add_property("panel_style", &PanelContainer::set_panel_style, &PanelContainer::get_panel_style);
}