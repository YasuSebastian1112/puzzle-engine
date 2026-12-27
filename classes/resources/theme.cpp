// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/resources/theme.h"
#include "core/class_db.h"
#include <algorithm>

/*estado estatico*/

Ref<Theme> Theme::s_default_theme;

/*utilidades internas*/

Ref<StyleBox> Theme::_make_flat_style(
    const Color& p_bg,
    const Color& p_border,
    float p_border_w,
    float p_radius,
    bool p_draw_center
) {
    StyleBoxFlat* sb = new StyleBoxFlat();
    sb->set_bg_color(p_bg);
    sb->set_border_color(p_border);
    sb->set_border_width(p_border_w);
    sb->set_corner_radius(p_radius);
    sb->set_draw_center(p_draw_center);
    return Ref<StyleBox>(sb);
}

/*tema por defecto del motor*/

Ref<Theme> Theme::get_default() {
    if (s_default_theme.is_valid()) {
        return s_default_theme;
    }

    Theme* t = new Theme();
    t->set_name("DefaultTheme");
    t->default_font_size = 16;
    t->default_font = FontResource::get_default_font(16);

    // configuracion base para botones
    t->set_color("font_color",          "Button", Color(0.95f, 0.95f, 0.98f, 1.0f));
    t->set_color("font_hover_color",    "Button", Color(1.00f, 1.00f, 1.00f, 1.0f));
    t->set_color("font_pressed_color",  "Button", Color(0.95f, 0.97f, 1.00f, 1.0f));
    t->set_color("font_disabled_color", "Button", Color(0.65f, 0.68f, 0.74f, 0.50f));
    t->set_color("icon_normal_color",   "Button", Color::white());
    t->set_color("icon_disabled_color", "Button", Color(1.0f, 1.0f, 1.0f, 0.45f));
    t->set_constant("h_separation",     "Button", 6);
    t->set_font_size("font_size",       "Button", 16);

    t->set_stylebox("normal",   "Button", _make_flat_style(Color(0.18f, 0.20f, 0.25f, 1.0f), Color(0.32f, 0.36f, 0.44f, 1.0f), 1.0f, 4.0f));
    t->set_stylebox("hover",    "Button", _make_flat_style(Color(0.24f, 0.28f, 0.35f, 1.0f), Color(0.45f, 0.50f, 0.60f, 1.0f), 1.0f, 4.0f));
    t->set_stylebox("pressed",  "Button", _make_flat_style(Color(0.12f, 0.50f, 0.85f, 1.0f), Color(0.25f, 0.68f, 1.00f, 1.0f), 1.0f, 4.0f));
    t->set_stylebox("disabled", "Button", _make_flat_style(Color(0.12f, 0.12f, 0.15f, 0.60f), Color(0.22f, 0.24f, 0.28f, 0.50f), 1.0f, 4.0f));
    t->set_stylebox("focus",    "Button", _make_flat_style(Color(0.0f, 0.0f, 0.0f, 0.0f), Color(0.20f, 0.58f, 0.92f, 1.0f), 2.0f, 4.0f, false));

    // configuracion base para etiquetas
    t->set_color("font_color",    "Label", Color(0.92f, 0.94f, 0.98f, 1.0f));
    t->set_constant("line_spacing", "Label", 3);
    t->set_font_size("font_size", "Label", 16);

    // configuracion base para paneles y campos de texto
    t->set_stylebox("panel",  "PanelContainer", _make_flat_style(Color(0.12f, 0.14f, 0.18f, 1.0f), Color(0.24f, 0.28f, 0.36f, 1.0f), 1.0f, 4.0f));
    t->set_stylebox("normal", "LineEdit",       _make_flat_style(Color(0.10f, 0.12f, 0.16f, 1.0f), Color(0.28f, 0.32f, 0.40f, 1.0f), 1.0f, 4.0f));
    t->set_stylebox("focus",  "LineEdit",       _make_flat_style(Color(0.11f, 0.13f, 0.18f, 1.0f), Color(0.24f, 0.62f, 0.96f, 1.0f), 1.5f, 4.0f));

    s_default_theme = Ref<Theme>(t);
    return s_default_theme;
}

void Theme::clear_default() {
    s_default_theme = Ref<Theme>();
}

/*fuente y tamano base del tema*/

void Theme::set_default_font(const Ref<FontResource>& p_font) {
    default_font = p_font;
}

void Theme::set_default_font_size(int p_size) {
    default_font_size = std::max(1, p_size);
}

/*colores*/

void Theme::set_color(const String& p_name, const String& p_theme_type, const Color& p_color) {
    color_map[p_theme_type][p_name] = p_color;
}

Color Theme::get_color(const String& p_name, const String& p_theme_type) const {
    auto type_it = color_map.find(p_theme_type);
    if (type_it != color_map.end()) {
        auto it = type_it->second.find(p_name);
        if (it != type_it->second.end()) return it->second;
    }
    return Color::white();
}

bool Theme::has_color(const String& p_name, const String& p_theme_type) const {
    auto type_it = color_map.find(p_theme_type);
    return type_it != color_map.end() && type_it->second.find(p_name) != type_it->second.end();
}

void Theme::clear_color(const String& p_name, const String& p_theme_type) {
    auto type_it = color_map.find(p_theme_type);
    if (type_it != color_map.end()) {
        type_it->second.erase(p_name);
    }
}

/*constantes enteras*/

