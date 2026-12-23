// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/splash_screen.h"
#include "editor/editor_theme.h"
#include "classes/interface/center_container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/texture_rect.h"
#include "classes/interface/label.h"
#include "classes/resources/font_resource.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "core/class_db.h"
#include <algorithm>
#include <cmath>

/*ciclo de vida*/

SplashScreen::SplashScreen(const String& p_name) : Interface(p_name) {
    set_anchors_preset(LayoutPreset::FullRect);

    center_box   = new CenterContainer("SplashCenter");
    content_vbox = new VBoxContainer("SplashContent");
    logo_rect    = new TextureRect("EngineLogo");
    title_label  = new Label("EngineTitle");
    status_label = new Label("InitStatus");

    // Contenedor central con logo y nombre del motor
    center_box->set_anchors_preset(LayoutPreset::FullRect);
    add_child(center_box);

    content_vbox->set_separation(18.0f);
    content_vbox->set_alignment(BoxContainer::AlignmentMode::Center);
    center_box->add_child(content_vbox);

    logo_rect->set_texture(EditorTheme::load_engine_logo());
    logo_rect->set_expand_mode(TextureRect::ExpandMode::IgnoreSize);
    logo_rect->set_stretch_mode(TextureRect::StretchMode::KeepAspectCentered);
    logo_rect->set_custom_minimum_size(Vector2(184.0f, 184.0f));
    logo_rect->set_size(Vector2(184.0f, 184.0f));
    content_vbox->add_child(logo_rect);

    title_label->set_text("Puzzle Engine");
    title_label->set_font(FontResource::get_default_font(40));
    title_label->set_font_color(EditorTheme::TEXT_MAIN);
    title_label->set_horizontal_alignment(Label::ALIGN_CENTER);
    title_label->set_custom_minimum_size(Vector2(340.0f, 48.0f));
    content_vbox->add_child(title_label);

    // Estado de carga en la esquina inferior derecha
    status_label->set_text("Inicializando...");
    status_label->set_font(FontResource::get_default_font(14));
    status_label->set_font_color(EditorTheme::TEXT_SECONDARY);
    status_label->set_horizontal_alignment(Label::ALIGN_RIGHT);
    status_label->set_anchors_preset(LayoutPreset::BottomRight);
    status_label->set_size(Vector2(280.0f, 26.0f));
    status_label->set_position(Vector2(-24.0f, -26.0f));
    add_child(status_label);

    // Garantiza el primer redibujado para arrancar la animacion en modo de bajo consumo
    queue_redraw();
}

/*busqueda de proyectos*/

void SplashScreen::_scan_projects_placeholder() {
    // Espacio reservado para escanear rutas recientes y archivos project.pzl en disco
    discovered_projects.clear();
    projects_scanned = true;
}

/*procesamiento y render*/

void SplashScreen::_process(float p_delta) {
    Interface::_process(p_delta);
    if (finished) return;

    elapsed += p_delta;
    dot_timer += p_delta;

    // Ejecuta la fase de busqueda de proyectos a mitad de la carga simulada
    if (!projects_scanned && elapsed >= duration * 0.40f) {
        _scan_projects_placeholder();
    }

    if (dot_timer >= 0.30f) {
        dot_timer = 0.0f;
        dot_count = (dot_count + 1) % 4;

        String dots(static_cast<size_t>(dot_count), '.');
        if (elapsed < duration * 0.40f) {
            status_label->set_text("Cargando" + dots);
        } else if (elapsed < duration * 0.80f) {
            status_label->set_text("Buscando proyectos" + dots);
        } else {
            status_label->set_font_color(EditorTheme::DETAIL_GREEN);
            status_label->set_text("Listo.");
        }
    }

    if (elapsed >= duration) {
        finished = true;
        emit_signal("splash_finished");
        return;
    }

    // Solicita el siguiente frame mientras la barra de progreso sigue animandose
    queue_redraw();
}

void SplashScreen::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();

    // Degradado vertical azulado: tono mas claro arriba hacia tono oscuro abajo
    const Color top_color    = EditorTheme::ACCENT_DARK;
    const Color bottom_color = EditorTheme::BG_DARKEST;

    constexpr int BANDS = 96;
    float band_h = rect.size.y / static_cast<float>(BANDS);
    for (int i = 0; i < BANDS; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(BANDS - 1);
        Color c = top_color.lerp(bottom_color, t);
        p_geometry->draw_rect(
            Rect2(rect.position.x, rect.position.y + i * band_h, rect.size.x, band_h + 1.0f),
            c * mod,
            true
        );
    }

    // Barra de progreso minimalista en el borde inferior
    float progress = (duration > 0.0f) ? std::clamp(elapsed / duration, 0.0f, 1.0f) : 1.0f;
    float bar_h = 3.0f;
    float bar_y = rect.position.y + rect.size.y - bar_h;
    Color bar_col = (progress >= 0.95f) ? EditorTheme::DETAIL_GREEN : EditorTheme::ACCENT_LIGHT;

    p_geometry->draw_rect(Rect2(rect.position.x, bar_y, rect.size.x, bar_h), EditorTheme::BORDER_SUBTLE * mod, true);
    p_geometry->draw_rect(Rect2(rect.position.x, bar_y, rect.size.x * progress, bar_h), bar_col * mod, true);
}

/*registro de clase*/

void SplashScreen::_bind_methods() {
    ClassDB::add_signal<SplashScreen>("splash_finished");
}