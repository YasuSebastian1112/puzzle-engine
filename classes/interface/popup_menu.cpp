// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/popup_menu.h"
#include "core/class_db.h"
#include "globals/input/input.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cmath>

/*popupmenu*/

PopupMenu::PopupMenu(const String& p_name) : Interface(p_name) {
    set_visible(false);
    set_top_level(true);
    set_focus_mode(FocusMode::All);
    set_process_input(true);
}

void PopupMenu::_on_theme_changed() {
    _recalculate_size();
    if (is_visible()) {
        set_position(_fit_position_in_viewport(get_position(), get_size()));
    }
    queue_redraw();
}

Vector2 PopupMenu::_get_viewport_size() const {
    // usa el tamano de la interfaz raiz para soportar tambien ventanas secundarias
    const Node* curr = get_parent();
    const Interface* root_ui = nullptr;
    while (curr) {
        if (const Interface* ui = Object::cast_to<Interface>(curr)) {
            root_ui = ui;
        }
        curr = curr->get_parent();
    }

    if (root_ui) {
        Vector2 rsz = root_ui->get_size();
        if (rsz.x > 1.0f && rsz.y > 1.0f) {
            return rsz;
        }
    }
    return Interface::get_default_viewport_size();
}

Vector2 PopupMenu::_fit_position_in_viewport(const Vector2& p_position, const Vector2& p_menu_size) const {
    constexpr float MARGIN = 6.0f;
    Vector2 vp = _get_viewport_size();

    float x = p_position.x;
    float y = p_position.y;

    // invierte hacia la izquierda si se desborda por el borde derecho
    if (x + p_menu_size.x > vp.x - MARGIN) {
        x = p_position.x - p_menu_size.x;
    }

    // invierte hacia arriba si se desborda por el borde inferior
    if (y + p_menu_size.y > vp.y - MARGIN) {
        y = p_position.y - p_menu_size.y;
    }

    // asegura que el rectangulo completo permanezca dentro del viewport
    float max_x = std::max(MARGIN, vp.x - p_menu_size.x - MARGIN);
    float max_y = std::max(MARGIN, vp.y - p_menu_size.y - MARGIN);
    x = std::clamp(x, MARGIN, max_x);
    y = std::clamp(y, MARGIN, max_y);

    return Vector2(std::floor(x), std::floor(y));
}

