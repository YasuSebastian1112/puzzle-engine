// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/tab_container.h"
#include "globals/input/input.h"
#include "core/class_db.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cmath>

/*tabbar*/

TabBar::TabBar(const String& p_name) : Interface(p_name) {
    set_size(Vector2(300.0f, tab_height));
    set_focus_mode(FocusMode::All);
}

void TabBar::add_tab(const String& p_title) {
    tabs.push_back(p_title);
    if (current_tab < 0) current_tab = 0;
    queue_redraw();
}

void TabBar::remove_tab(int p_idx) {
    if (p_idx < 0 || p_idx >= static_cast<int>(tabs.size())) return;
    tabs.erase(tabs.begin() + p_idx);
    if (tabs.empty()) {
        current_tab = -1;
    } else {
        current_tab = std::clamp(current_tab, 0, static_cast<int>(tabs.size()) - 1);
    }
    queue_redraw();
}

void TabBar::clear_tabs() {
    tabs.clear();
    current_tab = -1;
    hovered_tab = -1;
    queue_redraw();
}

void TabBar::set_tab_title(int p_idx, const String& p_title) {
    if (p_idx < 0 || p_idx >= static_cast<int>(tabs.size())) return;
    tabs[static_cast<size_t>(p_idx)] = p_title;
    queue_redraw();
}

String TabBar::get_tab_title(int p_idx) const {
    if (p_idx < 0 || p_idx >= static_cast<int>(tabs.size())) return "";
    return tabs[static_cast<size_t>(p_idx)];
}

void TabBar::set_current_tab(int p_idx) {
    if (tabs.empty()) {
        current_tab = -1;
        return;
    }
    int clamped = std::clamp(p_idx, 0, static_cast<int>(tabs.size()) - 1);
    if (current_tab != clamped) {
        current_tab = clamped;
        queue_redraw();
        emit_signal("tab_changed");
        if (on_tab_changed_callback) on_tab_changed_callback(current_tab);
    }
}

void TabBar::set_font(const Ref<FontResource>& p_font) {
    if (font != p_font) {
        font = p_font;
        queue_redraw();
    }
}

Vector2 TabBar::get_minimum_size() const {
    Vector2 min_sz = get_custom_minimum_size();
    return Vector2(std::max(min_sz.x, 80.0f), std::max(min_sz.y, tab_height));
}

void TabBar::_process(float p_delta) {
    Interface::_process(p_delta);
    if (!is_visible_in_tree() || tabs.empty()) {
        hovered_tab = -1;
        return;
    }

    Rect2 rect = get_global_rect();
    Vector2 mouse_pos = Input::get_mouse_position();
    Ref<FontResource> active_font = font.is_valid() ? font : FontResource::get_default_font(14);

    // Evalua las pestanas al vuelo sin reservar vectores temporales por frame
    hovered_tab = -1;
    float x = rect.position.x;
    for (size_t i = 0; i < tabs.size(); ++i) {
        float w = active_font.is_valid() ? std::max(64.0f, active_font->get_string_size(tabs[i]).x + 24.0f) : 80.0f;
        Rect2 tab_r(x, rect.position.y, w, rect.size.y);
        if (tab_r.has_point(mouse_pos)) {
            hovered_tab = static_cast<int>(i);
            if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
                grab_focus();
                set_current_tab(static_cast<int>(i));
            }
            break;
        }
        x += w + 2.0f;
    }
}

