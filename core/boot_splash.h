// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include "classes/resources/texture_2d.h"
#include <functional>
#include <vector>

class CenterContainer;
class VBoxContainer;
class TextureRect;
class Label;

class BootSplash : public Interface {
    CLASS_TYPE(BootSplash, Interface);

public:
    /*ciclo de vida*/
    BootSplash(const String& p_name = "BootSplash");
    virtual ~BootSplash() override = default;

    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*configuracion visual*/
    void configure_from_project_settings(const Ref<Texture2D>& p_fallback_logo = Ref<Texture2D>());
    void set_logo(const Ref<Texture2D>& p_texture);
    void set_title(const String& p_title);
    void set_background_color(const Color& p_color);
    void set_min_duration(float p_seconds) { min_duration = p_seconds; }
    void set_show_status_text(bool p_show);

    /*cola de tareas de carga*/
    void add_task(const String& p_status_label, std::function<bool()> p_task);
    void clear_tasks();
    void start();

    bool is_finished() const { return finished; }
    bool has_failed() const  { return failed; }
    const String& get_last_error() const { return last_error; }

    /*callback de finalizacion*/
    void set_on_finished(std::function<void(bool)> p_cb) { on_finished_cb = std::move(p_cb); }

private:
    /*estructuras internas*/
    struct BootTask {
        String label;
        std::function<bool()> fn;
    };

    /*elementos de interfaz*/
    CenterContainer* center_box = nullptr;
    VBoxContainer* content_vbox = nullptr;
    TextureRect* logo_rect = nullptr;
    Label* title_label = nullptr;
    Label* status_label = nullptr;

    /*estado visual*/
    Color bg_color = Color::from_hex("#0B0F14");
    Color accent_color = Color::from_hex("#4682B8");
    Color success_color = Color::from_hex("#3FB978");
    Color error_color = Color::from_hex("#D9535F");
    Vector2 last_viewport_size = Vector2(-1.0f, -1.0f);

    /*estado de ejecucion*/
    std::vector<BootTask> tasks;
    size_t current_task_index = 0;
    float elapsed = 0.0f;
    float min_duration = 0.35f;
    float visual_progress = 0.0f;
    int warmup_frames = 2; // espera frames iniciales para dibujar la pantalla antes de tareas pesadas
    bool running = false;
    bool finished = false;
    bool failed = false;
    String last_error;

    std::function<void(bool)> on_finished_cb;

    /*utilidades internas*/
    void _sync_responsive_layout();
    void _finish(bool p_success);
    static Ref<Texture2D> _load_texture_from_disk(const String& p_path);
};