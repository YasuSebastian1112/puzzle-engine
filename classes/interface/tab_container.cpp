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

std::vector<Rect2> TabBar::_compute_tab_rects(const Rect2& p_rect) const {
    std::vector<Rect2> rects;
    rects.reserve(tabs.size());
    Ref<FontResource> active_font = font.is_valid() ? font : FontResource::get_default_font(14);

    float x = p_rect.position.x;
    for (const auto& title : tabs) {
        float w = 80.0f;
        if (active_font.is_valid()) {
            w = std::max(64.0f, active_font->get_string_size(title).x + 24.0f);
        }
        rects.emplace_back(x, p_rect.position.y, w, p_rect.size.y);
        x += w + 2.0f;
    }
    return rects;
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

    Vector2 mouse_pos = Input::get_mouse_position();
    auto rects = _compute_tab_rects(get_global_rect());
    hovered_tab = -1;

    for (size_t i = 0; i < rects.size(); ++i) {
        if (rects[i].has_point(mouse_pos)) {
            hovered_tab = static_cast<int>(i);
            if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
                grab_focus();
                set_current_tab(static_cast<int>(i));
            }
            break;
        }
    }
}

void TabBar::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();

    p_geometry->draw_rect(rect, Color(0.10f, 0.11f, 0.14f, 1.0f) * mod, true);

    Ref<FontResource> active_font = font.is_valid() ? font : FontResource::get_default_font(14);
    auto rects = _compute_tab_rects(rect);

    for (size_t i = 0; i < rects.size(); ++i) {
        bool selected = (static_cast<int>(i) == current_tab);
        bool hovered  = (static_cast<int>(i) == hovered_tab);

        Color bg = selected ? Color(0.18f, 0.20f, 0.26f, 1.0f)
                 : hovered  ? Color(0.15f, 0.17f, 0.22f, 1.0f)
                 : Color(0.12f, 0.13f, 0.17f, 1.0f);

        p_geometry->draw_rect(rects[i], bg * mod, true);

        if (selected) {
            p_geometry->draw_rect(Rect2(rects[i].position.x, rects[i].position.y, rects[i].size.x, 2.0f),
                                  Color(0.24f, 0.62f, 0.96f, 1.0f) * mod, true);
        }

        if (active_font.is_valid()) {
            Vector2 text_sz = active_font->get_string_size(tabs[i]);
            Vector2 pos(
                std::floor(rects[i].position.x + (rects[i].size.x - text_sz.x) * 0.5f),
                std::floor(rects[i].position.y + (rects[i].size.y - text_sz.y) * 0.5f)
            );
            Color text_col = selected ? Color::white() : Color(0.70f, 0.74f, 0.82f, 1.0f);
            active_font->draw_text(p_geometry, pos, tabs[i], text_col * mod);
        }
    }
}

void TabBar::_bind_methods() {
    ClassDB::add_property("current_tab", &TabBar::set_current_tab, &TabBar::get_current_tab);
    ClassDB::add_property("font",        &TabBar::set_font,        &TabBar::get_font);

    ClassDB::add_signal<TabBar>("tab_changed");
}

/*tabcontainer*/

TabContainer::TabContainer(const String& p_name) : Container(p_name) {
    set_size(Vector2(360.0f, 260.0f));
}

std::vector<Interface*> TabContainer::_get_tab_children() const {
    std::vector<Interface*> list;
    for (size_t i = 0; i < get_child_count(); ++i) {
        if (Interface* child_ui = Object::cast_to<Interface>(get_child(i))) {
            list.push_back(child_ui);
        }
    }
    return list;
}