void TabBar::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();

    p_geometry->draw_rect(rect, Color(0.10f, 0.11f, 0.14f, 1.0f) * mod, true);

    Ref<FontResource> active_font = font.is_valid() ? font : FontResource::get_default_font(14);
    float x = rect.position.x;

    for (size_t i = 0; i < tabs.size(); ++i) {
        Vector2 text_sz = active_font.is_valid() ? active_font->get_string_size(tabs[i]) : Vector2::ZERO;
        float w = active_font.is_valid() ? std::max(64.0f, text_sz.x + 24.0f) : 80.0f;
        Rect2 tab_r(x, rect.position.y, w, rect.size.y);

        bool selected = (static_cast<int>(i) == current_tab);
        bool hovered  = (static_cast<int>(i) == hovered_tab);

        Color bg = selected ? Color(0.18f, 0.20f, 0.26f, 1.0f)
                 : hovered  ? Color(0.15f, 0.17f, 0.22f, 1.0f)
                 : Color(0.12f, 0.13f, 0.17f, 1.0f);

        p_geometry->draw_rect(tab_r, bg * mod, true);

        if (selected) {
            p_geometry->draw_rect(Rect2(tab_r.position.x, tab_r.position.y, tab_r.size.x, 2.0f),
                                  Color(0.24f, 0.62f, 0.96f, 1.0f) * mod, true);
        }

        if (active_font.is_valid()) {
            Vector2 pos(
                std::floor(tab_r.position.x + (tab_r.size.x - text_sz.x) * 0.5f),
                std::floor(tab_r.position.y + (tab_r.size.y - text_sz.y) * 0.5f)
            );
            Color text_col = selected ? Color::white() : Color(0.70f, 0.74f, 0.82f, 1.0f);
            active_font->draw_text(p_geometry, pos, tabs[i], text_col * mod);
        }

        x += w + 2.0f;
    }
}

void TabBar::_bind_methods() {
    ClassDB::add_property_group<TabBar>("TabBar");
    ClassDB::add_property("current_tab", &TabBar::set_current_tab, &TabBar::get_current_tab);

    ClassDB::add_property_group<TabBar>("Theme Overrides");
    ClassDB::add_property("font", &TabBar::set_font, &TabBar::get_font);

    ClassDB::bind_method("clear_tabs", &TabBar::clear_tabs, "Tabs");

    ClassDB::add_signal<TabBar>("tab_changed", {}, "Input");
}

/*tabcontainer*/

TabContainer::TabContainer(const String& p_name) : Container(p_name) {
    set_size(Vector2(360.0f, 260.0f));
}

int TabContainer::get_tab_count() const {
    int count = 0;
    for (size_t i = 0; i < get_child_count(); ++i) {
        const Interface* child_ui = Object::cast_to<Interface>(get_child(i));
        if (child_ui && !child_ui->is_top_level()) count++;
    }
    return count;
}

void TabContainer::set_current_tab(int p_idx) {
    int count = get_tab_count();
    if (count == 0) {
        current_tab = 0;
        return;
    }
    int clamped = std::clamp(p_idx, 0, count - 1);
    if (current_tab != clamped) {
        current_tab = clamped;
        _sort_children();
        queue_redraw();
        emit_signal("tab_changed");
        if (on_tab_changed_callback) on_tab_changed_callback(current_tab);
    }
}

void TabContainer::set_tabs_visible(bool p_visible) {
    if (tabs_visible != p_visible) {
        tabs_visible = p_visible;
        _sort_children();
        queue_redraw();
    }
}

void TabContainer::set_font(const Ref<FontResource>& p_font) {
    if (font != p_font) {
        font = p_font;
        queue_redraw();
    }
}

void TabContainer::_sort_children() {
    int total = get_tab_count();
    if (total == 0) return;

    current_tab = std::clamp(current_tab, 0, total - 1);

    Rect2 rect = get_global_rect();
    float top_offset = tabs_visible ? tab_bar_height : 0.0f;
    Vector2 content_size(rect.size.x, std::max(0.0f, rect.size.y - top_offset));

    // Muestra unicamente el hijo correspondiente a la pestana activa sin vectores temporales
    int tab_idx = 0;
    for (size_t i = 0; i < get_child_count(); ++i) {
        Interface* child = Object::cast_to<Interface>(get_child(i));
        if (!child || child->is_top_level()) continue;

        bool active = (tab_idx == current_tab);
        child->set_visible(active);
        if (active) {
            child->set_rotation_locked(true);
            child->set_anchors_preset(LayoutPreset::TopLeft);
            child->set_position(Vector2(0.0f, top_offset));
            child->set_size(content_size);
        }
        tab_idx++;
    }
}

