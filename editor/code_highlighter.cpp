// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/code_highlighter.h"
#include "editor/themes/cpp_theme.h"
#include "editor/themes/cmake_theme.h"
#include "editor/themes/puzzle_theme.h"
#include "core/class_db.h"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <unordered_set>

namespace fs = std::filesystem;

/*utilidades de analisis lexico*/

static String to_lower_str(const String& p_s) {
    String out = p_s;
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

static bool is_ident_start(char p_c) {
    unsigned char uc = static_cast<unsigned char>(p_c);
    return std::isalpha(uc) != 0 || p_c == '_';
}

static bool is_ident_char(char p_c) {
    unsigned char uc = static_cast<unsigned char>(p_c);
    return std::isalnum(uc) != 0 || p_c == '_';
}

static String trim_ch(const String& p_s) {
    size_t a = 0;
    while (a < p_s.size() && std::isspace(static_cast<unsigned char>(p_s[a]))) a++;
    size_t b = p_s.size();
    while (b > a && std::isspace(static_cast<unsigned char>(p_s[b - 1]))) b--;
    return p_s.substr(a, b - a);
}

/*utilidades compartidas de analisis*/

String CodeHighlighter::strip_type_qualifiers(String p_type) {
    p_type = trim_ch(p_type);
    const char* prefixes[] = {
        "const ", "static ", "mutable ", "volatile ", "virtual ",
        "inline ", "constexpr ", "class ", "struct "
    };

    bool stripped = true;
    while (stripped) {
        stripped = false;
        for (const char* pre : prefixes) {
            size_t len = std::char_traits<char>::length(pre);
            if (p_type.rfind(pre, 0) == 0) {
                p_type = trim_ch(p_type.substr(len));
                stripped = true;
            }
        }
    }

    // desenvuelve punteros inteligentes comunes para obtener el tipo subyacente
    auto unwrap_smart = [&](const String& p_wrapper) {
        if (p_type.rfind(p_wrapper, 0) == 0) {
            size_t lt = p_type.find('<');
            size_t gt = p_type.rfind('>');
            if (lt != String::npos && gt != String::npos && gt > lt + 1) {
                p_type = trim_ch(p_type.substr(lt + 1, gt - lt - 1));
            }
        }
    };
    unwrap_smart("Ref<");
    unwrap_smart("std::unique_ptr<");
    unwrap_smart("std::shared_ptr<");
    unwrap_smart("unique_ptr<");
    unwrap_smart("shared_ptr<");

    while (!p_type.empty() && (p_type.back() == '*' || p_type.back() == '&' ||
           std::isspace(static_cast<unsigned char>(p_type.back())))) {
        p_type.pop_back();
    }
    if (p_type.size() > 5 && p_type.substr(p_type.size() - 5) == "const") {
        p_type = trim_ch(p_type.substr(0, p_type.size() - 5));
    }

    // conserva tipos de biblioteca estandar frecuentes
    if (p_type.rfind("std::vector", 0) == 0)        return "std::vector";
    if (p_type.rfind("std::unordered_map", 0) == 0) return "std::unordered_map";
    if (p_type.rfind("std::map", 0) == 0)           return "std::map";
    if (p_type.rfind("std::string", 0) == 0)        return "String";
    if (p_type.rfind("fs::path", 0) == 0 || p_type.rfind("std::filesystem::path", 0) == 0) return "fs::path";

    size_t lt = p_type.find('<');
    if (lt != String::npos) p_type = trim_ch(p_type.substr(0, lt));

    size_t colons = p_type.rfind("::");
    if (colons != String::npos && p_type.rfind("std::", 0) != 0) {
        p_type = p_type.substr(colons + 2);
    }
    return trim_ch(p_type);
}

bool CodeHighlighter::is_cpp_keyword(const String& p_word) {
    static const std::unordered_set<String> k_set = {
        "if", "else", "for", "while", "do", "switch", "case", "default", "break", "continue",
        "return", "try", "catch", "throw", "new", "delete", "sizeof", "typedef", "using",
        "namespace", "public", "private", "protected", "virtual", "override", "final",
        "const", "constexpr", "static", "inline", "extern", "explicit", "friend", "operator",
        "class", "struct", "enum", "union", "template", "typename", "auto", "void",
        "bool", "char", "short", "int", "long", "float", "double", "size_t",
        "uint8_t", "uint16_t", "uint32_t", "uint64_t", "int8_t", "int16_t", "int32_t", "int64_t",
        "true", "false", "nullptr", "this"
    };
    return k_set.find(p_word) != k_set.end();
}

/*deteccion de lenguaje*/

CodeHighlighter::Language CodeHighlighter::detect_language(const String& p_path) {
    fs::path p(p_path);
    String filename = to_lower_str(p.filename().generic_string());
    String ext      = to_lower_str(p.extension().generic_string());

    if (filename == "cmakelists.txt" || ext == ".cmake") return Language::CMake;
    if (ext == ".cpp" || ext == ".c" || ext == ".cc" || ext == ".cxx" ||
        ext == ".h"   || ext == ".hpp" || ext == ".hh" || ext == ".inl") return Language::Cpp;
    if (ext == ".pzl" || ext == ".pzs") return Language::Puzzle;

    return Language::PlainText;
}

std::vector<TextEdit::HighlightSpan> CodeHighlighter::highlight_line(Language p_lang, const String& p_line) {
    if (p_line.empty()) return {};

    switch (p_lang) {
        case Language::Cpp:    return _highlight_cpp(p_line);
        case Language::CMake:  return _highlight_cmake(p_line);
        case Language::Puzzle: return _highlight_puzzle(p_line);
        case Language::PlainText:
        default:               return {};
    }
}

/*resaltado cpp y headers*/

std::vector<TextEdit::HighlightSpan> CodeHighlighter::_highlight_cpp(const String& p_line) {
    static const std::unordered_set<String> k_keywords = {
        "class", "struct", "enum", "union", "namespace", "using", "typedef", "template", "typename",
        "public", "private", "protected", "virtual", "override", "final", "const", "constexpr",
        "consteval", "constinit", "static", "inline", "extern", "explicit", "mutable", "friend",
        "operator", "new", "delete", "nullptr", "true", "false", "this", "auto", "void",
        "sizeof", "alignof", "decltype", "noexcept", "static_assert", "static_cast",
        "dynamic_cast", "reinterpret_cast", "const_cast", "concept", "requires"
    };
    static const std::unordered_set<String> k_control = {
        "if", "else", "for", "while", "do", "switch", "case", "default", "break", "continue",
        "return", "try", "catch", "throw", "goto", "co_await", "co_return", "co_yield"
    };
    static const std::unordered_set<String> k_types = {
        "bool", "char", "wchar_t", "char8_t", "char16_t", "char32_t", "short", "int", "long",
        "float", "double", "unsigned", "signed", "size_t", "ptrdiff_t", "intptr_t", "uintptr_t",
        "uint8_t", "uint16_t", "uint32_t", "uint64_t", "int8_t", "int16_t", "int32_t", "int64_t",
        "String", "Vector2", "Vector3", "Rect2", "Size2i", "Point2i", "Color", "Variant", "Ref",
        "string", "vector", "unordered_map", "unordered_set", "map", "set", "pair", "tuple",
        "optional", "function", "unique_ptr", "shared_ptr", "weak_ptr", "path", "error_code"
    };

    std::vector<TextEdit::HighlightSpan> spans;
    spans.reserve(20);

    const size_t n = p_line.size();
    size_t first_non_ws = 0;
    while (first_non_ws < n && std::isspace(static_cast<unsigned char>(p_line[first_non_ws]))) first_non_ws++;

    // directivas de preprocesador
    if (first_non_ws < n && p_line[first_non_ws] == '#') {
        size_t cur = first_non_ws + 1;
        while (cur < n && std::isspace(static_cast<unsigned char>(p_line[cur]))) cur++;
        size_t dir_start = cur;
        while (cur < n && is_ident_char(p_line[cur])) cur++;

        String directive = p_line.substr(dir_start, cur - dir_start);
        spans.push_back({ first_non_ws, cur - first_non_ws, CppTheme::PREPROCESSOR });

        while (cur < n && std::isspace(static_cast<unsigned char>(p_line[cur]))) cur++;

        if (directive == "include" && cur < n && (p_line[cur] == '<' || p_line[cur] == '"')) {
            char close_ch = (p_line[cur] == '<') ? '>' : '"';
            size_t end_inc = p_line.find(close_ch, cur + 1);
            size_t inc_len = (end_inc == String::npos) ? (n - cur) : (end_inc + 1 - cur);
            spans.push_back({ cur, inc_len, CppTheme::STRING });
            cur += inc_len;
        } else if ((directive == "define" || directive == "ifdef" || directive == "ifndef" || directive == "undef") &&
                   cur < n && is_ident_start(p_line[cur])) {
            size_t m_start = cur;
            while (cur < n && is_ident_char(p_line[cur])) cur++;
            spans.push_back({ m_start, cur - m_start, CppTheme::MACRO });
        }

        // resalta comentarios, numeros y cadenas restantes en la directiva
        while (cur < n) {
            if (p_line[cur] == '/' && cur + 1 < n && p_line[cur + 1] == '/') {
                spans.push_back({ cur, n - cur, CppTheme::COMMENT });
                break;
            }
            if (std::isdigit(static_cast<unsigned char>(p_line[cur]))) {
                size_t s = cur++;
                while (cur < n && (std::isalnum(static_cast<unsigned char>(p_line[cur])) || p_line[cur] == '.')) cur++;
                spans.push_back({ s, cur - s, CppTheme::NUMBER });
                continue;
            }
            if (p_line[cur] == '"' || p_line[cur] == '\'') {
                char q = p_line[cur];
                size_t s = cur++;
                while (cur < n) {
                    if (p_line[cur] == '\\' && cur + 1 < n) { cur += 2; continue; }
                    if (p_line[cur] == q) { cur++; break; }
                    cur++;
                }
                spans.push_back({ s, cur - s, CppTheme::STRING });
                continue;
            }
            cur++;
        }
        return spans;
    }

    const ClassDB& cdb = ClassDB::get_singleton();
    size_t i = 0;
    bool after_member_access = false;

    while (i < n) {
        char c = p_line[i];

        if (std::isspace(static_cast<unsigned char>(c))) {
            i++;
            continue;
        }

        // comentario de linea
        if (c == '/' && i + 1 < n && p_line[i + 1] == '/') {
            spans.push_back({ i, n - i, CppTheme::COMMENT });
            break;
        }

        // comentario de bloque en una linea
        if (c == '/' && i + 1 < n && p_line[i + 1] == '*') {
            size_t end = p_line.find("*/", i + 2);
            size_t len = (end == String::npos) ? (n - i) : (end + 2 - i);
            spans.push_back({ i, len, CppTheme::COMMENT });
            i += len;
            continue;
        }

        // cadenas de texto y caracteres
        if (c == '"' || c == '\'') {
            char quote = c;
            size_t start = i++;
            while (i < n) {
                if (p_line[i] == '\\' && i + 1 < n) { i += 2; continue; }
                if (p_line[i] == quote) { i++; break; }
                i++;
            }
            spans.push_back({ start, i - start, CppTheme::STRING });
            after_member_access = false;
            continue;
        }

        // literales numericos
        if (std::isdigit(static_cast<unsigned char>(c))) {
            size_t start = i++;
            while (i < n && (std::isalnum(static_cast<unsigned char>(p_line[i])) || p_line[i] == '.' || p_line[i] == '\'')) i++;
            spans.push_back({ start, i - start, CppTheme::NUMBER });
            after_member_access = false;
            continue;
        }

        // operadores de acceso a miembro
        if (c == '.') {
            spans.push_back({ i, 1, CppTheme::OPERATOR });
            after_member_access = true;
            i++;
            continue;
        }
        if (c == '-' && i + 1 < n && p_line[i + 1] == '>') {
            spans.push_back({ i, 2, CppTheme::OPERATOR });
            after_member_access = true;
            i += 2;
            continue;
        }

        // identificadores, palabras clave, tipos y llamadas
        if (is_ident_start(c)) {
            size_t start = i++;
            while (i < n && is_ident_char(p_line[i])) i++;
            String word = p_line.substr(start, i - start);

            size_t look = i;
            while (look < n && std::isspace(static_cast<unsigned char>(p_line[look]))) look++;

            bool is_call = (look < n && p_line[look] == '(');
            bool is_ns   = (look + 1 < n && p_line[look] == ':' && p_line[look + 1] == ':');

            bool all_upper = word.size() >= 2;
            if (all_upper) {
                for (char wc : word) {
                    if (std::isalpha(static_cast<unsigned char>(wc)) && !std::isupper(static_cast<unsigned char>(wc))) {
                        all_upper = false;
                        break;
                    }
                }
            }

            Color col = CppTheme::VARIABLE;
            if (k_control.count(word))                              col = CppTheme::CONTROL_FLOW;
            else if (k_keywords.count(word))                        col = CppTheme::KEYWORD;
            else if (k_types.count(word) || cdb.class_exists(word)) col = CppTheme::TYPE;
            else if (is_ns)                                         col = CppTheme::NAMESPACE;
            else if (all_upper)                                     col = CppTheme::MACRO;
            else if (is_call)                                       col = CppTheme::FUNCTION;
            else if (after_member_access)                           col = CppTheme::MEMBER;
            else if (word.size() > 1 && std::isupper(static_cast<unsigned char>(word[0]))) {
                col = CppTheme::TYPE;
            }

            spans.push_back({ start, i - start, col });
            after_member_access = false;
            continue;
        }

        after_member_access = false;

        if (c == '(' || c == ')' || c == '{' || c == '}' || c == '[' || c == ']' || c == ';' || c == ',') {
            spans.push_back({ i, 1, CppTheme::PUNCTUATION });
            i++;
            continue;
        }

        spans.push_back({ i, 1, CppTheme::OPERATOR });
        i++;
    }

    return spans;
}

/*resaltado cmake*/

std::vector<TextEdit::HighlightSpan> CodeHighlighter::_highlight_cmake(const String& p_line) {
    static const std::unordered_set<String> k_control = {
        "if", "elseif", "else", "endif", "foreach", "endforeach", "while", "endwhile",
        "function", "endfunction", "macro", "endmacro", "return", "break", "continue"
    };
    static const std::unordered_set<String> k_keywords = {
        "PUBLIC", "PRIVATE", "INTERFACE", "STATIC", "SHARED", "MODULE", "OBJECT", "REQUIRED",
        "VERSION", "LANGUAGES", "GLOB", "GLOB_RECURSE", "CONFIG", "CACHE", "FORCE",
        "PROPERTIES", "DESTINATION", "TARGETS", "FILES", "DIRECTORY", "APPEND", "PARENT_SCOPE"
    };
    static const std::unordered_set<String> k_operators = {
        "AND", "OR", "NOT", "EQUAL", "LESS", "GREATER", "STREQUAL", "MATCHES", "EXISTS",
        "IS_DIRECTORY", "DEFINED", "TARGET", "IN_LIST"
    };

    std::vector<TextEdit::HighlightSpan> spans;
    spans.reserve(14);

    const size_t n = p_line.size();
    size_t i = 0;

    while (i < n) {
        char c = p_line[i];

        if (c == '#') {
            spans.push_back({ i, n - i, CMakeTheme::COMMENT });
            break;
        }
        if (c == '"') {
            size_t start = i++;
            while (i < n && p_line[i] != '"') {
                if (p_line[i] == '\\' && i + 1 < n) i++;
                i++;
            }
            if (i < n) i++;
            spans.push_back({ start, i - start, CMakeTheme::STRING });
            continue;
        }
        if (c == '$' && i + 1 < n && (p_line[i + 1] == '{' || p_line[i + 1] == '<')) {
            char close = (p_line[i + 1] == '{') ? '}' : '>';
            Color col  = (close == '}') ? CMakeTheme::VARIABLE : CMakeTheme::GENERATOR_EXPR;
            size_t start = i;
            size_t end = p_line.find(close, i + 2);
            size_t len = (end == String::npos) ? (n - i) : (end + 1 - i);
            spans.push_back({ start, len, col });
            i += len;
            continue;
        }
        if (is_ident_start(c)) {
            size_t start = i++;
            while (i < n && is_ident_char(p_line[i])) i++;
            String word  = p_line.substr(start, i - start);
            String lower = to_lower_str(word);

            size_t look = i;
            while (look < n && std::isspace(static_cast<unsigned char>(p_line[look]))) look++;

            Color col = CMakeTheme::TEXT_DEFAULT;
            if (k_control.count(lower))              col = CMakeTheme::CONTROL_FLOW;
            else if (k_operators.count(word))        col = CMakeTheme::OPERATOR;
            else if (k_keywords.count(word))         col = CMakeTheme::KEYWORD;
            else if (look < n && p_line[look] == '(') col = CMakeTheme::COMMAND;

            spans.push_back({ start, i - start, col });
            continue;
        }
        if (std::isdigit(static_cast<unsigned char>(c))) {
            size_t start = i++;
            while (i < n && (std::isdigit(static_cast<unsigned char>(p_line[i])) || p_line[i] == '.')) i++;
            spans.push_back({ start, i - start, CMakeTheme::NUMBER });
            continue;
        }
        if (c == '(' || c == ')' || c == ';') {
            spans.push_back({ i, 1, CMakeTheme::PUNCTUATION });
            i++;
            continue;
        }
        i++;
    }

    return spans;
}

/*resaltado puzzle*/

std::vector<TextEdit::HighlightSpan> CodeHighlighter::_highlight_puzzle(const String& p_line) {
    std::vector<TextEdit::HighlightSpan> spans;
    spans.reserve(4);

    const size_t n = p_line.size();
    size_t i = 0;

    while (i < n && std::isspace(static_cast<unsigned char>(p_line[i]))) i++;
    if (i >= n) return spans;

    if (p_line[i] == '#' || p_line[i] == ';') {
        spans.push_back({ i, n - i, PuzzleTheme::COMMENT });
        return spans;
    }

    if (p_line[i] == '[') {
        size_t close = p_line.find(']', i);
        size_t len = (close == String::npos) ? (n - i) : (close + 1 - i);
        spans.push_back({ i, len, PuzzleTheme::SECTION });
        return spans;
    }

    size_t eq = p_line.find('=', i);
    if (eq != String::npos) {
        spans.push_back({ i, eq - i, PuzzleTheme::PROPERTY });
        spans.push_back({ eq, 1, PuzzleTheme::OPERATOR });

        size_t v = eq + 1;
        while (v < n && std::isspace(static_cast<unsigned char>(p_line[v]))) v++;

        size_t v_end = n;
        while (v_end > v && std::isspace(static_cast<unsigned char>(p_line[v_end - 1]))) v_end--;

        if (v < v_end) {
            String val = p_line.substr(v, v_end - v);
            Color col = PuzzleTheme::TEXT_DEFAULT;
            if (val.find("res://") != String::npos) col = PuzzleTheme::RESOURCE_PATH;
            else if (val == "true" || val == "false") col = PuzzleTheme::BOOLEAN;
            else if (val[0] == '"') col = PuzzleTheme::STRING;
            else if (std::isdigit(static_cast<unsigned char>(val[0])) || val[0] == '-') col = PuzzleTheme::NUMBER;
            spans.push_back({ v, v_end - v, col });
        }
    }

    return spans;
}

/*extraccion unificada de simbolos*/

std::vector<CodeHighlighter::SymbolEntry> CodeHighlighter::extract_symbols(
    Language p_lang,
    const String& p_full_text,
    bool p_include_variables
) {
    std::vector<SymbolEntry> symbols;
    if (p_lang == Language::PlainText || p_full_text.empty()) return symbols;

    static const std::unordered_set<String> k_cpp_skip = {
        "if", "else", "for", "while", "switch", "catch", "return", "sizeof",
        "alignof", "decltype", "static_assert", "CLASS_TYPE"
    };

    std::unordered_set<String> seen;
    size_t pos = 0;
    size_t line_idx = 0;
    const size_t total_len = p_full_text.size();

    String active_class;
    int brace_depth = 0;
    int class_brace_depth = -1;
    bool in_block_comment = false;

    while (pos <= total_len) {
        size_t nl = p_full_text.find('\n', pos);
        size_t end_pos = (nl == String::npos) ? total_len : nl;
        if (end_pos > pos && p_full_text[end_pos - 1] == '\r') {
            end_pos--;
        }

        String raw_line = p_full_text.substr(pos, end_pos - pos);

        // limpia comentarios de bloque y de linea antes de analizar
        String clean_line;
        clean_line.reserve(raw_line.size());
        for (size_t k = 0; k < raw_line.size(); ++k) {
            if (in_block_comment) {
                if (raw_line[k] == '*' && k + 1 < raw_line.size() && raw_line[k + 1] == '/') {
                    in_block_comment = false;
                    k++;
                }
                continue;
            }
            if (raw_line[k] == '/' && k + 1 < raw_line.size() && raw_line[k + 1] == '*') {
                in_block_comment = true;
                k++;
                continue;
            }
            if (raw_line[k] == '/' && k + 1 < raw_line.size() && raw_line[k + 1] == '/') {
                break;
            }
            clean_line.push_back(raw_line[k]);
        }

        String trimmed = trim_ch(clean_line);

        if (!trimmed.empty()) {
            if (p_lang == Language::Cpp) {
                // macros define
                if (trimmed[0] == '#') {
                    String after_hash = trim_ch(trimmed.substr(1));
                    if (after_hash.rfind("define ", 0) == 0 || after_hash.rfind("define\t", 0) == 0) {
                        size_t ms = 6;
                        while (ms < after_hash.size() && std::isspace(static_cast<unsigned char>(after_hash[ms]))) ms++;
                        size_t me = ms;
                        while (me < after_hash.size() && is_ident_char(after_hash[me])) me++;
                        if (me > ms) {
                            String mname = after_hash.substr(ms, me - ms);
                            if (mname.size() > 1 && mname.back() != '_' && seen.insert("M:" + mname).second) {
                                symbols.push_back({ mname, mname, "", "macro", SymbolKind::Macro, line_idx });
                            }
                        }
                    }
                }
                // clases, structs y enums
                else if ((trimmed.rfind("class ", 0) == 0 || trimmed.rfind("struct ", 0) == 0 || trimmed.rfind("enum ", 0) == 0) &&
                         trimmed.back() != ';') {
                    bool is_enum   = trimmed.rfind("enum ", 0) == 0;
                    bool is_struct = trimmed.rfind("struct ", 0) == 0;
                    size_t cs = trimmed.find(' ') + 1;
                    while (cs < trimmed.size() && std::isspace(static_cast<unsigned char>(trimmed[cs]))) cs++;
                    if (is_enum && trimmed.compare(cs, 6, "class ") == 0) {
                        cs += 6;
                        while (cs < trimmed.size() && std::isspace(static_cast<unsigned char>(trimmed[cs]))) cs++;
                    }
                    size_t ce = cs;
                    while (ce < trimmed.size() && is_ident_char(trimmed[ce])) ce++;

                    if (ce > cs && (trimmed.find('{') != String::npos || trimmed.find(':') != String::npos || is_enum)) {
                        String cname = trimmed.substr(cs, ce - cs);
                        SymbolKind kind = is_enum ? SymbolKind::Enum : (is_struct ? SymbolKind::Struct : SymbolKind::Class);

                        // extrae clase padre si hereda
                        String parent;
                        size_t colon = trimmed.find(':', ce);
                        if (!is_enum && colon != String::npos && (colon + 1 >= trimmed.size() || trimmed[colon + 1] != ':')) {
                            String inh = trim_ch(trimmed.substr(colon + 1));
                            size_t brace_p = inh.find('{');
                            if (brace_p != String::npos) inh = trim_ch(inh.substr(0, brace_p));
                            for (const char* acc : { "public ", "protected ", "private ", "virtual " }) {
                                size_t alen = std::char_traits<char>::length(acc);
                                if (inh.rfind(acc, 0) == 0) inh = trim_ch(inh.substr(alen));
                            }
                            size_t pe = 0;
                            while (pe < inh.size() && (is_ident_char(inh[pe]) || inh[pe] == ':')) pe++;
                            parent = strip_type_qualifiers(inh.substr(0, pe));
                        }

                        String owner = is_enum ? active_class : "";
                        String key = (is_enum ? "E:" : "C:") + owner + "::" + cname;
                        if (seen.insert(key).second) {
                            symbols.push_back({ cname, cname, owner, parent, kind, line_idx });
                        }
                        if (!is_enum) {
                            active_class = cname;
                            class_brace_depth = brace_depth;
                        }
                    }
                } else {
                    // funciones y metodos
                    size_t paren = trimmed.find('(');
                    if (paren != String::npos && paren > 0 && trimmed.find('=') > paren &&
                        (trimmed.find('{') != String::npos || trimmed.find(';') != String::npos || trimmed.back() == ')')) {
                        size_t ne = paren;
                        while (ne > 0 && std::isspace(static_cast<unsigned char>(trimmed[ne - 1]))) ne--;
                        size_t ns = ne;
                        while (ns > 0 && (is_ident_char(trimmed[ns - 1]) || trimmed[ns - 1] == ':' || trimmed[ns - 1] == '~')) ns--;

                        if (ne > ns) {
                            String full_fn  = trimmed.substr(ns, ne - ns);
                            String ret_part = trim_ch(trimmed.substr(0, ns));
                            size_t sep      = full_fn.rfind("::");
                            String short_fn = (sep != String::npos) ? full_fn.substr(sep + 2) : full_fn;
                            String owner    = (sep != String::npos) ? full_fn.substr(0, sep) : active_class;

                            bool is_ctor_dtor = (!short_fn.empty() && short_fn[0] == '~') ||
                                                (!owner.empty() && short_fn == owner);
                            if (!short_fn.empty() && k_cpp_skip.find(short_fn) == k_cpp_skip.end() &&
                                !is_cpp_keyword(short_fn) && (!ret_part.empty() || is_ctor_dtor)) {
                                size_t close_p = trimmed.find(')', paren);
                                String sig = (close_p != String::npos)
                                    ? trimmed.substr(paren, close_p - paren + 1)
                                    : "()";
                                String ret_clean = strip_type_qualifiers(ret_part);
                                String detail = ret_clean.empty() ? sig : (ret_clean + " " + sig);

                                String key = "F:" + owner + "::" + short_fn + sig;
                                if (seen.insert(key).second) {
                                    symbols.push_back({ full_fn, short_fn, owner, detail, SymbolKind::Function, line_idx });
                                }
                            }
                        }
                    }
                    // variables miembro y globales simples
                    else if (p_include_variables && paren == String::npos && trimmed.find(';') != String::npos &&
                             (class_brace_depth < 0 || brace_depth == class_brace_depth + 1)) {
                        size_t cut = trimmed.find('=');
                        if (cut == String::npos) cut = trimmed.find(';');
                        String left = trim_ch(trimmed.substr(0, cut));
                        size_t end_v = left.size();
                        while (end_v > 0 && is_ident_char(left[end_v - 1])) end_v--;
                        String vname = left.substr(end_v);
                        String vtype = strip_type_qualifiers(left.substr(0, end_v));

                        if (!vname.empty() && is_ident_start(vname[0]) && !vtype.empty() &&
                            !is_cpp_keyword(vname) && seen.insert("V:" + active_class + "::" + vname).second) {
                            symbols.push_back({ vname, vname, active_class, vtype, SymbolKind::Variable, line_idx });
                        }
                    }
                }
            } else if (p_lang == Language::CMake) {
                String low = to_lower_str(trimmed);
                if (low.rfind("function(", 0) == 0 || low.rfind("macro(", 0) == 0 ||
                    low.rfind("project(", 0) == 0 || low.rfind("add_executable(", 0) == 0 ||
                    low.rfind("add_library(", 0) == 0) {
                    symbols.push_back({ trimmed, trimmed, "", "", SymbolKind::Section, line_idx });
                }
            } else if (p_lang == Language::Puzzle) {
                if (trimmed[0] == '[') {
                    symbols.push_back({ trimmed, trimmed, "", "", SymbolKind::Section, line_idx });
                }
            }
        }

        // actualiza profundidad de llaves para cerrar el ambito de la clase activa
        if (p_lang == Language::Cpp) {
            for (char ch : clean_line) {
                if (ch == '{') {
                    brace_depth++;
                } else if (ch == '}') {
                    brace_depth = std::max(0, brace_depth - 1);
                    if (class_brace_depth >= 0 && brace_depth <= class_brace_depth) {
                        active_class.clear();
                        class_brace_depth = -1;
                    }
                }
            }
        }

        if (nl == String::npos) break;
        pos = nl + 1;
        line_idx++;
    }

    return symbols;
}