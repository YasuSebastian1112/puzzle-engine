// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/option_button.h"
#include "globals/input/input.h"
#include "core/class_db.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cmath>

/*ciclo de vida*/

OptionButton::OptionButton(const String& p_name) : Button(p_name) {
    set_text("");
    set_size(Vector2(160.0f, 32.0f));
}

/*gestion de elementos*/

void OptionButton::add_item(const String& p_label, int64_t p_id) {
    OptionItem item;
    item.text = p_label;
    item.id = (p_id < 0) ? static_cast<int64_t>(items.size()) : p_id;
    items.push_back(std::move(item));

    if (selected_index == -1) {
        select(0);
    }
}

void OptionButton::clear() {
    items.clear();
    selected_index = -1;
    hovered_item = -1;
    popup_open = false;
    set_text("");
    queue_redraw();
}

void OptionButton::populate_from_enum(const String& p_class_name, const String& p_enum_name) {
    clear();
    auto constants = ClassDB::get_singleton().get_enum_constants(p_class_name, p_enum_name);
    for (const auto& c : constants) {
        add_item(c.name, c.value);
    }
}

String OptionButton::get_item_text(int p_idx) const {
    if (p_idx < 0 || p_idx >= static_cast<int>(items.size())) return "";
    return items[static_cast<size_t>(p_idx)].text;
}

int64_t OptionButton::get_item_id(int p_idx) const {
    if (p_idx < 0 || p_idx >= static_cast<int>(items.size())) return -1;
    return items[static_cast<size_t>(p_idx)].id;
}

/*seleccion*/

void OptionButton::select(int p_idx) {
    if (p_idx < 0 || p_idx >= static_cast<int>(items.size())) return;
    if (items[static_cast<size_t>(p_idx)].disabled) return;

    if (selected_index != p_idx) {
        selected_index = p_idx;
        set_text(items[static_cast<size_t>(p_idx)].text);
        queue_redraw();
        emit_signal("item_selected");
        if (on_item_selected_callback) on_item_selected_callback(selected_index);
    } else {
        set_text(items[static_cast<size_t>(p_idx)].text);
    }
}

int64_t OptionButton::get_selected_id() const {
    return get_item_id(selected_index);
}

Rect2 OptionButton::_get_popup_rect(const Rect2& p_btn_rect) const {
    float total_h = static_cast<float>(items.size()) * item_height;
    return Rect2(p_btn_rect.position.x, p_btn_rect.position.y + p_btn_rect.size.y + 2.0f, p_btn_rect.size.x, total_h);
}

bool OptionButton::has_overlay_point(const Vector2& p_point) const {
    if (!popup_open || items.empty()) return false;
    return _get_popup_rect(get_global_rect()).has_point(p_point);
}

/*procesamiento y render*/

bool OptionButton::_consumes_focus_navigation(Side p_side) const {
    return popup_open && (p_side == Side::Top || p_side == Side::Bottom);
}

