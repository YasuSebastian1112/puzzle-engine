// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/popup_menu.h"
#include "globals/input/input.h"
#include "core/class_db.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cmath>

/*popupmenu*/

PopupMenu::PopupMenu(const String& p_name) : Interface(p_name) {
    set_visible(false);
    set_top_level(true);
    set_focus_mode(FocusMode::All);
}

void PopupMenu::_recalculate_size() {
    Ref<FontResource> active_font = font.is_valid() ? font : FontResource::get_default_font(14);
    float max_w = 150.0f;
    float total_h = 8.0f;

    for (const auto& item : items) {
        if (item.is_separator) {
            total_h += separator_height;
            continue;
        }
        total_h += item_height;
        if (active_font.is_valid()) {
            float label_w = active_font->get_string_size(item.text).x;
            float sc_w = item.shortcut_text.empty() ? 0.0f : (active_font->get_string_size(item.shortcut_text).x + 24.0f);
            max_w = std::max(max_w, 28.0f + label_w + sc_w + 16.0f);
        }
    }

    set_size(Vector2(std::ceil(max_w), std::ceil(total_h)));
}

void PopupMenu::add_item(const String& p_label, int64_t p_id, const String& p_shortcut) {
    PopupMenuItem item;
    item.text = p_label;
    item.shortcut_text = p_shortcut;
    item.id = (p_id < 0) ? static_cast<int64_t>(items.size()) : p_id;
    items.push_back(std::move(item));
    _recalculate_size();
}

void PopupMenu::add_check_item(const String& p_label, int64_t p_id, bool p_checked) {
    PopupMenuItem item;
    item.text = p_label;
    item.id = (p_id < 0) ? static_cast<int64_t>(items.size()) : p_id;
    item.checkable = true;
    item.checked = p_checked;
    items.push_back(std::move(item));
    _recalculate_size();
}

void PopupMenu::add_separator() {
    PopupMenuItem sep;
    sep.is_separator = true;
    items.push_back(std::move(sep));
    _recalculate_size();
}

void PopupMenu::clear() {
    items.clear();
    hovered_index = -1;
    _recalculate_size();
}

void PopupMenu::set_item_disabled(int p_idx, bool p_disabled) {
    if (p_idx < 0 || p_idx >= static_cast<int>(items.size())) return;
    items[static_cast<size_t>(p_idx)].disabled = p_disabled;
    queue_redraw();
}

void PopupMenu::set_item_checked(int p_idx, bool p_checked) {
    if (p_idx < 0 || p_idx >= static_cast<int>(items.size())) return;
    items[static_cast<size_t>(p_idx)].checked = p_checked;
    queue_redraw();
}

bool PopupMenu::is_item_checked(int p_idx) const {
    if (p_idx < 0 || p_idx >= static_cast<int>(items.size())) return false;
    return items[static_cast<size_t>(p_idx)].checked;
}

void PopupMenu::popup(const Vector2& p_position) {
    _recalculate_size();
    set_position(p_position);
    set_visible(true);
    hovered_index = -1;
    opened_this_frame = true;
    queue_redraw();
}

void PopupMenu::hide_popup() {
    if (is_visible()) {
        set_visible(false);
        hovered_index = -1;
        emit_signal("popup_hide");
    }
}

void PopupMenu::set_font(const Ref<FontResource>& p_font) {
    if (font != p_font) {
        font = p_font;
        _recalculate_size();
        queue_redraw();
    }
}

int PopupMenu::_get_item_at_y(float p_local_y) const {
    float cur_y = 4.0f;
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        float h = items[static_cast<size_t>(i)].is_separator ? separator_height : item_height;
        if (p_local_y >= cur_y && p_local_y < cur_y + h) {
            return items[static_cast<size_t>(i)].is_separator ? -1 : i;
        }
        cur_y += h;
    }
    return -1;
}

void PopupMenu::_activate_item(int p_idx) {
    if (p_idx < 0 || p_idx >= static_cast<int>(items.size())) return;
    PopupMenuItem& item = items[static_cast<size_t>(p_idx)];
    if (item.is_separator || item.disabled) return;

    if (item.checkable) {
        item.checked = !item.checked;
    }

    int64_t pressed_id = item.id;
    hide_popup();
    emit_signal("id_pressed");
    if (on_id_pressed_cb) on_id_pressed_cb(pressed_id);
}