void PopupMenu::_recalculate_size() {
    Ref<FontResource> active_font = get_theme_font("font");
    float max_w = 150.0f;
    float total_h = 8.0f;

    for (const auto& item : items) {
        if (item.is_separator()) {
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
    item.flags = PopupMenuItem::FLAG_CHECKABLE | (p_checked ? PopupMenuItem::FLAG_CHECKED : 0u);
    items.push_back(std::move(item));
    _recalculate_size();
}

void PopupMenu::add_separator() {
    PopupMenuItem sep;
    sep.flags = PopupMenuItem::FLAG_SEPARATOR;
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
    uint8_t& f = items[static_cast<size_t>(p_idx)].flags;
    if (p_disabled) f |= PopupMenuItem::FLAG_DISABLED;
    else            f &= static_cast<uint8_t>(~PopupMenuItem::FLAG_DISABLED);
    queue_redraw();
}

void PopupMenu::set_item_checked(int p_idx, bool p_checked) {
    if (p_idx < 0 || p_idx >= static_cast<int>(items.size())) return;
    uint8_t& f = items[static_cast<size_t>(p_idx)].flags;
    if (p_checked) f |= PopupMenuItem::FLAG_CHECKED;
    else           f &= static_cast<uint8_t>(~PopupMenuItem::FLAG_CHECKED);
    queue_redraw();
}

bool PopupMenu::is_item_checked(int p_idx) const {
    if (p_idx < 0 || p_idx >= static_cast<int>(items.size())) return false;
    return items[static_cast<size_t>(p_idx)].is_checked();
}

void PopupMenu::popup(const Vector2& p_position) {
    _recalculate_size();
    set_position(_fit_position_in_viewport(p_position, get_size()));
    set_visible(true);
    hovered_index = -1;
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
    if (p_font.is_valid()) add_theme_font_override("font", p_font);
    else                   remove_theme_font_override("font");
}

Ref<FontResource> PopupMenu::get_font() const {
    return get_theme_font("font");
}

int PopupMenu::_get_item_at_y(float p_local_y) const {
    float cur_y = 4.0f;
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        bool is_sep = items[static_cast<size_t>(i)].is_separator();
        float h = is_sep ? separator_height : item_height;
        if (p_local_y >= cur_y && p_local_y < cur_y + h) {
            return is_sep ? -1 : i;
        }
        cur_y += h;
    }
    return -1;
}

void PopupMenu::_activate_item(int p_idx) {
    if (p_idx < 0 || p_idx >= static_cast<int>(items.size())) return;
    PopupMenuItem& item = items[static_cast<size_t>(p_idx)];
    if (item.is_separator() || item.is_disabled()) return;

    if (item.is_checkable()) {
        item.flags ^= PopupMenuItem::FLAG_CHECKED;
    }

    int64_t pressed_id = item.id;
    hide_popup();
    emit_signal("id_pressed");
    if (on_id_pressed_cb) on_id_pressed_cb(pressed_id);
}

void PopupMenu::_input(const Variant& p_event) {
    (void)p_event;
    if (!is_visible()) return;

    const Input::Event& ev = Input::get_current_event();
    Rect2 rect = get_global_rect();
    Vector2 mouse_pos = Input::get_mouse_position();

    // cierra el menu emergente al presionar escape
    if (ev.type == Input::EventType::Key && ev.pressed && ev.key == Key::Escape) {
        hide_popup();
        Input::set_input_as_handled();
        return;
    }

    if (ev.type == Input::EventType::MouseMotion) {
        int next_hover = rect.has_point(mouse_pos)
            ? _get_item_at_y(mouse_pos.y - rect.position.y)
            : -1;
        if (next_hover != hovered_index) {
            hovered_index = next_hover;
            queue_redraw();
        }
        return;
    }

    if (ev.type == Input::EventType::MouseButton && ev.pressed && !Input::is_input_handled()) {
        if (rect.has_point(mouse_pos)) {
            hovered_index = _get_item_at_y(mouse_pos.y - rect.position.y);
            if (ev.mouse_button == MouseButton::Left && hovered_index >= 0) {
                _activate_item(hovered_index);
            }
            Input::set_input_as_handled();
        } else if (ev.mouse_button == MouseButton::Left || ev.mouse_button == MouseButton::Right) {
            hide_popup();
        }
    }
}

void PopupMenu::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry || !is_visible()) return;

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();
    Ref<FontResource> active_font = get_theme_font("font");

    // dibuja fondo usando el stylebox panel del tema o respaldo oscuro
    Ref<StyleBox> panel_sb = get_theme_stylebox("panel");
    if (panel_sb.is_valid()) {
        panel_sb->draw(p_geometry, rect, mod);
    } else {
        p_geometry->draw_rect(rect, Color(0.11f, 0.12f, 0.16f, 0.98f) * mod, true);
        p_geometry->draw_rect(rect, Color(0.28f, 0.32f, 0.40f, 1.0f) * mod, false, 1.0f);
    }

    Ref<StyleBox> hover_sb = get_theme_stylebox("hover");
    Color col_text = has_theme_color_override("font_color")
        ? get_theme_color("font_color") : Color(0.94f, 0.95f, 0.98f, 1.0f);
    Color col_disabled = has_theme_color_override("font_disabled_color")
        ? get_theme_color("font_disabled_color") : Color(0.55f, 0.58f, 0.65f, 0.55f);
    Color col_shortcut = has_theme_color_override("font_accelerator_color")
        ? get_theme_color("font_accelerator_color") : Color(0.60f, 0.65f, 0.74f, 0.90f);

    float cur_y = rect.position.y + 4.0f;
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        const PopupMenuItem& item = items[static_cast<size_t>(i)];

        if (item.is_separator()) {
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
        if (i == hovered_index && !item.is_disabled()) {
            if (hover_sb.is_valid()) hover_sb->draw(p_geometry, row_r, mod);
            else                     p_geometry->draw_rect(row_r, Color(0.20f, 0.45f, 0.78f, 1.0f) * mod, true);
        }

        if (active_font.is_valid()) {
            Color text_col = item.is_disabled() ? col_disabled : col_text;
            Vector2 text_sz = active_font->get_string_size(item.text);
            float text_y = std::floor(cur_y + (item_height - text_sz.y) * 0.5f);

            if (item.is_checkable() && item.is_checked()) {
                active_font->draw_text(p_geometry, Vector2(std::floor(rect.position.x + 9.0f), text_y), "*", text_col * mod);
            }

            active_font->draw_text(p_geometry, Vector2(std::floor(rect.position.x + 24.0f), text_y), item.text, text_col * mod);

            if (!item.shortcut_text.empty()) {
                Vector2 sc_sz = active_font->get_string_size(item.shortcut_text);
                active_font->draw_text(
                    p_geometry,
                    Vector2(std::floor(rect.position.x + rect.size.x - sc_sz.x - 10.0f), text_y),
                    item.shortcut_text,
                    col_shortcut * mod
                );
            }
        }

        cur_y += item_height;
    }
}

