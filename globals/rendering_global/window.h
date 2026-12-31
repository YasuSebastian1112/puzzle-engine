// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "device/rendering_device.h"
#include "classes/object.h"
#include "core/mathematics/math_2d.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "globals/rendering_global/device/rendering_texture.h"
#include "core/viewport.h"
#include "globals/rendering_global/text/rendering_text.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/style_box.h"
#include "classes/resources/texture.h"

typedef struct GLFWcursor GLFWcursor;

constexpr int TITLE_BAR_HEIGHT = 32;

class Window : public Object {
    CLASS_TYPE(Window, Object);

public:
    /*tipos y enums*/

    // perfiles de ventana segun el uso de barra de titulo personalizada
    enum class Type {
        Editor,
        Game,
        Custom
    };

    // mascara de bits para detectar bordes y esquinas durante redimensionado manual
    enum class ResizeDirection {
        None        = 0,
        Left        = 1 << 0,
        Right       = 1 << 1,
        Top         = 1 << 2,
        Bottom      = 1 << 3,
        TopLeft     = Top | Left,
        TopRight    = Top | Right,
        BottomLeft  = Bottom | Left,
        BottomRight = Bottom | Right
    };

    // modos de visualizacion de la ventana
    enum class Mode {
        Windowed,
        Minimized,
        Maximized,
        Fullscreen,
        ExclusiveFullscreen
    };

    // alineacion horizontal exclusiva para el texto del titulo
    enum class TitleAlignment {
        Left,
        Center,
        Right
    };

    // modo de fondo para la barra de titulo personalizada
    enum class TitleBarBackgroundMode {
        Solid,
        GradientVertical,
        GradientHorizontal,
        StyleBox
    };

    // callbacks de ciclo de frame: unificado (legado) o separados en logica y render
    using FrameCallback  = std::function<void(double delta)>;
    using UpdateCallback = std::function<void(double delta)>;
    using RenderCallback = std::function<void()>;

private:
    /*estado interno*/
    RenderingDevice rendering_device;
    RenderingGeometry m_geometry;
    RenderingTexture m_title_bar_icon;
    Ref<FontResource> m_title_bar_font;
    bool m_icon_loaded = false;
    bool m_show_icon = true;
    bool m_is_rendering = false;
    Color m_clear_color = Color(0.08f, 0.08f, 0.10f, 1.0f);

    /*modo de bajo consumo*/
    bool m_low_processor_mode = false;
    bool m_needs_redraw = true;  // requiere pase opengl + swap_buffers
    bool m_needs_update = true;  // requiere solo pase de logica/input
    double m_idle_sleep_seconds = 0.25;

    /*personalizacion de barra de titulo*/
    TitleAlignment m_title_alignment = TitleAlignment::Left;
    TitleBarBackgroundMode m_title_bar_bg_mode = TitleBarBackgroundMode::Solid;
    Color m_title_bar_bg_color = Color(0.10f, 0.10f, 0.13f, 1.0f);
    Color m_title_bar_bg_color_end = Color(0.10f, 0.10f, 0.13f, 1.0f);
    Color m_title_bar_border_color = Color(0.0f, 0.0f, 0.0f, 0.0f);
    Color m_title_bar_text_color = Color(0.85f, 0.85f, 0.90f, 1.0f);
    Color m_title_bar_icon_color = Color(0.85f, 0.85f, 0.88f, 1.0f);
    Color m_title_bar_btn_hover_color = Color(0.25f, 0.25f, 0.32f, 1.0f);
    Color m_title_bar_close_hover_color = Color(0.88f, 0.18f, 0.18f, 1.0f);

    Ref<StyleBox> m_title_bar_style;
    Ref<Texture> m_icon_close;
    Ref<Texture> m_icon_maximize;
    Ref<Texture> m_icon_restore;
    Ref<Texture> m_icon_minimize;

    Viewport m_game_viewport;
    Viewport m_title_bar_viewport;

    Type type = Type::Custom;
    Mode current_mode = Mode::Windowed;
    String title = "New Window";
    Size2i size = Size2i(1280, 720);
    Size2i min_size = Size2i(320, 200);
    Point2i position = Point2i(100, 100);
    bool vsync = true;

    Point2i m_saved_windowed_pos;
    Size2i m_saved_windowed_size;

    int m_prev_mouse_left = 0;
    double m_last_titlebar_click_time = 0.0;
    bool m_hover_close = false;
    bool m_hover_max = false;
    bool m_hover_min = false;

    bool m_is_dragging = false;
    double m_drag_screen_start_x = 0.0;
    double m_drag_screen_start_y = 0.0;
    int m_drag_win_start_x = 0;
    int m_drag_win_start_y = 0;

