// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/separator.h"
#include "core/class_db.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cmath>

/*ciclo de vida*/

Separator::Separator(const String& p_name, bool p_vertical)
    : Interface(p_name), vertical(p_vertical) {
    set_mouse_filter(MouseFilter::Ignore);
    set_size(p_vertical ? Vector2(6.0f, 40.0f) : Vector2(40.0f, 6.0f));
}

/*propiedades*/

void Separator::set_vertical(bool p_vertical) {
    if (vertical != p_vertical) {
        vertical = p_vertical;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Separator::set_color(const Color& p_color) {
    if (color != p_color) {
        color = p_color;
        queue_redraw();
    }
}

void Separator::set_thickness(float p_thickness) {
    float clamped = std::max(1.0f, p_thickness);
    if (thickness != clamped) {
        thickness = clamped;
        _invalidate_global_rect();
        queue_redraw();
    }
}

/*render y geometria*/

Vector2 Separator::get_minimum_size() const {
    Vector2 min_sz = get_custom_minimum_size();
    int sep_cfg = get_theme_constant("separation");
    float min_span = std::max(thickness + 4.0f, static_cast<float>(std::max(0, sep_cfg)));

    if (vertical) {
        return Vector2(std::max(min_sz.x, min_span), min_sz.y);
    }
    return Vector2(min_sz.x, std::max(min_sz.y, min_span));
}

void Separator::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();

    // usa el stylebox separator del tema si existe; de lo contrario dibuja linea simple
    Ref<StyleBox> sep_sb = get_theme_stylebox("separator");
    if (sep_sb.is_valid()) {
        sep_sb->draw(p_geometry, rect, mod);
        return;
    }

    Color col = color * mod;
    if (vertical) {
        float x = std::floor(rect.position.x + rect.size.x * 0.5f);
        p_geometry->draw_line(Vector2(x, rect.position.y), Vector2(x, rect.position.y + rect.size.y), col, thickness);
    } else {
        float y = std::floor(rect.position.y + rect.size.y * 0.5f);
        p_geometry->draw_line(Vector2(rect.position.x, y), Vector2(rect.position.x + rect.size.x, y), col, thickness);
    }
}

/*registro de clase*/

void Separator::_bind_methods() {
    ClassDB::add_property_group<Separator>("Separator");
    ClassDB::add_property("vertical",  &Separator::set_vertical,  &Separator::is_vertical);
    ClassDB::add_property("color",     &Separator::set_color,     &Separator::get_color);
    ClassDB::add_property("thickness", &Separator::set_thickness, &Separator::get_thickness);

    // elementos de tema equivalentes a separator en godot
    ClassDB::bind_theme_constant<Separator>("separation");
    ClassDB::bind_theme_stylebox<Separator>("separator");
}

void HSeparator::_bind_methods() {}
void VSeparator::_bind_methods() {}