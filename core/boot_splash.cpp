// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "core/boot_splash.h"
#include "core/class_db.h"
#include "core/project_settings.h"
#include "classes/file_access.h"
#include "classes/interface/center_container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/texture_rect.h"
#include "classes/interface/label.h"
#include "classes/resources/font_resource.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cmath>

/*ciclo de vida*/

BootSplash::BootSplash(const String& p_name) : Interface(p_name) {
    center_box   = new CenterContainer("BootSplashCenter");
    content_vbox = new VBoxContainer("BootSplashContent");
    logo_rect    = new TextureRect("BootSplashLogo");
    title_label  = new Label("BootSplashTitle");
    status_label = new Label("BootSplashStatus");

    add_child(center_box);

    content_vbox->set_separation(16.0f);
    content_vbox->set_alignment(BoxContainer::AlignmentMode::Center);
    center_box->add_child(content_vbox);

    logo_rect->set_expand_mode(TextureRect::ExpandMode::IgnoreSize);
    logo_rect->set_stretch_mode(TextureRect::StretchMode::KeepAspectCentered);
    logo_rect->set_custom_minimum_size(Vector2(220.0f, 220.0f));
    logo_rect->set_size(Vector2(220.0f, 220.0f));
    logo_rect->set_visible(false);
    content_vbox->add_child(logo_rect);

    title_label->set_text("Puzzle Engine");
    title_label->set_font(FontResource::get_default_font(36));
    title_label->set_font_color(Color::from_hex("#F2F5F8"));
    title_label->set_horizontal_alignment(Label::ALIGN_CENTER);
    title_label->set_custom_minimum_size(Vector2(420.0f, 46.0f));
    content_vbox->add_child(title_label);

    status_label->set_text("Preparando...");
    status_label->set_font(FontResource::get_default_font(13));
    status_label->set_font_color(Color::from_hex("#9EB0C4"));
    status_label->set_horizontal_alignment(Label::ALIGN_CENTER);
    status_label->set_custom_minimum_size(Vector2(420.0f, 22.0f));
    add_child(status_label);

    queue_redraw();
}

/*configuracion visual*/

void BootSplash::configure_from_project_settings(const Ref<Texture2D>& p_fallback_logo) {
    ProjectSettings& ps = ProjectSettings::get();

    set_title(ps.get_project_name());
    set_background_color(ps.get_color("application", "boot_splash_bg_color", Color::from_hex("#0B0F14")));

    // intenta cargar la imagen configurada en el proyecto o usa el respaldo proporcionado
    Ref<Texture2D> chosen_logo;
    String splash_img = ps.get_string("application", "boot_splash_image", "");
    if (!splash_img.empty()) {
        chosen_logo = _load_texture_from_disk(ps.resolve_path(splash_img));
    }
    if (!chosen_logo.is_valid()) {
        String icon_img = ps.get_project_icon();
        if (!icon_img.empty()) {
            chosen_logo = _load_texture_from_disk(ps.resolve_path(icon_img));
        }
    }
    if (!chosen_logo.is_valid()) {
        chosen_logo = p_fallback_logo;
    }

    set_logo(chosen_logo);
}

void BootSplash::set_logo(const Ref<Texture2D>& p_texture) {
    if (!logo_rect) return;
    if (p_texture.is_valid()) {
        logo_rect->set_texture(p_texture);
        logo_rect->set_visible(true);
    } else {
        logo_rect->set_visible(false);
    }
    queue_redraw();
}

void BootSplash::set_title(const String& p_title) {
    if (!title_label) return;
    title_label->set_text(p_title);
    title_label->set_visible(!p_title.empty());
    queue_redraw();
}

void BootSplash::set_background_color(const Color& p_color) {
    bg_color = p_color;
    queue_redraw();
}

void BootSplash::set_show_status_text(bool p_show) {
    if (status_label) {
        status_label->set_visible(p_show);
        queue_redraw();
    }
}

/*cola de tareas de carga*/

void BootSplash::add_task(const String& p_status_label, std::function<bool()> p_task) {
    if (!p_task) return;
    tasks.push_back({ p_status_label, std::move(p_task) });
}

void BootSplash::clear_tasks() {
    tasks.clear();
    current_task_index = 0;
    elapsed = 0.0f;
    visual_progress = 0.0f;
    running = false;
    finished = false;
    failed = false;
    last_error.clear();
}

void BootSplash::start() {
    current_task_index = 0;
    elapsed = 0.0f;
    visual_progress = 0.0f;
    warmup_frames = 2;
    running = true;
    finished = false;
    failed = false;
    last_error.clear();

    if (status_label) {
        status_label->set_font_color(Color::from_hex("#9EB0C4"));
        status_label->set_text(tasks.empty() ? "Iniciando..." : tasks[0].label);
    }
    queue_redraw();
}

/*layout adaptable*/

