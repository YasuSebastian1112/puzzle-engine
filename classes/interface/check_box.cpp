// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/check_box.h"
#include "core/class_db.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cmath>

/*ciclo de vida*/

CheckBox::CheckBox(const String& p_name) : Button(p_name) {
    set_text("CheckBox");
    set_size(Vector2(120.0f, 28.0f));
}

/*propiedades*/

void CheckBox::set_button_pressed(bool p_pressed) {
    if (button_pressed != p_pressed) {
        button_pressed = p_pressed;
        queue_redraw();
        emit_signal("toggled");
        if (on_toggled_callback) on_toggled_callback(button_pressed);
    }
}

void CheckBox::set_box_size(float p_size) {
    float clamped = std::max(10.0f, p_size);
    if (box_size != clamped) {
        box_size = clamped;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void CheckBox::set_separation(float p_sep) {
    float clamped = std::max(0.0f, p_sep);
    if (separation != clamped) {
        separation = clamped;
        _invalidate_global_rect();
        queue_redraw();
    }
}

/*entrada y render*/

void CheckBox::_on_pressed() {
    set_button_pressed(!button_pressed);
    Button::_on_pressed();
}

void CheckBox::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod  = get_global_modulate();
    float v_off = static_cast<float>(get_theme_constant("check_v_offset"));

    float box_y = std::floor(rect.position.y + (rect.size.y - box_size) * 0.5f + v_off);
    Rect2 box_rect(rect.position.x + 2.0f, box_y, box_size, box_size);

    // busca iconos de tema segun estado (checked / unchecked / disabled)
    Ref<Texture> state_icon;
    if (is_disabled()) {
        state_icon = get_theme_icon(button_pressed ? "checked_disabled" : "unchecked_disabled");
    }
    if (!state_icon.is_valid()) {
        state_icon = get_theme_icon(button_pressed ? "checked" : "unchecked");
    }

    if (state_icon.is_valid() && state_icon->is_valid()) {
        p_geometry->push_quad(
            Vector2(box_rect.position.x, box_rect.position.y),
            Vector2(box_rect.position.x + box_rect.size.x, box_rect.position.y),
            Vector2(box_rect.position.x + box_rect.size.x, box_rect.position.y + box_rect.size.y),
            Vector2(box_rect.position.x, box_rect.position.y + box_rect.size.y),
            Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(1.0f, 1.0f), Vector2(0.0f, 1.0f),
            Color::white() * mod,
            state_icon->get_rid()
        );
    } else {
        // respaldo vectorial cuando el tema no define texturas de casilla
        Color bg_color(0.14f, 0.16f, 0.20f, 1.0f);
        Color border_color(0.38f, 0.42f, 0.50f, 1.0f);

        if (is_disabled()) {
            bg_color = Color(0.10f, 0.10f, 0.12f, 0.6f);
            border_color = Color(0.24f, 0.26f, 0.30f, 0.5f);
        } else if (button_pressed) {
            bg_color = Color(0.16f, 0.52f, 0.86f, 1.0f);
            border_color = Color(0.32f, 0.70f, 1.00f, 1.0f);
        } else if (get_draw_mode() == DrawMode::Hover) {
            bg_color = Color(0.20f, 0.23f, 0.29f, 1.0f);
            border_color = Color(0.52f, 0.58f, 0.68f, 1.0f);
        }

        p_geometry->draw_rect(box_rect, bg_color * mod, true);
        p_geometry->draw_rect(box_rect, border_color * mod, false, has_focus() ? 2.0f : 1.0f);

        if (button_pressed) {
            float pad = std::floor(box_size * 0.26f);
            Rect2 inner(
                box_rect.position.x + pad,
                box_rect.position.y + pad,
                box_size - pad * 2.0f,
                box_size - pad * 2.0f
            );
            p_geometry->draw_rect(inner, Color::white() * mod, true);
        }
    }

    // reutiliza la cache de tamano de texto de button
    const String& label = get_text();
    if (!label.empty()) {
        Vector2 text_sz = _get_cached_text_size();
        Ref<FontResource> active_font = get_theme_font("font");
        if (active_font.is_valid()) {
            Vector2 text_pos(
                std::floor(box_rect.position.x + box_size + separation),
                std::floor(rect.position.y + (rect.size.y - text_sz.y) * 0.5f)
            );
            Color text_col = is_disabled()
                ? get_theme_color("font_disabled_color")
                : (get_draw_mode() == DrawMode::Hover ? get_theme_color("font_hover_color") : get_theme_color("font_color"));
            active_font->draw_text(p_geometry, text_pos, label, text_col * mod);
        }
    }
}

Vector2 CheckBox::get_minimum_size() const {
    Vector2 min_sz = get_custom_minimum_size();
    float w = box_size + 4.0f;
    float h = box_size + 6.0f;

    if (!get_text().empty()) {
        Vector2 text_sz = _get_cached_text_size();
        w += separation + text_sz.x + 6.0f;
        h = std::max(h, text_sz.y + 6.0f);
    }

    return Vector2(std::max(min_sz.x, w), std::max(min_sz.y, h));
}

/*registro de clase*/

void CheckBox::_bind_methods() {
    ClassDB::add_property_group<CheckBox>("CheckBox");
    ClassDB::add_property("button_pressed", &CheckBox::set_button_pressed, &CheckBox::is_button_pressed);
    ClassDB::add_property("box_size",       &CheckBox::set_box_size,       &CheckBox::get_box_size);
    ClassDB::add_property("separation",     &CheckBox::set_separation,     &CheckBox::get_separation);

    // elementos de tema propios de checkbox (hereda los de button automaticamente)
    ClassDB::bind_theme_constant<CheckBox>("check_v_offset");
    ClassDB::bind_theme_icon<CheckBox>("checked");
    ClassDB::bind_theme_icon<CheckBox>("unchecked");
    ClassDB::bind_theme_icon<CheckBox>("checked_disabled");
    ClassDB::bind_theme_icon<CheckBox>("unchecked_disabled");

    ClassDB::add_signal<CheckBox>("toggled", {}, "Input");
}