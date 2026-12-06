// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/splash_screen.h"
#include "editor/editor_theme.h"
#include "classes/interface/panel.h"
#include "classes/interface/center_container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/texture_rect.h"
#include "classes/interface/label.h"
#include "classes/resources/font_resource.h"
#include "core/class_db.h"

SplashScreen::SplashScreen(const String& p_name) : Interface(p_name) {
    set_anchors_preset(LayoutPreset::FullRect);

    // Declaracion y armado de elementos UI
    background   = new Panel("SplashBackground");
    center_box   = new CenterContainer("SplashCenter");
    content_vbox = new VBoxContainer("SplashContent");
    logo_rect    = new TextureRect("EngineLogo");
    title_label  = new Label("EngineTitle");
    status_label = new Label("InitStatus");

    // 1. Fondo con el color mas oscuro de la paleta (#243238)
    background->set_anchors_preset(LayoutPreset::FullRect);
    background->set_panel_style(EditorTheme::make_flat(EditorTheme::BG_DARKEST));
    add_child(background);

    // 2. Contenedor central (Logo + Titulo)
    center_box->set_anchors_preset(LayoutPreset::FullRect);
    add_child(center_box);

    content_vbox->set_separation(18.0f);
    content_vbox->set_alignment(BoxContainer::AlignmentMode::Center);
    center_box->add_child(content_vbox);

    // Logo centrado
    logo_rect->set_texture(EditorTheme::load_engine_logo());
    logo_rect->set_expand_mode(TextureRect::ExpandMode::IgnoreSize);
    logo_rect->set_stretch_mode(TextureRect::StretchMode::KeepAspectCentered);
    logo_rect->set_size(Vector2(180.0f, 180.0f));
    content_vbox->add_child(logo_rect);

    // Texto grande "Puzzle Engine" debajo del logo
    title_label->set_text("Puzzle Engine");
    title_label->set_font(FontResource::get_default_font(38));
    title_label->set_font_color(EditorTheme::ACCENT_LIGHT);
    title_label->set_horizontal_alignment(Label::ALIGN_CENTER);
    content_vbox->add_child(title_label);

    // 3. Texto "Inicializando..." en la esquina inferior derecha
    status_label->set_text("Inicializando...");
    status_label->set_font(FontResource::get_default_font(15));
    status_label->set_font_color(EditorTheme::ACCENT_MID);
    status_label->set_horizontal_alignment(Label::ALIGN_RIGHT);
    status_label->set_anchors_preset(LayoutPreset::BottomRight);
    status_label->set_size(Vector2(240.0f, 28.0f));
    status_label->set_position(Vector2(-24.0f, -20.0f));
    add_child(status_label);
}

void SplashScreen::_process(float p_delta) {
    Interface::_process(p_delta);
    if (finished) return;

    elapsed += p_delta;
    dot_timer += p_delta;

    // Animacion falsa de carga en la esquina inferior derecha
    if (dot_timer >= 0.35f) {
        dot_timer = 0.0f;
        dot_count = (dot_count + 1) % 4;

        std::string dots(static_cast<size_t>(dot_count), '.');
        if (elapsed < duration * 0.45f) {
            status_label->set_text(("Inicializando" + dots).c_str());
        } else if (elapsed < duration * 0.80f) {
            status_label->set_text(("Cargando interfaz" + dots).c_str());
        } else {
            status_label->set_text("Listo.");
        }
    }

    if (elapsed >= duration) {
        finished = true;
        emit_signal("splash_finished");
    }
}

void SplashScreen::_bind_methods() {
    ClassDB::add_signal<SplashScreen>("splash_finished");
}