int TabContainer::get_tab_count() const {
    return static_cast<int>(_get_tab_children().size());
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

std::vector<Rect2> TabContainer::_compute_header_rects(const Rect2& p_rect, const std::vector<Interface*>& p_children) const {
    std::vector<Rect2> rects;
    rects.reserve(p_children.size());
    Ref<FontResource> active_font = font.is_valid() ? font : FontResource::get_default_font(14);

    float x = p_rect.position.x;
    for (Interface* child : p_children) {
        float w = 80.0f;
        if (active_font.is_valid()) {
            w = std::max(64.0f, active_font->get_string_size(child->get_name()).x + 24.0f);
        }
        rects.emplace_back(x, p_rect.position.y, w, tab_bar_height);
        x += w + 2.0f;
    }
    return rects;
}

void TabContainer::_sort_children() {
    auto children = _get_tab_children();
    if (children.empty()) return;

    current_tab = std::clamp(current_tab, 0, static_cast<int>(children.size()) - 1);

    Rect2 rect = get_global_rect();
    float top_offset = tabs_visible ? tab_bar_height : 0.0f;
    Vector2 content_size(rect.size.x, std::max(0.0f, rect.size.y - top_offset));

    // Muestra unicamente el hijo correspondiente a la pestana activa
    for (size_t i = 0; i < children.size(); ++i) {
        bool active = (static_cast<int>(i) == current_tab);
        children[i]->set_visible(active);
        if (active) {
            children[i]->set_position(Vector2(0.0f, top_offset));
            children[i]->set_size(content_size);
        }
    }
}

void TabContainer::_process(float p_delta) {
    Container::_process(p_delta);
    _sort_children();

    if (!tabs_visible || !is_visible_in_tree()) {
        hovered_tab = -1;
        return;
    }

    auto children = _get_tab_children();
    auto rects = _compute_header_rects(get_global_rect(), children);
    Vector2 mouse_pos = Input::get_mouse_position();
    hovered_tab = -1;

    for (size_t i = 0; i < rects.size(); ++i) {
        if (rects[i].has_point(mouse_pos)) {
            hovered_tab = static_cast<int>(i);
            if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
                set_current_tab(static_cast<int>(i));
            }
            break;
        }
    }
}

void TabContainer::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();
    float top_offset = tabs_visible ? tab_bar_height : 0.0f;

    // Fondo del cuerpo del contenedor
    Rect2 body_rect(rect.position.x, rect.position.y + top_offset, rect.size.x, std::max(0.0f, rect.size.y - top_offset));
    p_geometry->draw_rect(body_rect, Color(0.14f, 0.16f, 0.20f, 1.0f) * mod, true);
    p_geometry->draw_rect(body_rect, Color(0.24f, 0.27f, 0.34f, 1.0f) * mod, false, 1.0f);

    if (!tabs_visible) return;

    p_geometry->draw_rect(Rect2(rect.position.x, rect.position.y, rect.size.x, tab_bar_height),
                          Color(0.09f, 0.10f, 0.13f, 1.0f) * mod, true);

    auto children = _get_tab_children();
    auto rects = _compute_header_rects(rect, children);
    Ref<FontResource> active_font = font.is_valid() ? font : FontResource::get_default_font(14);

    for (size_t i = 0; i < rects.size(); ++i) {
        bool selected = (static_cast<int>(i) == current_tab);
        bool hovered  = (static_cast<int>(i) == hovered_tab);

        Color bg = selected ? Color(0.14f, 0.16f, 0.20f, 1.0f)
                 : hovered  ? Color(0.16f, 0.18f, 0.24f, 1.0f)
                 : Color(0.11f, 0.12f, 0.16f, 1.0f);

        p_geometry->draw_rect(rects[i], bg * mod, true);

        if (selected) {
            p_geometry->draw_rect(Rect2(rects[i].position.x, rects[i].position.y, rects[i].size.x, 2.0f),
                                  Color(0.24f, 0.62f, 0.96f, 1.0f) * mod, true);
        }

        if (active_font.is_valid()) {
            const String& title = children[i]->get_name();
            Vector2 text_sz = active_font->get_string_size(title);
            Vector2 pos(
                std::floor(rects[i].position.x + (rects[i].size.x - text_sz.x) * 0.5f),
                std::floor(rects[i].position.y + (rects[i].size.y - text_sz.y) * 0.5f)
            );
            Color text_col = selected ? Color::white() : Color(0.68f, 0.72f, 0.80f, 1.0f);
            active_font->draw_text(p_geometry, pos, title, text_col * mod);
        }
    }
}

void TabContainer::_bind_methods() {
    ClassDB::add_property("current_tab",  &TabContainer::set_current_tab,  &TabContainer::get_current_tab);
    ClassDB::add_property("tabs_visible", &TabContainer::set_tabs_visible, &TabContainer::are_tabs_visible);
    ClassDB::add_property("font",         &TabContainer::set_font,         &TabContainer::get_font);

    ClassDB::add_signal<TabContainer>("tab_changed");
}