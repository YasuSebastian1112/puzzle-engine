// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/resource.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/style_box.h"
#include "classes/resources/texture.h"
#include "core/color.h"
#include <cstdint>
#include <unordered_map>
#include <vector>

class Theme : public Resource {
    CLASS_TYPE(Theme, Resource);

public:
    /*tipos y enums*/

    // categorias de elementos personalizables dentro de un tema
    enum class DataType : uint8_t {
        Color,
        Constant,
        Font,
        FontSize,
        Icon,
        StyleBox
    };

    /*ciclo de vida*/
    Theme() = default;
    virtual ~Theme() override = default;

    /*tema por defecto del motor*/
    static Ref<Theme> get_default();
    static void clear_default();

    /*fuente y tamano base del tema*/
    void set_default_font(const Ref<FontResource>& p_font);
    const Ref<FontResource>& get_default_font() const { return default_font; }

    void set_default_font_size(int p_size);
    int get_default_font_size() const { return default_font_size; }

    /*colores*/
    void set_color(const String& p_name, const String& p_theme_type, const Color& p_color);
    Color get_color(const String& p_name, const String& p_theme_type) const;
    bool has_color(const String& p_name, const String& p_theme_type) const;
    void clear_color(const String& p_name, const String& p_theme_type);

    /*constantes enteras*/
    void set_constant(const String& p_name, const String& p_theme_type, int p_constant);
    int get_constant(const String& p_name, const String& p_theme_type) const;
    bool has_constant(const String& p_name, const String& p_theme_type) const;
    void clear_constant(const String& p_name, const String& p_theme_type);

    /*fuentes*/
    void set_font(const String& p_name, const String& p_theme_type, const Ref<FontResource>& p_font);
    Ref<FontResource> get_font(const String& p_name, const String& p_theme_type) const;
    bool has_font(const String& p_name, const String& p_theme_type) const;
    void clear_font(const String& p_name, const String& p_theme_type);

    /*tamanos de fuente*/
    void set_font_size(const String& p_name, const String& p_theme_type, int p_font_size);
    int get_font_size(const String& p_name, const String& p_theme_type) const;
    bool has_font_size(const String& p_name, const String& p_theme_type) const;
    void clear_font_size(const String& p_name, const String& p_theme_type);

    /*iconos*/
    void set_icon(const String& p_name, const String& p_theme_type, const Ref<Texture>& p_icon);
    Ref<Texture> get_icon(const String& p_name, const String& p_theme_type) const;
    bool has_icon(const String& p_name, const String& p_theme_type) const;
    void clear_icon(const String& p_name, const String& p_theme_type);

    /*estilos*/
    void set_stylebox(const String& p_name, const String& p_theme_type, const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_stylebox(const String& p_name, const String& p_theme_type) const;
    bool has_stylebox(const String& p_name, const String& p_theme_type) const;
    void clear_stylebox(const String& p_name, const String& p_theme_type);

    /*limpieza*/
    void clear();

private:
    /*estado interno*/
    Ref<FontResource> default_font;
    int default_font_size = 16;

    // mapas indexados por nombre de clase (ej. "Button") -> nombre del item (ej. "normal")
    std::unordered_map<String, std::unordered_map<String, Color>> color_map;
    std::unordered_map<String, std::unordered_map<String, int>> constant_map;
    std::unordered_map<String, std::unordered_map<String, Ref<FontResource>>> font_map;
    std::unordered_map<String, std::unordered_map<String, int>> font_size_map;
    std::unordered_map<String, std::unordered_map<String, Ref<Texture>>> icon_map;
    std::unordered_map<String, std::unordered_map<String, Ref<StyleBox>>> stylebox_map;

    static Ref<Theme> s_default_theme;

    static Ref<StyleBox> _make_flat_style(
        const Color& p_bg,
        const Color& p_border,
        float p_border_w = 1.0f,
        float p_radius = 4.0f,
        bool p_draw_center = true
    );
};