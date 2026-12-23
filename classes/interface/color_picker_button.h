// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/button.h"
#include "classes/resources/texture_2d.h"
#include <cstdint>
#include <functional>
#include <vector>

class ColorPickerButton : public Button {
    CLASS_TYPE(ColorPickerButton, Button);

public:
    /*tipos y enums*/

    // Forma del area principal de seleccion de color
    enum class PickerShape : uint8_t {
        HSVRectangle,
        HSVWheel
    };

    // Formato numerico y de sliders de color
    enum class ColorMode : uint8_t {
        RGB,
        HSV,
        Linear
    };

    /*ciclo de vida*/
    ColorPickerButton(const String& p_name = "ColorPickerButton");
    virtual ~ColorPickerButton() override = default;

    virtual void _input(const Variant& p_event) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;
    virtual void _draw_overlay(RenderingGeometry* p_geometry) override;
    virtual bool has_overlay() const override { return is_popup_open(); }
    virtual bool has_overlay_point(const Vector2& p_point) const override;

    /*propiedades principales*/
    void set_pick_color(const Color& p_color);
    Color get_pick_color() const { return color; }

    void set_edit_alpha(bool p_edit);
    bool is_editing_alpha() const { return (cp_flags & FLAG_EDIT_ALPHA) != 0; }

    void set_picker_shape(PickerShape p_shape);
    PickerShape get_picker_shape() const { return picker_shape; }

    void set_color_mode(ColorMode p_mode);
    ColorMode get_color_mode() const { return color_mode; }

    /*opciones activables del desplegable*/
    void set_sliders_visible(bool p_vis) { _set_flag(FLAG_SLIDERS_VIS, p_vis); }
    bool are_sliders_visible() const     { return (cp_flags & FLAG_SLIDERS_VIS) != 0; }

    void set_hex_visible(bool p_vis)     { _set_flag(FLAG_HEX_VIS, p_vis); }
    bool is_hex_visible() const          { return (cp_flags & FLAG_HEX_VIS) != 0; }

    void set_presets_visible(bool p_vis) { _set_flag(FLAG_PRESETS_VIS, p_vis); }
    bool are_presets_visible() const     { return (cp_flags & FLAG_PRESETS_VIS) != 0; }

    void set_recents_visible(bool p_vis) { _set_flag(FLAG_RECENTS_VIS, p_vis); }
    bool are_recents_visible() const     { return (cp_flags & FLAG_RECENTS_VIS) != 0; }

    /*presets y recientes compartidos*/
    static void add_preset(const Color& p_color);
    static void push_recent(const Color& p_color);
    static const std::vector<Color>& get_presets();
    static const std::vector<Color>& get_recents();

    bool is_popup_open() const { return (cp_flags & FLAG_POPUP_OPEN) != 0; }
    void set_on_color_changed(std::function<void(Color)> p_cb) { on_color_changed_cb = std::move(p_cb); }

protected:
    virtual void _on_pressed() override;

private:
    /*banderas empaquetadas (1 byte)*/
    static constexpr uint8_t FLAG_EDIT_ALPHA  = 1u << 0;
    static constexpr uint8_t FLAG_SLIDERS_VIS = 1u << 1;
    static constexpr uint8_t FLAG_HEX_VIS     = 1u << 2;
    static constexpr uint8_t FLAG_PRESETS_VIS = 1u << 3;
    static constexpr uint8_t FLAG_RECENTS_VIS = 1u << 4;
    static constexpr uint8_t FLAG_POPUP_OPEN  = 1u << 5;

    enum class DragTarget : uint8_t {
        None,
        MainArea,
        SideBar,
        Channel0,
        Channel1,
        Channel2,
        Alpha
    };

    /*estado interno*/
    Color color = Color::white();
    std::function<void(Color)> on_color_changed_cb;

    float hue = 0.0f;
    float sat = 0.0f;
    float val = 1.0f;

    // Texturas por instancia creadas solo cuando el popup esta abierto
    Ref<Texture2D> sv_tex;
    Ref<Texture2D> wheel_tex;
    float cached_sv_hue = -1.0f;
    float cached_wheel_val = -1.0f;

    PickerShape picker_shape = PickerShape::HSVRectangle;
    ColorMode color_mode = ColorMode::RGB;
    DragTarget drag_target = DragTarget::None;
    uint8_t cp_flags = FLAG_EDIT_ALPHA | FLAG_SLIDERS_VIS | FLAG_HEX_VIS | FLAG_PRESETS_VIS | FLAG_RECENTS_VIS;

    static std::vector<Color> s_presets;
    static std::vector<Color> s_recents;
    static bool s_presets_initialized;

    /*texturas compartidas entre todas las instancias (ahorro de VRAM)*/
    static const Ref<Texture2D>& _get_shared_hue_tex();
    static const Ref<Texture2D>& _get_shared_checker_tex();

    /*utilidades internas*/
    void _set_flag(uint8_t p_bit, bool p_val);
    void _ensure_popup_textures();
    void _rebuild_sv_texture();
    void _rebuild_wheel_texture();
    void _sync_hsv_from_color();
    void _apply_hsv_to_color();
    void _notify_color_changed();
    void _update_drag_at(const Vector2& p_mouse_pos, const Rect2& p_popup);
    String _format_hex() const;

    Rect2 _get_popup_rect(const Rect2& p_btn_rect) const;
    Rect2 _get_main_area_rect(const Rect2& p_popup) const;
    Rect2 _get_side_bar_rect(const Rect2& p_popup) const;
    Rect2 _get_mode_tab_rect(const Rect2& p_popup, int p_idx) const;
    Rect2 _get_shape_btn_rect(const Rect2& p_popup) const;
    Rect2 _get_channel_bar_rect(const Rect2& p_popup, int p_row) const;

    static void _draw_tex(RenderingGeometry* p_geom, const Ref<Texture2D>& p_tex, const Rect2& p_r, const Color& p_tint, bool p_rotate_uv_90 = false);
    static void _draw_h_gradient(RenderingGeometry* p_geom, const Rect2& p_r, const Color& p_left, const Color& p_right, const Color& p_mod);
};