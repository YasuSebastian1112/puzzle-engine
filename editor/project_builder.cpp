// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/project_builder.h"
#include "editor/cmake_generator.h"
#include "editor/project_registry.h"
#include "core/project_settings.h"
#include "classes/file_access.h"
#include <filesystem>
#include <sstream>
#include <cctype>

namespace fs = std::filesystem;

/*utilidades de validacion*/

String ProjectBuilder::sanitize_target_name(const String& p_name) {
    // convierte el nombre libre del proyecto en un identificador valido para CMake y carpetas
    String out;
    out.reserve(p_name.size());

    for (char c : p_name) {
        unsigned char uc = static_cast<unsigned char>(c);
        if (std::isalnum(uc) || c == '_') {
            out.push_back(c);
        } else if (c == ' ' || c == '-') {
            out.push_back('_');
        }
    }

    if (out.empty()) {
        return "PuzzleGame";
    }

    // evita iniciar un identificador de CMake con un digito
    if (std::isdigit(static_cast<unsigned char>(out[0]))) {
        out.insert(out.begin(), '_');
    }

    return out;
}

bool ProjectBuilder::is_directory_empty(const String& p_dir_path) {
    std::error_code ec;
    if (!fs::exists(fs::path(p_dir_path), ec)) return true;
    if (!fs::is_directory(fs::path(p_dir_path), ec)) return false;
    return fs::is_empty(fs::path(p_dir_path), ec);
}

/*generadores de plantillas base*/

String ProjectBuilder::_build_main_cpp(const String& p_project_name, const String& p_author) {
    // genera el punto de entrada C++ con encabezado de proyecto y autor(es)
    std::ostringstream out;
    out << "// ========================================================================= //\n";
    out << "// " << p_project_name << "\n";
    if (!p_author.empty()) {
        out << "// ------------------------------------------------------------------------- //\n";
        out << "// Autor(es): " << p_author << "\n";
    }
    out << "// ========================================================================= //\n\n";
    out << "#include <iostream>\n\n";
    out << "int main() {\n";
    out << "    // punto de entrada inicial generado por Puzzle Engine\n";
    out << "    std::cout << \"Iniciando " << p_project_name << "...\" << std::endl;\n";
    out << "    return 0;\n";
    out << "}\n";
    return out.str();
}

String ProjectBuilder::_build_main_scene_pzs() {
    // crea una escena minima valida con un nodo raiz generico
    std::ostringstream out;
    out << "[pzs_scene format=1]\n\n";
    out << "[node name=Main type=Node]\n";
    return out.str();
}

String ProjectBuilder::_build_gitignore() {
    // ignora carpetas de compilacion, sdk reservado y archivos temporales del editor
    return "build/\n.puzzle/\n*.tmp\n.vscode/\n*.user\n";
}

/*operaciones principales*/

bool ProjectBuilder::create_project(
    const ProjectCreateOptions& p_options,
    String& r_out_pzl_path,
    String& r_out_error
) {
    r_out_pzl_path.clear();
    r_out_error.clear();

    if (p_options.name.empty()) {
        r_out_error = "El nombre del proyecto no puede estar vacio.";
        return false;
    }

    if (p_options.parent_dir.empty()) {
        r_out_error = "La carpeta de destino no puede estar vacia.";
        return false;
    }

    String target_name = sanitize_target_name(p_options.name);
    fs::path project_root = p_options.create_subfolder
        ? (fs::path(p_options.parent_dir) / target_name)
        : fs::path(p_options.parent_dir);

    String root_str = project_root.generic_string();
    String pzl_path = (project_root / "project.pzl").generic_string();

    if (FileAccess::file_exists(pzl_path)) {
        r_out_error = "Ya existe un archivo project.pzl en la carpeta seleccionada.";
        return false;
    }

    // crea la jerarquia modular base del proyecto (assets, scenes, scripts y classes)
    if (!FileAccess::make_dir_recursive(root_str) ||
        !FileAccess::make_dir_recursive((project_root / "assets").generic_string()) ||
        !FileAccess::make_dir_recursive((project_root / "scenes").generic_string()) ||
        !FileAccess::make_dir_recursive((project_root / "scripts").generic_string()) ||
        !FileAccess::make_dir_recursive((project_root / "classes").generic_string())) {
        r_out_error = "No se pudieron crear las carpetas base del proyecto.";
        return false;
    }

    // genera la escena inicial y el script principal en C++
    String main_scene_path = (project_root / "scenes" / "main.pzs").generic_string();
    if (!FileAccess::store_string_atomic(main_scene_path, _build_main_scene_pzs())) {
        r_out_error = "No se pudo crear la escena principal main.pzs.";
        return false;
    }

    String main_cpp_path = (project_root / "scripts" / "main.cpp").generic_string();
    if (!FileAccess::store_string_atomic(main_cpp_path, _build_main_cpp(p_options.name, p_options.author))) {
        r_out_error = "No se pudo crear el script principal scripts/main.cpp.";
        return false;
    }

    // delega la generacion de CMakeLists.txt y .puzzle/cmake/PuzzleSDK.cmake a CMakeGenerator
    if (p_options.generate_cmake) {
        if (!CMakeGenerator::generate_project_cmake_files(root_str, p_options.name, p_options.author, target_name, r_out_error)) {
            return false;
        }
    }

    if (p_options.generate_gitignore) {
        FileAccess::store_string_atomic((project_root / ".gitignore").generic_string(), _build_gitignore());
    }

    // guarda el manifiesto project.pzl con los metadatos y rutas iniciales
    ProjectSettings& settings = ProjectSettings::get();
    settings.load_defaults();
    settings.set_setting("application", "name", p_options.name);
    settings.set_setting("application", "author", p_options.author);
    settings.set_setting("application", "main_scene", "res://scenes/main.pzs");
    settings.set_int("display", "window_width", p_options.window_size.width);
    settings.set_int("display", "window_height", p_options.window_size.height);
    settings.set_setting("build", "target_name", target_name);
    settings.set_setting("build", "entry_script", "res://scripts/main.cpp");

    if (!settings.save_to_file(pzl_path)) {
        r_out_error = settings.get_last_error();
        return false;
    }

    // registra el proyecto recien creado en el indice global del editor
    r_out_pzl_path = settings.get_project_file();
    ProjectRegistry::get().register_project(r_out_pzl_path);
    return true;
}

