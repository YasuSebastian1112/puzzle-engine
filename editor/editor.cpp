namespace Sierra { void editor_stub() {} }// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/editor.h"
#include "editor/splash_screen.h"
#include "editor/project_manager.h"
#include "core/class_db.h"

EditorRoot::EditorRoot(const String& p_name) : Interface(p_name) {
    splash = new SplashScreen("SplashScreen");
    project_manager = new ProjectManager("ProjectManager");

    project_manager->set_visible(false);

    add_child(splash);
    add_child(project_manager);

    // Transicion automatica del splash al gestor de proyectos
    splash->connect("splash_finished", [this](const std::vector<Variant>&) {
        splash->set_visible(false);
        project_manager->set_visible(true);
    });
}

void EditorRoot::_bind_methods() {}