void PopupMenu::_bind_methods() {
    // elementos de tema equivalentes a popupmenu
    ClassDB::bind_theme_color<PopupMenu>("font_color");
    ClassDB::bind_theme_color<PopupMenu>("font_disabled_color");
    ClassDB::bind_theme_color<PopupMenu>("font_accelerator_color");
    ClassDB::bind_theme_font<PopupMenu>("font");
    ClassDB::bind_theme_font_size<PopupMenu>("font_size");
    ClassDB::bind_theme_stylebox<PopupMenu>("panel");
    ClassDB::bind_theme_stylebox<PopupMenu>("hover");

    ClassDB::bind_method("clear",      &PopupMenu::clear,      "Items");
    ClassDB::bind_method("hide_popup", &PopupMenu::hide_popup, "Popup");

    ClassDB::add_signal<PopupMenu>("id_pressed", {}, "Input");
    ClassDB::add_signal<PopupMenu>("popup_hide", {}, "Popup");
}

/*menubar*/

MenuBar::MenuBar(const String& p_name) : Interface(p_name) {
    set_size(Vector2(640.0f, bar_height));
    set_process_input(true);
}

PopupMenu* MenuBar::add_menu(const String& p_title) {
    PopupMenu* menu = new PopupMenu(p_title);
    add_child(menu);
    queue_redraw();
    return menu;
}

void MenuBar::close_all_menus() {
    for (size_t i = 0; i < get_child_count(); ++i) {
        if (PopupMenu* menu = Object::cast_to<PopupMenu>(get_child(i))) {
            menu->hide_popup();
        }
    }
    if (active_menu != -1) {
        active_menu = -1;
        queue_redraw();
    }
}

void MenuBar::set_font(const Ref<FontResource>& p_font) {
    if (p_font.is_valid()) add_theme_font_override("font", p_font);
    else                   remove_theme_font_override("font");
}

Ref<FontResource> MenuBar::get_font() const {
    return get_theme_font("font");
}

Vector2 MenuBar::get_minimum_size() const {
    Vector2 custom = get_custom_minimum_size();
    return Vector2(std::max(120.0f, custom.x), std::max(bar_height, custom.y));
}