void TabContainer::_process(float p_delta) {
    Container::_process(p_delta);
    _sort_children();

    if (!tabs_visible || !is_visible_in_tree()) {
        hovered_tab = -1;
        return;
    }

    Rect2 rect = get_global_rect();
    Vector2 mouse_pos = Input::get_mouse_position();
    Ref<FontResource> active_font = font.is_valid() ? font : FontResource::get_default_font(14);

    hovered_tab = -1;
    int tab_idx = 0;
    float x = rect.position.x;

    for (size_t i = 0; i < get_child_count(); ++i) {
        Interface* child = Object::cast_to<Interface>(get_child(i));
        if (!child || child->is_top_level()) continue;

        float w = active_font.is_valid() ? std::max(64.0f, active_font->get_string_size(child->get_name()).x + 24.0f) : 80.0f;
        Rect2 header_r(x, rect.position.y, w, tab_bar_height);

        if (header_r.has_point(mouse_pos)) {
            hovered_tab = tab_idx;
            if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
                set_current_tab(tab_idx);
            }
            break;
        }

        x += w + 2.0f;
        tab_idx++;
    }
}

void TabContainer::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();
    float top_offset = tabs_visible ? tab_bar_height : 0.0f;

    Rect2 body_rect(rect.position.x, rect.position.y + top_offset, rect.size.x, std::max(0.0f, rect.size.y - top_offset));
    p_geometry->draw_rect(body_rect, Color(0.14f, 0.16f, 0.20f, 1.0f) * mod, true);
    p_geometry->draw_rect(body_rect, Color(0.24f, 0.27f, 0.34f, 1.0f) * mod, false, 1.0f);

    if (!tabs_visible) return;

    p_geometry->draw_rect(Rect2(rect.position.x, rect.position.y, rect.size.x, tab_bar_height),
                          Color(0.09f, 0.10f, 0.13f, 1.0f) * mod, true);

    Ref<FontResource> active_font = font.is_valid() ? font : FontResource::get_default_font(14);
    int tab_idx = 0;
    float x = rect.position.x;

    for (size_t i = 0; i < get_child_count(); ++i) {
        Interface* child = Object::cast_to<Interface>(get_child(i));
        if (!child || child->is_top_level()) continue;

        const String& title = child->get_name();
        Vector2 text_sz = active_font.is_valid() ? active_font->get_string_size(title) : Vector2::ZERO;
        float w = active_font.is_valid() ? std::max(64.0f, text_sz.x + 24.0f) : 80.0f;
        Rect2 header_r(x, rect.position.y, w, tab_bar_height);

        bool selected = (tab_idx == current_tab);
        bool hovered  = (tab_idx == hovered_tab);

        Color bg = selected ? Color(0.14f, 0.16f, 0.20f, 1.0f)
                 : hovered  ? Color(0.16f, 0.18f, 0.24f, 1.0f)
                 : Color(0.11f, 0.12f, 0.16f, 1.0f);

        p_geometry->draw_rect(header_r, bg * mod, true);

        if (selected) {
            p_geometry->draw_rect(Rect2(header_r.position.x, header_r.position.y, header_r.size.x, 2.0f),
                                  Color(0.24f, 0.62f, 0.96f, 1.0f) * mod, true);
        }

        if (active_font.is_valid()) {
            Vector2 pos(
                std::floor(header_r.position.x + (header_r.size.x - text_sz.x) * 0.5f),
                std::floor(header_r.position.y + (header_r.size.y - text_sz.y) * 0.5f)
            );
            Color text_col = selected ? Color::white() : Color(0.68f, 0.72f, 0.80f, 1.0f);
            active_font->draw_text(p_geometry, pos, title, text_col * mod);
        }

        x += w + 2.0f;
        tab_idx++;
    }
}

void TabContainer::_bind_methods() {
    ClassDB::add_property_group<TabContainer>("TabContainer");
    ClassDB::add_property("current_tab",  &TabContainer::set_current_tab,  &TabContainer::get_current_tab);
    ClassDB::add_property("tabs_visible", &TabContainer::set_tabs_visible, &TabContainer::are_tabs_visible);

    ClassDB::add_property_group<TabContainer>("Theme Overrides");
    ClassDB::add_property("font", &TabContainer::set_font, &TabContainer::get_font);

    ClassDB::add_signal<TabContainer>("tab_changed", {}, "Input");
}