void OptionButton::_process(float p_delta) {
    bool was_pressed = (get_draw_mode() == DrawMode::Pressed);
    Button::_process(p_delta);

    if (is_disabled() || !is_visible_in_tree() || items.empty()) {
        popup_open = false;
        return;
    }

    Rect2 btn_rect = get_global_rect();
    Vector2 mouse_pos = Input::get_mouse_position();

    if (popup_open) {
        Rect2 popup_r = _get_popup_rect(btn_rect);

        if (popup_r.has_point(mouse_pos)) {
            int idx = static_cast<int>((mouse_pos.y - popup_r.position.y) / item_height);
            hovered_item = std::clamp(idx, 0, std::max(0, get_item_count() - 1));
        } else {
            hovered_item = -1;
        }

        if (Input::is_mouse_button_just_pressed(MouseButton::Left)) {
            if (hovered_item >= 0) {
                select(hovered_item);
            }
            popup_open = false;
            return;
        }

        if (Input::is_key_just_pressed(Key::Escape)) {
            popup_open = false;
            return;
        }

        // Navegacion por teclado dentro de la lista desplegada
        if (has_focus()) {
            if (Input::is_action_just_pressed("ui_down")) {
                hovered_item = (hovered_item + 1) % get_item_count();
            } else if (Input::is_action_just_pressed("ui_up")) {
                hovered_item = (hovered_item - 1 + get_item_count()) % get_item_count();
            } else if (Input::is_action_just_released("ui_accept")) {
                if (hovered_item >= 0) select(hovered_item);
                popup_open = false;
            }
        }
        return;
    }

    // Abre la lista desplegable al completar el clic o confirmar por teclado
    bool clicked  = was_pressed && is_mouse_hovered() && Input::is_mouse_button_just_released(MouseButton::Left);
    bool accepted = was_pressed && has_focus() && Input::is_action_just_released("ui_accept");
    if (clicked || accepted) {
        popup_open = true;
        hovered_item = selected_index;
    }
}

void OptionButton::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Button::_draw(p_geometry);

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();
    Ref<FontResource> active_font = get_font().is_valid() ? get_font() : FontResource::get_default_font(15);

    // Indicador visual desplegable en el extremo derecho del boton
    if (active_font.is_valid()) {
        String arrow = popup_open ? "^" : "v";
        Vector2 arrow_sz = active_font->get_string_size(arrow);
        Vector2 arrow_pos(
            std::floor(rect.position.x + rect.size.x - arrow_sz.x - 10.0f),
            std::floor(rect.position.y + (rect.size.y - arrow_sz.y) * 0.5f)
        );
        active_font->draw_text(p_geometry, arrow_pos, arrow, Color(0.80f, 0.85f, 0.92f, 1.0f) * mod);
    }
}

void OptionButton::_draw_overlay(RenderingGeometry* p_geometry) {
    if (!p_geometry || !popup_open || items.empty()) return;

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();
    Ref<FontResource> active_font = get_font().is_valid() ? get_font() : FontResource::get_default_font(15);

    // Renderiza la lista flotante sobre el resto de la interfaz
    Rect2 popup_r = _get_popup_rect(rect);
    p_geometry->draw_rect(popup_r, Color(0.12f, 0.14f, 0.18f, 0.98f) * mod, true);
    p_geometry->draw_rect(popup_r, Color(0.32f, 0.54f, 0.85f, 1.0f) * mod, false, 1.0f);

    for (int i = 0; i < get_item_count(); ++i) {
        Rect2 row_r(popup_r.position.x, popup_r.position.y + i * item_height, popup_r.size.x, item_height);

        if (i == hovered_item) {
            p_geometry->draw_rect(row_r, Color(0.20f, 0.45f, 0.78f, 1.0f) * mod, true);
        } else if (i == selected_index) {
            p_geometry->draw_rect(row_r, Color(0.18f, 0.24f, 0.34f, 1.0f) * mod, true);
        }

        if (active_font.is_valid()) {
            const String& label = items[static_cast<size_t>(i)].text;
            Vector2 text_sz = active_font->get_string_size(label);
            Vector2 text_pos(
                std::floor(row_r.position.x + 10.0f),
                std::floor(row_r.position.y + (row_r.size.y - text_sz.y) * 0.5f)
            );
            active_font->draw_text(p_geometry, text_pos, label, Color(0.95f, 0.95f, 0.98f, 1.0f) * mod);
        }
    }
}

/*registro de clase*/

void OptionButton::_bind_methods() {
    ClassDB::add_property_group<OptionButton>("OptionButton");
    ClassDB::add_property("selected", &OptionButton::select, &OptionButton::get_selected);

    ClassDB::bind_method("clear", &OptionButton::clear, "Items");

    ClassDB::add_signal<OptionButton>("item_selected", {}, "Input");
}