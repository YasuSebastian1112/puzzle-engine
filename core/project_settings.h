// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/object.h"
#include "core/mathematics/math_2d.h"
#include "core/color.h"
#include <map>
#include <string>

class ProjectSettings {
public:
    /*ciclo de vida*/
    static ProjectSettings& get() {
        static ProjectSettings singleton;
        return singleton;
    }

    /*persistencia pzl*/
    bool load_from_file(const String& p_path);
    bool save_to_file(const String& p_path = "");
    void load_defaults();
    void clear();

    /*rutas del proyecto*/
    bool is_loaded() const { return loaded; }
    const String& get_project_file() const { return project_file; }
    const String& get_project_dir() const { return project_dir; }
    const String& get_last_error() const { return last_error; }

    static String get_system_data_root();
    String get_user_data_dir() const;

    String resolve_path(const String& p_path) const;
    String localize_path(const String& p_path) const;

    /*acceso generico*/
    bool has_setting(const String& p_section, const String& p_key) const;
    void set_setting(const String& p_section, const String& p_key, const String& p_value);

    String get_string(const String& p_section, const String& p_key, const String& p_default = "") const;
    int get_int(const String& p_section, const String& p_key, int p_default = 0) const;
    float get_float(const String& p_section, const String& p_key, float p_default = 0.0f) const;
    bool get_bool(const String& p_section, const String& p_key, bool p_default = false) const;
    Color get_color(const String& p_section, const String& p_key, const Color& p_default = Color::black()) const;

    void set_int(const String& p_section, const String& p_key, int p_value);
    void set_float(const String& p_section, const String& p_key, float p_value);
    void set_bool(const String& p_section, const String& p_key, bool p_value);
    void set_color(const String& p_section, const String& p_key, const Color& p_value);

    /*accesores de proyecto*/
    String get_project_name() const { return get_string("application", "name", "Puzzle Project"); }
    String get_project_author() const { return get_string("application", "author", ""); }
    String get_main_scene() const { return get_string("application", "main_scene", ""); }
    Size2i get_window_size() const {
        return Size2i(
            get_int("display", "window_width", 1280),
            get_int("display", "window_height", 720)
        );
    }

private:
    /*estado interno*/
    static constexpr int FORMAT_VERSION = 1;

    ProjectSettings() { load_defaults(); }
    ~ProjectSettings() = default;

    std::map<String, std::map<String, String>> sections;
    String project_file;
    String project_dir;
    String last_error;
    bool loaded = false;

    String _serialize_to_string() const;
    bool _deserialize_from_string(const String& p_content);

    static String _escape_value(const String& p_value);
    static String _unescape_value(const String& p_raw);
};