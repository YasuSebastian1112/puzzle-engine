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
    // mantiene la raiz en modo posicion para respetar el tamano real de la ventana al maximizar
    center_box   = new CenterContainer("SplashCenter");
    content_vbox = new VBoxContainer("SplashContent");
    logo_rect    = new TextureRect("EngineLogo");
    title_label  = new Label("EngineTitle");

    // contenedor central con logo grande y titulo
    add_child(center_box);

    content_vbox->set_separation(16.0f);
    content_vbox->set_alignment(BoxContainer::AlignmentMode::Center);
    center_box->add_child(content_vbox);

    logo_rect->set_texture(EditorTheme::load_engine_logo());
    logo_rect->set_expand_mode(TextureRect::ExpandMode::IgnoreSize);
    logo_rect->set_stretch_mode(TextureRect::StretchMode::KeepAspectCentered);
    logo_rect->set_custom_minimum_size(Vector2(240.0f, 240.0f));
    logo_rect->set_size(Vector2(240.0f, 240.0f));
    content_vbox->add_child(logo_rect);

    title_label->set_text("Puzzle Engine");
    title_label->set_font(FontResource::get_default_font(42));
    title_label->set_font_color(EditorTheme::TEXT_MAIN);
    title_label->set_horizontal_alignment(Label::ALIGN_CENTER);
    title_label->set_custom_minimum_size(Vector2(360.0f, 50.0f));
    content_vbox->add_child(title_label);

    queue_redraw();
}

/*layout adaptable y animacion*/

void SplashScreen::_sync_responsive_layout() {
    Vector2 sz = get_size();
    if (sz.x <= 1.0f || sz.y <= 1.0f || sz == last_viewport_size) return;
    last_viewport_size = sz;

    // centra el bloque principal ligeramente arriba para dar aire a la barra de progreso
    if (center_box) {
        center_box->set_position(Vector2(0.0f, -20.0f));
        center_box->set_size(sz);
    }
}

float SplashScreen::_compute_fade_alpha() const {
    constexpr float FADE_OUT = 0.28f;

    if (duration > FADE_OUT && elapsed > duration - FADE_OUT) {
        float t = std::clamp((duration - elapsed) / FADE_OUT, 0.0f, 1.0f);
        return t * t * (3.0f - 2.0f * t);
    }
    return 1.0f;
}

/*busqueda de proyectos*/

void SplashScreen::_scan_projects_placeholder() {
    // espacio reservado para escanear rutas recientes y archivos project.pzl en disco
    discovered_projects.clear();
    projects_scanned = true;
}

/*procesamiento y render*/

void SplashScreen::_process(float p_delta) {
    _sync_responsive_layout();

    Interface::_process(p_delta);
    if (finished) return;

    elapsed += p_delta;

    // ejecuta la fase de busqueda de proyectos a mitad de la carga
    if (!projects_scanned && elapsed >= duration * 0.40f) {
        _scan_projects_placeholder();
    }

    if (elapsed >= duration) {
        finished = true;
        emit_signal("splash_finished");
        return;
    }

    // mantiene el repintado continuo mientras la animacion siga activa
    queue_redraw();
}

void SplashScreen::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod  = get_global_modulate();

    // fondo con degradado vertical azulado oscuro
    const Color top_color    = EditorTheme::ACCENT_DARK.lerp(EditorTheme::BG_DARKEST, 0.28f);
    const Color bottom_color = EditorTheme::BG_DARKEST;

    constexpr int BANDS = 72;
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

    // grilla tecnica sutil con espaciado amplio
    constexpr float GRID_STEP = 96.0f;
    Color grid_col(EditorTheme::ACCENT_LIGHT.r, EditorTheme::ACCENT_LIGHT.g, EditorTheme::ACCENT_LIGHT.b, 0.045f);
    for (float x = rect.position.x; x <= rect.position.x + rect.size.x; x += GRID_STEP) {
        p_geometry->draw_line(
            Vector2(x, rect.position.y),
            Vector2(x, rect.position.y + rect.size.y),
            grid_col * mod,
            1.0f
        );
    }
    for (float y = rect.position.y; y <= rect.position.y + rect.size.y; y += GRID_STEP) {
        p_geometry->draw_line(
            Vector2(rect.position.x, y),
            Vector2(rect.position.x + rect.size.x, y),
            grid_col * mod,
            1.0f
        );
    }

    // barra de progreso estilizada centrada debajo del titulo
    float raw_progress = (duration > 0.0f) ? std::clamp(elapsed / duration, 0.0f, 1.0f) : 1.0f;
    float progress = 1.0f - (1.0f - raw_progress) * (1.0f - raw_progress);

    float bar_w = std::clamp(rect.size.x * 0.34f, 260.0f, 440.0f);
    float bar_h = 5.0f;
    float bar_x = std::floor(rect.position.x + (rect.size.x - bar_w) * 0.5f);
    float bar_y = std::floor(rect.position.y + rect.size.y * 0.5f + 162.0f);

    Rect2 track_rect(bar_x, bar_y, bar_w, bar_h);
    Color track_bg(0.08f, 0.10f, 0.14f, 0.90f);
    p_geometry->draw_rect(track_rect, track_bg * mod, true);
    p_geometry->draw_rect(track_rect, EditorTheme::BORDER_SUBTLE * mod, false, 1.0f);

    float fill_w = bar_w * progress;
    Color bar_col = (raw_progress >= 0.85f) ? EditorTheme::DETAIL_GREEN : EditorTheme::ACCENT_LIGHT;
    if (fill_w > 0.5f) {
        p_geometry->draw_rect(Rect2(bar_x, bar_y, fill_w, bar_h), bar_col * mod, true);

        // destello luminoso en la punta activa de la barra
        Vector2 tip(bar_x + fill_w, bar_y + bar_h * 0.5f);
        Color tip_glow(bar_col.r, bar_col.g, bar_col.b, 0.35f);
        p_geometry->draw_circle(tip, 6.0f, tip_glow * mod, true, 16);
        p_geometry->draw_circle(tip, 2.5f, Color::white() * mod, true, 12);
    }
}

/*registro de clase*/

void SplashScreen::_bind_methods() {
    ClassDB::add_signal<SplashScreen>("splash_finished");
}