// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include <iostream>
#include <string>
#include <vector>
#include "globals/rendering_global/rendering_global.h"
#include "classes/register_class_types.h"
#include "classes/interface/interface.h"
#include "classes/interface/panel.h"
#include "classes/interface/panel_container.h"
#include "classes/interface/margin_container.h"
#include "classes/interface/center_container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/grid_container.h"
#include "classes/interface/label.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/button.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/style_box.h"
#include "classes/resources/texture_2d.h"
#include "classes/resources/atlas_texture.h"
#include "classes/resources/gradient_texture_2d.h"
#include "classes/resources/noise_texture_2d.h"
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

static Ref<StyleBox> make_tex_style(
    const Ref<Texture>& p_tex,
    const Rect2& p_region = Rect2(0.0f, 0.0f, 0.0f, 0.0f),
    const Color& p_mod = Color(1.0f, 1.0f, 1.0f, 1.0f)
) {
    StyleBoxTexture* sb = new StyleBoxTexture();
    sb->set_texture(p_tex);
    sb->set_region_rect(p_region);
    sb->set_modulate(p_mod);
    return Ref<StyleBox>(sb);
}

int main() {
    register_core_classes();

    auto& rg = RenderingGlobal::get();
    rg.init();

    auto win = rg.create_window(
        Size2i(1160, 760),
        "Puzzle Engine - UI Showcase",
        Point2i(80, 60),
        Window::Type::Editor
    );
    if (!win) return -1;

    win->set_content_scale_mode(Viewport::StretchMode::CanvasItems);
    win->set_content_scale_aspect(Viewport::StretchAspect::Keep);

    const Color BG_DARKEST   = Color(0.141f, 0.196f, 0.220f, 1.0f);
    const Color SURFACE      = Color(0.247f, 0.341f, 0.380f, 1.0f);
    const Color BORDER_MUTED = Color(0.353f, 0.482f, 0.541f, 1.0f);
    const Color ACCENT_MID   = Color(0.455f, 0.627f, 0.702f, 1.0f);
    const Color ACCENT_LIGHT = Color(0.545f, 0.749f, 0.839f, 1.0f);
    const Color TEXT_MAIN    = Color(0.920f, 0.955f, 0.975f, 1.0f);

    auto style_button = [&](Button* p_btn, bool p_primary = false) {
        Color normal_bg = p_primary ? BORDER_MUTED : BG_DARKEST;
        Color hover_bg  = p_primary ? ACCENT_MID   : BORDER_MUTED;
        p_btn->set_style_normal(make_flat(normal_bg, BORDER_MUTED, 1.0f));
        p_btn->set_style_hover(make_flat(hover_bg, ACCENT_LIGHT, 1.0f));
        p_btn->set_style_pressed(make_flat(ACCENT_LIGHT, TEXT_MAIN, 1.0f));
        p_btn->set_style_focus(make_flat(Color(0.0f, 0.0f, 0.0f, 0.0f), ACCENT_LIGHT, 3.0f, 0.0f, false));
    };

    // --- TEXTURAS ---
    Ref<Texture2D> tex_a = new Texture2D();
    tex_a->load("a.jpg", true);

    Ref<Texture2D> tex_hellbunny = new Texture2D();
    tex_hellbunny->load("HELLBUNNY OG.png", false);

    Ref<Texture2D> tex_logo = new Texture2D();
    tex_logo->load("logo.png", true);

    GradientTexture2D* grad_linear_ptr = new GradientTexture2D();
    grad_linear_ptr->set_width(128);
    grad_linear_ptr->set_height(64);
    grad_linear_ptr->set_fill(GradientTexture2D::Fill::Linear);
    grad_linear_ptr->set_fill_from(Vector2(0.0f, 0.0f));
    grad_linear_ptr->set_fill_to(Vector2(1.0f, 1.0f));
    grad_linear_ptr->clear_points();
    grad_linear_ptr->add_point(0.0f, Color(0.12f, 0.20f, 0.45f, 1.0f));
    grad_linear_ptr->add_point(0.5f, Color(0.75f, 0.18f, 0.35f, 1.0f));
    grad_linear_ptr->add_point(1.0f, Color(0.95f, 0.70f, 0.20f, 1.0f));
    Ref<Texture> tex_grad_linear(grad_linear_ptr);

    GradientTexture2D* grad_radial_ptr = new GradientTexture2D();
    grad_radial_ptr->set_width(128);
    grad_radial_ptr->set_height(128);
    grad_radial_ptr->set_fill(GradientTexture2D::Fill::Radial);
    grad_radial_ptr->set_fill_from(Vector2(0.5f, 0.5f));
    grad_radial_ptr->set_fill_to(Vector2(1.0f, 0.5f));
    grad_radial_ptr->clear_points();
    grad_radial_ptr->add_point(0.0f, Color(0.40f, 0.95f, 0.85f, 1.0f));
    grad_radial_ptr->add_point(0.6f, Color(0.15f, 0.40f, 0.65f, 1.0f));
    grad_radial_ptr->add_point(1.0f, Color(0.06f, 0.09f, 0.14f, 1.0f));
    Ref<Texture> tex_grad_radial(grad_radial_ptr);

    NoiseTexture2D* noise_ptr = new NoiseTexture2D();
    noise_ptr->set_width(128);
    noise_ptr->set_height(128);
    noise_ptr->set_seed(42);
    noise_ptr->set_frequency(0.05f);
    noise_ptr->set_octaves(4);
    Ref<Texture> tex_noise(noise_ptr);

    Ref<AtlasTexture> atlas_hb = new AtlasTexture();
    atlas_hb->set_atlas(Ref<Texture>(tex_hellbunny.ptr()));
    float hb_w = static_cast<float>(tex_hellbunny->get_width());
    float hb_h = static_cast<float>(tex_hellbunny->get_height());
    atlas_hb->set_region(Rect2(hb_w * 0.25f, hb_h * 0.10f, hb_w * 0.50f, hb_h * 0.60f));

    Ref<AtlasTexture> atlas_a = new AtlasTexture();
    atlas_a->set_atlas(Ref<Texture>(tex_a.ptr()));
    float a_w = static_cast<float>(tex_a->get_width());
    float a_h = static_cast<float>(tex_a->get_height());
    atlas_a->set_region(Rect2(a_w * 0.20f, a_h * 0.05f, a_w * 0.60f, a_h * 0.55f));

    // --- JERARQUIA PRINCIPAL ---
    Interface* root = new Interface("Root");
    root->set_size(win->get_viewport_size());

    Panel* bg = new Panel("Background");
    bg->set_anchors_preset(Interface::LayoutPreset::FullRect);
    bg->set_panel_style(make_flat(BG_DARKEST));
    root->add_child(bg);

    MarginContainer* margin = new MarginContainer("RootMargin");
    margin->set_anchors_preset(Interface::LayoutPreset::FullRect);
    margin->set_margins(22.0f);
    root->add_child(margin);

    VBoxContainer* vbox = new VBoxContainer("MainVBox");
    vbox->set_separation(14.0f);
    margin->add_child(vbox);

    Label* status = new Label("StatusLabel");
    status->set_text("Navega con Flechas / Tab y activa con Enter o Espacio");
    status->set_font(FontResource::get_default_font(18));
    status->set_font_color(ACCENT_LIGHT);
    vbox->add_child(status);

    // --- BARRA SUPERIOR (LineEdit + Modulate + Modal) ---
    PanelContainer* top_bar_panel = new PanelContainer("TopBarPanel");
    top_bar_panel->set_panel_style(make_flat(SURFACE, BORDER_MUTED, 1.0f, 10.0f));
    vbox->add_child(top_bar_panel);

    HBoxContainer* top_bar = new HBoxContainer("TopBarHBox");
    top_bar->set_separation(12.0f);
    top_bar_panel->add_child(top_bar);

    LineEdit* cmd_input = new LineEdit("DemoLineEdit");
    cmd_input->set_placeholder_text("Escribe un mensaje y presiona Enter...");
    cmd_input->set_size(Vector2(420.0f, 38.0f));
    cmd_input->set_focus_mode(Interface::FocusMode::All);
    cmd_input->set_style_normal(make_flat(BG_DARKEST, BORDER_MUTED, 1.0f));
    cmd_input->set_style_focus(make_flat(Color(0.0f, 0.0f, 0.0f, 0.0f), ACCENT_LIGHT, 3.0f, 0.0f, false));
    top_bar->add_child(cmd_input);

    Button* btn_modulate = new Button("BtnModulate");
    btn_modulate->set_text("Modulate: Normal");
    btn_modulate->set_size(Vector2(210.0f, 38.0f));
    btn_modulate->set_focus_mode(Interface::FocusMode::All);
    style_button(btn_modulate, true);
    top_bar->add_child(btn_modulate);

    Button* btn_open_modal = new Button("BtnOpenModal");
    btn_open_modal->set_text("Probar Modal (Z-Order)");
    btn_open_modal->set_size(Vector2(220.0f, 38.0f));
    btn_open_modal->set_focus_mode(Interface::FocusMode::All);
    style_button(btn_open_modal);
    top_bar->add_child(btn_open_modal);

    // --- GRILLA 3x3 DE TEXTURAS ---
    GridContainer* grid = new GridContainer("TexturesGrid");
    grid->set_columns(3);
    grid->set_h_separation(14.0f);
    grid->set_v_separation(14.0f);
    vbox->add_child(grid);

    std::vector<Button*> grid_btns;
    auto make_tex_btn = [&](const String& p_name, const String& p_label, const Ref<Texture>& p_tex) {
        Button* b = new Button(p_name);
        b->set_text(p_label);
        b->set_size(Vector2(345.0f, 155.0f));
        b->set_focus_mode(Interface::FocusMode::All);
        b->set_texture(p_tex);
        b->set_style_focus(make_flat(Color(0.0f, 0.0f, 0.0f, 0.0f), ACCENT_LIGHT, 3.0f, 0.0f, false));
        b->connect("pressed", [status, p_label](const std::vector<Variant>&) {
            status->set_text(String("Activado: ") + p_label);
        });
        b->connect("focus_entered", [status, p_label](const std::vector<Variant>&) {
            status->set_text(String("Foco en: ") + p_label);
        });
        grid->add_child(b);
        grid_btns.push_back(b);
        return b;
    };

    make_tex_btn("BtnTexA", "a.jpg", Ref<Texture>(tex_a.ptr()));
    make_tex_btn("BtnTexHB", "HELLBUNNY OG.png", Ref<Texture>(tex_hellbunny.ptr()));
    make_tex_btn("BtnTexLogo", "logo.png", Ref<Texture>(tex_logo.ptr()));

    make_tex_btn("BtnGradLinear", "Gradient Linear", tex_grad_linear);
    make_tex_btn("BtnGradRadial", "Gradient Radial", tex_grad_radial);

    Button* btn_noise = make_tex_btn("BtnNoise", "Noise (Enter/Click = Seed)", tex_noise);
    btn_noise->connect("pressed", [&, noise_ptr](const std::vector<Variant>&) {
        int next_seed = noise_ptr->get_seed() + 1;
        noise_ptr->set_seed(next_seed);
        status->set_text(String("Noise actualizado -> Seed: ") + String(std::to_string(next_seed).c_str()));
    });

    make_tex_btn("BtnAtlasHB", "Atlas (HELLBUNNY)", Ref<Texture>(atlas_hb.ptr()));
    make_tex_btn("BtnAtlasA", "Atlas (a.jpg)", Ref<Texture>(atlas_a.ptr()));

    Button* btn_style_tex = new Button("BtnStyleBoxTex");
    btn_style_tex->set_text("StyleBoxTexture + Tinte");
    btn_style_tex->set_size(Vector2(345.0f, 155.0f));
    btn_style_tex->set_focus_mode(Interface::FocusMode::All);
    btn_style_tex->set_style_normal(make_tex_style(Ref<Texture>(tex_a.ptr()), Rect2(), Color(0.85f, 0.25f, 0.30f, 1.0f)));
    btn_style_tex->set_style_hover(make_tex_style(Ref<Texture>(tex_a.ptr()), Rect2(), Color(1.0f, 0.45f, 0.50f, 1.0f)));
    btn_style_tex->set_style_pressed(make_tex_style(Ref<Texture>(tex_a.ptr()), Rect2(), Color(0.45f, 0.85f, 0.95f, 1.0f)));
    btn_style_tex->set_style_focus(make_flat(Color(0.0f, 0.0f, 0.0f, 0.0f), ACCENT_LIGHT, 3.0f, 0.0f, false));
    btn_style_tex->connect("pressed", [status](const std::vector<Variant>&) {
        status->set_text("Activado: StyleBoxTexture + Tinte");
    });
    btn_style_tex->connect("focus_entered", [status](const std::vector<Variant>&) {
        status->set_text("Foco en: StyleBoxTexture + Tinte");
    });
    grid->add_child(btn_style_tex);
    grid_btns.push_back(btn_style_tex);

    // --- MODAL FLOTANTE (Z-Order) ---
    Panel* modal_backdrop = new Panel("ModalBackdrop");
    modal_backdrop->set_anchors_preset(Interface::LayoutPreset::FullRect);
    modal_backdrop->set_panel_style(make_flat(Color(0.02f, 0.04f, 0.05f, 0.72f)));
    modal_backdrop->set_visible(false);
    root->add_child(modal_backdrop);

    CenterContainer* modal_center = new CenterContainer("ModalCenter");
    modal_center->set_anchors_preset(Interface::LayoutPreset::FullRect);
    modal_backdrop->add_child(modal_center);

    PanelContainer* modal_box = new PanelContainer("ModalBox");
    modal_box->set_panel_style(make_flat(SURFACE, ACCENT_LIGHT, 2.0f, 22.0f));
    modal_center->add_child(modal_box);

    VBoxContainer* modal_vbox = new VBoxContainer("ModalVBox");
    modal_vbox->set_separation(14.0f);
    modal_box->add_child(modal_vbox);

    Label* modal_title = new Label("ModalTitle");
    modal_title->set_text("Modal Activo: el fondo esta bloqueado por Z-Order");
    modal_title->set_font(FontResource::get_default_font(17));
    modal_title->set_font_color(TEXT_MAIN);
    modal_vbox->add_child(modal_title);

    Button* btn_close_modal = new Button("BtnCloseModal");
    btn_close_modal->set_text("Cerrar Modal (Enter / Click)");
    btn_close_modal->set_size(Vector2(240.0f, 40.0f));
    btn_close_modal->set_focus_mode(Interface::FocusMode::All);
    style_button(btn_close_modal, true);
    modal_vbox->add_child(btn_close_modal);

    // --- SENALES DE LA BARRA SUPERIOR Y MODAL ---
    cmd_input->connect("text_submitted", [&](const std::vector<Variant>&) {
        status->set_text(String("LineEdit -> ") + cmd_input->get_text());
        std::cout << "[LineEdit] " << cmd_input->get_text().c_str() << "\n";
    });

    int mod_idx = 0;
    const std::vector<Color> mod_colors = {
        Color(1.0f, 1.0f, 1.0f, 1.0f),
        Color(1.0f, 0.35f, 0.40f, 1.0f),
        Color(1.0f, 1.0f, 1.0f, 0.45f)
    };
    const std::vector<String> mod_labels = {
        "Modulate: Normal",
        "Modulate: Carmesi",
        "Modulate: Alfa 45%"
    };

    btn_modulate->connect("pressed", [&](const std::vector<Variant>&) {
        mod_idx = (mod_idx + 1) % static_cast<int>(mod_colors.size());
        grid->set_modulate(mod_colors[mod_idx]);
        btn_modulate->set_text(mod_labels[mod_idx]);
        status->set_text(String("Aplicado ") + mod_labels[mod_idx]);
    });

    btn_open_modal->connect("pressed", [&](const std::vector<Variant>&) {
        modal_backdrop->set_visible(true);
        btn_close_modal->grab_focus();
        status->set_text("Modal abierto.");
    });

    btn_close_modal->connect("pressed", [&](const std::vector<Variant>&) {
        modal_backdrop->set_visible(false);
        btn_open_modal->grab_focus();
        status->set_text("Modal cerrado.");
    });

    // --- CONEXION DE VECINOS (FOCUS NEIGHBORS + TAB) ---
    std::vector<Interface*> top_row = { cmd_input, btn_modulate, btn_open_modal };

    // Fila superior (izquierda/derecha y arriba/abajo hacia la grilla)
    for (int c = 0; c < 3; ++c) {
        top_row[c]->set_focus_neighbor(Interface::Side::Left,   top_row[(c + 2) % 3]);
        top_row[c]->set_focus_neighbor(Interface::Side::Right,  top_row[(c + 1) % 3]);
        top_row[c]->set_focus_neighbor(Interface::Side::Bottom, grid_btns[c]);
        top_row[c]->set_focus_neighbor(Interface::Side::Top,    grid_btns[6 + c]);
    }

    // Grilla 3x3 (con salto fluido a la barra superior)
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            int idx = r * 3 + c;
            grid_btns[idx]->set_focus_neighbor(Interface::Side::Left,  grid_btns[r * 3 + (c + 2) % 3]);
            grid_btns[idx]->set_focus_neighbor(Interface::Side::Right, grid_btns[r * 3 + (c + 1) % 3]);
            grid_btns[idx]->set_focus_neighbor(Interface::Side::Top,    (r == 0) ? top_row[c] : grid_btns[(r - 1) * 3 + c]);
            grid_btns[idx]->set_focus_neighbor(Interface::Side::Bottom, (r == 2) ? top_row[c] : grid_btns[(r + 1) * 3 + c]);
        }
    }

    // Orden secuencial para Tab / Shift+Tab
    std::vector<Interface*> tab_order = { cmd_input, btn_modulate, btn_open_modal };
    for (Button* b : grid_btns) tab_order.push_back(b);

    for (size_t i = 0; i < tab_order.size(); ++i) {
        tab_order[i]->set_focus_next(tab_order[(i + 1) % tab_order.size()]);
        tab_order[i]->set_focus_previous(tab_order[(i + tab_order.size() - 1) % tab_order.size()]);
    }

    root->propagate_ready();
    grid_btns[0]->grab_focus();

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