// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "globals/rendering_global/rendering_global.h"
#include "core/scene_tree.h"
#include "core/class_db.h"
#include "classes/register_class_types.h"
#include "classes/resources/texture_2d.h"

#include "editor/editor.h"
#include "editor/editor_theme.h"
#include "editor/splash_screen.h"
#include "editor/project_manager.h"
#include "editor/docks/editor_dock.h"
#include "editor/editor_workspace.h"
#include "editor/docks/filesystem_dock.h"
#include "editor/docks/script_editor_dock.h"
#include "editor/docks/viewport_2d_dock.h"
#include "editor/docks/inspector_dock.h"
#include "editor/docks/scene_tree_dock.h"
#include "editor/create_node_dialog.h"

/*registro de clases del editor*/

static void register_editor_classes() {
    ClassDB::register_class<SplashScreen>();
    ClassDB::register_class<ProjectManager>();
    ClassDB::register_class<EditorRoot>();
    ClassDB::register_class<EditorDock>();
    ClassDB::register_class<EditorWorkspace>();
    ClassDB::register_class<FileSystemDock>();
    ClassDB::register_class<ScriptEditorDock>();
    ClassDB::register_class<Viewport2DDock>();
    ClassDB::register_class<CreateNodeDialog>();
    ClassDB::register_class<SceneTreeDock>();
    ClassDB::register_class<InspectorDock>();
}

/*punto de entrada*/

int main() {
    register_core_classes();
    register_editor_classes();

    auto window = RenderingGlobal::get().create_window(
        Size2i(1280, 720),
        "Puzzle Engine",
        Point2i(100, 80),
        Window::Type::Editor
    );
    if (!window) return -1;

    // Configura modo Expand para acoplar la interfaz a toda el area de la ventana sin barras negras
    window->set_content_scale_size(Size2i(1280, 720));
    window->set_content_scale_mode(Viewport::StretchMode::Disabled);
    window->set_content_scale_aspect(Viewport::StretchAspect::Expand);

    // Aplica el tema grafito-azul a la barra de titulo principal
    window->set_title_bar_gradient(EditorTheme::SURFACE, EditorTheme::BG_DARKEST, true);
    window->set_title_bar_border_color(EditorTheme::BORDER_SUBTLE);
    window->set_title_bar_text_color(EditorTheme::TEXT_MAIN);
    window->set_title_bar_button_hover_color(EditorTheme::SURFACE_HOVER);

    EditorRoot* editor_root = new EditorRoot("EditorRoot");
    editor_root->set_size(window->get_viewport_size());
    SceneTree::get().set_root(editor_root);

    /*bucle principal*/

    window->set_frame_callback([&](double p_delta) {
        // Sincroniza el tamano logico de la raiz UI y el renderer con el viewport actual
        Vector2 vp_size = window->get_viewport_size();
        if (editor_root->get_size() != vp_size) {
            editor_root->set_size(vp_size);
        }

        RenderingGeometry& geom = window->get_rendering_geometry();
        geom.set_logical_viewport_size(vp_size);

        float dt = static_cast<float>(p_delta);
        SceneTree::get().physics_iteration(dt);
        SceneTree::get().iteration(dt);
        editor_root->propagate_draw(&geom);
    });

    RenderingGlobal::get().run(nullptr, RenderingGlobal::ClosePolicy::WhenPrimaryClosed);

    Texture2D::clear_cache();
    SceneTree::get().shutdown();
    return 0;
}