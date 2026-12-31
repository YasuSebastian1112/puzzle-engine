// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/cmake_generator.h"
#include "classes/file_access.h"
#include <filesystem>
#include <sstream>

namespace fs = std::filesystem;

/*plantillas*/

String CMakeGenerator::build_header(const String& p_project_name, const String& p_author, const String& p_subtitle) {
    // construye el encabezado uniforme con nombre del proyecto y autor(es)
    std::ostringstream out;
    out << "# ========================================================================= #\n";
    out << "# " << p_project_name << " - " << p_subtitle << "\n";
    if (!p_author.empty()) {
        out << "# Autor(es): " << p_author << "\n";
    }
    out << "# ========================================================================= #\n\n";
    return out.str();
}

String CMakeGenerator::build_sdk_cmake() {
    // archivo oculto y reservado: enlaza el proyecto con puzzle_runtime sin compilar el editor
    std::ostringstream out;
    out << "# ========================================================================= #\n";
    out << "# (NO MODIFICAR DE PREFERENCIA)\n";
    out << "# ========================================================================= #\n\n";
#ifdef PUZZLE_ENGINE_ROOT
    out << "set(PUZZLE_ENGINE_ROOT \"" << PUZZLE_ENGINE_ROOT << "\" CACHE PATH \"Ruta raiz de Puzzle Engine\")\n";
#else
    out << "set(PUZZLE_ENGINE_ROOT \"\" CACHE PATH \"Ruta raiz de Puzzle Engine\")\n";
#endif
    out << "set(PUZZLE_BUILD_EDITOR OFF CACHE BOOL \"\" FORCE)\n\n";
    out << "if(NOT EXISTS \"${PUZZLE_ENGINE_ROOT}/CMakeLists.txt\")\n";
    out << "    message(FATAL_ERROR \"[PuzzleSDK] No se encontro Puzzle Engine en: ${PUZZLE_ENGINE_ROOT}\")\n";
    out << "endif()\n\n";
    out << "add_subdirectory(\"${PUZZLE_ENGINE_ROOT}\" \"${CMAKE_BINARY_DIR}/_puzzle_runtime\" EXCLUDE_FROM_ALL)\n\n";
    out << "function(puzzle_link_runtime TARGET_NAME)\n";
    out << "    target_link_libraries(${TARGET_NAME} PRIVATE puzzle_runtime)\n";
    out << "endfunction()\n";
    return out.str();
}

String CMakeGenerator::build_root_cmake(const String& p_project_name, const String& p_author, const String& p_target_name) {
    // detecta automaticamente cualquier .cpp del usuario en la estructura libre del proyecto
    std::ostringstream out;
    out << build_header(p_project_name, p_author, "Configuracion CMake Principal");
    out << "cmake_minimum_required(VERSION 3.20)\n";
    out << "project(" << p_target_name << " VERSION 0.1.0 LANGUAGES C CXX)\n\n";
    out << "set(CMAKE_CXX_STANDARD 20)\n";
    out << "set(CMAKE_CXX_STANDARD_REQUIRED ON)\n";
    out << "set(CMAKE_CXX_EXTENSIONS OFF)\n";
    out << "set(CMAKE_RUNTIME_OUTPUT_DIRECTORY \"${CMAKE_BINARY_DIR}/bin\")\n\n";
    out << "# carga el runtime reservado de Puzzle Engine\n";
    out << "include(.puzzle/cmake/PuzzleSDK.cmake)\n\n";
    out << "# descubre automaticamente todos los fuentes C++ del proyecto (estructura libre)\n";
    out << "file(GLOB_RECURSE PROJECT_USER_SOURCES CONFIGURE_DEPENDS \"${CMAKE_CURRENT_SOURCE_DIR}/*.cpp\")\n";
    out << "list(FILTER PROJECT_USER_SOURCES EXCLUDE REGEX \"/(build|\\\\.puzzle)/\")\n\n";
    out << "add_executable(" << p_target_name << "\n";
    out << "    \"${CMAKE_CURRENT_SOURCE_DIR}/.puzzle/runtime/main.cpp\"\n";
    out << "    ${PROJECT_USER_SOURCES}\n";
    out << ")\n";
    out << "target_include_directories(" << p_target_name << " PRIVATE \"${CMAKE_CURRENT_SOURCE_DIR}\")\n";
    out << "puzzle_link_runtime(" << p_target_name << ")\n";
    return out.str();
}

String CMakeGenerator::build_module_cmake(const String& p_project_name, const String& p_author, const String& p_target_name) {
    // plantilla generica para nuevas carpetas modulares agregadas opcionalmente desde el editor
    std::ostringstream out;
    out << build_header(p_project_name, p_author, "Submodulo " + p_target_name);
    out << "file(GLOB_RECURSE MODULE_SOURCES CONFIGURE_DEPENDS \"${CMAKE_CURRENT_SOURCE_DIR}/*.cpp\")\n\n";
    out << "add_library(" << p_target_name << " INTERFACE)\n";
    out << "target_include_directories(" << p_target_name << " INTERFACE \"${CMAKE_CURRENT_SOURCE_DIR}\")\n";
    out << "if(MODULE_SOURCES)\n";
    out << "    target_sources(" << p_target_name << " INTERFACE ${MODULE_SOURCES})\n";
    out << "endif()\n";
    return out.str();
}

/*generacion de archivos*/

bool CMakeGenerator::ensure_sdk_files(const String& p_project_root, String& r_out_error) {
    r_out_error.clear();
    fs::path sdk_dir = fs::path(p_project_root) / ".puzzle" / "cmake";

    if (!FileAccess::make_dir_recursive(sdk_dir.generic_string())) {
        r_out_error = "No se pudo crear la carpeta reservada .puzzle/cmake.";
        return false;
    }

    if (!FileAccess::store_string_atomic((sdk_dir / "PuzzleSDK.cmake").generic_string(), build_sdk_cmake())) {
        r_out_error = "No se pudo escribir .puzzle/cmake/PuzzleSDK.cmake.";
        return false;
    }
    return true;
}

bool CMakeGenerator::generate_project_cmake_files(
    const String& p_project_root,
    const String& p_project_name,
    const String& p_author,
    const String& p_target_name,
    String& r_out_error
) {
    r_out_error.clear();
    fs::path root(p_project_root);

    if (!ensure_sdk_files(p_project_root, r_out_error)) {
        return false;
    }

    if (!FileAccess::store_string_atomic(
            (root / "CMakeLists.txt").generic_string(),
            build_root_cmake(p_project_name, p_author, p_target_name)
        )) {
        r_out_error = "No se pudo generar el archivo CMakeLists.txt principal.";
        return false;
    }
    return true;
}

bool CMakeGenerator::generate_module_cmake(
    const String& p_dir_path,
    const String& p_project_name,
    const String& p_author,
    const String& p_target_name,
    String& r_out_error
) {
    r_out_error.clear();
    String cmake_path = (fs::path(p_dir_path) / "CMakeLists.txt").generic_string();
    if (!FileAccess::store_string_atomic(cmake_path, build_module_cmake(p_project_name, p_author, p_target_name))) {
        r_out_error = "No se pudo crear CMakeLists.txt en: " + p_dir_path;
        return false;
    }
    return true;
}