// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/project_registry.h"
#include "editor/editor_paths.h"
#include "classes/file_access.h"
#include <filesystem>
#include <sstream>
#include <algorithm>
#include <chrono>
#include <cctype>

namespace fs = std::filesystem;

/*utilidades de cadena*/

static String trim_registry_ws(const String& p_str) {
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

static String to_lower_registry(const String& p_str) {
    String out = p_str;
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

/*ciclo de vida*/

ProjectRegistry& ProjectRegistry::get() {
    static ProjectRegistry singleton;
    return singleton;
}

String ProjectRegistry::_normalize_path(const String& p_path) {
    if (p_path.empty()) return "";
    std::error_code ec;
    fs::path abs = fs::weakly_canonical(fs::path(p_path), ec);
    return ec ? fs::path(p_path).generic_string() : abs.generic_string();
}

int64_t ProjectRegistry::_current_timestamp() {
    auto now = std::chrono::system_clock::now();
    return std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
}

String ProjectRegistry::_escape_value(const String& p_value) {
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

String ProjectRegistry::_unescape_value(const String& p_raw) {
    String trimmed = trim_registry_ws(p_raw);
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

String ProjectRegistry::_join_tags(const std::vector<String>& p_tags) {
    String out;
    for (size_t i = 0; i < p_tags.size(); ++i) {
        if (i > 0) out.push_back(',');
        out += p_tags[i];
    }
    return out;
}

std::vector<String> ProjectRegistry::_split_tags(const String& p_raw) {
    std::vector<String> out;
    std::istringstream ss(p_raw);
    String token;
    while (std::getline(ss, token, ',')) {
        String clean = trim_registry_ws(token);
        if (!clean.empty() && std::find(out.begin(), out.end(), clean) == out.end()) {
            out.push_back(std::move(clean));
        }
    }
    return out;
}

void ProjectRegistry::_read_pzl_metadata(ProjectRecord& r_record) {
    r_record.dir = fs::path(r_record.path).parent_path().generic_string();
    r_record.missing = !FileAccess::file_exists(r_record.path);

    if (r_record.missing) {
        if (r_record.name.empty()) {
            r_record.name = fs::path(r_record.dir).filename().generic_string();
        }
        return;
    }

    // Lee unicamente la seccion [application] sin alterar el singleton ProjectSettings
    String content = FileAccess::get_file_as_string(r_record.path);
    std::istringstream in(content);
    String raw_line;
    String current_section;
    String parsed_name;
    String parsed_icon;

    while (std::getline(in, raw_line)) {
        if (!raw_line.empty() && raw_line.back() == '\r') raw_line.pop_back();
        String line = trim_registry_ws(raw_line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;

        if (line.front() == '[' && line.back() == ']') {
            current_section = trim_registry_ws(line.substr(1, line.size() - 2));
            continue;
        }

        if (current_section == "application") {
            size_t eq = line.find('=');
            if (eq == String::npos) continue;
            String key = trim_registry_ws(line.substr(0, eq));
            String val = _unescape_value(line.substr(eq + 1));

            if (key == "name")      parsed_name = val;
            else if (key == "icon") parsed_icon = val;
        }
    }

    r_record.name = !parsed_name.empty() ? parsed_name : fs::path(r_record.dir).filename().generic_string();
    r_record.icon = parsed_icon;
}

/*persistencia*/

bool ProjectRegistry::load() {
    records.clear();
    String reg_file = EditorPaths::get().get_projects_registry_file();
    if (!FileAccess::file_exists(reg_file)) {
        return true;
    }

    String content = FileAccess::get_file_as_string(reg_file);
    std::istringstream in(content);
    String raw_line;
    ProjectRecord* current = nullptr;

    while (std::getline(in, raw_line)) {
        if (!raw_line.empty() && raw_line.back() == '\r') raw_line.pop_back();
        String line = trim_registry_ws(raw_line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;

        if (line == "[project]") {
            records.emplace_back();
            current = &records.back();
            continue;
        }

        if (!current) continue;

        size_t eq = line.find('=');
        if (eq == String::npos) continue;

        String key = trim_registry_ws(line.substr(0, eq));
        String val = _unescape_value(line.substr(eq + 1));

        if (key == "path") {
            current->path = _normalize_path(val);
        } else if (key == "favorite") {
            current->favorite = (val == "true" || val == "1");
        } else if (key == "last_edited") {
            try { current->last_edited = std::stoll(val); } catch (...) { current->last_edited = 0; }
        } else if (key == "tags") {
            current->tags = _split_tags(val);
        }
    }

    // Descarta entradas vacias o duplicadas tras la carga
    std::vector<ProjectRecord> unique_records;
    for (auto& rec : records) {
        if (rec.path.empty()) continue;
        bool exists = std::any_of(unique_records.begin(), unique_records.end(),
            [&](const ProjectRecord& r) { return r.path == rec.path; });
        if (!exists) {
            unique_records.push_back(std::move(rec));
        }
    }
    records = std::move(unique_records);

    refresh_metadata();
    return true;
}

bool ProjectRegistry::save() const {
    String reg_file = EditorPaths::get().get_projects_registry_file();

    std::ostringstream out;
    out << "[pzl_registry format=" << FORMAT_VERSION << "]\n";

    for (const auto& rec : records) {
        out << "\n[project]\n";
        out << "path = " << _escape_value(rec.path) << '\n';
        out << "favorite = " << (rec.favorite ? "true" : "false") << '\n';
        out << "last_edited = " << rec.last_edited << '\n';
        out << "tags = " << _escape_value(_join_tags(rec.tags)) << '\n';
    }

    return FileAccess::store_string_atomic(reg_file, out.str());
}

void ProjectRegistry::refresh_metadata() {
    for (auto& rec : records) {
        _read_pzl_metadata(rec);
    }
}

/*gestion de proyectos*/

ProjectRecord* ProjectRegistry::_find_mutable(const String& p_normalized_path) {
    for (auto& rec : records) {
        if (rec.path == p_normalized_path) return &rec;
    }
    return nullptr;
}

bool ProjectRegistry::register_project(const String& p_pzl_path) {
    String norm = _normalize_path(p_pzl_path);
    if (norm.empty() || !FileAccess::file_exists(norm)) return false;

    if (ProjectRecord* existing = _find_mutable(norm)) {
        existing->last_edited = _current_timestamp();
        _read_pzl_metadata(*existing);
        return save();
    }

    ProjectRecord rec;
    rec.path = norm;
    rec.last_edited = _current_timestamp();
    _read_pzl_metadata(rec);
    records.push_back(std::move(rec));
    return save();
}

bool ProjectRegistry::unregister_project(const String& p_pzl_path) {
    String norm = _normalize_path(p_pzl_path);
    auto it = std::remove_if(records.begin(), records.end(),
        [&](const ProjectRecord& r) { return r.path == norm; });
    if (it == records.end()) return false;

    records.erase(it, records.end());
    return save();
}

size_t ProjectRegistry::remove_missing() {
    refresh_metadata();
    size_t before = records.size();
    records.erase(
        std::remove_if(records.begin(), records.end(),
            [](const ProjectRecord& r) { return r.missing; }),
        records.end()
    );
    size_t removed = before - records.size();
    if (removed > 0) save();
    return removed;
}

size_t ProjectRegistry::scan_directory(const String& p_root_dir, int p_max_depth) {
    if (p_root_dir.empty() || !FileAccess::dir_exists(p_root_dir)) return 0;

    size_t added = 0;
    std::error_code ec;
    fs::recursive_directory_iterator it(
        fs::path(p_root_dir),
        fs::directory_options::skip_permission_denied,
        ec
    );
    fs::recursive_directory_iterator end;

    while (!ec && it != end) {
        if (it.depth() > p_max_depth) {
            it.disable_recursion_pending();
        } else if (it->is_regular_file(ec)) {
            String ext = to_lower_registry(it->path().extension().generic_string());
            if (ext == ".pzl") {
                String norm = _normalize_path(it->path().generic_string());
                if (!_find_mutable(norm)) {
                    ProjectRecord rec;
                    rec.path = norm;
                    rec.last_edited = _current_timestamp();
                    _read_pzl_metadata(rec);
                    records.push_back(std::move(rec));
                    added++;
                }
            }
        }
        it.increment(ec);
    }

    if (added > 0) save();
    return added;
}

bool ProjectRegistry::touch_project(const String& p_pzl_path) {
    ProjectRecord* rec = _find_mutable(_normalize_path(p_pzl_path));
    if (!rec) return false;
    rec->last_edited = _current_timestamp();
    return save();
}

bool ProjectRegistry::set_favorite(const String& p_pzl_path, bool p_favorite) {
    ProjectRecord* rec = _find_mutable(_normalize_path(p_pzl_path));
    if (!rec) return false;
    rec->favorite = p_favorite;
    return save();
}

bool ProjectRegistry::set_tags(const String& p_pzl_path, const std::vector<String>& p_tags) {
    ProjectRecord* rec = _find_mutable(_normalize_path(p_pzl_path));
    if (!rec) return false;
    rec->tags.clear();
    for (const auto& t : p_tags) {
        String clean = trim_registry_ws(t);
        if (!clean.empty() && std::find(rec->tags.begin(), rec->tags.end(), clean) == rec->tags.end()) {
            rec->tags.push_back(std::move(clean));
        }
    }
    return save();
}

bool ProjectRegistry::add_tag(const String& p_pzl_path, const String& p_tag) {
    ProjectRecord* rec = _find_mutable(_normalize_path(p_pzl_path));
    String clean = trim_registry_ws(p_tag);
    if (!rec || clean.empty()) return false;
    if (std::find(rec->tags.begin(), rec->tags.end(), clean) != rec->tags.end()) return true;
    rec->tags.push_back(std::move(clean));
    return save();
}

bool ProjectRegistry::remove_tag(const String& p_pzl_path, const String& p_tag) {
    ProjectRecord* rec = _find_mutable(_normalize_path(p_pzl_path));
    if (!rec) return false;
    auto it = std::remove(rec->tags.begin(), rec->tags.end(), p_tag);
    if (it == rec->tags.end()) return false;
    rec->tags.erase(it, rec->tags.end());
    return save();
}

/*consultas*/

const ProjectRecord* ProjectRegistry::find_project(const String& p_pzl_path) const {
    String norm = _normalize_path(p_pzl_path);
    for (const auto& rec : records) {
        if (rec.path == norm) return &rec;
    }
    return nullptr;
}

std::vector<ProjectRecord> ProjectRegistry::query(const String& p_filter, SortMode p_sort) const {
    String q = to_lower_registry(trim_registry_ws(p_filter));
    std::vector<ProjectRecord> result;
    result.reserve(records.size());

    for (const auto& rec : records) {
        if (q.empty()) {
            result.push_back(rec);
            continue;
        }

        bool match = (to_lower_registry(rec.name).find(q) != String::npos)
                  || (to_lower_registry(rec.dir).find(q)  != String::npos);

        if (!match) {
            for (const auto& tag : rec.tags) {
                if (to_lower_registry(tag).find(q) != String::npos) {
                    match = true;
                    break;
                }
            }
        }

        if (match) result.push_back(rec);
    }

    // Prioriza favoritos y luego ordena segun el criterio seleccionado
    std::sort(result.begin(), result.end(), [p_sort](const ProjectRecord& a, const ProjectRecord& b) {
        if (a.favorite != b.favorite) return a.favorite > b.favorite;

        switch (p_sort) {
            case SortMode::Name:
                return to_lower_registry(a.name) < to_lower_registry(b.name);
            case SortMode::Path:
                return to_lower_registry(a.dir) < to_lower_registry(b.dir);
            case SortMode::LastEdited:
            default:
                return a.last_edited > b.last_edited;
        }
    });

    return result;
}