bool ProjectBuilder::rename_project(
    const String& p_pzl_path,
    const String& p_new_name,
    String& r_out_error
) {
    r_out_error.clear();
    if (p_new_name.empty()) {
        r_out_error = "El nuevo nombre no puede estar vacio.";
        return false;
    }

    ProjectSettings& settings = ProjectSettings::get();
    if (!settings.load_from_file(p_pzl_path)) {
        r_out_error = settings.get_last_error();
        return false;
    }

    settings.set_setting("application", "name", p_new_name);
    if (!settings.save_to_file(p_pzl_path)) {
        r_out_error = settings.get_last_error();
        return false;
    }

    ProjectRegistry::get().refresh_metadata();
    ProjectRegistry::get().save();
    return true;
}

bool ProjectBuilder::duplicate_project(
    const String& p_source_pzl_path,
    const String& p_dest_dir,
    const String& p_new_name,
    String& r_out_pzl_path,
    String& r_out_error
) {
    r_out_pzl_path.clear();
    r_out_error.clear();

    if (!FileAccess::file_exists(p_source_pzl_path)) {
        r_out_error = "El proyecto origen no existe.";
        return false;
    }

    fs::path src_dir = fs::path(p_source_pzl_path).parent_path();
    fs::path dst_dir = fs::path(p_dest_dir);

    std::error_code ec;
    fs::create_directories(dst_dir, ec);
    if (ec) {
        r_out_error = "No se pudo crear el directorio destino: " + ec.message();
        return false;
    }

    // copia recursivamente el contenido del proyecto omitiendo build/ y .puzzle/
    for (const auto& entry : fs::recursive_directory_iterator(src_dir, ec)) {
        if (ec) break;
        fs::path rel = fs::relative(entry.path(), src_dir, ec);
        if (ec) continue;

        String rel_str = rel.generic_string();
        if (rel_str == "build" || rel_str.rfind("build/", 0) == 0 ||
            rel_str == ".puzzle" || rel_str.rfind(".puzzle/", 0) == 0) {
            continue;
        }

        fs::path target = dst_dir / rel;
        if (entry.is_directory(ec)) {
            fs::create_directories(target, ec);
        } else if (entry.is_regular_file(ec)) {
            fs::create_directories(target.parent_path(), ec);
            fs::copy_file(entry.path(), target, fs::copy_options::overwrite_existing, ec);
        }
    }

    if (ec) {
        r_out_error = "Error al duplicar archivos del proyecto: " + ec.message();
        return false;
    }

    // regenera el sdk reservado para la copia nueva
    CMakeGenerator::ensure_sdk_files(dst_dir.generic_string(), r_out_error);

    String new_pzl = (dst_dir / "project.pzl").generic_string();
    if (!p_new_name.empty()) {
        if (!rename_project(new_pzl, p_new_name, r_out_error)) {
            return false;
        }
    }

    r_out_pzl_path = new_pzl;
    ProjectRegistry::get().register_project(r_out_pzl_path);
    return true;
}

bool ProjectBuilder::delete_project(
    const String& p_pzl_path,
    bool p_delete_files_on_disk,
    String& r_out_error
) {
    r_out_error.clear();
    ProjectRegistry::get().unregister_project(p_pzl_path);

    if (p_delete_files_on_disk) {
        fs::path proj_dir = fs::path(p_pzl_path).parent_path();
        if (proj_dir.empty() || !FileAccess::dir_exists(proj_dir.generic_string())) {
            return true;
        }

        std::error_code ec;
        fs::remove_all(proj_dir, ec);
        if (ec) {
            r_out_error = "Se quito de la lista, pero no se pudo borrar del disco: " + ec.message();
            return false;
        }
    }

    return true;
}

/*modulos y carpetas del proyecto*/

bool ProjectBuilder::create_directory_module(
    const String& p_dir_path,
    const String& p_target_name,
    bool p_create_cmake,
    String& r_out_error
) {
    r_out_error.clear();
    if (p_dir_path.empty()) {
        r_out_error = "Ruta de carpeta vacia.";
        return false;
    }

    if (!FileAccess::make_dir_recursive(p_dir_path)) {
        r_out_error = "No se pudo crear la carpeta: " + p_dir_path;
        return false;
    }

    if (p_create_cmake) {
        // genera el CMakeLists modular usando el nombre y autor del proyecto activo
        String safe_target = sanitize_target_name(p_target_name);
        const ProjectSettings& settings = ProjectSettings::get();
        return CMakeGenerator::generate_module_cmake(
            p_dir_path,
            settings.get_project_name(),
            settings.get_project_author(),
            safe_target,
            r_out_error
        );
    }

    return true;
}