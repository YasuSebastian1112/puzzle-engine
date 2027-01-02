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
    out << "# Generado por Puzzle Engine\n";
    out << "# ========================================================================= #\n\n";
    return out.str();
}

String CMakeGenerator::build_sdk_cmake() {
    // archivo oculto y reservado que enlaza el proyecto con puzzle_runtime sin compilar el editor
    std::ostringstream out;
    out << "# ========================================================================= #\n";
    out << "# PUZZLE ENGINE SDK - ARCHIVO RESERVADO (NO MODIFICAR MANUALMENTE)\n";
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
    out << "    target_include_directories(${TARGET_NAME} PRIVATE \"${PUZZLE_ENGINE_ROOT}\")\n";
    out << "endfunction()\n";
    return out.str();
}

String CMakeGenerator::build_web_stage_cmake() {
    // script ejecutado antes de enlazar en Emscripten para copiar solo project.pzl y recursos del juego
    std::ostringstream out;
    out << "# ========================================================================= #\n";
    out << "# PUZZLE ENGINE WEB STAGING - ARCHIVO RESERVADO (NO MODIFICAR MANUALMENTE)\n";
    out << "# ========================================================================= #\n\n";
    out << "file(REMOVE_RECURSE \"${DST_DIR}\")\n";
    out << "file(MAKE_DIRECTORY \"${DST_DIR}\")\n\n";
    out << "file(GLOB_RECURSE ALL_FILES RELATIVE \"${SRC_DIR}\" \"${SRC_DIR}/*\")\n";
    out << "foreach(REL_PATH IN LISTS ALL_FILES)\n";
    out << "    # omite carpetas internas, builds, git y fuentes C++/CMake\n";
    out << "    if(REL_PATH MATCHES \"^(build|build-web|\\\\.puzzle|\\\\.git|\\\\.vscode)(/|$)\")\n";
    out << "        continue()\n";
    out << "    endif()\n";
    out << "    if(REL_PATH MATCHES \"(^|/)(CMakeLists\\\\.txt|\\\\.gitignore)$\")\n";
    out << "        continue()\n";
    out << "    endif()\n";
    out << "    if(REL_PATH MATCHES \"\\\\.(cpp|cc|cxx|c|h|hpp|hh|user|tmp)$\")\n";
    out << "        continue()\n";
    out << "    endif()\n\n";
    out << "    get_filename_component(PARENT_DIR \"${DST_DIR}/${REL_PATH}\" DIRECTORY)\n";
    out << "    file(MAKE_DIRECTORY \"${PARENT_DIR}\")\n";
    out << "    file(COPY_FILE \"${SRC_DIR}/${REL_PATH}\" \"${DST_DIR}/${REL_PATH}\" ONLY_IF_DIFFERENT)\n";
    out << "endforeach()\n";
    return out.str();
}

String CMakeGenerator::build_web_shell_html() {
    // plantilla HTML minimalista con canvas centrado y paso de ?scene= hacia argv
    return R"HTML(<!DOCTYPE html>
<html lang="es">
<head>
    <meta charset="utf-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Puzzle Engine Web</title>
    <style>
        * { box-sizing: border-box; margin: 0; padding: 0; }
        html, body {
            width: 100%; height: 100%;
            background: #0d1017; color: #e6ebf5;
            font-family: system-ui, -apple-system, sans-serif;
            overflow: hidden;
            display: flex; align-items: center; justify-content: center;
        }
        #canvas {
            display: block;
            max-width: 100vw; max-height: 100vh;
            background: #000;
            outline: none;
        }
        #status {
            position: fixed; bottom: 14px; left: 50%; transform: translateX(-50%);
            padding: 6px 14px; border-radius: 6px;
            background: rgba(18, 22, 32, 0.9); border: 1px solid #2b3447;
            font-size: 13px; color: #a9b4c8; pointer-events: none;
        }
    </style>
