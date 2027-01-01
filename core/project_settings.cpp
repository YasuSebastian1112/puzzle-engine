// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "core/project_settings.h"
#include "classes/file_access.h"
#include <filesystem>
#include <sstream>
#include <cctype>
#include <cstdlib>

namespace fs = std::filesystem;

/*utilidades internas*/

static String trim_ws(const String& p_str) {
    size_t start = 0;
    while (start < p_str.size() && std::isspace(static_cast<unsigned char>(p_str[start]))) {
        start++;
    }
    size_t end = p_str.size();
    while (end > start && std::isspace(static_cast<unsigned char>(p_str[end - 1]))) {
        end--;
    }
    return p_str.substr(start, end - start);
}

String ProjectSettings::_escape_value(const String& p_value) {
    // conserva numeros y booleanos sin comillas; envuelve cadenas con texto o espacios
    bool needs_quotes = p_value.empty();
    if (!needs_quotes) {
        for (char c : p_value) {
            if (std::isspace(static_cast<unsigned char>(c)) || c == '"' || c == '\\' || c == ':' || c == '/') {
                needs_quotes = true;
                break;
            }
        }
    }

    if (!needs_quotes) return p_value;

    String out;
    out.reserve(p_value.size() + 4);
    out.push_back('"');
    for (char c : p_value) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '"':  out += "\\\""; break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:   out.push_back(c); break;
        }
    }
    out.push_back('"');
    return out;
}

String ProjectSettings::_unescape_value(const String& p_raw) {
    String trimmed = trim_ws(p_raw);
    if (trimmed.size() < 2 || trimmed.front() != '"' || trimmed.back() != '"') {
        return trimmed;
    }

    String out;
    out.reserve(trimmed.size() - 2);
    for (size_t i = 1; i + 1 < trimmed.size(); ++i) {
        if (trimmed[i] == '\\' && i + 2 < trimmed.size()) {
            i++;
            switch (trimmed[i]) {
                case 'n':  out.push_back('\n'); break;
                case 'r':  out.push_back('\r'); break;
                case 't':  out.push_back('\t'); break;
                case '\\': out.push_back('\\'); break;
                case '"':  out.push_back('"');  break;
                default:   out.push_back(trimmed[i]); break;
            }
        } else {
            out.push_back(trimmed[i]);
        }
    }
    return out;
}

/*persistencia pzl*/

void ProjectSettings::load_defaults() {
    sections.clear();

    // metadatos generales de la aplicacion y pantalla de arranque
    set_setting("application", "name", "Puzzle Project");
    set_setting("application", "description", "");
    set_setting("application", "author", "");
    set_setting("application", "version", "0.1.0");
    set_setting("application", "main_scene", "");
    set_setting("application", "icon", "");
    set_setting("application", "boot_splash_image", "");
    set_color("application", "boot_splash_bg_color", Color(0.08f, 0.08f, 0.10f, 1.0f));

    // parametros de ventana, limites y escalado de viewport
    set_int("display", "window_width", 1280);
    set_int("display", "window_height", 720);
    set_int("display", "window_min_width", 320);
    set_int("display", "window_min_height", 200);
    set_bool("display", "window_resizable", true);
    set_bool("display", "window_fullscreen", false);
    set_bool("display", "window_borderless", false);
    set_bool("display", "window_vsync", true);
    set_int("display", "stretch_mode", 1);
    set_int("display", "stretch_aspect", 1);
    set_float("display", "stretch_scale", 1.0f);
    set_color("display", "clear_color", Color(0.08f, 0.08f, 0.10f, 1.0f));

    // opciones de renderizado 2D y calidad grafica
    set_int("rendering", "target_fps", 60);
    set_setting("rendering", "default_texture_filter", "nearest");
    set_int("rendering", "msaa_2d", 0);
    set_bool("rendering", "snap_2d_transforms_to_pixel", false);
    set_bool("rendering", "snap_2d_vertices_to_pixel", false);

    // simulacion fisica 2D
    set_int("physics", "physics_ticks_per_second", 60);
    set_int("physics", "max_physics_steps_per_frame", 8);
    set_float("physics", "default_gravity_2d", 980.0f);
    set_vector2("physics", "default_gravity_vector_2d", Vector2(0.0f, 1.0f));

    // mezcla y comportamiento de audio
    set_float("audio", "master_volume", 1.0f);
    set_float("audio", "music_volume", 1.0f);
    set_float("audio", "sfx_volume", 1.0f);
    set_bool("audio", "mute_on_focus_loss", false);

    // herramientas de depuracion y registro de logs
    set_bool("debug", "show_fps", false);
    set_bool("debug", "show_collision_shapes", false);
    set_bool("debug", "file_logging_enabled", true);
    set_setting("debug", "log_level", "info");

    // configuracion de compilacion y exportacion (nativo y WebAssembly)
    set_setting("build", "target_name", "PuzzleGame");
    set_setting("build", "entry_script", ".puzzle/runtime/main.cpp");
    set_bool("build", "export_web_canvas_resize", true);
}

