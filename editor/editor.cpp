// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/editor.h"
#include "editor/splash_screen.h"
#include "editor/project_manager.h"
#include "editor/editor_workspace.h"
#include "core/class_db.h"

/*ciclo de vida*/

EditorRoot::EditorRoot(const String& p_name) : Interface(p_name) {
    set_anchors_preset(LayoutPreset::FullRect);

    splash = new SplashScreen("SplashScreen");
    project_manager = new ProjectManager("ProjectManager");
    workspace = new EditorWorkspace("EditorWorkspace");

    project_manager->set_visible(false);
    workspace->set_visible(false);

    add_child(splash);
    add_child(project_manager);
    add_child(workspace);

    // Transicion automatica del splash hacia el gestor de proyectos
    splash->connect("splash_finished", [this](const std::vector<Variant>&) {
        splash->set_visible(false);
        project_manager->set_visible(true);
    });

    // Transicion del gestor de proyectos al espacio de trabajo del editor
    project_manager->set_on_project_opened([this](const String&) {
        project_manager->set_visible(false);
        workspace->open_active_project();
        workspace->set_visible(true);
    });

    // Retorno desde el editor al gestor de proyectos
    // Retorno desde el editor al gestor de proyectos
    workspace->connect("return_to_project_manager", [this](const std::vector<Variant>&) {
        workspace->set_visible(false);
        project_manager->set_visible(true);
        project_manager->refresh_projects();
    });
}

void EditorRoot::_process(float p_delta) {
    Interface::_process(p_delta);

    // Propaga el tamano del viewport a las pantallas hijas cuando cambia la ventana
    Vector2 sz = get_size();
    if (sz.x > 1.0f && sz.y > 1.0f && sz != last_root_size) {
        last_root_size = sz;
        if (splash)          splash->set_size(sz);
        if (project_manager) project_manager->set_size(sz);
        if (workspace)       workspace->set_size(sz);
    }
}

/*registro de clase*/

void EditorRoot::_bind_methods() {}