// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include <iostream>
#include <string>
#include <algorithm>
#include "globals/rendering_global/rendering_global.h"
#include "classes/register_class_types.h"
#include "classes/interface/interface.h"
#include "classes/interface/panel.h"
#include "classes/interface/panel_container.h"
#include "classes/interface/margin_container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/label.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/button.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/style_box.h"
#include "classes/resources/texture_2d.h"
#include "script/puzzle_cli/engine_console.h"

static Ref<StyleBox> make_flat(
    const Color& p_bg,
    const Color& p_border = Color(0.0f, 0.0f, 0.0f, 0.0f),
    float p_border_w = 0.0f,
    bool p_draw_center = true
) {
    StyleBoxFlat* sb = new StyleBoxFlat();
    sb->set_bg_color(p_bg);
    sb->set_border_color(p_border);
    sb->set_border_width(p_border_w);
    sb->set_draw_center(p_draw_center);
    return Ref<StyleBox>(sb);
}

static Ref<StyleBox> make_nine_slice(
    const Ref<Texture>& p_tex,
    float p_slice_margin,
    const Color& p_mod = Color(1.0f, 1.0f, 1.0f, 1.0f),
    float p_content_margin = 0.0f,
    StyleBoxTexture::AxisStretchMode p_mode = StyleBoxTexture::AxisStretchMode::Tile,
    bool p_draw_center = true
) {
    StyleBoxTexture* sb = new StyleBoxTexture();
    sb->set_texture(p_tex);
    sb->set_texture_margins_all(p_slice_margin);
    sb->set_axis_stretch_horizontal(p_mode);
    sb->set_axis_stretch_vertical(p_mode);
    sb->set_modulate(p_mod);
    sb->set_content_margins_all(p_content_margin);
    sb->set_draw_center(p_draw_center);
    return Ref<StyleBox>(sb);
}

