// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/editor_settings.h"
#include "editor/editor_paths.h"
#include "classes/file_access.h"
#include <cctype>
#include <sstream>

/*utilidades internas*/

static String trim_es(const String& p_str) {
    size_t start = 0;
    while (start < p_str.size() && std::isspace(static_cast<unsigned char>(p_str[start]))) start++;
    size_t end = p_str.size();
    while (end > start && std::isspace(static_cast<unsigned char>(p_str[end - 1]))) end--;
    return p_str.substr(start, end - start);
}

/*ciclo de vida*/

EditorSettings& EditorSettings::get() {
    static EditorSettings singleton;
    return singleton;
}

EditorSettings::EditorSettings() {
    load_defaults();
    load();
}

void EditorSettings::load_defaults() {
    sections.clear();

    // interfaz general del editor
    set_setting("interface", "editor_fps", "60");
    set_setting("interface", "low_processor_mode", "true");
    set_setting("interface", "auto_save_on_run", "true");
    set_setting("interface", "confirm_on_quit", "false");

    // viewport 2D y grilla
    set_setting("viewport_2d", "grid_step", "32");
    set_setting("viewport_2d", "snap_enabled_by_default", "false");
    set_setting("viewport_2d", "show_grid_by_default", "true");
    set_setting("viewport_2d", "show_axes_by_default", "true");

    // compilacion y herramientas externas
    set_setting("toolchain", "default_projects_dir", EditorPaths::get().get_default_projects_dir());
    set_setting("toolchain", "emsdk_dir", "");
    set_setting("toolchain", "build_jobs", "0");
    set_setting("toolchain", "clear_output_on_build", "true");
}

String EditorSettings::_escape_value(const String& p_value) {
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

String EditorSettings::_unescape_value(const String& p_raw) {
    String trimmed = trim_es(p_raw);
    if (trimmed.size() < 2 || trimmed.front() != '"' || trimmed.back() != '"') return trimmed;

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

String EditorSettings::_serialize_to_string() const {
    std::ostringstream out;
    out << "[pzl_editor_settings format=" << FORMAT_VERSION << "]\n";
    for (const auto& [sec_name, entries] : sections) {
        out << "\n[" << sec_name << "]\n";
        for (const auto& [key, val] : entries) {
            out << key << " = " << _escape_value(val) << '\n';
        }
    }
    return out.str();
}

bool EditorSettings::_deserialize_from_string(const String& p_content) {
    load_defaults();
    std::istringstream in(p_content);
    String raw_line;
    String current_section;

    while (std::getline(in, raw_line)) {
        if (!raw_line.empty() && raw_line.back() == '\r') raw_line.pop_back();
        String line = trim_es(raw_line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;
        if (line.rfind("[pzl_editor_settings", 0) == 0) continue;

        if (line.front() == '[' && line.back() == ']') {
            current_section = trim_es(line.substr(1, line.size() - 2));
            continue;
        }
        if (!current_section.empty()) {
            size_t eq = line.find('=');
            if (eq == String::npos) continue;
            String key = trim_es(line.substr(0, eq));
            String val = _unescape_value(line.substr(eq + 1));
            if (!key.empty()) sections[current_section][key] = val;
        }
    }
    return true;
}

bool EditorSettings::load() {
    String path = EditorPaths::get().get_editor_settings_file();
    if (!FileAccess::file_exists(path)) return false;
    return _deserialize_from_string(FileAccess::get_file_as_string(path));
}

bool EditorSettings::save() {
    String path = EditorPaths::get().get_editor_settings_file();
    return FileAccess::store_string_atomic(path, _serialize_to_string());
}

/*acceso generico*/

bool EditorSettings::has_setting(const String& p_section, const String& p_key) const {
    auto s = sections.find(p_section);
    return s != sections.end() && s->second.find(p_key) != s->second.end();
}

void EditorSettings::set_setting(const String& p_section, const String& p_key, const String& p_value) {
    sections[p_section][p_key] = p_value;
}

String EditorSettings::get_string(const String& p_section, const String& p_key, const String& p_default) const {
    auto s = sections.find(p_section);
    if (s == sections.end()) return p_default;
    auto k = s->second.find(p_key);
    return (k != s->second.end()) ? k->second : p_default;
}

int EditorSettings::get_int(const String& p_section, const String& p_key, int p_default) const {
    String v = get_string(p_section, p_key, "");
    if (v.empty()) return p_default;
    try { return std::stoi(v); } catch (...) { return p_default; }
}

float EditorSettings::get_float(const String& p_section, const String& p_key, float p_default) const {
    String v = get_string(p_section, p_key, "");
    if (v.empty()) return p_default;
    try { return std::stof(v); } catch (...) { return p_default; }
}

bool EditorSettings::get_bool(const String& p_section, const String& p_key, bool p_default) const {
    String v = get_string(p_section, p_key, "");
    if (v.empty()) return p_default;
    return (v == "true" || v == "1");
}

Color EditorSettings::get_color(const String& p_section, const String& p_key, const Color& p_default) const {
    String v = get_string(p_section, p_key, "");
    if (v.empty()) return p_default;
    if (v[0] == '#') return Color::from_hex(v);
    std::istringstream ss(v);
    float r = 0.0f, g = 0.0f, b = 0.0f, a = 1.0f;
    if (ss >> r >> g >> b) {
        if (!(ss >> a)) a = 1.0f;
        return Color(r, g, b, a);
    }
    return p_default;
}

/*esquema para SettingsDialog*/

ConfigSchema EditorSettings::build_schema() {
    ConfigSchema s;
    s.title = "Configuracion del Editor";

    s.add_int("interface", "Interfaz", "editor_fps", "FPS", 60, 15, 240);
    s.add_bool("interface", "Interfaz", "low_processor_mode", "Modo de bajo consumo", true);
    s.add_bool("interface", "Interfaz", "auto_save_on_run", "Guardar escena al ejecutar", true);
    s.add_bool("interface", "Interfaz", "confirm_on_quit", "Confirmar al salir", false);

    s.add_int("viewport_2d", "Viewport 2D", "grid_step", "Tamano de grilla (px)", 32, 4, 256);
    s.add_bool("viewport_2d", "Viewport 2D", "snap_enabled_by_default", "Activar snap por defecto", false);
    s.add_bool("viewport_2d", "Viewport 2D", "show_grid_by_default", "Mostrar grilla por defecto", true);
    s.add_bool("viewport_2d", "Viewport 2D", "show_axes_by_default", "Mostrar ejes por defecto", true);

    s.add_dir_path("toolchain", "Compilacion", "default_projects_dir", "Carpeta de proyectos", EditorPaths::get().get_default_projects_dir());
    s.add_dir_path("toolchain", "Compilacion", "emsdk_dir", "Ruta de Emscripten (emsdk)", "");
    s.add_int("toolchain", "Compilacion", "build_jobs", "Hilos de compilacion (0 = auto)", 0, 0, 64);
    s.add_bool("toolchain", "Compilacion", "clear_output_on_build", "Limpiar consola al compilar", true);

    s.get_value = [this](const String& p_sec, const String& p_key, const String& p_def) {
        return get_string(p_sec, p_key, p_def);
    };
    s.set_value = [this](const String& p_sec, const String& p_key, const String& p_val) {
        set_setting(p_sec, p_key, p_val);
    };
    s.save = [this]() {
        return save();
    };

    return s;
}