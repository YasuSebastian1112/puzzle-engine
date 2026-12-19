// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/editor_paths.h"
#include "core/project_settings.h"
#include "classes/file_access.h"
#include <filesystem>
#include <fstream>
#include <cstdlib>

#if defined(_WIN32)
#include <windows.h>
#include <shlobj.h>
#endif

namespace fs = std::filesystem;

/*ciclo de vida*/

EditorPaths& EditorPaths::get() {
    static EditorPaths singleton;
    return singleton;
}

EditorPaths::EditorPaths() {
    // Separa los datos propios del editor de app_userdata (user:// de los juegos)
    fs::path base_root = fs::path(ProjectSettings::get_system_data_root()) / "editor";

    data_dir             = base_root.generic_string();
    config_dir           = (base_root / "config").generic_string();
    cache_dir            = (base_root / "cache").generic_string();
    templates_dir        = (base_root / "templates").generic_string();
    default_projects_dir = _resolve_default_projects_dir();

    ensure_directories();
}

bool EditorPaths::ensure_directories() {
    // Garantiza que las carpetas internas del editor existan antes de leer o escribir
    bool ok = true;
    ok &= FileAccess::make_dir_recursive(data_dir);
    ok &= FileAccess::make_dir_recursive(config_dir);
    ok &= FileAccess::make_dir_recursive(cache_dir);
    ok &= FileAccess::make_dir_recursive(templates_dir);
    return ok;
}

/*archivos de configuracion*/

String EditorPaths::get_projects_registry_file() const {
    return get_config_file("projects.cfg");
}

String EditorPaths::get_editor_settings_file() const {
    return get_config_file("editor_settings.cfg");
}

/*utilidades*/

String EditorPaths::get_config_file(const String& p_filename) const {
    return (fs::path(config_dir) / fs::path(p_filename)).generic_string();
}

String EditorPaths::get_cache_file(const String& p_filename) const {
    return (fs::path(cache_dir) / fs::path(p_filename)).generic_string();
}

String EditorPaths::_resolve_default_projects_dir() {
    std::error_code ec;
#if defined(_WIN32)
    // Consulta al shell de Windows la carpeta real de Documentos (respeta OneDrive y redirecciones)
    PWSTR raw_docs = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &raw_docs)) && raw_docs) {
        fs::path docs_path(raw_docs);
        CoTaskMemFree(raw_docs);
        return (docs_path / "PuzzleProjects").generic_string();
    }
    // Respaldo mediante USERPROFILE si la consulta al shell falla
    if (const char* profile = std::getenv("USERPROFILE"); profile && profile[0] != '\0') {
        return (fs::path(profile) / "Documents" / "PuzzleProjects").generic_string();
    }
#else
    if (const char* home = std::getenv("HOME"); home && home[0] != '\0') {
        fs::path home_path(home);
        fs::path xdg_cfg = home_path / ".config" / "user-dirs.dirs";

        // Lee XDG_DOCUMENTS_DIR para detectar la ruta localizada de Documentos en Linux
        std::ifstream in(xdg_cfg);
        std::string line;
        while (std::getline(in, line)) {
            const std::string key = "XDG_DOCUMENTS_DIR=";
            if (line.rfind(key, 0) == 0) {
                std::string val = line.substr(key.size());
                if (val.size() >= 2 && val.front() == '"' && val.back() == '"') {
                    val = val.substr(1, val.size() - 2);
                }
                const std::string home_var = "\$HOME";
                if (val.rfind(home_var, 0) == 0) {
                    val = home_path.generic_string() + val.substr(home_var.size());
                }
                if (!val.empty()) {
                    return (fs::path(val) / "PuzzleProjects").generic_string();
                }
            }
        }

        // Respaldo directo buscando carpetas comunes en espanol o ingles
        if (FileAccess::dir_exists((home_path / "Documentos").generic_string())) {
            return (home_path / "Documentos" / "PuzzleProjects").generic_string();
        }
        return (home_path / "Documents" / "PuzzleProjects").generic_string();
    }
#endif
    return (fs::current_path(ec) / "PuzzleProjects").generic_string();
}