// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"

class SplashScreen;
class ProjectManager;

class EditorRoot : public Interface {
    CLASS_TYPE(EditorRoot, Interface);

public:
    EditorRoot(const String& p_name = "EditorRoot");
    virtual ~EditorRoot() override = default;

private:
    SplashScreen* splash = nullptr;
    ProjectManager* project_manager = nullptr;
};