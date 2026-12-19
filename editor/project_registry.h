// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/object.h"
#include <vector>
#include <cstdint>

/*registro individual de proyecto*/

struct ProjectRecord {
    String path;
    String dir;
    String name;
    String icon;
    std::vector<String> tags;
    int64_t last_edited = 0;
    bool favorite = false;
    bool missing = false;
};

/*registro global de proyectos*/

class ProjectRegistry {
public:
    /*tipos y enums*/

    // Criterios de ordenamiento compatibles con el gestor de proyectos
    enum class SortMode {
        LastEdited,
        Name,
        Path
    };

    /*ciclo de vida*/
    static ProjectRegistry& get();

    bool load();
    bool save() const;
    void refresh_metadata();

    /*gestion de proyectos*/
    bool register_project(const String& p_pzl_path);
    bool unregister_project(const String& p_pzl_path);
    size_t remove_missing();
    size_t scan_directory(const String& p_root_dir, int p_max_depth = 4);

    bool touch_project(const String& p_pzl_path);
    bool set_favorite(const String& p_pzl_path, bool p_favorite);
    bool set_tags(const String& p_pzl_path, const std::vector<String>& p_tags);
    bool add_tag(const String& p_pzl_path, const String& p_tag);
    bool remove_tag(const String& p_pzl_path, const String& p_tag);

    /*consultas*/
    const std::vector<ProjectRecord>& get_all() const { return records; }
    const ProjectRecord* find_project(const String& p_pzl_path) const;
    std::vector<ProjectRecord> query(const String& p_filter = "", SortMode p_sort = SortMode::LastEdited) const;

private:
    /*estado interno*/
    static constexpr int FORMAT_VERSION = 1;

    ProjectRegistry() = default;
    ~ProjectRegistry() = default;

    ProjectRegistry(const ProjectRegistry&) = delete;
    ProjectRegistry& operator=(const ProjectRegistry&) = delete;

    std::vector<ProjectRecord> records;

    ProjectRecord* _find_mutable(const String& p_normalized_path);
    static String _normalize_path(const String& p_path);
    static int64_t _current_timestamp();
    static void _read_pzl_metadata(ProjectRecord& r_record);
    static String _escape_value(const String& p_value);
    static String _unescape_value(const String& p_raw);
    static String _join_tags(const std::vector<String>& p_tags);
    static std::vector<String> _split_tags(const String& p_raw);
};