int main() {
    register_core_classes();

    auto& rg = RenderingGlobal::get();
    rg.init();

    auto win = rg.create_window(
        Size2i(1160, 720),
        "Puzzle Engine - 9-Slice Test (panel.png)",
        Point2i(90, 80),
        Window::Type::Editor
    );
    if (!win) return -1;

    win->set_content_scale_mode(Viewport::StretchMode::CanvasItems);
    win->set_content_scale_aspect(Viewport::StretchAspect::Keep);

    const Color BG_DARKEST   = Color(0.110f, 0.145f, 0.170f, 1.0f);
    const Color SURFACE      = Color(0.247f, 0.341f, 0.380f, 1.0f);
    const Color BORDER_MUTED = Color(0.353f, 0.482f, 0.541f, 1.0f);
    const Color ACCENT_MID   = Color(0.455f, 0.627f, 0.702f, 1.0f);
    const Color ACCENT_LIGHT = Color(0.545f, 0.749f, 0.839f, 1.0f);
    const Color CRIMSON      = Color(0.760f, 0.220f, 0.280f, 1.0f);
    const Color CRIMSON_HI   = Color(0.900f, 0.320f, 0.380f, 1.0f);

    Ref<Texture2D> panel_tex = new Texture2D();
    panel_tex->load("panel.png", false);

    const float slice_px = 6.0f;
    Ref<Texture> panel_ref(panel_tex.ptr());
    Ref<StyleBox> focus_ring = make_flat(Color(0.0f, 0.0f, 0.0f, 0.0f), ACCENT_LIGHT, 2.0f, false);

    auto style_9slice_btn = [&](
        Button* p_btn,
        const Color& p_normal,
        const Color& p_hover,
        const Color& p_pressed,
        StyleBoxTexture::AxisStretchMode p_mode = StyleBoxTexture::AxisStretchMode::Tile
    ) {
        p_btn->set_style_normal(make_nine_slice(panel_ref, slice_px, p_normal, 0.0f, p_mode));
        p_btn->set_style_hover(make_nine_slice(panel_ref, slice_px, p_hover, 0.0f, p_mode));
        p_btn->set_style_pressed(make_nine_slice(panel_ref, slice_px, p_pressed, 0.0f, p_mode));
        p_btn->set_style_focus(focus_ring);
    };

    Interface* root = new Interface("Root");
    root->set_size(win->get_viewport_size());

    Panel* bg = new Panel("Background");
    bg->set_anchors_preset(Interface::LayoutPreset::FullRect);
    bg->set_panel_style(make_flat(BG_DARKEST));
    root->add_child(bg);

    MarginContainer* margin = new MarginContainer("RootMargin");
    margin->set_anchors_preset(Interface::LayoutPreset::FullRect);
    margin->set_margins(24.0f);
    root->add_child(margin);

    VBoxContainer* main_vbox = new VBoxContainer("MainVBox");
    main_vbox->set_separation(18.0f);
    margin->add_child(main_vbox);

    Label* status = new Label("StatusLabel");
    status->set_text("9-Slice con panel.png | Margen: 6 px");
    status->set_font(FontResource::get_default_font(18));
    status->set_font_color(ACCENT_LIGHT);
    main_vbox->add_child(status);

    // --- FILA 1: BOTONES ANCHOS Y COMPACTOS + LINEEDIT ---
    PanelContainer* top_card = new PanelContainer("TopCard");
    top_card->set_panel_style(make_nine_slice(panel_ref, slice_px, SURFACE, 16.0f, StyleBoxTexture::AxisStretchMode::Tile));
    main_vbox->add_child(top_card);

    HBoxContainer* top_row = new HBoxContainer("TopRow");
    top_row->set_separation(14.0f);
    top_card->add_child(top_row);

    Button* btn_compact = new Button("BtnCompact");
    btn_compact->set_text("Corto");
    btn_compact->set_custom_minimum_size(Vector2(110.0f, 44.0f));
    style_9slice_btn(btn_compact, BORDER_MUTED, ACCENT_MID, ACCENT_LIGHT);
    btn_compact->connect("pressed", [status](const std::vector<Variant>&) {
        status->set_text("Click en Boton Corto (110x44)");
    });
    top_row->add_child(btn_compact);

    Button* btn_wide = new Button("BtnWide");
    btn_wide->set_text("Boton Muy Ancho (420x44 - Tile)");
    btn_wide->set_custom_minimum_size(Vector2(420.0f, 44.0f));
    style_9slice_btn(btn_wide, CRIMSON, CRIMSON_HI, ACCENT_LIGHT);
    btn_wide->connect("pressed", [status](const std::vector<Variant>&) {
        status->set_text("Click en Boton Muy Ancho (420x44)");
    });
    top_row->add_child(btn_wide);

    LineEdit* edit = new LineEdit("NineSliceLineEdit");
    edit->set_placeholder_text("LineEdit con 9-Slice (380x44)...");
    edit->set_custom_minimum_size(Vector2(380.0f, 44.0f));
    edit->set_size(Vector2(380.0f, 44.0f));
    edit->set_style_normal(make_nine_slice(panel_ref, slice_px, BG_DARKEST, 0.0f, StyleBoxTexture::AxisStretchMode::Stretch));
    edit->set_style_focus(focus_ring);
    edit->connect("text_submitted", [status, edit](const std::vector<Variant>&) {
        status->set_text(String("LineEdit -> ") + edit->get_text());
    });
    top_row->add_child(edit);

    // --- FILA 2: PANELES DE DISTINTAS PROPORCIONES (ALTO, GRANDE, MARCO HUECO) ---
    HBoxContainer* mid_row = new HBoxContainer("MidRow");
    mid_row->set_separation(18.0f);
    main_vbox->add_child(mid_row);

    // 1. Boton vertical alto
    Button* btn_tall = new Button("BtnTall");
    btn_tall->set_text("Alto\n150x340");
    btn_tall->set_custom_minimum_size(Vector2(150.0f, 340.0f));
    style_9slice_btn(btn_tall, BORDER_MUTED, ACCENT_MID, ACCENT_LIGHT, StyleBoxTexture::AxisStretchMode::TileFit);
    btn_tall->connect("pressed", [status](const std::vector<Variant>&) {
        status->set_text("Click en Boton Vertical (150x340 - TileFit)");
    });
    mid_row->add_child(btn_tall);

    // 2. PanelContainer grande con contenido interno
    PanelContainer* big_panel = new PanelContainer("BigPanel");
    big_panel->set_panel_style(make_nine_slice(panel_ref, slice_px, SURFACE, 22.0f, StyleBoxTexture::AxisStretchMode::Stretch));
    mid_row->add_child(big_panel);

    VBoxContainer* big_vbox = new VBoxContainer("BigPanelVBox");
    big_vbox->set_separation(14.0f);
    big_panel->add_child(big_vbox);

    Label* big_title = new Label("BigTitle");
    big_title->set_text("PanelContainer 9-Slice (Stretch + Content Margin)");
    big_title->set_font(FontResource::get_default_font(17));
    big_vbox->add_child(big_title);

    Button* btn_med = new Button("BtnMedium");
    btn_med->set_text("Boton Grande (420x110 - Stretch)");
    btn_med->set_custom_minimum_size(Vector2(420.0f, 110.0f));
    style_9slice_btn(btn_med, BG_DARKEST, BORDER_MUTED, ACCENT_MID, StyleBoxTexture::AxisStretchMode::Stretch);
    btn_med->connect("pressed", [status](const std::vector<Variant>&) {
        status->set_text("Click en Boton Grande (420x110)");
    });
    big_vbox->add_child(btn_med);

    Button* btn_med_tile = new Button("BtnMediumTile");
    btn_med_tile->set_text("Boton Grande (420x110 - Tile)");
    btn_med_tile->set_custom_minimum_size(Vector2(420.0f, 110.0f));
    style_9slice_btn(btn_med_tile, Color(0.20f, 0.45f, 0.38f, 1.0f), Color(0.28f, 0.60f, 0.50f, 1.0f), ACCENT_LIGHT, StyleBoxTexture::AxisStretchMode::Tile);
    btn_med_tile->connect("pressed", [status](const std::vector<Variant>&) {
        status->set_text("Click en Boton Tile (420x110)");
    });
    big_vbox->add_child(btn_med_tile);

    // 3. Panel hueco (draw_center = false) para ver solo bordes y esquinas
    Panel* hollow_panel = new Panel("HollowFrame");
    hollow_panel->set_custom_minimum_size(Vector2(320.0f, 340.0f));
    hollow_panel->set_panel_style(make_nine_slice(panel_ref, slice_px, ACCENT_LIGHT, 0.0f, StyleBoxTexture::AxisStretchMode::Tile, false));
    mid_row->add_child(hollow_panel);

    Label* hollow_lbl = new Label("HollowLabel");
    hollow_lbl->set_text("Marco hueco (draw_center = false)");
    hollow_lbl->set_anchors_preset(Interface::LayoutPreset::Center);
    hollow_lbl->set_font_color(ACCENT_LIGHT);
    hollow_panel->add_child(hollow_lbl);

    root->propagate_ready();

    EngineConsole console;
    console.set_scene_root(root);
    console.start();

    win->set_frame_callback([&](double delta) {
        float dt = static_cast<float>(delta);
        Vector2 vp = win->get_viewport_size();
        auto& geom = win->get_rendering_geometry();

        if (root->get_size() != vp) {
            root->set_size(vp);
        }

        root->propagate_process(dt);
        root->propagate_draw(&geom);
    });

    rg.run([&](double) {
        console.process_commands();
    }, RenderingGlobal::ClosePolicy::WhenPrimaryClosed);

    console.stop();
    delete root;
    return 0;
}