void PopupMenu::_process(float p_delta) {
    Interface::_process(p_delta);

    if (!is_visible()) return;

    // Evita cerrar el menu en el mismo frame en que se abrio por clic
    if (opened_this_frame) {
        opened_this_frame = false;
        return;
    }

    if (Input::is_key_just_pressed(Key::Escape)) {
        hide_popup();
        return;
    }

    Rect2 rect = get_global_rect();
    Vector2 mouse_pos = Input::get_mouse_position();

    if (rect.has_point(mouse_pos)) {
        hovered_index = _get_item_at_y(mouse_pos.y - rect.position.y);
        if (Input::is_mouse_button_just_pressed(MouseButton::Left) && hovered_index >= 0) {
            _activate_item(hovered_index);
        }
    } else {
        hovered_index = -1;
        if (Input::is_mouse_button_just_pressed(MouseButton::Left) ||
            Input::is_mouse_button_just_pressed(MouseButton::Right)) {
            hide_popup();
        }
    }
}

void PopupMenu::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry || !is_visible()) return;

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();
    Ref<FontResource> active_font = font.is_valid() ? font : FontResource::get_default_font(14);

    p_geometry->draw_rect(rect, Color(0.11f, 0.12f, 0.16f, 0.98f) * mod, true);
    p_geometry->draw_rect(rect, Color(0.28f, 0.32f, 0.40f, 1.0f) * mod, false, 1.0f);

    float cur_y = rect.position.y + 4.0f;
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        const PopupMenuItem& item = items[static_cast<size_t>(i)];

        if (item.is_separator) {
            float line_y = std::floor(cur_y + separator_height * 0.5f);
            p_geometry->draw_line(
                Vector2(rect.position.x + 8.0f, line_y),
                Vector2(rect.position.x + rect.size.x - 8.0f, line_y),
                Color(0.24f, 0.27f, 0.34f, 1.0f) * mod, 1.0f
            );
            cur_y += separator_height;
            continue;
        }

        Rect2 row_r(rect.position.x + 3.0f, cur_y, rect.size.x - 6.0f, item_height);
        if (i == hovered_index && !item.disabled) {
            p_geometry->draw_rect(row_r, Color(0.20f, 0.45f, 0.78f, 1.0f) * mod, true);
        }

        if (active_font.is_valid()) {
            Color text_col = item.disabled
                ? Color(0.55f, 0.58f, 0.65f, 0.55f)
                : Color(0.94f, 0.95f, 0.98f, 1.0f);

            Vector2 text_sz = active_font->get_string_size(item.text);
            float text_y = std::floor(cur_y + (item_height - text_sz.y) * 0.5f);

            // Indicador de casilla marcada en elementos checkable
            if (item.checkable && item.checked) {
                active_font->draw_text(p_geometry, Vector2(std::floor(rect.position.x + 9.0f), text_y), "*", text_col * mod);
            }

            active_font->draw_text(p_geometry, Vector2(std::floor(rect.position.x + 24.0f), text_y), item.text, text_col * mod);

            if (!item.shortcut_text.empty()) {
                Vector2 sc_sz = active_font->get_string_size(item.shortcut_text);
                active_font->draw_text(
                    p_geometry,
                    Vector2(std::floor(rect.position.x + rect.size.x - sc_sz.x - 10.0f), text_y),
                    item.shortcut_text,
                    Color(0.60f, 0.65f, 0.74f, 0.90f) * mod
                );
            }
        }

        cur_y += item_height;
    }
}

void PopupMenu::_bind_methods() {
    ClassDB::add_property("font", &PopupMenu::set_font, &PopupMenu::get_font);

    ClassDB::add_signal<PopupMenu>("id_pressed");
    ClassDB::add_signal<PopupMenu>("popup_hide");
}

/*menubar*/

MenuBar::MenuBar(const String& p_name) : Interface(p_name) {
    set_size(Vector2(640.0f, bar_height));
}

PopupMenu* MenuBar::add_menu(const String& p_title) {
    PopupMenu* menu = new PopupMenu(p_title);
    add_child(menu);
    queue_redraw();
    return menu;
}

void MenuBar::close_all_menus() {
    for (PopupMenu* menu : _get_menus()) {
        menu->hide_popup();
    }
    active_menu = -1;
}

void MenuBar::set_font(const Ref<FontResource>& p_font) {
    if (font != p_font) {
        font = p_font;
        queue_redraw();
    }
}

