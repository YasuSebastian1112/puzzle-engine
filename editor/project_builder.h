// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/object.h"
#include "core/mathematics/math_2d.h"

/*opciones de creacion de proyecto*/

struct ProjectCreateOptions {
    String name = "New Puzzle Project";
    String author = "";
    String parent_dir;
    bool create_subfolder = true;
    Size2i window_size = Size2i(1280, 720);
    bool generate_cmake = true;
    bool generate_gitignore = true;
};

/*constructor y gestor de proyectos en disco*/

class ProjectBuilder {
public:
    /*operaciones principales*/
    static bool create_project(
        const ProjectCreateOptions& p_options,
        String& r_out_pzl_path,
        String& r_out_error
    );

    static bool ensure_runtime_entry(
        const String& p_project_root,
        String& r_out_error
    );

    static bool rename_project(
        const String& p_pzl_path,
        const String& p_new_name,
        String& r_out_error
    );

    static bool duplicate_project(
        const String& p_source_pzl_path,
        const String& p_dest_dir,
        const String& p_new_name,
        String& r_out_pzl_path,
        String& r_out_error
    );

    static bool delete_project(
        const String& p_pzl_path,
        bool p_delete_files_on_disk,
        String& r_out_error
    );

    /*modulos y carpetas del proyecto*/
    static bool create_directory_module(
        const String& p_dir_path,
        const String& p_target_name,
        bool p_create_cmake,
        String& r_out_error
    );

    /*validacion*/
    static String sanitize_target_name(const String& p_name);
    static bool is_directory_empty(const String& p_dir_path);

private:
    /*generadores de plantillas base*/
    static String _build_main_cpp(const String& p_project_name, const String& p_author);
    static String _build_gitignore();
};