</head>
<body>
    <canvas id="canvas" tabindex="0" oncontextmenu="event.preventDefault()"></canvas>
    <div id="status">Cargando WebAssembly...</div>
    <script>
        var statusEl = document.getElementById('status');
        var canvasEl = document.getElementById('canvas');
        canvasEl.addEventListener('click', function () { canvasEl.focus(); });

        // reenvia ?scene=res://... desde la URL hacia argv (--scene) del runtime
        var launchArgs = [];
        var params = new URLSearchParams(window.location.search);
        var sceneParam = params.get('scene');
        if (sceneParam) {
            launchArgs.push('--scene', sceneParam);
        }

        var Module = {
            arguments: launchArgs,
            canvas: canvasEl,
            setStatus: function (text) {
                if (!text) {
                    statusEl.style.display = 'none';
                } else {
                    statusEl.style.display = 'block';
                    statusEl.textContent = text;
                }
            },
            print: function (text) { console.log(text); },
            printErr: function (text) { console.error(text); }
        };
    </script>
    {{{ SCRIPT }}}
</body>
</html>
)HTML";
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
    out << "list(FILTER PROJECT_USER_SOURCES EXCLUDE REGEX \"/(build|build-web|\\\\.puzzle)/\")\n\n";
    out << "add_executable(" << p_target_name << "\n";
    out << "    \"${CMAKE_CURRENT_SOURCE_DIR}/.puzzle/runtime/main.cpp\"\n";
    out << "    ${PROJECT_USER_SOURCES}\n";
    out << ")\n";
    out << "target_include_directories(" << p_target_name << " PRIVATE \"${CMAKE_CURRENT_SOURCE_DIR}\")\n";
    out << "puzzle_link_runtime(" << p_target_name << ")\n\n";
    out << "# empaquetado HTML y precarga de recursos cuando se compila para WebAssembly\n";
    out << "if(EMSCRIPTEN)\n";
    out << "    set(WEB_PACK_DIR \"${CMAKE_BINARY_DIR}/_web_pack\")\n";
    out << "    add_custom_target(" << p_target_name << "_web_assets ALL\n";
    out << "        COMMAND \"${CMAKE_COMMAND}\"\n";
    out << "            \"-DSRC_DIR=${CMAKE_CURRENT_SOURCE_DIR}\"\n";
    out << "            \"-DDST_DIR=${WEB_PACK_DIR}\"\n";
    out << "            -P \"${CMAKE_CURRENT_SOURCE_DIR}/.puzzle/cmake/stage_web_assets.cmake\"\n";
    out << "        COMMENT \"Preparando recursos del proyecto para WebAssembly...\"\n";
    out << "    )\n";
    out << "    add_dependencies(" << p_target_name << " " << p_target_name << "_web_assets)\n\n";
    out << "    set_target_properties(" << p_target_name << " PROPERTIES SUFFIX \".html\")\n";
    out << "    target_link_options(" << p_target_name << " PRIVATE\n";
    out << "        \"--shell-file=${CMAKE_CURRENT_SOURCE_DIR}/.puzzle/web/shell.html\"\n";
    out << "        \"--preload-file=${WEB_PACK_DIR}@/\"\n";
    out << "    )\n";
    out << "endif()\n";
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
    fs::path web_dir = fs::path(p_project_root) / ".puzzle" / "web";

    if (!FileAccess::make_dir_recursive(sdk_dir.generic_string()) ||
        !FileAccess::make_dir_recursive(web_dir.generic_string())) {
        r_out_error = "No se pudieron crear las carpetas reservadas de .puzzle/.";
        return false;
    }

    if (!FileAccess::store_string_atomic((sdk_dir / "PuzzleSDK.cmake").generic_string(), build_sdk_cmake())) {
        r_out_error = "No se pudo escribir .puzzle/cmake/PuzzleSDK.cmake.";
        return false;
    }
    if (!FileAccess::store_string_atomic((sdk_dir / "stage_web_assets.cmake").generic_string(), build_web_stage_cmake())) {
        r_out_error = "No se pudo escribir .puzzle/cmake/stage_web_assets.cmake.";
        return false;
    }
    if (!FileAccess::store_string_atomic((web_dir / "shell.html").generic_string(), build_web_shell_html())) {
        r_out_error = "No se pudo escribir .puzzle/web/shell.html.";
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