// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/object.h"
#include "core/color.h"
#include "core/config_schema.h"
#include "core/mathematics/math_2d.h"
#include <map>

class EditorSettings {
public:
    /*ciclo de vida*/
    static EditorSettings& get();

    bool load();
    bool save();
    void load_defaults();

    /*acceso generico*/
    bool has_setting(const String& p_section, const String& p_key) const;
    void set_setting(const String& p_section, const String& p_key, const String& p_value);
    String get_string(const String& p_section, const String& p_key, const String& p_default = "") const;
    int get_int(const String& p_section, const String& p_key, int p_default = 0) const;
    float get_float(const String& p_section, const String& p_key, float p_default = 0.0f) const;
    bool get_bool(const String& p_section, const String& p_key, bool p_default = false) const;
    Color get_color(const String& p_section, const String& p_key, const Color& p_default = Color::black()) const;

    /*esquema para SettingsDialog*/
    ConfigSchema build_schema();

private:
    /*estado interno*/
    static constexpr int FORMAT_VERSION = 1;

    EditorSettings();
    ~EditorSettings() = default;

    EditorSettings(const EditorSettings&) = delete;
    EditorSettings& operator=(const EditorSettings&) = delete;

    std::map<String, std::map<String, String>> sections;

    String _serialize_to_string() const;
    bool _deserialize_from_string(const String& p_content);

    static String _escape_value(const String& p_value);
    static String _unescape_value(const String& p_raw);
};