// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/editor.h"
#include "editor/splash_screen.h"
#include "editor/project_manager.h"
#include "core/class_db.h"

/*ciclo de vida*/

EditorRoot::EditorRoot(const String& p_name) : Interface(p_name) {
    set_anchors_preset(LayoutPreset::FullRect);

    splash = new SplashScreen("SplashScreen");
    project_manager = new ProjectManager("ProjectManager");

    project_manager->set_visible(false);

    add_child(splash);
    add_child(project_manager);

    // Transicion automatica del splash hacia el gestor de proyectos
    splash->connect("splash_finished", [this](const std::vector<Variant>&) {
        splash->set_visible(false);
        project_manager->set_visible(true);
    });
}

void EditorRoot::_process(float p_delta) {
    Interface::_process(p_delta);

    // Propaga el tamano del viewport a las pantallas hijas cuando cambia la ventana
    Vector2 sz = get_size();
    if (sz.x > 1.0f && sz.y > 1.0f && sz != last_root_size) {
        last_root_size = sz;
        if (splash) splash->set_size(sz);
        if (project_manager) project_manager->set_size(sz);
    }
}

/*registro de clase*/

void EditorRoot::_bind_methods() {}