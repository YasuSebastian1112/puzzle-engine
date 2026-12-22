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

/*estilo compartido*/

static const Ref<StyleBox>& get_default_panel_container_style() {
    static Ref<StyleBox> style = []() {
        StyleBoxFlat* sb = new StyleBoxFlat();
        sb->set_bg_color(Color(0.11f, 0.13f, 0.18f, 0.94f));
        sb->set_border_color(Color(0.26f, 0.30f, 0.38f, 1.0f));
        sb->set_border_width(1.0f);
        sb->set_content_margins_all(10.0f);
        return Ref<StyleBox>(sb);
    }();
    return style;
}

/*ciclo de vida*/

PanelContainer::PanelContainer(const String& p_name) : Container(p_name) {
}

void PanelContainer::_ensure_default_style() const {
    if (!panel_style.is_valid()) {
        const_cast<PanelContainer*>(this)->panel_style = get_default_panel_container_style();
    }
}

/*estilo y layout*/

void PanelContainer::set_panel_style(const Ref<StyleBox>& p_style) {
    if (panel_style != p_style) {
        panel_style = p_style;
        queue_sort();
    }
}

Vector2 PanelContainer::get_minimum_size() const {
    _ensure_default_style();

    Vector2 max_sz(0.0f, 0.0f);
    const size_t count = get_child_count();
    for (size_t i = 0; i < count; ++i) {
        const Interface* child = Object::cast_to<Interface>(get_child(i));
        if (!child || !child->is_visible() || child->is_top_level()) continue;

        Vector2 min_sz = child->get_minimum_size();
        max_sz.x = std::max(max_sz.x, min_sz.x);
        max_sz.y = std::max(max_sz.y, min_sz.y);
    }

    if (panel_style.is_valid()) {
        max_sz += panel_style->get_minimum_size();
    }

    Vector2 custom = get_custom_minimum_size();
    return Vector2(std::max(max_sz.x, custom.x), std::max(max_sz.y, custom.y));
}

void PanelContainer::_sort_children() {
    _ensure_default_style();

    Vector2 container_size = get_global_rect().size;

    float ml = panel_style.is_valid() ? panel_style->get_content_margin_left()   : 0.0f;
    float mt = panel_style.is_valid() ? panel_style->get_content_margin_top()    : 0.0f;
    float mr = panel_style.is_valid() ? panel_style->get_content_margin_right()  : 0.0f;
    float mb = panel_style.is_valid() ? panel_style->get_content_margin_bottom() : 0.0f;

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

    _ensure_default_style();
    if (panel_style.is_valid()) {
        panel_style->draw(p_geometry, get_global_rect(), get_global_modulate());
    }
}

/*registro de clase*/

void PanelContainer::_bind_methods() {
    ClassDB::add_property_group<PanelContainer>("Theme Overrides");
    ClassDB::add_property("panel_style", &PanelContainer::set_panel_style, &PanelContainer::get_panel_style);
}