void MenuBar::_input(const Variant& p_event) {
    (void)p_event;
    if (!is_visible_in_tree()) return;

    const Input::Event& ev = Input::get_current_event();
    if (ev.type != Input::EventType::MouseMotion &&
        !(ev.type == Input::EventType::MouseButton && ev.mouse_button == MouseButton::Left && ev.pressed)) {
        return;
    }

    Rect2 rect = get_global_rect();
    Vector2 mouse_pos = Input::get_mouse_position();
    Ref<FontResource> active_font = get_theme_font("font");

    bool active_still_open = false;
    int menu_idx = 0;
    float x = rect.position.x + 4.0f;
    int next_hover = -1;

    for (size_t i = 0; i < get_child_count(); ++i) {
        PopupMenu* menu = Object::cast_to<PopupMenu>(get_child(i));
        if (!menu) continue;

        if (menu_idx == active_menu && menu->is_open()) {
            active_still_open = true;
        }

        float w = active_font.is_valid() ? std::ceil(active_font->get_string_size(menu->get_name()).x + 20.0f) : 64.0f;
        Rect2 item_r(x, rect.position.y, w, rect.size.y);

        if (item_r.has_point(mouse_pos)) {
            next_hover = menu_idx;
            // al mover el cursor sobre otro menu mientras uno esta abierto cambia automaticamente
            if (ev.type == Input::EventType::MouseMotion && active_menu >= 0 && active_menu != next_hover) {
                close_all_menus();
                active_menu = next_hover;
                hovered_menu = next_hover;
                menu->popup(Vector2(item_r.position.x, rect.position.y + rect.size.y));
                queue_redraw();
                return;
            }
            if (ev.type == Input::EventType::MouseButton && ev.pressed && !Input::is_input_handled()) {
                if (active_menu == next_hover) {
                    close_all_menus();
                } else {
                    close_all_menus();
                    active_menu = next_hover;
                    menu->popup(Vector2(item_r.position.x, rect.position.y + rect.size.y));
                }
                hovered_menu = next_hover;
                queue_redraw();
                Input::set_input_as_handled();
                return;
            }
        }

        x += w + 2.0f;
        menu_idx++;
    }

    bool changed = (next_hover != hovered_menu);
    hovered_menu = next_hover;

    if (active_menu >= 0 && !active_still_open) {
        active_menu = -1;
        changed = true;
    }

    if (changed) {
        queue_redraw();
    }
}

void MenuBar::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();
    Ref<FontResource> active_font = get_theme_font("font");

    p_geometry->draw_rect(rect, Color(0.09f, 0.10f, 0.13f, 1.0f) * mod, true);
    p_geometry->draw_line(
        Vector2(rect.position.x, rect.position.y + rect.size.y),
        Vector2(rect.position.x + rect.size.x, rect.position.y + rect.size.y),
        Color(0.20f, 0.23f, 0.29f, 1.0f) * mod, 1.0f
    );

    Color col_text = has_theme_color_override("font_color")
        ? get_theme_color("font_color") : Color(0.92f, 0.94f, 0.98f, 1.0f);

    int menu_idx = 0;
    float x = rect.position.x + 4.0f;

    for (size_t i = 0; i < get_child_count(); ++i) {
        PopupMenu* menu = Object::cast_to<PopupMenu>(get_child(i));
        if (!menu) continue;

        const String& title = menu->get_name();
        Vector2 text_sz = active_font.is_valid() ? active_font->get_string_size(title) : Vector2::ZERO;
        float w = active_font.is_valid() ? std::ceil(text_sz.x + 20.0f) : 64.0f;
        Rect2 item_r(x, rect.position.y, w, rect.size.y);

        if (menu_idx == active_menu && menu->is_open()) {
            p_geometry->draw_rect(item_r, Color(0.20f, 0.45f, 0.78f, 1.0f) * mod, true);
        } else if (menu_idx == hovered_menu) {
            p_geometry->draw_rect(item_r, Color(0.16f, 0.19f, 0.25f, 1.0f) * mod, true);
        }

        if (active_font.is_valid()) {
            Vector2 pos(
                std::floor(item_r.position.x + (item_r.size.x - text_sz.x) * 0.5f),
                std::floor(item_r.position.y + (item_r.size.y - text_sz.y) * 0.5f)
            );
            active_font->draw_text(p_geometry, pos, title, col_text * mod);
        }

        x += w + 2.0f;
        menu_idx++;
    }
}

void MenuBar::_bind_methods() {
    // elementos de tema equivalentes a menubar
    ClassDB::bind_theme_color<MenuBar>("font_color");
    ClassDB::bind_theme_font<MenuBar>("font");
    ClassDB::bind_theme_font_size<MenuBar>("font_size");
    ClassDB::bind_theme_stylebox<MenuBar>("normal");
    ClassDB::bind_theme_stylebox<MenuBar>("hover");
    ClassDB::bind_theme_stylebox<MenuBar>("pressed");

    ClassDB::bind_method("close_all_menus", &MenuBar::close_all_menus, "Menus");
}