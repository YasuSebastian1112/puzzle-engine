// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"

class Panel;
class CenterContainer;
class VBoxContainer;
class TextureRect;
class Label;

class SplashScreen : public Interface {
    CLASS_TYPE(SplashScreen, Interface);

public:
    SplashScreen(const String& p_name = "SplashScreen");
    virtual ~SplashScreen() override = default;

    void set_duration(float p_seconds) { duration = p_seconds; }

    virtual void _process(float p_delta) override;

private:
    Panel* background = nullptr;
    CenterContainer* center_box = nullptr;
    VBoxContainer* content_vbox = nullptr;
    TextureRect* logo_rect = nullptr;
    Label* title_label = nullptr;
    Label* status_label = nullptr;

    float elapsed = 0.0f;
    float duration = 2.8f;
    float dot_timer = 0.0f;
    int dot_count = 0;
    bool finished = false;
};