void ProjectSettings::clear() {
    sections.clear();
    project_file.clear();
    project_dir.clear();
    last_error.clear();
    loaded = false;
}

String ProjectSettings::_serialize_to_string() const {
    std::ostringstream out;
    out << "[pzl_project format=" << FORMAT_VERSION << "]\n";

    for (const auto& [sec_name, entries] : sections) {
        out << "\n[" << sec_name << "]\n";
        for (const auto& [key, val] : entries) {
            out << key << " = " << _escape_value(val) << '\n';
        }
    }

    return out.str();
}

bool ProjectSettings::_deserialize_from_string(const String& p_content) {
    load_defaults();
    last_error.clear();

    std::istringstream in(p_content);
    String raw_line;
    bool header_found = false;
    String current_section;

    while (std::getline(in, raw_line)) {
        if (!raw_line.empty() && raw_line.back() == '\r') {
            raw_line.pop_back();
        }

        String line = trim_ws(raw_line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;

        if (line.rfind("[pzl_project", 0) == 0) {
            header_found = true;
            continue;
        }

        // detecta encabezados de seccion [nombre]
        if (line.front() == '[' && line.back() == ']') {
            current_section = trim_ws(line.substr(1, line.size() - 2));
            continue;
        }

        if (!current_section.empty()) {
            size_t eq = line.find('=');
            if (eq == String::npos) continue;

            String key = trim_ws(line.substr(0, eq));
            String val = _unescape_value(line.substr(eq + 1));
            if (!key.empty()) {
                sections[current_section][key] = val;
            }
        }
    }

    if (!header_found) {
        last_error = "Archivo sin cabecera [pzl_project] valida.";
        return false;
    }

    return true;
}

bool ProjectSettings::load_from_file(const String& p_path) {
    if (!FileAccess::file_exists(p_path)) {
        last_error = "El archivo de proyecto no existe: " + p_path;
        return false;
    }

    String content = FileAccess::get_file_as_string(p_path);
    if (!_deserialize_from_string(content)) {
        return false;
    }

    std::error_code ec;
    fs::path abs_path = fs::weakly_canonical(fs::path(p_path), ec);
    project_file = ec ? p_path : abs_path.generic_string();
    project_dir = fs::path(project_file).parent_path().generic_string();
    loaded = true;
    return true;
}

bool ProjectSettings::save_to_file(const String& p_path) {
    String target = p_path.empty() ? project_file : p_path;
    if (target.empty()) {
        last_error = "Ruta de destino vacia para guardar el proyecto.";
        return false;
    }

    String content = _serialize_to_string();
    if (!FileAccess::store_string_atomic(target, content)) {
        last_error = "No se pudo guardar el proyecto en: " + target;
        return false;
    }

    std::error_code ec;
    fs::path abs_path = fs::weakly_canonical(fs::path(target), ec);
    project_file = ec ? target : abs_path.generic_string();
    project_dir = fs::path(project_file).parent_path().generic_string();
    loaded = true;
    return true;
}

/*rutas del proyecto*/

String ProjectSettings::get_system_data_root() {
    // resuelve el directorio base de datos de usuario del sistema operativo
    std::error_code ec;
#if defined(_WIN32)
    if (const char* appdata = std::getenv("APPDATA"); appdata && appdata[0] != '\0') {
        return (fs::path(appdata) / "PuzzleEngine").generic_string();
    }
    if (const char* profile = std::getenv("USERPROFILE"); profile && profile[0] != '\0') {
        return (fs::path(profile) / "AppData" / "Roaming" / "PuzzleEngine").generic_string();
    }
#elif defined(__APPLE__)
    if (const char* home = std::getenv("HOME"); home && home[0] != '\0') {
        return (fs::path(home) / "Library" / "Application Support" / "PuzzleEngine").generic_string();
    }
#else
    if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg && xdg[0] != '\0') {
        return (fs::path(xdg) / "PuzzleEngine").generic_string();
    }
    if (const char* home = std::getenv("HOME"); home && home[0] != '\0') {
        return (fs::path(home) / ".local" / "share" / "PuzzleEngine").generic_string();
    }
#endif
    return (fs::current_path(ec) / "puzzle_data").generic_string();
}

