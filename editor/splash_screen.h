// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include <vector>

class CenterContainer;
class VBoxContainer;
class TextureRect;
class Label;

class SplashScreen : public Interface {
    CLASS_TYPE(SplashScreen, Interface);

public:
    /*ciclo de vida*/
    SplashScreen(const String& p_name = "SplashScreen");
    virtual ~SplashScreen() override = default;

    void set_duration(float p_seconds) { duration = p_seconds; }
    const std::vector<String>& get_discovered_projects() const { return discovered_projects; }

    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

private:
    /*elementos de interfaz*/
    CenterContainer* center_box = nullptr;
    VBoxContainer* content_vbox = nullptr;
    TextureRect* logo_rect = nullptr;
    Label* title_label = nullptr;

    /*estado de carga y animacion*/
    std::vector<String> discovered_projects;
    Vector2 last_viewport_size = Vector2(-1.0f, -1.0f);
    float elapsed = 0.0f;
    float duration = 2.8f;
    bool projects_scanned = false;
    bool finished = false;

    /*utilidades internas*/
    void _sync_responsive_layout();
    void _scan_projects_placeholder();
    float _compute_fade_alpha() const;
};