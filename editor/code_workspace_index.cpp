// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/code_workspace_index.h"
#include "editor/editor_theme.h"
#include "core/project_settings.h"
#include "core/class_db.h"
#include "classes/file_access.h"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <unordered_set>

namespace fs = std::filesystem;

/*utilidades internas*/

static bool is_ident_char_ws(char p_c) {
    unsigned char uc = static_cast<unsigned char>(p_c);
    return std::isalnum(uc) != 0 || p_c == '_';
}

static bool is_ident_start_ws(char p_c) {
    unsigned char uc = static_cast<unsigned char>(p_c);
    return std::isalpha(uc) != 0 || p_c == '_';
}

static String to_lower_ws(const String& p_s) {
    String out = p_s;
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

static String trim_ws(const String& p_s) {
    size_t a = 0;
    while (a < p_s.size() && std::isspace(static_cast<unsigned char>(p_s[a]))) a++;
    size_t b = p_s.size();
    while (b > a && std::isspace(static_cast<unsigned char>(p_s[b - 1]))) b--;
    return p_s.substr(a, b - a);
}

/*utilidades de archivos*/

String CodeWorkspaceIndex::normalize_path(const String& p_path) {
    if (p_path.empty()) return "";
    std::error_code ec;
    fs::path p(p_path);
    fs::path norm = fs::weakly_canonical(p, ec);
    if (ec) norm = p.lexically_normal();
    return norm.generic_string();
}

bool CodeWorkspaceIndex::is_header_ext(const String& p_ext_low) {
    return p_ext_low == ".h" || p_ext_low == ".hpp" || p_ext_low == ".hh" || p_ext_low == ".inl";
}

bool CodeWorkspaceIndex::is_source_ext(const String& p_ext_low) {
    return p_ext_low == ".cpp" || p_ext_low == ".c" || p_ext_low == ".cc" || p_ext_low == ".cxx";
}

bool CodeWorkspaceIndex::is_text_openable(const String& p_ext_low, const String& p_filename_low) {
    if (p_filename_low == "cmakelists.txt") return true;
    return is_header_ext(p_ext_low) || is_source_ext(p_ext_low) ||
           p_ext_low == ".pzs" || p_ext_low == ".pzl" || p_ext_low == ".cmake" ||
           p_ext_low == ".txt" || p_ext_low == ".md"  || p_ext_low == ".json"  ||
           p_ext_low == ".ini" || p_ext_low == ".cfg" || p_ext_low == ".glsl"  ||
           p_ext_low == ".vert" || p_ext_low == ".frag" || p_ext_low == ".shader";
}

/*ciclo de vida e indexado*/

void CodeWorkspaceIndex::invalidate() {
    indexed = false;
}

void CodeWorkspaceIndex::_add_include_root(const String& p_dir) {
    if (p_dir.empty()) return;
    std::error_code ec;
    fs::path dir_path(p_dir);
    if (!fs::exists(dir_path, ec) || !fs::is_directory(dir_path, ec)) return;

    String norm = normalize_path(dir_path.generic_string());
    if (std::find(include_roots.begin(), include_roots.end(), norm) == include_roots.end()) {
        include_roots.push_back(norm);
    }
}

void CodeWorkspaceIndex::ensure_indexed(const String& p_hint_abs_path) {
    String proj_dir = ProjectSettings::get().get_project_dir();
    if (!proj_dir.empty()) {
        proj_dir = normalize_path(proj_dir);
    }

    if (indexed && proj_dir == indexed_project_dir) {
        return;
    }

    indexed = true;
    indexed_project_dir = proj_dir;
    include_roots.clear();
    code_files.clear();
    include_paths.clear();
    res_paths.clear();
    symbols.clear();
    class_parent_map.clear();

    // registra la jerarquia de clases vivas desde classdb
    const ClassDB& cdb = ClassDB::get_singleton();
    for (const String& cname : cdb.get_registered_classes()) {
        String parent = cdb.get_parent_class(cname);
        if (!parent.empty()) {
            class_parent_map[cname] = parent;
        }
    }

    // agrega carpetas raiz del proyecto activo
    if (!proj_dir.empty()) {
        fs::path pd(proj_dir);
        _add_include_root(pd.generic_string());
        _add_include_root((pd / "src").generic_string());
        _add_include_root((pd / "include").generic_string());
        _add_include_root((pd / "scripts").generic_string());
    }

    // agrega la raiz del motor para resolver includes de puzzle engine desde cualquier proyecto
#ifdef PUZZLE_ENGINE_ROOT
    _add_include_root(String(PUZZLE_ENGINE_ROOT));
#endif

    // detecta raiz de codigo cercana al archivo abierto si pertenece a otro arbol
    if (!p_hint_abs_path.empty()) {
        std::error_code ec;
        fs::path cur = fs::path(p_hint_abs_path).parent_path();
        for (int depth = 0; depth < 6 && !cur.empty(); ++depth) {
            if (fs::exists(cur / "CMakeLists.txt", ec) ||
                fs::is_directory(cur / "core", ec) ||
                fs::is_directory(cur / "classes", ec)) {
                _add_include_root(cur.generic_string());
                _add_include_root((cur / "src").generic_string());
                _add_include_root((cur / "include").generic_string());
                break;
            }
            fs::path parent = cur.parent_path();
            if (parent == cur) break;
            cur = parent;
        }
    }

    if (!proj_dir.empty()) {
        _scan_directory_tree(proj_dir, true);
    }
    for (const String& root : include_roots) {
        if (root != proj_dir) {
            _scan_directory_tree(root, false);
        }
    }

    std::sort(include_paths.begin(), include_paths.end());
    include_paths.erase(std::unique(include_paths.begin(), include_paths.end()), include_paths.end());

    std::sort(res_paths.begin(), res_paths.end());
    res_paths.erase(std::unique(res_paths.begin(), res_paths.end()), res_paths.end());
}

void CodeWorkspaceIndex::_scan_directory_tree(const String& p_root, bool p_is_project_root) {
    static const std::unordered_set<String> k_skip_dirs = {
        ".git", ".svn", ".hg", ".vs", ".vscode", ".idea", ".cache", ".puzzle",
        "out", "bin", "obj", "node_modules", "third_party", "external", "licenses_generated", "editor"
    };

    std::error_code ec;
    fs::path root_path(p_root);
    if (!fs::exists(root_path, ec) || !fs::is_directory(root_path, ec)) return;

    std::unordered_set<String> visited_files(code_files.begin(), code_files.end());

    fs::recursive_directory_iterator it(root_path, fs::directory_options::skip_permission_denied, ec);
    fs::recursive_directory_iterator end;

    size_t scanned_count = 0;
    constexpr size_t MAX_SCANNED_FILES = 2500;

    while (it != end && !ec && scanned_count < MAX_SCANNED_FILES) {
        const fs::path entry_path = it->path();
        String fname_low = to_lower_ws(entry_path.filename().generic_string());

        if (it->is_directory(ec)) {
            bool is_build_dir = (fname_low == "build" || fname_low.rfind("build-", 0) == 0 ||
                                 fname_low.rfind("build_", 0) == 0 || fname_low.rfind("cmake-build", 0) == 0);
            if (is_build_dir || k_skip_dirs.count(fname_low) || (!fname_low.empty() && fname_low[0] == '.')) {
                it.disable_recursion_pending();
            }
            it.increment(ec);
            continue;
        }

        if (!it->is_regular_file(ec)) {
            it.increment(ec);
            continue;
        }

        scanned_count++;
        String abs_norm = normalize_path(entry_path.generic_string());
        String ext_low  = to_lower_ws(entry_path.extension().generic_string());

        if (p_is_project_root) {
            std::error_code rel_ec;
            fs::path rel = fs::relative(entry_path, root_path, rel_ec);
            if (!rel_ec && !rel.empty()) {
                res_paths.push_back("res://" + rel.generic_string());
            }
        }

        if (is_header_ext(ext_low)) {
            for (const String& inc_root : include_roots) {
                std::error_code rel_ec;
                fs::path rel = fs::relative(entry_path, fs::path(inc_root), rel_ec);
                if (!rel_ec && !rel.empty()) {
                    String rel_str = rel.generic_string();
                    if (rel_str.rfind("..", 0) != 0) {
                        include_paths.push_back(rel_str);
                    }
                }
            }
        }

        if ((is_header_ext(ext_low) || is_source_ext(ext_low)) && visited_files.insert(abs_norm).second) {
            code_files.push_back(abs_norm);
            if (is_header_ext(ext_low) || code_files.size() <= 400) {
                std::uintmax_t fsize = fs::file_size(entry_path, ec);
                if (!ec && fsize > 0 && fsize <= 512 * 1024) {
                    String content = FileAccess::get_file_as_string(abs_norm);
                    if (!content.empty()) {
                        reindex_file(abs_norm, content);
                    }
                }
            }
        }

        it.increment(ec);
    }
}

void CodeWorkspaceIndex::reindex_file(const String& p_abs_path, const String& p_content) {
    symbols.erase(
        std::remove_if(symbols.begin(), symbols.end(),
                       [&](const WorkspaceSymbol& s) { return s.abs_path == p_abs_path; }),
        symbols.end()
    );

    auto extracted = CodeHighlighter::extract_symbols(CodeHighlighter::Language::Cpp, p_content, true);
    for (const auto& s : extracted) {
        if ((s.kind == CodeHighlighter::SymbolKind::Class || s.kind == CodeHighlighter::SymbolKind::Struct) &&
            !s.detail.empty()) {
            class_parent_map[s.short_name] = s.detail;
        }
        symbols.push_back({
            s.short_name,
            s.owner_class,
            s.detail,
            p_abs_path,
            s.kind,
            s.line
        });
    }
}

/*resolucion de rutas y pares header source*/

String CodeWorkspaceIndex::resolve_include_or_res_path(const String& p_raw_path, const String& p_current_file_abs) const {
    if (p_raw_path.empty()) return "";

    std::error_code ec;
    if (p_raw_path.rfind("res://", 0) == 0) {
        String resolved = ProjectSettings::get().resolve_path(p_raw_path);
        if (FileAccess::file_exists(resolved)) return normalize_path(resolved);
        return "";
    }

    // busca relativo al archivo actual
    if (!p_current_file_abs.empty()) {
        fs::path sibling = fs::path(p_current_file_abs).parent_path() / p_raw_path;
        if (fs::exists(sibling, ec) && fs::is_regular_file(sibling, ec)) {
            return normalize_path(sibling.generic_string());
        }
    }

    // busca en las raices de include del proyecto y del motor
    for (const String& root : include_roots) {
        fs::path candidate = fs::path(root) / p_raw_path;
        if (fs::exists(candidate, ec) && fs::is_regular_file(candidate, ec)) {
            return normalize_path(candidate.generic_string());
        }
    }

    // respaldo por sufijo en los archivos de codigo indexados
    String suffix = "/" + p_raw_path;
    for (const String& f : code_files) {
        if (f == p_raw_path ||
            (f.size() >= suffix.size() && f.compare(f.size() - suffix.size(), suffix.size(), suffix) == 0)) {
            return f;
        }
    }
    return "";
}

String CodeWorkspaceIndex::find_header_source_pair(const String& p_current_file_abs) const {
    if (p_current_file_abs.empty()) return "";

    fs::path cur_path(p_current_file_abs);
    String ext_low  = to_lower_ws(cur_path.extension().generic_string());
    String stem_low = to_lower_ws(cur_path.stem().generic_string());

    bool from_header = is_header_ext(ext_low);
    bool from_source = is_source_ext(ext_low);
    if (!from_header && !from_source) return "";

    const std::vector<String> target_exts = from_header
        ? std::vector<String>{ ".cpp", ".cc", ".cxx", ".c" }
        : std::vector<String>{ ".h", ".hpp", ".hh" };

    for (const String& te : target_exts) {
        fs::path sibling = cur_path.parent_path() / (cur_path.stem().generic_string() + te);
        String sib_str = sibling.generic_string();
        if (FileAccess::file_exists(sib_str)) {
            return normalize_path(sib_str);
        }
    }

    for (const String& f : code_files) {
        fs::path cand(f);
        if (to_lower_ws(cand.stem().generic_string()) != stem_low) continue;
        String cand_ext = to_lower_ws(cand.extension().generic_string());
        if ((from_header && is_source_ext(cand_ext)) || (from_source && is_header_ext(cand_ext))) {
            return f;
        }
    }
    return "";
}

/*herencia, inferencia de tipos e ir a definicion*/

String CodeWorkspaceIndex::_resolve_parent_class(const String& p_class_name) const {
    auto it = class_parent_map.find(p_class_name);
    if (it != class_parent_map.end()) return it->second;

    const ClassDB& cdb = ClassDB::get_singleton();
    if (cdb.class_exists(p_class_name)) {
        return cdb.get_parent_class(p_class_name);
    }
    return "";
}

bool CodeWorkspaceIndex::_is_owner_compatible(const String& p_target_owner, const String& p_symbol_owner) const {
    if (p_target_owner.empty()) return true;
    String cur = p_target_owner;
    int guard = 0;
    while (!cur.empty() && guard++ < 16) {
        if (cur == p_symbol_owner) return true;
        cur = _resolve_parent_class(cur);
    }
    return false;
}

String CodeWorkspaceIndex::find_enclosing_class(
    const TextEdit* p_edit,
    const std::vector<CodeHighlighter::SymbolEntry>& p_doc_symbols,
    size_t p_line
) const {
    if (!p_edit || p_edit->get_line_count() == 0) return "";

    // detecta definicion de metodo fuera de clase en archivos cpp
    int start_l = static_cast<int>(std::min(p_line, p_edit->get_line_count() - 1));
    for (int i = start_l; i >= 0; --i) {
        String raw = p_edit->get_line(static_cast<size_t>(i));
        if (raw.empty() || std::isspace(static_cast<unsigned char>(raw[0]))) continue;
        String ln = trim_ws(raw);
        if (ln.rfind("//", 0) == 0 || ln[0] == '#') continue;

        size_t paren = ln.find('(');
        if (paren != String::npos) {
            size_t sc = ln.rfind("::", paren);
            if (sc != String::npos) {
                size_t cs = sc;
                while (cs > 0 && is_ident_char_ws(ln[cs - 1])) cs--;
                if (sc > cs) return ln.substr(cs, sc - cs);
            }
        }
    }

    // detecta declaracion de clase o struct envolvente en headers
    String best_cls;
    for (const auto& sym : p_doc_symbols) {
        if ((sym.kind == CodeHighlighter::SymbolKind::Class || sym.kind == CodeHighlighter::SymbolKind::Struct) &&
            sym.line <= p_line) {
            best_cls = sym.short_name;
        }
    }
    return best_cls;
}

String CodeWorkspaceIndex::infer_expression_type(
    const TextEdit* p_edit,
    const std::vector<CodeHighlighter::SymbolEntry>& p_doc_symbols,
    const String& p_expr,
    size_t p_caret_line
) const {
    String expr = trim_ws(p_expr);
    if (expr.empty() || !p_edit || p_edit->get_line_count() == 0) return "";

    if (expr == "this" || expr == "(*this)") {
        return find_enclosing_class(p_edit, p_doc_symbols, p_caret_line);
    }

    // singletons estaticos con get_singleton o get
    size_t gs = expr.find("::get_singleton()");
    if (gs == String::npos) gs = expr.find("::get()");
    if (gs != String::npos) {
        return trim_ws(expr.substr(0, gs));
    }

    if (expr.rfind("this->", 0) == 0) expr = trim_ws(expr.substr(6));
    if (expr.rfind("this.", 0) == 0)  expr = trim_ws(expr.substr(5));

    if (!is_ident_start_ws(expr[0])) return "";
    for (char c : expr) {
        if (!is_ident_char_ws(c)) return "";
    }

    // escanea hacia arriba buscando declaracion local o parametro
    int start_scan = static_cast<int>(std::min(p_caret_line, p_edit->get_line_count() - 1));
    int min_scan   = std::max(0, start_scan - 140);

    for (int l = start_scan; l >= min_scan; --l) {
        String raw = p_edit->get_line(static_cast<size_t>(l));
        size_t pos = 0;
        while ((pos = raw.find(expr, pos)) != String::npos) {
            bool l_ok = (pos == 0) || !is_ident_char_ws(raw[pos - 1]);
            size_t ep = pos + expr.size();
            bool r_ok = (ep >= raw.size()) || !is_ident_char_ws(raw[ep]);

            if (l_ok && r_ok && !(pos > 0 && (raw[pos - 1] == '.' || raw[pos - 1] == '>'))) {
                size_t te = pos;
                while (te > 0 && (std::isspace(static_cast<unsigned char>(raw[te - 1])) ||
                                  raw[te - 1] == '*' || raw[te - 1] == '&')) te--;
                size_t ts = te;
                int angle_depth = 0;
                while (ts > 0) {
                    char ch = raw[ts - 1];
                    if (ch == '>') { angle_depth++; ts--; continue; }
                    if (ch == '<') {
                        if (angle_depth > 0) { angle_depth--; ts--; continue; }
                        break;
                    }
                    if (angle_depth > 0 || is_ident_char_ws(ch) || ch == ':') {
                        ts--;
                        continue;
                    }
                    break;
                }

                if (te > ts) {
                    String raw_type = trim_ws(raw.substr(ts, te - ts));
                    if (raw_type == "auto") {
                        size_t eq = raw.find('=', ep);
                        if (eq != String::npos) {
                            String rhs = trim_ws(raw.substr(eq + 1));
                            if (rhs.rfind("new ", 0) == 0) {
                                String after_new = trim_ws(rhs.substr(4));
                                size_t p_end = 0;
                                while (p_end < after_new.size() && (is_ident_char_ws(after_new[p_end]) || after_new[p_end] == ':')) p_end++;
                                if (p_end > 0) return CodeHighlighter::strip_type_qualifiers(after_new.substr(0, p_end));
                            }
                            size_t cast_p = rhs.find("cast_to<");
                            if (cast_p != String::npos) {
                                size_t gt = rhs.find('>', cast_p + 8);
                                if (gt != String::npos) {
                                    return CodeHighlighter::strip_type_qualifiers(rhs.substr(cast_p + 8, gt - (cast_p + 8)));
                                }
                            }
                        }
                    } else if (!CodeHighlighter::is_cpp_keyword(raw_type) || raw_type == "String") {
                        String clean_t = CodeHighlighter::strip_type_qualifiers(raw_type);
                        if (!clean_t.empty() && clean_t != "return" && clean_t != "else" && clean_t != "case") {
                            return clean_t;
                        }
                    }
                }
            }
            pos = ep;
        }
    }

    // busca en variables del documento activo
    for (const auto& sym : p_doc_symbols) {
        if (sym.kind == CodeHighlighter::SymbolKind::Variable && sym.short_name == expr && !sym.detail.empty()) {
            return sym.detail;
        }
    }

    // busca en atributos de la clase envolvente y sus padres
    String enc = find_enclosing_class(p_edit, p_doc_symbols, p_caret_line);
    int guard = 0;
    while (!enc.empty() && guard++ < 16) {
        for (const auto& ws_sym : symbols) {
            if (ws_sym.kind == CodeHighlighter::SymbolKind::Variable &&
                ws_sym.owner_class == enc && ws_sym.name == expr) {
                return ws_sym.detail;
            }
        }
        enc = _resolve_parent_class(enc);
    }
    return "";
}

DefinitionLocation CodeWorkspaceIndex::resolve_definition(
    const TextEdit* p_edit,
    const String& p_current_file_abs,
    const std::vector<CodeHighlighter::SymbolEntry>& p_doc_symbols,
    size_t p_line,
    size_t p_col
) const {
    DefinitionLocation out;
    if (!p_edit) return out;

    String line_str = p_edit->get_line(p_line);
    if (line_str.empty()) return out;

    // navega directo a headers en directivas include
    String trimmed = trim_ws(line_str);
    if (!trimmed.empty() && trimmed[0] == '#') {
        size_t q1 = line_str.find_first_of("\"<");
        if (q1 != String::npos) {
            char close_ch = (line_str[q1] == '<') ? '>' : '"';
            size_t q2 = line_str.find(close_ch, q1 + 1);
            if (q2 != String::npos && q2 > q1 + 1) {
                String resolved = resolve_include_or_res_path(line_str.substr(q1 + 1, q2 - q1 - 1), p_current_file_abs);
                if (!resolved.empty()) {
                    return { resolved, 0, 0, true };
                }
            }
        }
    }

    // navega a archivos de texto referenciados con res://
    size_t res_pos = line_str.find("res://");
    if (res_pos != String::npos) {
        size_t end_res = res_pos;
        while (end_res < line_str.size() && line_str[end_res] != '"' && line_str[end_res] != '\'' &&
               !std::isspace(static_cast<unsigned char>(line_str[end_res]))) {
            end_res++;
        }
        if (p_col >= res_pos && p_col <= end_res) {
            String resolved = resolve_include_or_res_path(line_str.substr(res_pos, end_res - res_pos), p_current_file_abs);
            if (!resolved.empty()) {
                fs::path rp(resolved);
                if (is_text_openable(to_lower_ws(rp.extension().generic_string()),
                                     to_lower_ws(rp.filename().generic_string()))) {
                    return { resolved, 0, 0, true };
                }
            }
        }
    }

    // resuelve simbolos cpp bajo la posicion indicada
    String word = p_edit->get_word_at_pos(p_line, p_col);
    if (word.empty() || !is_ident_start_ws(word[0])) return out;

    size_t ws = std::min(p_col, line_str.size());
    while (ws > 0 && is_ident_char_ws(line_str[ws - 1])) ws--;

    String target_owner;
    if (ws >= 2 && line_str[ws - 2] == ':' && line_str[ws - 1] == ':') {
        size_t sc_end = ws - 2;
        size_t sc_start = sc_end;
        while (sc_start > 0 && is_ident_char_ws(line_str[sc_start - 1])) sc_start--;
        if (sc_end > sc_start) target_owner = line_str.substr(sc_start, sc_end - sc_start);
    } else if (ws >= 1 && (line_str[ws - 1] == '.' || (ws >= 2 && line_str[ws - 2] == '-' && line_str[ws - 1] == '>'))) {
        size_t op_pos = (line_str[ws - 1] == '.') ? (ws - 1) : (ws - 2);
        size_t expr_end = op_pos;
        while (expr_end > 0 && std::isspace(static_cast<unsigned char>(line_str[expr_end - 1]))) expr_end--;
        size_t expr_start = expr_end;
        while (expr_start > 0 && (is_ident_char_ws(line_str[expr_start - 1]) || line_str[expr_start - 1] == ')')) {
            if (line_str[expr_start - 1] == ')') {
                int depth = 1;
                expr_start--;
                while (expr_start > 0 && depth > 0) {
                    expr_start--;
                    if (line_str[expr_start] == ')') depth++;
                    else if (line_str[expr_start] == '(') depth--;
                }
            } else {
                expr_start--;
            }
        }
        String recv_expr = trim_ws(line_str.substr(expr_start, expr_end - expr_start));
        target_owner = infer_expression_type(p_edit, p_doc_symbols, recv_expr, p_line);
    }

    // busca primero dentro del mismo documento
    if (target_owner.empty() || _is_owner_compatible(target_owner, find_enclosing_class(p_edit, p_doc_symbols, p_line))) {
        for (const auto& sym : p_doc_symbols) {
            if ((sym.short_name == word || sym.name == word) && sym.line != p_line) {
                if (target_owner.empty() || sym.owner_class.empty() || _is_owner_compatible(target_owner, sym.owner_class)) {
                    return { p_current_file_abs, sym.line, 0, true };
                }
            }
        }
    }

    // busca en todo el indice del workspace priorizando clases y headers
    const WorkspaceSymbol* best = nullptr;
    int best_score = -1;

    for (const auto& ws_sym : symbols) {
        if (ws_sym.name != word) continue;
        if (ws_sym.abs_path == p_current_file_abs && ws_sym.line == p_line) continue;
        if (!target_owner.empty() && !_is_owner_compatible(target_owner, ws_sym.owner_class)) continue;

        int score = 10;
        if (!target_owner.empty() && ws_sym.owner_class == target_owner) score += 50;
        if (ws_sym.kind == CodeHighlighter::SymbolKind::Class ||
            ws_sym.kind == CodeHighlighter::SymbolKind::Struct) score += 30;
        if (ws_sym.abs_path != p_current_file_abs) score += 15;
        if (is_header_ext(to_lower_ws(fs::path(ws_sym.abs_path).extension().generic_string()))) score += 10;

        if (score > best_score) {
            best_score = score;
            best = &ws_sym;
        }
    }

    if (best) {
        return { best->abs_path, best->line, 0, true };
    }
    return out;
}

/*autocompletado contextual*/

CodeCompletionResult CodeWorkspaceIndex::build_completions(
    const TextEdit* p_edit,
    CodeHighlighter::Language p_lang,
    const String& p_current_file_abs,
    const std::vector<CodeHighlighter::SymbolEntry>& p_doc_symbols,
    bool p_force
) const {
    CodeCompletionResult result;
    if (!p_edit) return result;

    size_t caret_l = p_edit->get_caret_line();
    String line    = p_edit->get_line(caret_l);
    size_t col     = std::min(p_edit->get_caret_column(), line.size());
    String before  = line.substr(0, col);

    std::unordered_set<String> seen;

    auto push_scored = [&](const String& p_label, const String& p_insert, const String& p_detail,
                           const String& p_tag, const Color& p_color, const String& p_query_low, int p_base_priority) {
        if (p_label.empty()) return;
        String cand_low = to_lower_ws(p_label);
        if (!p_force && cand_low == p_query_low) return;

        int score = p_base_priority;
        if (!p_query_low.empty()) {
            size_t fpos = cand_low.find(p_query_low);
            if (fpos == String::npos) return;
            if (fpos == 0) score += 120;
            else           score += 45 - static_cast<int>(std::min<size_t>(30, fpos));
        }
        score -= static_cast<int>(std::min<size_t>(25, p_label.size() / 3));

        if (seen.insert(p_insert.empty() ? p_label : p_insert).second) {
            result.items.push_back({ p_label, p_insert, p_detail, p_tag, p_color, score });
        }
    };

    auto sort_and_trim = [&]() {
        std::sort(result.items.begin(), result.items.end(), [](const CodeCompletionItem& a, const CodeCompletionItem& b) {
            if (a.score != b.score) return a.score > b.score;
            return a.label < b.label;
        });
        if (result.items.size() > 80) result.items.resize(80);
    };

    // modo include para headers de biblioteca estandar, locales y del motor
    String trimmed_before = trim_ws(before);
    if (p_lang == CodeHighlighter::Language::Cpp && !trimmed_before.empty() && trimmed_before[0] == '#') {
        size_t inc_kw = before.find("include");
        if (inc_kw != String::npos) {
            size_t open_q = before.find_first_of("\"<", inc_kw + 7);
            if (open_q != String::npos && open_q < col) {
                char qch = before[open_q];
                char close_ch = (qch == '<') ? '>' : '"';
                if (before.find(close_ch, open_q + 1) == String::npos) {
                    result.replace_from = open_q + 1;
                    result.replace_to   = col;
                    String query_low = to_lower_ws(before.substr(open_q + 1, col - (open_q + 1)));

                    if (qch == '<') {
                        static const char* k_std_headers[] = {
                            "algorithm", "array", "atomic", "cassert", "cctype", "chrono", "cmath",
                            "concepts", "condition_variable", "cstddef", "cstdint", "cstdio", "cstdlib",
                            "cstring", "deque", "exception", "filesystem", "fstream", "functional",
                            "future", "initializer_list", "iomanip", "iostream", "iterator", "limits",
                            "list", "map", "memory", "mutex", "numbers", "numeric", "optional",
                            "ostream", "queue", "random", "ranges", "regex", "set", "shared_mutex",
                            "sstream", "stack", "stdexcept", "string", "string_view", "system_error",
                            "thread", "tuple", "type_traits", "typeindex", "typeinfo", "unordered_map",
                            "unordered_set", "utility", "variant", "vector"
                        };
                        for (const char* sh : k_std_headers) {
                            push_scored(sh, sh, "C++ STL", "[lib]", Color(0.35f, 0.88f, 1.0f, 1.0f), query_low, 100);
                        }
                    }

                    if (!p_current_file_abs.empty()) {
                        std::error_code ec;
                        fs::path parent_dir = fs::path(p_current_file_abs).parent_path();
                        if (fs::is_directory(parent_dir, ec)) {
                            for (const auto& entry : fs::directory_iterator(parent_dir, ec)) {
                                if (!entry.is_regular_file(ec)) continue;
                                String ext = to_lower_ws(entry.path().extension().generic_string());
                                if (is_header_ext(ext)) {
                                    String fn = entry.path().filename().generic_string();
                                    push_scored(fn, fn, "local", "[inc]", EditorTheme::DETAIL_GREEN, query_low, 110);
                                }
                            }
                        }
                    }

                    for (const String& inc_path : include_paths) {
                        push_scored(inc_path, inc_path, "header", "[inc]", EditorTheme::DETAIL_YELLOW, query_low, 90);
                    }

                    sort_and_trim();
                    return result;
                }
            }
        }
    }

    // deteccion de comentarios y cadenas antes del cursor
    bool in_string = false;
    bool in_char   = false;
    size_t last_quote_open = String::npos;

    for (size_t i = 0; i < before.size(); ++i) {
        char c = before[i];
        if (!in_string && !in_char) {
            if (p_lang == CodeHighlighter::Language::Cpp && c == '/' && i + 1 < before.size() && before[i + 1] == '/') {
                return result;
            }
            if (p_lang != CodeHighlighter::Language::Cpp && (c == '#' || c == ';')) {
                return result;
            }
        }
        if (c == '\\' && (in_string || in_char)) { i++; continue; }
        if (c == '"' && !in_char) {
            in_string = !in_string;
            if (in_string) last_quote_open = i;
        }
        if (c == '\'' && !in_string) in_char = !in_char;
    }

    if (in_char) return result;

    // modo cadenas para rutas res:// y claves de senales o temas en classdb
    if (in_string && last_quote_open != String::npos) {
        String inside_str = before.substr(last_quote_open + 1);
        String inside_low = to_lower_ws(inside_str);

        if (inside_low.rfind("res://", 0) == 0 || (p_force && inside_str.empty())) {
            result.replace_from = last_quote_open + 1;
            result.replace_to   = col;
            for (const String& rp : res_paths) {
                String ext = to_lower_ws(fs::path(rp).extension().generic_string());
                push_scored(rp, rp, ext, "[res]", EditorTheme::DETAIL_GREEN, inside_low, 100);
            }
            if (!result.items.empty()) {
                sort_and_trim();
                return result;
            }
        }

        if (p_lang == CodeHighlighter::Language::Cpp) {
            String call_ctx = trim_ws(before.substr(0, last_quote_open));
            const ClassDB& cdb = ClassDB::get_singleton();

            auto ends_with_call = [&](const String& p_fn) -> bool {
                String pat = p_fn + "(";
                return call_ctx.size() >= pat.size() &&
                       call_ctx.compare(call_ctx.size() - pat.size(), pat.size(), pat) == 0;
            };

            if (ends_with_call("connect") || ends_with_call("emit_signal") || ends_with_call("has_signal")) {
                result.replace_from = last_quote_open + 1;
                result.replace_to   = col;

                String target_cls;
                size_t paren_p = call_ctx.rfind('(');
                if (paren_p != String::npos) {
                    String pre = trim_ws(call_ctx.substr(0, paren_p));
                    size_t arrow = pre.rfind("->");
                    size_t dot   = pre.rfind('.');
                    if (arrow != String::npos)    target_cls = infer_expression_type(p_edit, p_doc_symbols, pre.substr(0, arrow), caret_l);
                    else if (dot != String::npos) target_cls = infer_expression_type(p_edit, p_doc_symbols, pre.substr(0, dot), caret_l);
                    else                          target_cls = find_enclosing_class(p_edit, p_doc_symbols, caret_l);
                }

                std::vector<String> scan_cls = (!target_cls.empty() && cdb.class_exists(target_cls))
                    ? std::vector<String>{ target_cls } : cdb.get_registered_classes();

                for (const String& cn : scan_cls) {
                    for (const auto& [owner_cn, sigs] : cdb.get_signal_list(cn)) {
                        for (const auto& sig : sigs) {
                            push_scored(sig.name, sig.name, owner_cn, "[sig]", EditorTheme::DETAIL_YELLOW, inside_low, 110);
                        }
                    }
                }
                sort_and_trim();
                return result;
            }

            ThemeItemType theme_filter = ThemeItemType::Color;
            bool is_theme_query = false;
            if (ends_with_call("get_theme_color") || ends_with_call("add_theme_color_override") || ends_with_call("has_theme_color_override")) {
                theme_filter = ThemeItemType::Color; is_theme_query = true;
            } else if (ends_with_call("get_theme_stylebox") || ends_with_call("add_theme_stylebox_override")) {
                theme_filter = ThemeItemType::StyleBox; is_theme_query = true;
            } else if (ends_with_call("get_theme_font") || ends_with_call("add_theme_font_override")) {
                theme_filter = ThemeItemType::Font; is_theme_query = true;
            } else if (ends_with_call("get_theme_constant")) {
                theme_filter = ThemeItemType::Constant; is_theme_query = true;
            }

            if (is_theme_query) {
                result.replace_from = last_quote_open + 1;
                result.replace_to   = col;
                String enc = find_enclosing_class(p_edit, p_doc_symbols, caret_l);
                std::vector<String> scan_cls = (!enc.empty() && cdb.class_exists(enc))
                    ? std::vector<String>{ enc } : cdb.get_registered_classes();

                for (const String& cn : scan_cls) {
                    for (const auto& ti : cdb.get_theme_items_by_type(cn, theme_filter)) {
                        push_scored(ti.name, ti.name, ti.owner_class, "[thm]", EditorTheme::ACCENT_LIGHT, inside_low, 105);
                    }
                }
                sort_and_trim();
                return result;
            }
        }
        return result;
    }

    // rutas res:// sin comillas en archivos de escenas y configuracion
    if (p_lang == CodeHighlighter::Language::Puzzle) {
        size_t res_p = before.rfind("res://");
        if (res_p != String::npos) {
            result.replace_from = res_p;
            result.replace_to   = col;
            String q_low = to_lower_ws(before.substr(res_p));
            for (const String& rp : res_paths) {
                push_scored(rp, rp, "resource", "[res]", EditorTheme::DETAIL_GREEN, q_low, 100);
            }
            sort_and_trim();
            return result;
        }
    }

    // calcula prefijo de identificador bajo el cursor
    size_t word_start = col;
    while (word_start > 0 && is_ident_char_ws(before[word_start - 1])) word_start--;
    String prefix     = before.substr(word_start, col - word_start);
    String low_prefix = to_lower_ws(prefix);

    result.replace_from = word_start;
    result.replace_to   = col;

    // sugerencias para cmake
    if (p_lang == CodeHighlighter::Language::CMake) {
        if (!p_force && prefix.size() < 2) return result;
        static const char* k_cmake_cmds[] = {
            "cmake_minimum_required", "project", "add_executable", "add_library", "add_subdirectory",
            "target_include_directories", "target_link_libraries", "target_compile_definitions",
            "target_compile_options", "target_sources", "set", "option", "find_package", "file",
            "include", "if", "elseif", "else", "endif", "foreach", "endforeach", "message",
            "PUBLIC", "PRIVATE", "INTERFACE", "STATIC", "SHARED", "REQUIRED", "GLOB_RECURSE",
            "CMAKE_CXX_STANDARD", "CMAKE_CXX_STANDARD_REQUIRED", "CMAKE_CURRENT_SOURCE_DIR", "PROJECT_NAME"
        };
        for (const char* cmd : k_cmake_cmds) {
            push_scored(cmd, cmd, "CMake", "[cmk]", EditorTheme::ACCENT_LIGHT, low_prefix, 95);
        }
        sort_and_trim();
        return result;
    }

    // sugerencias para archivos puzzle
    if (p_lang == CodeHighlighter::Language::Puzzle) {
        if (!p_force && prefix.size() < 2) return result;
        const ClassDB& cdb = ClassDB::get_singleton();
        for (const String& cn : cdb.get_registered_classes()) {
            push_scored(cn, cn, "ClassDB", "[cls]", EditorTheme::DETAIL_YELLOW, low_prefix, 95);
            for (const auto& [_, props] : cdb.get_property_info_list(cn)) {
                for (const auto& pi : props) {
                    push_scored(pi.name, pi.name, cn, "[prp]", EditorTheme::DETAIL_GREEN, low_prefix, 85);
                }
            }
        }
        sort_and_trim();
        return result;
    }

    if (p_lang != CodeHighlighter::Language::Cpp) return result;

    // directivas de preprocesador
    if (!trimmed_before.empty() && trimmed_before[0] == '#' &&
        trimmed_before.find(' ') == String::npos && trimmed_before.find('\t') == String::npos) {
        static const char* k_preproc[] = {
            "include", "pragma once", "pragma", "define", "ifdef", "ifndef", "endif", "if", "else", "elif", "undef"
        };
        for (const char* pp : k_preproc) {
            push_scored(pp, pp, "preprocessor", "[#]", EditorTheme::DETAIL_YELLOW, low_prefix, 100);
        }
        sort_and_trim();
        return result;
    }

    // acceso de ambito con doble dos puntos
    if (word_start >= 2 && before[word_start - 2] == ':' && before[word_start - 1] == ':') {
        size_t sc_end = word_start - 2;
        size_t sc_start = sc_end;
        while (sc_start > 0 && is_ident_char_ws(before[sc_start - 1])) sc_start--;
        String scope_name = before.substr(sc_start, sc_end - sc_start);

        if (scope_name == "std") {
            static const char* k_std_syms[] = {
                "vector", "string", "string_view", "unordered_map", "unordered_set", "map", "set",
                "unique_ptr", "shared_ptr", "make_unique", "make_shared", "function", "optional",
                "pair", "tuple", "array", "move", "forward", "clamp", "min", "max", "sort",
                "find", "find_if", "remove_if", "floor", "ceil", "round", "abs", "sqrt", "pow",
                "sin", "cos", "atan2", "to_string", "stoi", "stof", "isspace", "isalnum", "isalpha",
                "tolower", "toupper", "filesystem", "istringstream", "ostringstream", "cout", "cerr"
            };
            for (const char* ss : k_std_syms) {
                push_scored(ss, ss, "std", "[std]", Color(0.35f, 0.88f, 1.0f, 1.0f), low_prefix, 105);
            }
        } else if (scope_name == "fs" || scope_name == "filesystem") {
            static const char* k_fs_syms[] = {
                "path", "exists", "is_directory", "is_regular_file", "directory_iterator",
                "recursive_directory_iterator", "create_directories", "remove", "relative",
                "weakly_canonical", "canonical", "file_size", "current_path"
            };
            for (const char* fs_s : k_fs_syms) {
                push_scored(fs_s, fs_s, "std::filesystem", "[fs]", Color(0.35f, 0.88f, 1.0f, 1.0f), low_prefix, 105);
            }
        } else {
            const ClassDB& cdb = ClassDB::get_singleton();
            if (cdb.class_exists(scope_name)) {
                push_scored("get_class_static()", "get_class_static()", scope_name, "[fn]", EditorTheme::ACCENT_LIGHT, low_prefix, 100);
                for (const String& en : cdb.get_enum_list(scope_name)) {
                    push_scored(en, en, scope_name + " enum", "[enm]", EditorTheme::DETAIL_YELLOW, low_prefix, 105);
                    for (const auto& ec : cdb.get_enum_constants(scope_name, en)) {
                        push_scored(ec.name, ec.name, en, "[val]", EditorTheme::DETAIL_GREEN, low_prefix, 102);
                    }
                }
            }
            for (const auto& ws_sym : symbols) {
                if (ws_sym.owner_class == scope_name) {
                    bool is_fn = (ws_sym.kind == CodeHighlighter::SymbolKind::Function);
                    push_scored(ws_sym.name, ws_sym.name, ws_sym.detail,
                                is_fn ? "[fn]" : "[sym]",
                                is_fn ? EditorTheme::ACCENT_LIGHT : EditorTheme::DETAIL_GREEN, low_prefix, 110);
                }
            }
        }
        sort_and_trim();
        return result;
    }

    // acceso a miembros con punto o flecha
    bool is_dot   = (word_start >= 1 && before[word_start - 1] == '.');
    bool is_arrow = (word_start >= 2 && before[word_start - 2] == '-' && before[word_start - 1] == '>');
    if (is_dot || is_arrow) {
        size_t op_pos = is_dot ? (word_start - 1) : (word_start - 2);
        size_t expr_end = op_pos;
        while (expr_end > 0 && std::isspace(static_cast<unsigned char>(before[expr_end - 1]))) expr_end--;

        size_t expr_start = expr_end;
        while (expr_start > 0) {
            char ch = before[expr_start - 1];
            if (is_ident_char_ws(ch) || ch == ':') {
                expr_start--;
            } else if (ch == ')') {
                int depth = 1;
                expr_start--;
                while (expr_start > 0 && depth > 0) {
                    expr_start--;
                    if (before[expr_start] == ')') depth++;
                    else if (before[expr_start] == '(') depth--;
                }
            } else {
                break;
            }
        }

        String recv_expr = trim_ws(before.substr(expr_start, expr_end - expr_start));
        String recv_type = infer_expression_type(p_edit, p_doc_symbols, recv_expr, caret_l);

        if (recv_type == "String") {
            static const char* k_str_m[] = {
                "size()", "empty()", "clear()", "substr(", "find(", "rfind(", "compare(",
                "c_str()", "data()", "push_back(", "pop_back()", "append(", "erase(", "insert(", "replace(", "back()", "front()"
            };
            for (const char* m : k_str_m) push_scored(m, m, "String", "[fn]", EditorTheme::ACCENT_LIGHT, low_prefix, 115);
        } else if (recv_type == "std::vector") {
            static const char* k_vec_m[] = {
                "size()", "empty()", "clear()", "push_back(", "emplace_back(", "pop_back()",
                "reserve(", "resize(", "begin()", "end()", "front()", "back()", "erase(", "insert(", "data()"
            };
            for (const char* m : k_vec_m) push_scored(m, m, "std::vector", "[fn]", EditorTheme::ACCENT_LIGHT, low_prefix, 115);
        } else if (recv_type == "std::unordered_map" || recv_type == "std::map") {
            static const char* k_map_m[] = {
                "find(", "count(", "insert(", "emplace(", "erase(", "clear()", "size()", "empty()", "begin()", "end()"
            };
            for (const char* m : k_map_m) push_scored(m, m, recv_type, "[fn]", EditorTheme::ACCENT_LIGHT, low_prefix, 115);
        } else if (recv_type == "fs::path") {
            static const char* k_path_m[] = {
                "generic_string()", "string()", "filename()", "stem()", "extension()",
                "parent_path()", "empty()", "lexically_normal()", "replace_extension("
            };
            for (const char* m : k_path_m) push_scored(m, m, "fs::path", "[fn]", EditorTheme::ACCENT_LIGHT, low_prefix, 115);
        } else if (!recv_type.empty()) {
            const ClassDB& cdb = ClassDB::get_singleton();

            if (cdb.class_exists(recv_type)) {
                for (const auto& [owner_cn, methods] : cdb.get_method_list(recv_type)) {
                    for (const auto& mi : methods) {
                        String ins = mi.arguments.empty() ? (mi.name + "()") : (mi.name + "(");
                        push_scored(mi.name + "()", ins, owner_cn, "[fn]", EditorTheme::ACCENT_LIGHT, low_prefix, 115);
                    }
                }
                for (const auto& [owner_cn, props] : cdb.get_property_info_list(recv_type)) {
                    for (const auto& pi : props) {
                        push_scored("set_" + pi.name + "(", "set_" + pi.name + "(", owner_cn, "[set]", EditorTheme::ACCENT_LIGHT, low_prefix, 105);
                        String gp = (pi.type == PropertyType::Bool) ? "is_" : "get_";
                        push_scored(gp + pi.name + "()", gp + pi.name + "()", owner_cn, "[get]", EditorTheme::ACCENT_LIGHT, low_prefix, 105);
                    }
                }
            }

            String cur_cls = recv_type;
            int depth_guard = 0;
            while (!cur_cls.empty() && depth_guard++ < 16) {
                int prio = 120 - depth_guard * 2;
                for (const auto& sym : p_doc_symbols) {
                    if (sym.owner_class == cur_cls) {
                        bool is_fn = (sym.kind == CodeHighlighter::SymbolKind::Function);
                        String ins = is_fn ? (sym.short_name + "(") : sym.short_name;
                        push_scored(sym.short_name, ins, cur_cls, is_fn ? "[fn]" : "[var]",
                                    is_fn ? EditorTheme::ACCENT_LIGHT : EditorTheme::DETAIL_GREEN, low_prefix, prio);
                    }
                }
                for (const auto& ws_sym : symbols) {
                    if (ws_sym.owner_class == cur_cls) {
                        bool is_fn = (ws_sym.kind == CodeHighlighter::SymbolKind::Function);
                        bool no_args = (ws_sym.detail.find("()") != String::npos);
                        String ins = is_fn ? (no_args ? (ws_sym.name + "()") : (ws_sym.name + "(")) : ws_sym.name;
                        push_scored(ws_sym.name, ins, cur_cls + " | " + ws_sym.detail,
                                    is_fn ? "[fn]" : "[var]",
                                    is_fn ? EditorTheme::ACCENT_LIGHT : EditorTheme::DETAIL_GREEN, low_prefix, prio);
                    }
                }
                cur_cls = _resolve_parent_class(cur_cls);
            }
        }

        sort_and_trim();
        return result;
    }

    // identificadores generales en codigo cpp
    if (!p_force && prefix.size() < 2) return result;

    // variables locales cercanas al cursor
    int scan_from = std::max(0, static_cast<int>(caret_l) - 60);
    for (int l = static_cast<int>(caret_l); l >= scan_from; --l) {
        String ln = trim_ws(p_edit->get_line(static_cast<size_t>(l)));
        if (ln.empty() || ln.rfind("//", 0) == 0 || ln[0] == '#') continue;
        size_t eq = ln.find('=');
        if (eq != String::npos && eq > 0) {
            String lhs = trim_ws(ln.substr(0, eq));
            size_t vs = lhs.size();
            while (vs > 0 && is_ident_char_ws(lhs[vs - 1])) vs--;
            if (vs > 0 && vs < lhs.size()) {
                String vname = lhs.substr(vs);
                String vtype = CodeHighlighter::strip_type_qualifiers(lhs.substr(0, vs));
                if (is_ident_start_ws(vname[0]) && !vtype.empty() && !CodeHighlighter::is_cpp_keyword(vname)) {
                    push_scored(vname, vname, vtype, "[loc]", EditorTheme::DETAIL_GREEN, low_prefix, 125);
                }
            }
        }
    }

    // simbolos del documento activo
    for (const auto& sym : p_doc_symbols) {
        String tag = "[fn]";
        Color col_t = EditorTheme::ACCENT_LIGHT;
        if (sym.kind == CodeHighlighter::SymbolKind::Variable)      { tag = "[var]"; col_t = EditorTheme::DETAIL_GREEN; }
        else if (sym.kind == CodeHighlighter::SymbolKind::Class ||
                 sym.kind == CodeHighlighter::SymbolKind::Struct)   { tag = "[cls]"; col_t = EditorTheme::DETAIL_YELLOW; }
        else if (sym.kind == CodeHighlighter::SymbolKind::Enum)     { tag = "[enm]"; col_t = EditorTheme::DETAIL_YELLOW; }
        else if (sym.kind == CodeHighlighter::SymbolKind::Macro)    { tag = "[mac]"; col_t = Color(1.0f, 0.45f, 0.20f, 1.0f); }

        push_scored(sym.short_name, sym.short_name, sym.detail.empty() ? sym.owner_class : sym.detail,
                    tag, col_t, low_prefix, 115);
    }

    // miembros heredados de la clase envolvente
    String enc_cls = find_enclosing_class(p_edit, p_doc_symbols, caret_l);
    if (!enc_cls.empty()) {
        String cur_c = enc_cls;
        int guard = 0;
        while (!cur_c.empty() && guard++ < 12) {
            for (const auto& ws_sym : symbols) {
                if (ws_sym.owner_class == cur_c) {
                    bool is_fn = (ws_sym.kind == CodeHighlighter::SymbolKind::Function);
                    push_scored(ws_sym.name, ws_sym.name, cur_c, is_fn ? "[fn]" : "[mbr]",
                                is_fn ? EditorTheme::ACCENT_LIGHT : EditorTheme::DETAIL_GREEN, low_prefix, 112);
                }
            }
            cur_c = _resolve_parent_class(cur_c);
        }
    }

    // clases, enums, macros y funciones libres indexadas en el workspace
    for (const auto& ws_sym : symbols) {
        if (!ws_sym.owner_class.empty() &&
            ws_sym.kind != CodeHighlighter::SymbolKind::Class &&
            ws_sym.kind != CodeHighlighter::SymbolKind::Struct &&
            ws_sym.kind != CodeHighlighter::SymbolKind::Enum) {
            continue;
        }
        String tag = "[fn]";
        Color col_t = EditorTheme::ACCENT_LIGHT;
        if (ws_sym.kind == CodeHighlighter::SymbolKind::Class ||
            ws_sym.kind == CodeHighlighter::SymbolKind::Struct)  { tag = "[cls]"; col_t = EditorTheme::DETAIL_YELLOW; }
        else if (ws_sym.kind == CodeHighlighter::SymbolKind::Enum)  { tag = "[enm]"; col_t = EditorTheme::DETAIL_YELLOW; }
        else if (ws_sym.kind == CodeHighlighter::SymbolKind::Macro) { tag = "[mac]"; col_t = Color(1.0f, 0.45f, 0.20f, 1.0f); }

        String fname = fs::path(ws_sym.abs_path).filename().generic_string();
        push_scored(ws_sym.name, ws_sym.name, fname, tag, col_t, low_prefix, 95);
    }

    // palabras clave estandar de cpp
    static const char* k_cpp_keywords[] = {
        "auto", "bool", "break", "case", "catch", "char", "class", "const", "constexpr",
        "continue", "default", "delete", "do", "double", "else", "enum", "explicit",
        "extern", "false", "final", "float", "for", "friend", "if", "inline", "int",
        "int32_t", "int64_t", "mutable", "namespace", "new", "noexcept", "nullptr",
        "operator", "override", "private", "protected", "public", "return", "short",
        "size_t", "sizeof", "static", "static_assert", "static_cast", "dynamic_cast",
        "struct", "switch", "template", "this", "throw", "true", "try", "typedef",
        "typename", "uint8_t", "uint16_t", "uint32_t", "uint64_t", "union", "unsigned",
        "using", "virtual", "void", "volatile", "while", "std"
    };
    for (const char* kw : k_cpp_keywords) {
        push_scored(kw, kw, "keyword", "[kw]", EditorTheme::TEXT_SECONDARY, low_prefix, 80);
    }

    sort_and_trim();
    return result;
}