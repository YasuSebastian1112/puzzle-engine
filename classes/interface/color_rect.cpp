// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/color_rect.h"
#include "core/class_db.h"
#include "globals/rendering_global/device/rendering_geometry.h"

/*ciclo de vida*/

ColorRect::ColorRect(const String& p_name) : Interface(p_name) {
    set_size(Vector2(40.0f, 40.0f));
}

/*propiedades*/

void ColorRect::set_color(const Color& p_color) {
    if (color != p_color) {
        color = p_color;
        queue_redraw();
    }
}

/*render*/

void ColorRect::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;
    p_geometry->draw_rect(get_global_rect(), color * get_global_modulate(), true);
}

/*registro de clase*/

void ColorRect::_bind_methods() {
    ClassDB::add_property_group<ColorRect>("ColorRect");
    ClassDB::add_property("color", &ColorRect::set_color, &ColorRect::get_color);
}