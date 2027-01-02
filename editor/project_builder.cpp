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
#include <cctype>
#include <filesystem>
#include <sstream>

namespace fs = std::filesystem;

/*utilidades de validacion*/

String ProjectBuilder::sanitize_target_name(const String& p_name) {
    // convierte el nombre del proyecto en un identificador valido para cmake y carpetas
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

    if (std::isdigit(static_cast<unsigned char>(out[0]))) {
        out.insert(out.begin(), '_');
    }

    return out;
}

String ProjectBuilder::sanitize_class_name(const String& p_name) {
    // genera un identificador pascal case valido para clases de scripts cpp
    String out;
    out.reserve(p_name.size());
    bool upper_next = true;

    for (char c : p_name) {
        unsigned char uc = static_cast<unsigned char>(c);
        if (std::isalnum(uc)) {
            out.push_back(upper_next ? static_cast<char>(std::toupper(uc)) : c);
            upper_next = false;
        } else {
            upper_next = true;
        }
    }

    if (out.empty()) {
        return "NewScript";
    }

    if (std::isdigit(static_cast<unsigned char>(out[0]))) {
        out.insert(out.begin(), 'S');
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
    // genera el punto de entrada oculto con bootsplash, auto registro de scripts y soporte de argumentos
    std::ostringstream out;
    out << "// ========================================================================= //\n";
    out << "// " << p_project_name << "\n";
    if (!p_author.empty()) {
        out << "// ------------------------------------------------------------------------- //\n";
        out << "// Autor(es): " << p_author << "\n";
    }
    out << "// ========================================================================= //\n\n";
    out << "#include \"globals/rendering_global/rendering_global.h\"\n";
    out << "#include \"core/boot_splash.h\"\n";
    out << "#include \"core/project_settings.h\"\n";
    out << "#include \"core/scene_tree.h\"\n";
    out << "#include \"core/script_registry.h\"\n";
    out << "#include \"classes/register_class_types.h\"\n";
    out << "#include \"classes/resources/scene.h\"\n";
    out << "#include \"classes/resources/texture_2d.h\"\n";
    out << "#include \"platform/logger.h\"\n";
    out << "#include <cstdio>\n";
    out << "#include <iostream>\n";
    out << "#include <filesystem>\n";
    out << "#include <memory>\n";
    out << "#include <string>\n\n";
    out << "namespace fs = std::filesystem;\n\n";
    out << "int main(int argc, char** argv) {\n";
    out << "    std::setvbuf(stdout, nullptr, _IONBF, 0);\n";
    out << "    std::setvbuf(stderr, nullptr, _IONBF, 0);\n";
    out << "    std::cout.setf(std::ios::unitbuf);\n";
    out << "    std::cerr.setf(std::ios::unitbuf);\n\n";
    out << "    register_core_classes();\n";
    out << "    register_project_scripts();\n\n";
    out << "    // parsea argumentos opcionales enviados desde el editor\n";
    out << "    std::string project_dir;\n";
    out << "    std::string override_scene;\n";
    out << "    for (int i = 1; i < argc; ++i) {\n";
    out << "        std::string arg = argv[i];\n";
    out << "        if (arg == \"--project\" && i + 1 < argc) {\n";
    out << "            project_dir = argv[++i];\n";
    out << "        } else if (arg == \"--scene\" && i + 1 < argc) {\n";
    out << "            override_scene = argv[++i];\n";
    out << "        }\n";
    out << "    }\n\n";
    out << "    // localiza project.pzl desde argumentos o desde el directorio actual\n";
    out << "    fs::path pzl_path = project_dir.empty()\n";
    out << "        ? (fs::current_path() / \"project.pzl\")\n";
    out << "        : (fs::path(project_dir) / \"project.pzl\");\n\n";
    out << "    if (!ProjectSettings::get().load_from_file(pzl_path.generic_string())) {\n";
    out << "        PZ_LOG_ERROR(\"No se pudo cargar project.pzl en: \" + pzl_path.generic_string());\n";
    out << "        return -1;\n";
    out << "    }\n\n";
    out << "    const auto& settings = ProjectSettings::get();\n";
    out << "    String target_scene = override_scene.empty() ? settings.get_main_scene() : override_scene;\n";
    out << "    if (target_scene.empty()) {\n";
    out << "        PZ_LOG_ERROR(\"No hay escena principal configurada en project.pzl.\");\n";
    out << "        return -1;\n";
    out << "    }\n\n";
    out << "    auto window = RenderingGlobal::get().create_window(\n";
    out << "        settings.get_window_size(),\n";
    out << "        settings.get_project_name(),\n";
    out << "        Point2i(100, 80),\n";
    out << "        Window::Type::Game\n";
    out << "    );\n";
    out << "    if (!window) return -1;\n\n";
    out << "    // arranca con bootsplash para cargar la escena sin congelar la ventana\n";
    out << "    auto loaded_root = std::make_shared<Node*>(nullptr);\n";
    out << "    String resolved_scene = settings.resolve_path(target_scene);\n\n";
    out << "    BootSplash* splash = new BootSplash(\"GameBootSplash\");\n";
    out << "    splash->set_size(window->get_viewport_size());\n";
    out << "    splash->configure_from_project_settings();\n";
    out << "    splash->set_min_duration(0.45f);\n\n";
    out << "    splash->add_task(\"Cargando escena principal...\", [resolved_scene, target_scene, loaded_root]() {\n";
    out << "        Ref<Scene> scene = Scene::load(resolved_scene);\n";
    out << "        if (!scene.is_valid() || !scene->can_instantiate()) {\n";
    out << "            PZ_LOG_ERROR(\"No se pudo cargar la escena: \" + resolved_scene);\n";
    out << "            return false;\n";
    out << "        }\n";
    out << "        Node* root = scene->instantiate();\n";
    out << "        if (!root) return false;\n";
    out << "        root->set_scene_file_path(target_scene);\n";
    out << "        *loaded_root = root;\n";
    out << "        return true;\n";
    out << "    });\n\n";
    out << "    splash->set_on_finished([loaded_root](bool p_ok) {\n";
    out << "        if (p_ok && *loaded_root) {\n";
    out << "            SceneTree::get().set_root(*loaded_root);\n";
    out << "        }\n";
    out << "    });\n\n";
    out << "    SceneTree::get().set_root(splash);\n";
    out << "    splash->start();\n\n";
    out << "    // ejecuta el bucle principal del juego\n";
    out << "    RenderingGlobal::get().run(nullptr, RenderingGlobal::ClosePolicy::WhenPrimaryClosed);\n\n";
    out << "    Texture2D::clear_cache();\n";
    out << "    SceneTree::get().shutdown();\n";
    out << "    return SceneTree::get().get_exit_code();\n";
    out << "}\n";
    return out.str();
}

String ProjectBuilder::_build_script_header(
    const String& p_class_name,
    const String& p_base_class,
    const String& p_project_name,
    const String& p_author
) {
    std::ostringstream out;
    out << "// ========================================================================= //\n";
    out << "// " << (p_project_name.empty() ? String("Puzzle Project") : p_project_name) << "\n";
    if (!p_author.empty()) {
        out << "// ------------------------------------------------------------------------- //\n";
        out << "// Autor(es): " << p_author << "\n";
    }
    out << "// ========================================================================= //\n\n";
    out << "#pragma once\n\n";
    out << "#include \"puzzle.h\"\n\n";
    out << "class " << p_class_name << " : public " << p_base_class << " {\n";
    out << "    CLASS_TYPE(" << p_class_name << ", " << p_base_class << ");\n\n";
    out << "public:\n";
    out << "    " << p_class_name << "(const String& p_name = \"" << p_class_name << "\") : " << p_base_class << "(p_name) {}\n";
    out << "    virtual ~" << p_class_name << "() override = default;\n\n";
    out << "    virtual void _ready() override;\n";
    out << "    virtual void _process(float p_delta) override;\n";
    out << "};\n";
    return out.str();
}

String ProjectBuilder::_build_script_source(
    const String& p_header_filename,
    const String& p_class_name,
    const String& p_project_name,
    const String& p_author
) {
    std::ostringstream out;
    out << "// ========================================================================= //\n";
    out << "// " << (p_project_name.empty() ? String("Puzzle Project") : p_project_name) << "\n";
    if (!p_author.empty()) {
        out << "// ------------------------------------------------------------------------- //\n";
        out << "// Autor(es): " << p_author << "\n";
    }
    out << "// ========================================================================= //\n\n";
    out << "#include \"" << p_header_filename << "\"\n\n";
    out << "PUZZLE_REGISTER_SCRIPT(" << p_class_name << ")\n\n";
    out << "/*ciclo de vida*/\n\n";
    out << "void " << p_class_name << "::_ready() {\n";
    out << "}\n\n";
    out << "void " << p_class_name << "::_process(float p_delta) {\n";
    out << "    (void)p_delta;\n";
    out << "}\n\n";
    out << "/*registro de clase*/\n\n";
    out << "void " << p_class_name << "::_bind_methods() {\n";
    out << "}\n";
    return out.str();
}

String ProjectBuilder::_build_gitignore() {
    // ignora carpetas de compilacion, sdk reservado y archivos temporales
    return "build/\nbuild-web/\n.puzzle/\n*.tmp\n.vscode/\n*.user\n";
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

    fs::path runtime_dir = project_root / ".puzzle" / "runtime";
    if (!FileAccess::make_dir_recursive(root_str) ||
        !FileAccess::make_dir_recursive(runtime_dir.generic_string())) {
        r_out_error = "No se pudo crear el directorio base del proyecto.";
        return false;
    }

    String main_cpp_path = (runtime_dir / "main.cpp").generic_string();
    if (!FileAccess::store_string_atomic(main_cpp_path, _build_main_cpp(p_options.name, p_options.author))) {
        r_out_error = "No se pudo crear el punto de entrada .puzzle/runtime/main.cpp.";
        return false;
    }

    if (p_options.generate_cmake) {
        if (!CMakeGenerator::generate_project_cmake_files(root_str, p_options.name, p_options.author, target_name, r_out_error)) {
            return false;
        }
    }

    if (p_options.generate_gitignore) {
        FileAccess::store_string_atomic((project_root / ".gitignore").generic_string(), _build_gitignore());
    }

    ProjectSettings& settings = ProjectSettings::get();
    settings.load_defaults();
    settings.set_setting("application", "name", p_options.name);
    settings.set_setting("application", "author", p_options.author);
    settings.set_setting("application", "main_scene", "");
    settings.set_int("display", "window_width", p_options.window_size.width);
    settings.set_int("display", "window_height", p_options.window_size.height);
    settings.set_setting("build", "target_name", target_name);
    settings.set_setting("build", "entry_script", ".puzzle/runtime/main.cpp");

    if (!settings.save_to_file(pzl_path)) {
        r_out_error = settings.get_last_error();
        return false;
    }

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

    // copia recursivamente omitiendo builds y carpeta reservada
    for (const auto& entry : fs::recursive_directory_iterator(src_dir, ec)) {
        if (ec) break;
        fs::path rel = fs::relative(entry.path(), src_dir, ec);
        if (ec) continue;

        String rel_str = rel.generic_string();
        if (rel_str == "build" || rel_str.rfind("build/", 0) == 0 ||
            rel_str == "build-web" || rel_str.rfind("build-web/", 0) == 0 ||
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

    CMakeGenerator::ensure_sdk_files(dst_dir.generic_string(), r_out_error);
    fs::path runtime_dir = dst_dir / ".puzzle" / "runtime";
    if (FileAccess::make_dir_recursive(runtime_dir.generic_string())) {
        ProjectSettings& settings = ProjectSettings::get();
        String new_pzl_tmp = (dst_dir / "project.pzl").generic_string();
        if (settings.load_from_file(new_pzl_tmp)) {
            String proj_name = p_new_name.empty() ? settings.get_project_name() : p_new_name;
            FileAccess::store_string_atomic(
                (runtime_dir / "main.cpp").generic_string(),
                _build_main_cpp(proj_name, settings.get_project_author())
            );
        }
    }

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

bool ProjectBuilder::ensure_runtime_entry(const String& p_project_root, String& r_out_error) {
    r_out_error.clear();
    if (p_project_root.empty()) {
        r_out_error = "Ruta de proyecto vacia.";
        return false;
    }

    fs::path runtime_dir = fs::path(p_project_root) / ".puzzle" / "runtime";
    if (!FileAccess::make_dir_recursive(runtime_dir.generic_string())) {
        r_out_error = "No se pudo crear .puzzle/runtime/.";
        return false;
    }

    const ProjectSettings& settings = ProjectSettings::get();
    String main_cpp_path = (runtime_dir / "main.cpp").generic_string();
    String content = _build_main_cpp(settings.get_project_name(), settings.get_project_author());

    // solo reescribe si cambio el contenido para evitar recompilaciones innecesarias
    if (FileAccess::file_exists(main_cpp_path) && FileAccess::get_file_as_string(main_cpp_path) == content) {
        return true;
    }

    if (!FileAccess::store_string_atomic(main_cpp_path, content)) {
        r_out_error = "No se pudo actualizar .puzzle/runtime/main.cpp.";
        return false;
    }
    return true;
}

/*modulos, carpetas y scripts del proyecto*/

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

bool ProjectBuilder::create_script_files(
    const String& p_header_abs_path,
    const String& p_class_name,
    const String& p_base_class,
    String& r_out_error
) {
    r_out_error.clear();
    if (p_header_abs_path.empty()) {
        r_out_error = "La ruta del script no puede estar vacia.";
        return false;
    }

    fs::path header_path(p_header_abs_path);
    if (header_path.extension().empty()) {
        header_path.replace_extension(".h");
    }

    fs::path source_path = header_path;
    source_path.replace_extension(".cpp");

    String header_str = header_path.generic_string();
    String source_str = source_path.generic_string();

    if (FileAccess::file_exists(header_str) || FileAccess::file_exists(source_str)) {
        r_out_error = "Ya existe un script en esa ruta.";
        return false;
    }

    fs::path parent_dir = header_path.parent_path();
    if (!parent_dir.empty() && !FileAccess::make_dir_recursive(parent_dir.generic_string())) {
        r_out_error = "No se pudo crear la carpeta destino del script.";
        return false;
    }

    String safe_class = sanitize_class_name(p_class_name);
    String base_class = p_base_class.empty() ? String("Node") : p_base_class;
    const ProjectSettings& settings = ProjectSettings::get();

    String header_content = _build_script_header(
        safe_class,
        base_class,
        settings.get_project_name(),
        settings.get_project_author()
    );
    String source_content = _build_script_source(
        header_path.filename().generic_string(),
        safe_class,
        settings.get_project_name(),
        settings.get_project_author()
    );

    if (!FileAccess::store_string_atomic(header_str, header_content)) {
        r_out_error = "No se pudo escribir el header: " + header_str;
        return false;
    }
    if (!FileAccess::store_string_atomic(source_str, source_content)) {
        r_out_error = "No se pudo escribir el archivo fuente: " + source_str;
        return false;
    }

    return true;
}