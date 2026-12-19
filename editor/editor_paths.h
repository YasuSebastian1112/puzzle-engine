// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/object.h"
#include <string>

class EditorPaths {
public:
    /*ciclo de vida*/
    static EditorPaths& get();

    bool ensure_directories();

    /*directorios del editor y motor*/
    const String& get_data_dir() const { return data_dir; }
    const String& get_config_dir() const { return config_dir; }
    const String& get_cache_dir() const { return cache_dir; }
    const String& get_templates_dir() const { return templates_dir; }
    const String& get_default_projects_dir() const { return default_projects_dir; }

    /*archivos de configuracion*/
    String get_projects_registry_file() const;
    String get_editor_settings_file() const;

    /*utilidades*/
    String get_config_file(const String& p_filename) const;
    String get_cache_file(const String& p_filename) const;

private:
    /*estado interno*/
    EditorPaths();
    ~EditorPaths() = default;

    EditorPaths(const EditorPaths&) = delete;
    EditorPaths& operator=(const EditorPaths&) = delete;

    String data_dir;
    String config_dir;
    String cache_dir;
    String templates_dir;
    String default_projects_dir;

    static String _resolve_default_projects_dir();
};