std::vector<PopupMenu*> MenuBar::_get_menus() const {
    std::vector<PopupMenu*> list;
    for (size_t i = 0; i < get_child_count(); ++i) {
        if (PopupMenu* m = Object::cast_to<PopupMenu>(get_child(i))) {
            list.push_back(m);
        }
    }
    return list;
}

std::vector<Rect2> MenuBar::_compute_menu_rects(const Rect2& p_rect, const std::vector<PopupMenu*>& p_menus) const {
    std::vector<Rect2> rects;
    rects.reserve(p_menus.size());
    Ref<FontResource> active_font = font.is_valid() ? font : FontResource::get_default_font(14);

    float x = p_rect.position.x + 4.0f;
    for (PopupMenu* m : p_menus) {
        float w = 64.0f;
        if (active_font.is_valid()) {
            w = std::ceil(active_font->get_string_size(m->get_name()).x + 20.0f);
        }
        rects.emplace_back(x, p_rect.position.y, w, p_rect.size.y);
        x += w + 2.0f;
    }
    return rects;
}

Vector2 MenuBar::get_minimum_size() const {
    Vector2 custom = get_custom_minimum_size();
    return Vector2(std::max(120.0f, custom.x), std::max(bar_height, custom.y));
}

void MenuBar::_process(float p_delta) {
    Interface::_process(p_delta);
    if (!is_visible_in_tree()) return;

    auto menus = _get_menus();
    if (menus.empty()) return;

    // Sincroniza el indice activo si el PopupMenu se cerro internamente
    if (active_menu >= 0 && (active_menu >= static_cast<int>(menus.size()) || !menus[static_cast<size_t>(active_menu)]->is_open())) {
        active_menu = -1;
    }

    Rect2 rect = get_global_rect();
    auto rects = _compute_menu_rects(rect, menus);
    Vector2 mouse_pos = Input::get_mouse_position();
    hovered_menu = -1;

    for (size_t i = 0; i < rects.size(); ++i) {
        if (rects[i].has_point(mouse_pos)) {
            hovered_menu = static_cast<int>(i);

            // Cambia de menu automaticamente al deslizar el puntero si ya hay uno abierto
            if (active_menu >= 0 && active_menu != hovered_menu) {
                menus[static_cast<size_t>(active_menu)]->hide_popup();
                active_menu = hovered_menu;
                menus[i]->popup(Vector2(rects[i].position.x - rect.position.x, rect.size.y));
            } else if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
                if (active_menu == hovered_menu) {
                    close_all_menus();
                } else {
                    close_all_menus();
                    active_menu = hovered_menu;
                    menus[i]->popup(Vector2(rects[i].position.x - rect.position.x, rect.size.y));
                }
            }
            break;
        }
    }
}

void MenuBar::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();
    Ref<FontResource> active_font = font.is_valid() ? font : FontResource::get_default_font(14);

    p_geometry->draw_rect(rect, Color(0.09f, 0.10f, 0.13f, 1.0f) * mod, true);
    p_geometry->draw_line(
        Vector2(rect.position.x, rect.position.y + rect.size.y),
        Vector2(rect.position.x + rect.size.x, rect.position.y + rect.size.y),
        Color(0.20f, 0.23f, 0.29f, 1.0f) * mod, 1.0f
    );

    auto menus = _get_menus();
    auto rects = _compute_menu_rects(rect, menus);

    for (size_t i = 0; i < rects.size(); ++i) {
        bool is_active = (static_cast<int>(i) == active_menu);
        bool is_hover  = (static_cast<int>(i) == hovered_menu);

        if (is_active) {
            p_geometry->draw_rect(rects[i], Color(0.20f, 0.45f, 0.78f, 1.0f) * mod, true);
        } else if (is_hover) {
            p_geometry->draw_rect(rects[i], Color(0.16f, 0.19f, 0.25f, 1.0f) * mod, true);
        }

        if (active_font.is_valid()) {
            const String& title = menus[i]->get_name();
            Vector2 text_sz = active_font->get_string_size(title);
            Vector2 pos(
                std::floor(rects[i].position.x + (rects[i].size.x - text_sz.x) * 0.5f),
                std::floor(rects[i].position.y + (rects[i].size.y - text_sz.y) * 0.5f)
            );
            active_font->draw_text(p_geometry, pos, title, Color(0.92f, 0.94f, 0.98f, 1.0f) * mod);
        }
    }
}

void MenuBar::_bind_methods() {
    ClassDB::add_property("font", &MenuBar::set_font, &MenuBar::get_font);
}