// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/editor.h"
#include "editor/editor_theme.h"
#include "editor/splash_screen.h"
#include "editor/project_manager.h"
#include "editor/editor_workspace.h"
#include "core/boot_splash.h"
#include "core/class_db.h"

/*ciclo de vida*/

EditorRoot::EditorRoot(const String& p_name) : Interface(p_name) {
    set_anchors_preset(LayoutPreset::FullRect);

    splash = new SplashScreen("SplashScreen");
    project_boot_splash = new BootSplash("ProjectBootSplash");
    project_manager = new ProjectManager("ProjectManager");
    workspace = new EditorWorkspace("EditorWorkspace");

    project_boot_splash->set_visible(false);
    project_manager->set_visible(false);
    workspace->set_visible(false);

    add_child(splash);
    add_child(project_boot_splash);
    add_child(project_manager);
    add_child(workspace);

    // transicion automatica del splash inicial hacia el gestor de proyectos
    splash->connect("splash_finished", [this](const std::vector<Variant>&) {
        splash->set_visible(false);
        project_manager->set_visible(true);
    });

    // transicion del gestor de proyectos al editor pasando por BootSplash
    project_manager->set_on_project_opened([this](const String&) {
        project_manager->set_visible(false);
        workspace->set_visible(false);

        project_boot_splash->clear_tasks();
        project_boot_splash->configure_from_project_settings(EditorTheme::load_engine_logo());
        project_boot_splash->set_min_duration(0.45f);
        project_boot_splash->add_task("Verificando SDK del proyecto...", [this]() {
            return workspace->load_step_prepare_sdk();
        });
        project_boot_splash->add_task("Indexando sistema de archivos...", [this]() {
            return workspace->load_step_refresh_filesystem();
        });
        project_boot_splash->add_task("Abriendo escena principal...", [this]() {
            return workspace->load_step_open_initial_scene();
        });
        project_boot_splash->set_on_finished([this](bool) {
            project_boot_splash->set_visible(false);
            workspace->set_visible(true);
        });

        project_boot_splash->set_size(get_size());
        project_boot_splash->set_visible(true);
        project_boot_splash->start();
    });

    // retorno desde el editor al gestor de proyectos
    workspace->connect("return_to_project_manager", [this](const std::vector<Variant>&) {
        project_boot_splash->set_visible(false);
        workspace->set_visible(false);
        project_manager->set_visible(true);
        project_manager->refresh_projects();
    });
}

void EditorRoot::_process(float p_delta) {
    Interface::_process(p_delta);

    // propaga el tamano del viewport a las pantallas hijas cuando cambia la ventana
    Vector2 sz = get_size();
    if (sz.x > 1.0f && sz.y > 1.0f && sz != last_root_size) {
        last_root_size = sz;
        if (splash)              splash->set_size(sz);
        if (project_boot_splash) project_boot_splash->set_size(sz);
        if (project_manager)     project_manager->set_size(sz);
        if (workspace)           workspace->set_size(sz);
    }
}

/*registro de clase*/

void EditorRoot::_bind_methods() {}