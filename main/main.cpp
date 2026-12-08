// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include <iostream>
#include "globals/rendering_global/rendering_global.h"
#include "classes/register_class_types.h"
#include "classes/interface/interface.h"
#include "classes/interface/panel.h"
#include "classes/interface/center_container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/grid_container.h"
#include "classes/interface/label.h"
#include "classes/interface/button.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/style_box.h"
#include "script/puzzle_cli/engine_console.h"

static Ref<StyleBox> make_flat(
    const Color& p_bg,
    const Color& p_border = Color(0.0f, 0.0f, 0.0f, 0.0f),
    float p_border_w = 0.0f,
    float p_margin = 0.0f,
    bool p_draw_center = true
) {
    StyleBoxFlat* sb = new StyleBoxFlat();
    sb->set_bg_color(p_bg);
    sb->set_border_color(p_border);
    sb->set_border_width(p_border_w);
    sb->set_draw_center(p_draw_center);
    sb->set_content_margins_all(p_margin);
    return Ref<StyleBox>(sb);
}

int main() {
    register_core_classes();

    auto& rg = RenderingGlobal::get();
    rg.init();

    auto win = rg.create_window(
        Size2i(800, 500),
        "Puzzle Engine - Focus Neighbors Test",
        Point2i(150, 150),
        Window::Type::Editor
    );
    if (!win) return -1;

    win->set_content_scale_mode(Viewport::StretchMode::CanvasItems);
    win->set_content_scale_aspect(Viewport::StretchAspect::Keep);

    const Color BG_DARKEST   = Color(0.141f, 0.196f, 0.220f, 1.0f);
    const Color BORDER_MUTED = Color(0.353f, 0.482f, 0.541f, 1.0f);
    const Color ACCENT_MID   = Color(0.455f, 0.627f, 0.702f, 1.0f);
    const Color ACCENT_LIGHT = Color(0.545f, 0.749f, 0.839f, 1.0f);
    const Color TEXT_MAIN    = Color(0.920f, 0.955f, 0.975f, 1.0f);

    Interface* root = new Interface("Root");
    root->set_size(win->get_viewport_size());

    Panel* bg = new Panel("Background");
    bg->set_anchors_preset(Interface::LayoutPreset::FullRect);
    bg->set_panel_style(make_flat(BG_DARKEST));
    root->add_child(bg);

    CenterContainer* center = new CenterContainer("Center");
    center->set_anchors_preset(Interface::LayoutPreset::FullRect);
    root->add_child(center);

    VBoxContainer* vbox = new VBoxContainer("MainVBox");
    vbox->set_separation(16.0f);
    center->add_child(vbox);

    Label* status = new Label("StatusLabel");
    status->set_text("Usa Flechas o Tab / Shift+Tab para mover el foco");
    status->set_font(FontResource::get_default_font(16));
    status->set_font_color(ACCENT_LIGHT);
    vbox->add_child(status);

    GridContainer* grid = new GridContainer("ButtonsGrid");
    grid->set_columns(2);
    grid->set_h_separation(16.0f);
    grid->set_v_separation(16.0f);
    vbox->add_child(grid);

    auto make_btn = [&](const String& p_name, const String& p_text) {
        Button* b = new Button(p_name);
        b->set_text(p_text);
        b->set_size(Vector2(180.0f, 54.0f));
        b->set_focus_mode(Interface::FocusMode::All);
        b->set_style_normal(make_flat(BG_DARKEST, BORDER_MUTED, 1.0f));
        b->set_style_hover(make_flat(BORDER_MUTED, ACCENT_LIGHT, 1.0f));
        b->set_style_pressed(make_flat(ACCENT_MID, TEXT_MAIN, 1.0f));
        b->set_style_focus(make_flat(Color(0.0f, 0.0f, 0.0f, 0.0f), ACCENT_LIGHT, 3.0f, 0.0f, false));
        b->connect("focus_entered", [status, p_text](const std::vector<Variant>&) {
            status->set_text(String("Foco actual: ") + p_text);
            std::cout << "[Focus] " << p_text.c_str() << "\n";
        });
        grid->add_child(b);
        return b;
    };

    Button* b_tl = make_btn("BtnTL", "Arriba Izq");
    Button* b_tr = make_btn("BtnTR", "Arriba Der");
    Button* b_bl = make_btn("BtnBL", "Abajo Izq");
    Button* b_br = make_btn("BtnBR", "Abajo Der");

    // Vecinos direccionales (2x2 con wrap-around)
    b_tl->set_focus_neighbor(Interface::Side::Right,  b_tr);
    b_tl->set_focus_neighbor(Interface::Side::Left,   b_tr);
    b_tl->set_focus_neighbor(Interface::Side::Bottom, b_bl);
    b_tl->set_focus_neighbor(Interface::Side::Top,    b_bl);

    b_tr->set_focus_neighbor(Interface::Side::Left,   b_tl);
    b_tr->set_focus_neighbor(Interface::Side::Right,  b_tl);
    b_tr->set_focus_neighbor(Interface::Side::Bottom, b_br);
    b_tr->set_focus_neighbor(Interface::Side::Top,    b_br);

    b_bl->set_focus_neighbor(Interface::Side::Right,  b_br);
    b_bl->set_focus_neighbor(Interface::Side::Left,   b_br);
    b_bl->set_focus_neighbor(Interface::Side::Top,    b_tl);
    b_bl->set_focus_neighbor(Interface::Side::Bottom, b_tl);

    b_br->set_focus_neighbor(Interface::Side::Left,   b_bl);
    b_br->set_focus_neighbor(Interface::Side::Right,  b_bl);
    b_br->set_focus_neighbor(Interface::Side::Top,    b_tr);
    b_br->set_focus_neighbor(Interface::Side::Bottom, b_tr);

    // Ciclo Tab / Shift+Tab
    b_tl->set_focus_next(b_tr);     b_tl->set_focus_previous(b_br);
    b_tr->set_focus_next(b_bl);     b_tr->set_focus_previous(b_tl);
    b_bl->set_focus_next(b_br);     b_bl->set_focus_previous(b_tr);
    b_br->set_focus_next(b_tl);     b_br->set_focus_previous(b_bl);

    root->propagate_ready();
    b_tl->grab_focus();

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