String ProjectSettings::get_user_data_dir() const {
    // sanitiza el nombre del proyecto para aislar los datos persistentes (user://) por juego
    String raw_name = get_project_name();
    String safe_name;
    safe_name.reserve(raw_name.size());
    for (char c : raw_name) {
        unsigned char uc = static_cast<unsigned char>(c);
        if (std::isalnum(uc) || c == '_' || c == '-' || c == ' ') {
            safe_name.push_back(c);
        } else {
            safe_name.push_back('_');
        }
    }
    safe_name = trim_ws(safe_name);
    if (safe_name.empty()) {
        safe_name = "DefaultProject";
    }

    String dir = (fs::path(get_system_data_root()) / "app_userdata" / safe_name).generic_string();
    FileAccess::make_dir_recursive(dir);
    return dir;
}

String ProjectSettings::resolve_path(const String& p_path) const {
    // convierte rutas virtuales res:// y user:// a rutas fisicas en disco
    const String res_prefix = "res://";
    if (p_path.rfind(res_prefix, 0) == 0) {
        String rel = p_path.substr(res_prefix.size());
        if (project_dir.empty()) return rel;
        return (fs::path(project_dir) / fs::path(rel)).generic_string();
    }

    const String user_prefix = "user://";
    if (p_path.rfind(user_prefix, 0) == 0) {
        String rel = p_path.substr(user_prefix.size());
        return (fs::path(get_user_data_dir()) / fs::path(rel)).generic_string();
    }

    return p_path;
}

String ProjectSettings::localize_path(const String& p_path) const {
    // convierte rutas fisicas dentro del proyecto o app_userdata a prefijo res:// o user://
    if (p_path.empty()) return p_path;
    if (p_path.rfind("res://", 0) == 0 || p_path.rfind("user://", 0) == 0) return p_path;

    std::error_code ec;
    if (!project_dir.empty()) {
        fs::path rel = fs::relative(fs::path(p_path), fs::path(project_dir), ec);
        if (!ec && !rel.empty()) {
            String rel_str = rel.generic_string();
            if (rel_str.rfind("..", 0) != 0) {
                return (rel_str == ".") ? "res://" : ("res://" + rel_str);
            }
        }
    }

    String user_dir = get_user_data_dir();
    if (!user_dir.empty()) {
        fs::path rel = fs::relative(fs::path(p_path), fs::path(user_dir), ec);
        if (!ec && !rel.empty()) {
            String rel_str = rel.generic_string();
            if (rel_str.rfind("..", 0) != 0) {
                return (rel_str == ".") ? "user://" : ("user://" + rel_str);
            }
        }
    }

    return p_path;
}

/*acceso generico*/

bool ProjectSettings::has_setting(const String& p_section, const String& p_key) const {
    auto sec_it = sections.find(p_section);
    if (sec_it == sections.end()) return false;
    return sec_it->second.find(p_key) != sec_it->second.end();
}

void ProjectSettings::set_setting(const String& p_section, const String& p_key, const String& p_value) {
    sections[p_section][p_key] = p_value;
}

