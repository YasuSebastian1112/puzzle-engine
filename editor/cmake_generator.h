// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/object.h"

class CMakeGenerator {
public:
    /*generacion de archivos*/

    // crea el CMakeLists raiz, el SDK reservado (.puzzle/) y los submodulos base
    static bool generate_project_cmake_files(
        const String& p_project_root,
        const String& p_project_name,
        const String& p_author,
        const String& p_target_name,
        String& r_out_error
    );

    // regenera unicamente el archivo reservado .puzzle/cmake/PuzzleSDK.cmake
    static bool ensure_sdk_files(
        const String& p_project_root,
        String& r_out_error
    );

    // crea un CMakeLists.txt independiente dentro de una subcarpeta modular
    static bool generate_module_cmake(
        const String& p_dir_path,
        const String& p_project_name,
        const String& p_author,
        const String& p_target_name,
        String& r_out_error
    );

    /*plantillas*/
    static String build_header(const String& p_project_name, const String& p_author, const String& p_subtitle);
    static String build_root_cmake(const String& p_project_name, const String& p_author, const String& p_target_name);
    static String build_sdk_cmake();
    static String build_classes_cmake(const String& p_project_name, const String& p_author, const String& p_target_name);
    static String build_scripts_cmake(const String& p_project_name, const String& p_author, const String& p_target_name);
    static String build_module_cmake(const String& p_project_name, const String& p_author, const String& p_target_name);
};