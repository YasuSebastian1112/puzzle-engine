// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"

class SplashScreen;
class BootSplash;
class ProjectManager;
class EditorWorkspace;

class EditorRoot : public Interface {
    CLASS_TYPE(EditorRoot, Interface);

public:
    /*ciclo de vida*/
    EditorRoot(const String& p_name = "EditorRoot");
    virtual ~EditorRoot() override = default;

    virtual void _process(float p_delta) override;

private:
    /*pantallas principales*/
    SplashScreen* splash = nullptr;
    BootSplash* project_boot_splash = nullptr;
    ProjectManager* project_manager = nullptr;
    EditorWorkspace* workspace = nullptr;
    Vector2 last_root_size = Vector2(-1.0f, -1.0f);
};