void ProjectSettings::remove_setting(const String& p_section, const String& p_key) {
    auto sec_it = sections.find(p_section);
    if (sec_it == sections.end()) return;
    sec_it->second.erase(p_key);
    if (sec_it->second.empty()) {
        sections.erase(sec_it);
    }
}

String ProjectSettings::get_string(const String& p_section, const String& p_key, const String& p_default) const {
    auto sec_it = sections.find(p_section);
    if (sec_it == sections.end()) return p_default;
    auto key_it = sec_it->second.find(p_key);
    return (key_it != sec_it->second.end()) ? key_it->second : p_default;
}

int ProjectSettings::get_int(const String& p_section, const String& p_key, int p_default) const {
    String val = get_string(p_section, p_key, "");
    if (val.empty()) return p_default;
    try { return std::stoi(val); } catch (...) { return p_default; }
}

float ProjectSettings::get_float(const String& p_section, const String& p_key, float p_default) const {
    String val = get_string(p_section, p_key, "");
    if (val.empty()) return p_default;
    try { return std::stof(val); } catch (...) { return p_default; }
}

bool ProjectSettings::get_bool(const String& p_section, const String& p_key, bool p_default) const {
    String val = get_string(p_section, p_key, "");
    if (val.empty()) return p_default;
    return (val == "true" || val == "1");
}

Color ProjectSettings::get_color(const String& p_section, const String& p_key, const Color& p_default) const {
    String val = get_string(p_section, p_key, "");
    if (val.empty()) return p_default;
    if (val[0] == '#') return Color::from_hex(val);

    std::istringstream ss(val);
    float r = 0.0f, g = 0.0f, b = 0.0f, a = 1.0f;
    if (ss >> r >> g >> b) {
        if (!(ss >> a)) a = 1.0f;
        return Color(r, g, b, a);
    }
    return p_default;
}

Vector2 ProjectSettings::get_vector2(const String& p_section, const String& p_key, const Vector2& p_default) const {
    String val = get_string(p_section, p_key, "");
    if (val.empty()) return p_default;

    std::istringstream ss(val);
    float x = 0.0f, y = 0.0f;
    if (ss >> x >> y) {
        return Vector2(x, y);
    }
    return p_default;
}

void ProjectSettings::set_int(const String& p_section, const String& p_key, int p_value) {
    set_setting(p_section, p_key, std::to_string(p_value));
}

void ProjectSettings::set_float(const String& p_section, const String& p_key, float p_value) {
    set_setting(p_section, p_key, std::to_string(p_value));
}

void ProjectSettings::set_bool(const String& p_section, const String& p_key, bool p_value) {
    set_setting(p_section, p_key, p_value ? "true" : "false");
}

void ProjectSettings::set_color(const String& p_section, const String& p_key, const Color& p_value) {
    set_setting(
        p_section,
        p_key,
        std::to_string(p_value.r) + " " + std::to_string(p_value.g) + " " +
        std::to_string(p_value.b) + " " + std::to_string(p_value.a)
    );
}

void ProjectSettings::set_vector2(const String& p_section, const String& p_key, const Vector2& p_value) {
    set_setting(
        p_section,
        p_key,
        std::to_string(p_value.x) + " " + std::to_string(p_value.y)
    );
}

