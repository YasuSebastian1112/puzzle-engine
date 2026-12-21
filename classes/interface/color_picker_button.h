// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/button.h"
#include "classes/resources/texture_2d.h"
#include <functional>
#include <vector>

class ColorPickerButton : public Button {
    CLASS_TYPE(ColorPickerButton, Button);

public:
    /*tipos y enums*/

    // Forma del area principal de seleccion de color
    enum class PickerShape {
        HSVRectangle,
        HSVWheel
    };

    // Formato numerico y de sliders de color
    enum class ColorMode {
        RGB,
        HSV,
        Linear
    };

    /*ciclo de vida*/
    ColorPickerButton(const String& p_name = "ColorPickerButton");
    virtual ~ColorPickerButton() override = default;

    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;
    virtual void _draw_overlay(RenderingGeometry* p_geometry) override;
    virtual bool has_overlay() const override { return popup_open; }
    virtual bool has_overlay_point(const Vector2& p_point) const override;

    /*propiedades principales*/
    void set_pick_color(const Color& p_color);
    Color get_pick_color() const { return color; }

    void set_edit_alpha(bool p_edit);
    bool is_editing_alpha() const { return edit_alpha; }

    void set_picker_shape(PickerShape p_shape);
    PickerShape get_picker_shape() const { return picker_shape; }

    void set_color_mode(ColorMode p_mode);
    ColorMode get_color_mode() const { return color_mode; }

    /*opciones activables del desplegable*/
    void set_sliders_visible(bool p_vis) { sliders_visible = p_vis; queue_redraw(); }
    bool are_sliders_visible() const     { return sliders_visible; }

    void set_hex_visible(bool p_vis)     { hex_visible = p_vis; queue_redraw(); }
    bool is_hex_visible() const          { return hex_visible; }

    void set_presets_visible(bool p_vis) { presets_visible = p_vis; queue_redraw(); }
    bool are_presets_visible() const     { return presets_visible; }

    void set_recents_visible(bool p_vis) { recents_visible = p_vis; queue_redraw(); }
    bool are_recents_visible() const     { return recents_visible; }

    /*presets y recientes compartidos*/
    static void add_preset(const Color& p_color);
    static void push_recent(const Color& p_color);
    static const std::vector<Color>& get_presets();
    static const std::vector<Color>& get_recents();

    bool is_popup_open() const { return popup_open; }
    void set_on_color_changed(std::function<void(Color)> p_cb) { on_color_changed_cb = std::move(p_cb); }

private:
    /*estado interno*/
    enum class DragTarget {
        None,
        MainArea,
        SideBar,
        Channel0,
        Channel1,
        Channel2,
        Alpha
    };

    Color color = Color::white();
    std::function<void(Color)> on_color_changed_cb;

    float hue = 0.0f;
    float sat = 0.0f;
    float val = 1.0f;

    PickerShape picker_shape = PickerShape::HSVRectangle;
    ColorMode color_mode = ColorMode::RGB;
    DragTarget drag_target = DragTarget::None;

    bool edit_alpha = true;
    bool sliders_visible = true;
    bool hex_visible = true;
    bool presets_visible = true;
    bool recents_visible = true;
    bool popup_open = false;

    /*texturas suaves generadas bajo demanda*/
    Ref<Texture2D> sv_tex;
    Ref<Texture2D> wheel_tex;
    Ref<Texture2D> hue_tex;
    Ref<Texture2D> checker_tex;
    float cached_sv_hue = -1.0f;
    float cached_wheel_val = -1.0f;

    static std::vector<Color> s_presets;
    static std::vector<Color> s_recents;
    static bool s_presets_initialized;

    /*utilidades internas*/
    void _ensure_textures();
    void _rebuild_sv_texture();
    void _rebuild_wheel_texture();
    void _sync_hsv_from_color();
    void _apply_hsv_to_color();
    void _notify_color_changed();
    String _format_hex() const;

    Rect2 _get_popup_rect(const Rect2& p_btn_rect) const;
    Rect2 _get_main_area_rect(const Rect2& p_popup) const;
    Rect2 _get_side_bar_rect(const Rect2& p_popup) const;
    Rect2 _get_mode_tab_rect(const Rect2& p_popup, int p_idx) const;
    Rect2 _get_shape_btn_rect(const Rect2& p_popup) const;
    Rect2 _get_channel_bar_rect(const Rect2& p_popup, int p_row) const;

    static void _draw_tex(RenderingGeometry* p_geom, const Ref<Texture2D>& p_tex, const Rect2& p_r, const Color& p_tint);
    static void _draw_h_gradient(RenderingGeometry* p_geom, const Rect2& p_r, const Color& p_left, const Color& p_right, const Color& p_mod);
};