    ResizeDirection m_resize_direction = ResizeDirection::None;
    double m_resize_screen_start_x = 0.0;
    double m_resize_screen_start_y = 0.0;
    int m_resize_win_start_x = 0;
    int m_resize_win_start_y = 0;
    int m_resize_win_start_w = 0;
    int m_resize_win_start_h = 0;

    GLFWcursor* m_cursor_arrow = nullptr;
    GLFWcursor* m_cursor_hresize = nullptr;
    GLFWcursor* m_cursor_vresize = nullptr;
    GLFWcursor* m_cursor_nesw = nullptr;
    GLFWcursor* m_cursor_nwse = nullptr;
    GLFWcursor* m_current_cursor = nullptr;

    FrameCallback  m_frame_callback  = nullptr;
    UpdateCallback m_update_callback = nullptr;
    RenderCallback m_render_callback = nullptr;

    /*metodos internos*/
    void start_dragging();
    bool update_dragging();
    void stop_dragging();

    ResizeDirection hit_test_resize_borders(const Point2i& p_cursor_pos, int p_border_thickness = 8) const;
    void start_resizing(ResizeDirection p_dir);
    bool update_resizing();
    void stop_resizing();
    void update_cursor_icon(ResizeDirection p_dir);
    void update_viewports(int p_fb_w, int p_fb_h);
    bool is_minimized_native() const;
    bool sync_framebuffer_and_viewports(int& r_fb_w, int& r_fb_h);

    bool _handle_platform_key_shortcut(int p_key, int p_action, int p_mods);
    void _apply_edge_snap_on_drop();

    void enable_native_windows_snap(void* p_native_window_handle);
    void disable_native_windows_snap(void* p_native_window_handle);

    void _refresh_modal_render_hook();
    void render_frame_passes(const FrameCallback& p_frame_callback, double p_delta, int p_fb_w, int p_fb_h);
    void draw_button_texture(RenderingGeometry& p_geometry, const Ref<Texture>& p_tex, const Rect2& p_btn_rect, const Color& p_tint);

public:
    /*ciclo de vida*/
    Window();
    virtual ~Window();

    bool initialize(const String& p_title, const Size2i& p_size, const Point2i& p_pos, Type p_type);
    void run(FrameCallback p_frame_callback);
    void set_frame_callback(FrameCallback p_callback);
    void set_update_callback(UpdateCallback p_callback);
    void set_render_callback(RenderCallback p_callback);
    void process_frame(double p_delta);
    void close();

    /*modo de bajo consumo*/
    void set_low_processor_mode(bool p_enabled) { m_low_processor_mode = p_enabled; }
    bool is_low_processor_mode() const          { return m_low_processor_mode; }
    void set_idle_sleep_seconds(double p_sec)   { m_idle_sleep_seconds = (p_sec > 0.01) ? p_sec : 0.01; }
    double get_idle_sleep_seconds() const       { return m_idle_sleep_seconds; }

    // solicita pase completo de logica y render opengl
    void request_redraw()                       { m_needs_redraw = true; m_needs_update = true; }
    // solicita solo pase de logica/input (omite opengl si ningun nodo llama a queue_redraw)
    void request_update()                       { m_needs_update = true; }
    // indica al bucle principal si la ventana tiene trabajo pendiente (input o redibujo)
    bool needs_redraw() const                   { return m_needs_redraw || m_needs_update; }
    bool needs_visual_redraw() const            { return m_needs_redraw; }

    /*propiedades de ventana*/
    bool has_custom_title_bar() const {
#if defined(__EMSCRIPTEN__)
        return false;
#else
        return (type == Type::Editor || type == Type::Game) && !is_fullscreen();
#endif
    }

    void set_clear_color(const Color& p_color) { m_clear_color = p_color; request_redraw(); }
    Color get_clear_color() const              { return m_clear_color; }

    void set_position(const Point2i& p_pos);
    Point2i get_position() const;

    void set_size(const Size2i& p_size);
    Size2i get_size() const;

    void set_min_size(const Size2i& p_size);
    Size2i get_min_size() const { return min_size; }

    Size2i get_os_window_size() const;

    void set_vsync(bool p_enabled);
    bool is_vsync_enabled() const { return vsync; }

    String get_title() const { return title; }
    void set_title(const String& p_title);
    bool set_icon(const String& p_filepath);
    bool set_icon_from_memory(const uint8_t* p_buffer, size_t p_size);
    void clear_icon();
    void set_icon_visible(bool p_visible) { m_show_icon = p_visible; request_redraw(); }
    bool is_icon_visible() const { return m_show_icon; }

    /*personalizacion de barra de titulo*/
    void set_title_alignment(TitleAlignment p_alignment) { m_title_alignment = p_alignment; request_redraw(); }
    TitleAlignment get_title_alignment() const { return m_title_alignment; }

