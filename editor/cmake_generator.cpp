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
    // Construye el encabezado uniforme con nombre del proyecto y autor(es)
    std::ostringstream out;
    out << "# ========================================================================= #\n";
    out << "# " << p_project_name << " - " << p_subtitle << "\n";
    if (!p_author.empty()) {
        out << "# Autor(es): " << p_author << "\n";
    }
    out << "# Generado por Puzzle Engine\n";
    out << "# ========================================================================= #\n\n";
    return out.str();
}

String CMakeGenerator::build_root_cmake(const String& p_project_name, const String& p_author, const String& p_target_name) {
    // Define el proyecto CMake raiz enlazando solo las librerias modulares usadas por el juego
    std::ostringstream out;
    out << build_header(p_project_name, p_author, "Configuracion CMake Principal");
    out << "cmake_minimum_required(VERSION 3.20)\n";
    out << "project(" << p_target_name << " VERSION 0.1.0 LANGUAGES CXX)\n\n";
    out << "set(CMAKE_CXX_STANDARD 17)\n";
    out << "set(CMAKE_CXX_STANDARD_REQUIRED ON)\n";
    out << "set(CMAKE_RUNTIME_OUTPUT_DIRECTORY \"${CMAKE_BINARY_DIR}/bin\")\n\n";
    out << "# Modulos internos del juego (solo se compilan las clases incluidas en classes/)\n";
    out << "add_subdirectory(classes)\n";
    out << "add_subdirectory(scripts)\n\n";
    out << "add_executable(" << p_target_name << " scripts/main.cpp)\n";
    out << "target_link_libraries(" << p_target_name << " PRIVATE\n";
    out << "    " << p_target_name << "_classes\n";
    out << "    " << p_target_name << "_scripts\n";
    out << ")\n";
    return out.str();
}

String CMakeGenerator::build_classes_cmake(const String& p_project_name, const String& p_author, const String& p_target_name) {
    // Declara una libreria INTERFACE para permitir compilar incluso cuando classes/ aun esta vacia
    std::ostringstream out;
    out << build_header(p_project_name, p_author, "Modulo de Clases del Motor");
    out << "file(GLOB_RECURSE PROJECT_CLASS_SOURCES CONFIGURE_DEPENDS \"${CMAKE_CURRENT_SOURCE_DIR}/*.cpp\")\n\n";
    out << "add_library(" << p_target_name << "_classes INTERFACE)\n";
    out << "target_include_directories(" << p_target_name << "_classes INTERFACE \"${CMAKE_CURRENT_SOURCE_DIR}\")\n";
    out << "if(PROJECT_CLASS_SOURCES)\n";
    out << "    target_sources(" << p_target_name << "_classes INTERFACE ${PROJECT_CLASS_SOURCES})\n";
    out << "endif()\n";
    return out.str();
}

String CMakeGenerator::build_scripts_cmake(const String& p_project_name, const String& p_author, const String& p_target_name) {
    // Agrupa los scripts del proyecto excluyendo main.cpp porque ya pertenece al ejecutable raiz
    std::ostringstream out;
    out << build_header(p_project_name, p_author, "Modulo de Scripts (C++ / Witch Craft)");
    out << "file(GLOB_RECURSE PROJECT_SCRIPT_SOURCES CONFIGURE_DEPENDS \"${CMAKE_CURRENT_SOURCE_DIR}/*.cpp\")\n";
    out << "list(REMOVE_ITEM PROJECT_SCRIPT_SOURCES \"${CMAKE_CURRENT_SOURCE_DIR}/main.cpp\")\n\n";
    out << "add_library(" << p_target_name << "_scripts INTERFACE)\n";
    out << "target_include_directories(" << p_target_name << "_scripts INTERFACE \"${CMAKE_CURRENT_SOURCE_DIR}\")\n";
    out << "if(PROJECT_SCRIPT_SOURCES)\n";
    out << "    target_sources(" << p_target_name << "_scripts INTERFACE ${PROJECT_SCRIPT_SOURCES})\n";
    out << "endif()\n";
    return out.str();
}

String CMakeGenerator::build_module_cmake(const String& p_project_name, const String& p_author, const String& p_target_name) {
    // Plantilla generica para nuevas carpetas modulares agregadas desde el editor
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

bool CMakeGenerator::generate_project_cmake_files(
    const String& p_project_root,
    const String& p_project_name,
    const String& p_author,
    const String& p_target_name,
    String& r_out_error
) {
    r_out_error.clear();
    fs::path root(p_project_root);

    // Escribe de forma atomica el CMake raiz y los dos submodulos base del proyecto
    bool ok = true;
    ok &= FileAccess::store_string_atomic(
        (root / "CMakeLists.txt").generic_string(),
        build_root_cmake(p_project_name, p_author, p_target_name)
    );
    ok &= FileAccess::store_string_atomic(
        (root / "classes" / "CMakeLists.txt").generic_string(),
        build_classes_cmake(p_project_name, p_author, p_target_name)
    );
    ok &= FileAccess::store_string_atomic(
        (root / "scripts" / "CMakeLists.txt").generic_string(),
        build_scripts_cmake(p_project_name, p_author, p_target_name)
    );

    if (!ok) {
        r_out_error = "No se pudieron generar los archivos CMakeLists.txt iniciales.";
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