ConfigSchema ProjectSettings::build_schema() {
    ConfigSchema s;
    s.title = "Configuracion del Proyecto";

    // aplicacion
    s.add_string("application", "Aplicacion", "name", "Nombre del proyecto", "Puzzle Project");
    s.add_string("application", "Aplicacion", "description", "Descripcion", "");
    s.add_string("application", "Aplicacion", "author", "Autor(es)", "");
    s.add_string("application", "Aplicacion", "version", "Version", "0.1.0");
    s.add_file_path("application", "Aplicacion", "main_scene", "Escena principal", "", "*.pzs");
    s.add_file_path("application", "Aplicacion", "icon", "Icono de aplicacion", "", "*.png;*.jpg");
    s.add_color("application", "Aplicacion", "boot_splash_bg_color", "Color de fondo splash", Color(0.08f, 0.08f, 0.10f, 1.0f));

    // pantalla y ventana
    s.add_int("display", "Pantalla", "window_width", "Ancho de ventana", 1280, 160, 7680);
    s.add_int("display", "Pantalla", "window_height", "Alto de ventana", 720, 120, 4320);
    s.add_int("display", "Pantalla", "window_min_width", "Ancho minimo", 320, 64, 4096);
    s.add_int("display", "Pantalla", "window_min_height", "Alto minimo", 200, 64, 4096);
    s.add_bool("display", "Pantalla", "window_resizable", "Ventana redimensionable", true);
    s.add_bool("display", "Pantalla", "window_fullscreen", "Pantalla completa", false);
    s.add_bool("display", "Pantalla", "window_borderless", "Sin bordes", false);
    s.add_bool("display", "Pantalla", "window_vsync", "Sincronizacion vertical (VSync)", true);
    s.add_enum("display", "Pantalla", "stretch_mode", "Modo de escalado", { "Disabled", "CanvasItems", "Viewport" }, "1", false);
    s.add_enum("display", "Pantalla", "stretch_aspect", "Aspecto de escalado", { "Ignore", "Keep", "KeepWidth", "KeepHeight", "Expand" }, "1", false);
    s.add_float("display", "Pantalla", "stretch_scale", "Escala base", 1.0f, 0.25f, 4.0f, 0.25f);
    s.add_color("display", "Pantalla", "clear_color", "Color de fondo (Clear)", Color(0.08f, 0.08f, 0.10f, 1.0f));

    // renderizado
    s.add_int("rendering", "Renderizado", "target_fps", "FPS objetivo", 60, 0, 360);
    s.add_enum("rendering", "Renderizado", "default_texture_filter", "Filtro de textura", { "nearest", "linear" }, "nearest", true);
    s.add_int("rendering", "Renderizado", "msaa_2d", "MSAA 2D", 0, 0, 8);
    s.add_bool("rendering", "Renderizado", "snap_2d_transforms_to_pixel", "Snap 2D a pixeles", false);

    // fisica
    s.add_int("physics", "Fisica", "physics_ticks_per_second", "Ticks fisicos por segundo", 60, 15, 240);
    s.add_int("physics", "Fisica", "max_physics_steps_per_frame", "Pasos maximos por frame", 8, 1, 32);
    s.add_float("physics", "Fisica", "default_gravity_2d", "Gravedad 2D", 980.0f, -10000.0f, 10000.0f, 10.0f);
    s.add_vector2("physics", "Fisica", "default_gravity_vector_2d", "Vector de gravedad 2D", Vector2(0.0f, 1.0f));

    // audio
    s.add_float("audio", "Audio", "master_volume", "Volumen maestro", 1.0f, 0.0f, 1.0f, 0.05f);
    s.add_float("audio", "Audio", "music_volume", "Volumen musica", 1.0f, 0.0f, 1.0f, 0.05f);
    s.add_float("audio", "Audio", "sfx_volume", "Volumen efectos", 1.0f, 0.0f, 1.0f, 0.05f);
    s.add_bool("audio", "Audio", "mute_on_focus_loss", "Silenciar al perder foco", false);

    // depuracion y compilacion
    s.add_bool("debug", "Depuracion", "show_fps", "Mostrar contador de FPS", false);
    s.add_bool("debug", "Depuracion", "show_collision_shapes", "Mostrar colisiones", false);
    s.add_bool("debug", "Depuracion", "file_logging_enabled", "Guardar logs en archivo", true);
    s.add_enum("debug", "Depuracion", "log_level", "Nivel de log", { "debug", "info", "warn", "error" }, "info", true);

    s.add_string("build", "Compilacion", "target_name", "Nombre del ejecutable", "PuzzleGame");
    s.add_bool("build", "Compilacion", "export_web_canvas_resize", "Ajustar canvas en Web", true);

    s.get_value = [this](const String& p_sec, const String& p_key, const String& p_def) {
        return get_string(p_sec, p_key, p_def);
    };
    s.set_value = [this](const String& p_sec, const String& p_key, const String& p_val) {
        set_setting(p_sec, p_key, p_val);
    };
    s.save = [this]() {
        return save_to_file();
    };

    return s;
}