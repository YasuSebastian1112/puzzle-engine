// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "globals/rendering_global/rendering_global.h"
#include "classes/register_class_types.h"
#include "core/class_db.h"
#include "editor/editor.h"
#include "editor/splash_screen.h"
#include "editor/project_manager.h"

int main() {
    register_core_classes();
    ClassDB::register_class<SplashScreen>();
    ClassDB::register_class<ProjectManager>();
    ClassDB::register_class<EditorRoot>();

    auto& rg = RenderingGlobal::get();
    rg.init();

    auto win = rg.create_window(
        Size2i(1280, 720),
        "Puzzle Engine - Editor",
        Point2i(100, 100),
        Window::Type::Editor
    );
    if (!win) {
        return -1;
    }

    win->set_content_scale_mode(Viewport::StretchMode::CanvasItems);
    win->set_content_scale_aspect(Viewport::StretchAspect::Keep);

    // Raiz de la interfaz del editor (Splash -> ProjectManager)
    EditorRoot* editor = new EditorRoot("Editor");
    editor->set_size(win->get_viewport_size());
    editor->propagate_ready();

    win->set_frame_callback([&](double delta) {
        float dt = static_cast<float>(delta);
        Vector2 vp = win->get_viewport_size();
        auto& geom = win->get_rendering_geometry();

        if (editor->get_size() != vp) {
            editor->set_size(vp);
        }

        editor->propagate_process(dt);
        editor->propagate_draw(&geom);
    });

    rg.run(nullptr, RenderingGlobal::ClosePolicy::WhenPrimaryClosed);

    delete editor;
    return 0;
}