    void set_title_bar_font(const Ref<FontResource>& p_font) { m_title_bar_font = p_font; request_redraw(); }
    const Ref<FontResource>& get_title_bar_font() const { return m_title_bar_font; }

    void set_title_bar_text_color(const Color& p_color) { m_title_bar_text_color = p_color; request_redraw(); }
    Color get_title_bar_text_color() const { return m_title_bar_text_color; }

    void set_title_bar_color(const Color& p_color);
    Color get_title_bar_color() const { return m_title_bar_bg_color; }

    void set_title_bar_gradient(const Color& p_start, const Color& p_end, bool p_vertical = true);
    void set_title_bar_style(const Ref<StyleBox>& p_style);
    const Ref<StyleBox>& get_title_bar_style() const { return m_title_bar_style; }

    void set_title_bar_border_color(const Color& p_color) { m_title_bar_border_color = p_color; request_redraw(); }
    Color get_title_bar_border_color() const { return m_title_bar_border_color; }

    void set_title_bar_icon_color(const Color& p_color) { m_title_bar_icon_color = p_color; request_redraw(); }
    Color get_title_bar_icon_color() const { return m_title_bar_icon_color; }

    void set_title_bar_button_hover_color(const Color& p_color) { m_title_bar_btn_hover_color = p_color; request_redraw(); }
    Color get_title_bar_button_hover_color() const { return m_title_bar_btn_hover_color; }

    void set_title_bar_close_hover_color(const Color& p_color) { m_title_bar_close_hover_color = p_color; request_redraw(); }
    Color get_title_bar_close_hover_color() const { return m_title_bar_close_hover_color; }

    void set_close_icon(const Ref<Texture>& p_tex)    { m_icon_close = p_tex; request_redraw(); }
    void set_maximize_icon(const Ref<Texture>& p_tex) { m_icon_maximize = p_tex; request_redraw(); }
    void set_restore_icon(const Ref<Texture>& p_tex)  { m_icon_restore = p_tex; request_redraw(); }
    void set_minimize_icon(const Ref<Texture>& p_tex) { m_icon_minimize = p_tex; request_redraw(); }

    void reset_title_bar_theme();

    /*modos de ventana*/
    void set_mode(Mode p_mode);
    Mode get_mode() const { return current_mode; }

    void minimize();
    void maximize();
    void restore();
    void toggle_maximize();
    void toggle_fullscreen();
    void snap_left();
    void snap_right();

    bool is_maximized() const { return current_mode == Mode::Maximized; }
    bool is_fullscreen() const { return current_mode == Mode::Fullscreen || current_mode == Mode::ExclusiveFullscreen; }
    bool is_dragging() const { return m_is_dragging; }
    bool is_resizing() const { return m_resize_direction != ResizeDirection::None; }

    /*interaccion y renderizado*/
    void process_window_interaction();
    void draw_title_bar(RenderingGeometry& p_geometry);

    void clear(const Color& p_color);
    void swap_buffers();
    void poll_events();
    void wait_events_timeout(double p_timeout_seconds);
    bool should_close() const;

    /*escala y viewport*/
    void set_content_scale_size(const Size2i& p_size) { m_game_viewport.set_base_size(p_size); request_redraw(); }
    Size2i get_content_scale_size() const { return m_game_viewport.get_base_size(); }

    void set_content_scale_mode(Viewport::StretchMode p_mode) { m_game_viewport.set_stretch_mode(p_mode); request_redraw(); }
    Viewport::StretchMode get_content_scale_mode() const { return m_game_viewport.get_stretch_mode(); }

    void set_content_scale_aspect(Viewport::StretchAspect p_aspect) { m_game_viewport.set_stretch_aspect(p_aspect); request_redraw(); }
    Viewport::StretchAspect get_content_scale_aspect() const { return m_game_viewport.get_stretch_aspect(); }

    void set_content_scale_factor(float p_scale) { m_game_viewport.set_stretch_scale(p_scale); request_redraw(); }
    float get_content_scale_factor() const { return m_game_viewport.get_stretch_scale(); }

    void set_content_scale_stretch(Viewport::StretchScaleMode p_mode) { m_game_viewport.set_stretch_scale_mode(p_mode); request_redraw(); }
    Viewport::StretchScaleMode get_content_scale_stretch() const { return m_game_viewport.get_stretch_scale_mode(); }

    Vector2 get_viewport_size() const { return m_game_viewport.get_logical_size(); }
    Viewport& get_game_viewport() { return m_game_viewport; }

    RenderingDevice& get_rendering_device() { return rendering_device; }
    RenderingGeometry& get_rendering_geometry() { return m_geometry; }
};