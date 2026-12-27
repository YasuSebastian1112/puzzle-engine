// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include "classes/ref_counted.h"
#include "globals/rendering_global/text/rendering_text.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/texture.h"
#include "classes/resources/style_box.h"
#include <cstdint>
#include <functional>

class Button : public Interface {
    CLASS_TYPE(Button, Interface);

public:
    /*tipos y enums*/

    // estado visual actual del boton
    enum class DrawMode : uint8_t {
        Normal,
        Hover,
        Pressed,
        Disabled
    };

    // disposicion del icono respecto al texto del boton
    enum class IconLayout : uint8_t {
        Left,
        Top,
        IconOnly
    };

    /*ciclo de vida*/
    Button(const String& p_name = "Button");
    virtual ~Button() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _input(const Variant& p_event) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*propiedades*/
    void set_text(const String& p_text);
    const String& get_text() const { return text; }

    void set_flat(bool p_flat);
    bool is_flat() const { return (btn_flags & FLAG_FLAT) != 0; }

    void set_texture(const Ref<Texture>& p_texture);
    const Ref<Texture>& get_texture() const { return texture; }

    void set_icon(const Ref<Texture>& p_icon);
    const Ref<Texture>& get_icon() const { return icon; }

    void set_icon_modulate(const Color& p_color);
    Color get_icon_modulate() const { return icon_modulate; }

    void set_icon_size(const Vector2& p_size);
    Vector2 get_icon_size() const { return icon_size; }

    void set_icon_layout(IconLayout p_layout);
    IconLayout get_icon_layout() const { return icon_layout; }

    void set_disabled(bool p_disabled);
    bool is_disabled() const { return (btn_flags & FLAG_DISABLED) != 0; }

    /*atajos sobre theme overrides (compatibilidad con codigo existente)*/
    void set_font(const Ref<FontResource>& p_font);
    Ref<FontResource> get_font() const;

    void set_style_normal(const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_style_normal() const;

    void set_style_hover(const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_style_hover() const;

    void set_style_pressed(const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_style_pressed() const;

    void set_style_disabled(const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_style_disabled() const;

    void set_style_focus(const Ref<StyleBox>& p_style);
    Ref<StyleBox> get_style_focus() const;

    DrawMode get_draw_mode() const;
    void set_on_pressed(std::function<void()> p_callback) { on_pressed_callback = std::move(p_callback); }

protected:
    // hook virtual invocado al completar una pulsacion valida (sobrescribible por checkbox, colorpickerbutton, etc.)
    virtual void _on_pressed();
    virtual void _on_theme_changed() override;

    // disponible para clases derivadas para evitar medir el texto en cada frame
    Vector2 _get_cached_text_size() const;
    void _ensure_default_font() const {}

private:
    /*banderas empaquetadas (1 byte en total)*/
    static constexpr uint8_t FLAG_DISABLED        = 1u << 0;
    static constexpr uint8_t FLAG_PRESSED         = 1u << 1;
    static constexpr uint8_t FLAG_TEXT_SIZE_DIRTY = 1u << 2;
    static constexpr uint8_t FLAG_FLAT            = 1u << 3;

    /*estado interno*/
    String text = "Button";
    Ref<Texture> texture;
    Ref<Texture> icon;

    std::function<void()> on_pressed_callback;
    Color icon_modulate = Color::white();
    Vector2 icon_size = Vector2(20.0f, 20.0f);
    mutable Vector2 cached_text_size = Vector2::ZERO;

    IconLayout icon_layout = IconLayout::Left;
    mutable uint8_t btn_flags = FLAG_TEXT_SIZE_DIRTY;

    Ref<Texture> _get_effective_icon() const;
    static void _draw_textured_quad(RenderingGeometry* p_geometry, const Ref<Texture>& p_tex, const Rect2& p_rect, const Color& p_tint);
};