void Theme::set_constant(const String& p_name, const String& p_theme_type, int p_constant) {
    constant_map[p_theme_type][p_name] = p_constant;
}

int Theme::get_constant(const String& p_name, const String& p_theme_type) const {
    auto type_it = constant_map.find(p_theme_type);
    if (type_it != constant_map.end()) {
        auto it = type_it->second.find(p_name);
        if (it != type_it->second.end()) return it->second;
    }
    return 0;
}

bool Theme::has_constant(const String& p_name, const String& p_theme_type) const {
    auto type_it = constant_map.find(p_theme_type);
    return type_it != constant_map.end() && type_it->second.find(p_name) != type_it->second.end();
}

void Theme::clear_constant(const String& p_name, const String& p_theme_type) {
    auto type_it = constant_map.find(p_theme_type);
    if (type_it != constant_map.end()) {
        type_it->second.erase(p_name);
    }
}

/*fuentes*/

void Theme::set_font(const String& p_name, const String& p_theme_type, const Ref<FontResource>& p_font) {
    font_map[p_theme_type][p_name] = p_font;
}

Ref<FontResource> Theme::get_font(const String& p_name, const String& p_theme_type) const {
    auto type_it = font_map.find(p_theme_type);
    if (type_it != font_map.end()) {
        auto it = type_it->second.find(p_name);
        if (it != type_it->second.end() && it->second.is_valid()) return it->second;
    }
    return default_font;
}

bool Theme::has_font(const String& p_name, const String& p_theme_type) const {
    auto type_it = font_map.find(p_theme_type);
    return type_it != font_map.end() && type_it->second.find(p_name) != type_it->second.end();
}

void Theme::clear_font(const String& p_name, const String& p_theme_type) {
    auto type_it = font_map.find(p_theme_type);
    if (type_it != font_map.end()) {
        type_it->second.erase(p_name);
    }
}

/*tamanos de fuente*/

void Theme::set_font_size(const String& p_name, const String& p_theme_type, int p_font_size) {
    font_size_map[p_theme_type][p_name] = std::max(1, p_font_size);
}

int Theme::get_font_size(const String& p_name, const String& p_theme_type) const {
    auto type_it = font_size_map.find(p_theme_type);
    if (type_it != font_size_map.end()) {
        auto it = type_it->second.find(p_name);
        if (it != type_it->second.end()) return it->second;
    }
    return default_font_size;
}

bool Theme::has_font_size(const String& p_name, const String& p_theme_type) const {
    auto type_it = font_size_map.find(p_theme_type);
    return type_it != font_size_map.end() && type_it->second.find(p_name) != type_it->second.end();
}

void Theme::clear_font_size(const String& p_name, const String& p_theme_type) {
    auto type_it = font_size_map.find(p_theme_type);
    if (type_it != font_size_map.end()) {
        type_it->second.erase(p_name);
    }
}

/*iconos*/

void Theme::set_icon(const String& p_name, const String& p_theme_type, const Ref<Texture>& p_icon) {
    icon_map[p_theme_type][p_name] = p_icon;
}

Ref<Texture> Theme::get_icon(const String& p_name, const String& p_theme_type) const {
    auto type_it = icon_map.find(p_theme_type);
    if (type_it != icon_map.end()) {
        auto it = type_it->second.find(p_name);
        if (it != type_it->second.end()) return it->second;
    }
    return Ref<Texture>();
}

bool Theme::has_icon(const String& p_name, const String& p_theme_type) const {
    auto type_it = icon_map.find(p_theme_type);
    return type_it != icon_map.end() && type_it->second.find(p_name) != type_it->second.end();
}

void Theme::clear_icon(const String& p_name, const String& p_theme_type) {
    auto type_it = icon_map.find(p_theme_type);
    if (type_it != icon_map.end()) {
        type_it->second.erase(p_name);
    }
}

/*estilos*/

void Theme::set_stylebox(const String& p_name, const String& p_theme_type, const Ref<StyleBox>& p_style) {
    stylebox_map[p_theme_type][p_name] = p_style;
}

Ref<StyleBox> Theme::get_stylebox(const String& p_name, const String& p_theme_type) const {
    auto type_it = stylebox_map.find(p_theme_type);
    if (type_it != stylebox_map.end()) {
        auto it = type_it->second.find(p_name);
        if (it != type_it->second.end()) return it->second;
    }
    return Ref<StyleBox>();
}

bool Theme::has_stylebox(const String& p_name, const String& p_theme_type) const {
    auto type_it = stylebox_map.find(p_theme_type);
    return type_it != stylebox_map.end() && type_it->second.find(p_name) != type_it->second.end();
}

void Theme::clear_stylebox(const String& p_name, const String& p_theme_type) {
    auto type_it = stylebox_map.find(p_theme_type);
    if (type_it != stylebox_map.end()) {
        type_it->second.erase(p_name);
    }
}

/*limpieza*/

void Theme::clear() {
    color_map.clear();
    constant_map.clear();
    font_map.clear();
    font_size_map.clear();
    icon_map.clear();
    stylebox_map.clear();
    default_font = Ref<FontResource>();
    default_font_size = 16;
}

/*registro de clase*/

void Theme::_bind_methods() {
    ClassDB::add_property_group<Theme>("Theme");
    ClassDB::add_property("default_font",      &Theme::set_default_font,      &Theme::get_default_font);
    ClassDB::add_property("default_font_size", &Theme::set_default_font_size, &Theme::get_default_font_size);
    ClassDB::bind_method("clear", &Theme::clear, "Theme");
}