void BootSplash::_sync_responsive_layout() {
    if (Interface* parent_ui = Object::cast_to<Interface>(get_parent())) {
        Vector2 parent_sz = parent_ui->get_size();
        if (parent_sz.x > 1.0f && parent_sz.y > 1.0f && get_size() != parent_sz) {
            set_size(parent_sz);
        }
    }

    Vector2 sz = get_size();
    if (sz.x <= 1.0f || sz.y <= 1.0f || sz == last_viewport_size) return;
    last_viewport_size = sz;

    if (center_box) {
        center_box->set_position(Vector2(0.0f, -24.0f));
        center_box->set_size(sz);
    }
    if (status_label) {
        float w = std::min(520.0f, std::max(260.0f, sz.x - 64.0f));
        status_label->set_size(Vector2(w, 22.0f));
        status_label->set_position(Vector2(std::floor((sz.x - w) * 0.5f), std::floor(sz.y * 0.5f + 172.0f)));
    }
}

void BootSplash::_finish(bool p_success) {
    running = false;
    finished = true;
    failed = !p_success;
    visual_progress = p_success ? 1.0f : visual_progress;

    emit_signal("boot_finished");
    if (on_finished_cb) {
        on_finished_cb(p_success);
    }
}

Ref<Texture2D> BootSplash::_load_texture_from_disk(const String& p_path) {
    if (p_path.empty() || !FileAccess::file_exists(p_path)) return Ref<Texture2D>();
    std::vector<uint8_t> bytes = FileAccess::get_file_as_bytes(p_path);
    if (bytes.empty()) return Ref<Texture2D>();

    Texture2D* tex = new Texture2D();
    if (!tex->load_from_memory(bytes.data(), bytes.size(), true)) {
        delete tex;
        return Ref<Texture2D>();
    }
    return Ref<Texture2D>(tex);
}

/*procesamiento y render*/

void BootSplash::_process(float p_delta) {
    _sync_responsive_layout();
    Interface::_process(p_delta);

    if (!running || finished) return;

    elapsed += p_delta;

    // permite dibujar los primeros frames antes de ejecutar tareas sincronas pesadas
    if (warmup_frames > 0) {
        warmup_frames--;
        queue_redraw();
        return;
    }

    // ejecuta una tarea por frame para evitar congelamientos visibles
    if (current_task_index < tasks.size()) {
        const BootTask& task = tasks[current_task_index];
        if (status_label && !task.label.empty()) {
            status_label->set_text(task.label);
        }

        bool ok = task.fn ? task.fn() : true;
        if (!ok) {
            last_error = "Error durante: " + task.label;
            if (status_label) {
                status_label->set_font_color(error_color);
                status_label->set_text(last_error);
            }
            _finish(false);
            queue_redraw();
            return;
        }

        current_task_index++;
        if (current_task_index < tasks.size() && status_label) {
            status_label->set_text(tasks[current_task_index].label);
        }
    }

    float task_ratio = tasks.empty()
        ? 1.0f
        : (static_cast<float>(current_task_index) / static_cast<float>(tasks.size()));
    float time_ratio = (min_duration > 0.0f) ? std::clamp(elapsed / min_duration, 0.0f, 1.0f) : 1.0f;
    float target_progress = std::min(task_ratio, time_ratio);

    visual_progress = visual_progress + (target_progress - visual_progress) * std::clamp(p_delta * 14.0f, 0.0f, 1.0f);

    if (current_task_index >= tasks.size() && elapsed >= min_duration) {
        if (status_label) {
            status_label->set_font_color(success_color);
            status_label->set_text("Listo");
        }
        _finish(true);
        return;
    }

    queue_redraw();
}

void BootSplash::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod  = get_global_modulate();

    // fondo con degradado vertical sutil basado en bg_color
    Color top_col = bg_color.lightened(0.06f);
    Color bot_col = bg_color;
    constexpr int BANDS = 48;
    float band_h = rect.size.y / static_cast<float>(BANDS);
    for (int i = 0; i < BANDS; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(BANDS - 1);
        Color c = top_col.lerp(bot_col, t);
        p_geometry->draw_rect(
            Rect2(rect.position.x, rect.position.y + i * band_h, rect.size.x, band_h + 1.0f),
            c * mod,
            true
        );
    }

    // barra de progreso centrada debajo del titulo
    float bar_w = std::clamp(rect.size.x * 0.34f, 260.0f, 440.0f);
    float bar_h = 5.0f;
    float bar_x = std::floor(rect.position.x + (rect.size.x - bar_w) * 0.5f);
    float bar_y = std::floor(rect.position.y + rect.size.y * 0.5f + 154.0f);

    Rect2 track_rect(bar_x, bar_y, bar_w, bar_h);
    p_geometry->draw_rect(track_rect, Color(0.07f, 0.09f, 0.12f, 0.90f) * mod, true);
    p_geometry->draw_rect(track_rect, Color(0.18f, 0.24f, 0.32f, 0.90f) * mod, false, 1.0f);

    float fill_w = bar_w * std::clamp(visual_progress, 0.0f, 1.0f);
    Color bar_col = failed ? error_color : ((visual_progress >= 0.98f) ? success_color : accent_color);
    if (fill_w > 0.5f) {
        p_geometry->draw_rect(Rect2(bar_x, bar_y, fill_w, bar_h), bar_col * mod, true);
    }
}

/*registro de clase*/

void BootSplash::_bind_methods() {
    ClassDB::add_signal<BootSplash>("boot_finished");
}