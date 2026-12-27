// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/label.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "core/class_db.h"
#include <algorithm>
#include <cmath>

/*ciclo de vida*/

Label::Label(const String& p_name)
    : Interface(p_name) {
}

void Label::_on_theme_changed() {
    label_flags |= FLAG_TEXT_SIZE_DIRTY;
    _invalidate_global_rect();
    queue_redraw();
}

Vector2 Label::_get_cached_text_size() const {
    if (text.empty()) return Vector2::ZERO;
    if (label_flags & FLAG_TEXT_SIZE_DIRTY) {
        Ref<FontResource> active_font = get_theme_font("font");
        cached_text_size = active_font.is_valid() ? active_font->get_string_size(text) : Vector2::ZERO;
        label_flags &= static_cast<uint8_t>(~FLAG_TEXT_SIZE_DIRTY);
    }
    return cached_text_size;
}

/*propiedades*/

void Label::set_text(const String& p_text) {
    if (text != p_text) {
        text = p_text;
        label_flags |= FLAG_TEXT_SIZE_DIRTY;
        _invalidate_global_rect();
        queue_redraw();
        emit_signal("text_changed");
    }
}

void Label::set_horizontal_alignment(HorizontalAlignment p_alignment) {
    if (h_align != p_alignment) {
        h_align = p_alignment;
        queue_redraw();
    }
}

void Label::set_vertical_alignment(VerticalAlignment p_alignment) {
    if (v_align != p_alignment) {
        v_align = p_alignment;
        queue_redraw();
    }
}

/*atajos sobre theme overrides*/

void Label::set_font(const Ref<FontResource>& p_font) {
    if (p_font.is_valid()) add_theme_font_override("font", p_font);
    else                   remove_theme_font_override("font");
}

Ref<FontResource> Label::get_font() const {
    return get_theme_font("font");
}

void Label::set_font_color(const Color& p_color) {
    add_theme_color_override("font_color", p_color);
}

Color Label::get_font_color() const {
    return get_theme_color("font_color");
}

/*layout y render*/

Vector2 Label::get_minimum_size() const {
    Vector2 min_sz = get_custom_minimum_size();
    if (!text.empty()) {
        Vector2 text_sz = _get_cached_text_size();
        min_sz.x = std::max(min_sz.x, text_sz.x);
        min_sz.y = std::max(min_sz.y, text_sz.y);
    }

    Ref<StyleBox> normal_sb = get_theme_stylebox("normal");
    if (normal_sb.is_valid()) {
        min_sz += normal_sb->get_minimum_size();
    }
    return min_sz;
}

void Label::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 global_rect = get_global_rect();
    Color mod = get_global_modulate();

    // dibuja estilo de fondo si existe en el tema o en los overrides
    Ref<StyleBox> normal_sb = get_theme_stylebox("normal");
    if (normal_sb.is_valid()) {
        normal_sb->draw(p_geometry, global_rect, mod);
    }

    if (has_focus()) {
        Ref<StyleBox> focus_sb = get_theme_stylebox("focus");
        if (focus_sb.is_valid()) {
            focus_sb->draw(p_geometry, global_rect, mod);
        }
    }

    if (text.empty()) return;

    Ref<FontResource> active_font = get_theme_font("font");
    if (!active_font.is_valid()) return;

    Vector2 text_size = _get_cached_text_size();
    Vector2 draw_pos = global_rect.position;

    switch (h_align) {
        case ALIGN_CENTER: draw_pos.x += (global_rect.size.x - text_size.x) * 0.5f; break;
        case ALIGN_RIGHT:  draw_pos.x += global_rect.size.x - text_size.x; break;
        case ALIGN_LEFT:
        default: break;
    }

    switch (v_align) {
        case VALIGN_CENTER: draw_pos.y += (global_rect.size.y - text_size.y) * 0.5f; break;
        case VALIGN_BOTTOM: draw_pos.y += global_rect.size.y - text_size.y; break;
        case VALIGN_TOP:
        default: break;
    }

    draw_pos.x = std::floor(draw_pos.x);
    draw_pos.y = std::floor(draw_pos.y);

    // dibuja sombra de texto si se definio font_shadow_color con alfa positivo
    if (has_theme_color_override("font_shadow_color")) {
        Color shadow_col = get_theme_color("font_shadow_color");
        if (shadow_col.a > 0.0f) {
            float ox = static_cast<float>(get_theme_constant("shadow_offset_x"));
            float oy = static_cast<float>(get_theme_constant("shadow_offset_y"));
            active_font->draw_text(p_geometry, draw_pos + Vector2(ox, oy), text, shadow_col * mod);
        }
    }

    Color font_col = get_theme_color("font_color");
    active_font->draw_text(p_geometry, draw_pos, text, font_col * mod);
}

/*registro de clase*/

void Label::_bind_methods() {
    ClassDB::add_property_group<Label>("Label");
    ClassDB::add_property("text",                 &Label::set_text,                 &Label::get_text);
    ClassDB::add_property("horizontal_alignment", &Label::set_horizontal_alignment, &Label::get_horizontal_alignment, PropertyHint::Enum, "HorizontalAlignment");
    ClassDB::add_property("vertical_alignment",   &Label::set_vertical_alignment,   &Label::get_vertical_alignment,   PropertyHint::Enum, "VerticalAlignment");

    // elementos de tema equivalentes a label en godot
    ClassDB::bind_theme_color<Label>("font_color");
    ClassDB::bind_theme_color<Label>("font_shadow_color");
    ClassDB::bind_theme_color<Label>("font_outline_color");

    ClassDB::bind_theme_constant<Label>("line_spacing");
    ClassDB::bind_theme_constant<Label>("paragraph_spacing");
    ClassDB::bind_theme_constant<Label>("shadow_offset_x");
    ClassDB::bind_theme_constant<Label>("shadow_offset_y");
    ClassDB::bind_theme_constant<Label>("outline_size");
    ClassDB::bind_theme_constant<Label>("shadow_outline_size");

    ClassDB::bind_theme_font<Label>("font");
    ClassDB::bind_theme_font_size<Label>("font_size");

    ClassDB::bind_theme_stylebox<Label>("normal");
    ClassDB::bind_theme_stylebox<Label>("focus");

    ClassDB::bind_enum_constant<Label>("HorizontalAlignment", "ALIGN_LEFT",   ALIGN_LEFT);
    ClassDB::bind_enum_constant<Label>("HorizontalAlignment", "ALIGN_CENTER", ALIGN_CENTER);
    ClassDB::bind_enum_constant<Label>("HorizontalAlignment", "ALIGN_RIGHT",  ALIGN_RIGHT);

    ClassDB::bind_enum_constant<Label>("VerticalAlignment", "VALIGN_TOP",    VALIGN_TOP);
    ClassDB::bind_enum_constant<Label>("VerticalAlignment", "VALIGN_CENTER", VALIGN_CENTER);
    ClassDB::bind_enum_constant<Label>("VerticalAlignment", "VALIGN_BOTTOM", VALIGN_BOTTOM);

    ClassDB::add_signal<Label>("text_changed", {}, "Label");
}