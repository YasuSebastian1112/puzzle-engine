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
#include <filesystem>
#include <unordered_set>
#include <cctype>

namespace fs = std::filesystem;

/*utilidades de analisis lexico*/

static String to_lower_str(const String& p_s) {
    String out = p_s;
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

static bool is_ident_start(char c) {
    unsigned char uc = static_cast<unsigned char>(c);
    return std::isalpha(uc) != 0 || c == '_';
}

static bool is_ident_char(char c) {
    unsigned char uc = static_cast<unsigned char>(c);
    return std::isalnum(uc) != 0 || c == '_';
}

/*deteccion de lenguaje*/

CodeHighlighter::Language CodeHighlighter::detect_language(const String& p_path) {
    fs::path p(p_path);
    String filename = to_lower_str(p.filename().generic_string());
    String ext      = to_lower_str(p.extension().generic_string());

    if (filename == "cmakelists.txt" || ext == ".cmake") return Language::CMake;
    if (ext == ".cpp" || ext == ".c" || ext == ".cc" || ext == ".cxx" ||
        ext == ".h"   || ext == ".hpp" || ext == ".hh")  return Language::Cpp;
    if (ext == ".pzl" || ext == ".pzs")                  return Language::Puzzle;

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

/*resaltado c / cpp / headers*/

std::vector<TextEdit::HighlightSpan> CodeHighlighter::_highlight_cpp(const String& p_line) {
    static const std::unordered_set<String> k_keywords = {
        "class", "struct", "enum", "union", "namespace", "using", "typedef", "template", "typename",
        "public", "private", "protected", "virtual", "override", "final", "const", "constexpr",
        "static", "inline", "extern", "explicit", "mutable", "friend", "operator", "new", "delete",
        "nullptr", "true", "false", "this", "auto", "void", "sizeof", "noexcept"
    };
    static const std::unordered_set<String> k_control = {
        "if", "else", "for", "while", "do", "switch", "case", "default", "break", "continue",
        "return", "try", "catch", "throw", "goto"
    };
    static const std::unordered_set<String> k_types = {
        "bool", "char", "short", "int", "long", "float", "double", "unsigned", "signed",
        "size_t", "uint8_t", "uint16_t", "uint32_t", "uint64_t", "int8_t", "int16_t", "int32_t", "int64_t",
        "String", "Vector2", "Rect2", "Size2i", "Point2i", "Color", "Variant", "Node", "Node2D",
        "Interface", "Container", "Button", "Label", "LineEdit", "TextEdit", "Ref", "Camera2D", "Object"
    };

    std::vector<TextEdit::HighlightSpan> spans;
    spans.reserve(16);

    const size_t n = p_line.size();
    size_t i = 0;

    // Directivas de preprocesador (#include, #pragma, #define...)
    size_t first_non_ws = 0;
    while (first_non_ws < n && std::isspace(static_cast<unsigned char>(p_line[first_non_ws]))) first_non_ws++;
    if (first_non_ws < n && p_line[first_non_ws] == '#') {
        spans.push_back({ first_non_ws, n - first_non_ws, CppTheme::PREPROCESSOR });
        return spans;
    }

    while (i < n) {
        char c = p_line[i];

        // Comentario de linea //
        if (c == '/' && i + 1 < n && p_line[i + 1] == '/') {
            spans.push_back({ i, n - i, CppTheme::COMMENT });
            break;
        }

        // Comentario de bloque /* ... */ dentro de la linea
        if (c == '/' && i + 1 < n && p_line[i + 1] == '*') {
            size_t end = p_line.find("*/", i + 2);
            size_t len = (end == String::npos) ? (n - i) : (end + 2 - i);
            spans.push_back({ i, len, CppTheme::COMMENT });
            i += len;
            continue;
        }

        // Cadenas de texto y literales de caracter
        if (c == '"' || c == '\'') {
            char quote = c;
            size_t start = i++;
            while (i < n) {
                if (p_line[i] == '\\' && i + 1 < n) { i += 2; continue; }
                if (p_line[i] == quote) { i++; break; }
                i++;
            }
            spans.push_back({ start, i - start, CppTheme::STRING });
            continue;
        }

        // Literales numericos (enteros, flotantes y hexadecimales)
        if (std::isdigit(static_cast<unsigned char>(c))) {
            size_t start = i++;
            while (i < n && (std::isalnum(static_cast<unsigned char>(p_line[i])) || p_line[i] == '.')) i++;
            spans.push_back({ start, i - start, CppTheme::NUMBER });
            continue;
        }

        // Identificadores: palabras clave, tipos, namespaces, funciones y macros
        if (is_ident_start(c)) {
            size_t start = i++;
            while (i < n && is_ident_char(p_line[i])) i++;
            String word = p_line.substr(start, i - start);

            Color col = CppTheme::VARIABLE;
            if (k_control.count(word))       col = CppTheme::CONTROL_FLOW;
            else if (k_keywords.count(word)) col = CppTheme::KEYWORD;
            else if (k_types.count(word))    col = CppTheme::TYPE;
            else if (i + 1 < n && p_line[i] == ':' && p_line[i + 1] == ':') col = CppTheme::NAMESPACE;
            else if (i < n && p_line[i] == '(') col = CppTheme::FUNCTION;
            else if (word.size() > 2 && std::isupper(static_cast<unsigned char>(word[0])) &&
                     std::isupper(static_cast<unsigned char>(word[1]))) col = CppTheme::MACRO;

            spans.push_back({ start, i - start, col });
            continue;
        }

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
        "PUBLIC", "PRIVATE", "INTERFACE", "STATIC", "SHARED", "REQUIRED", "VERSION",
        "GLOB", "GLOB_RECURSE", "CONFIG", "CACHE", "FORCE", "PROPERTIES", "DESTINATION"
    };

    std::vector<TextEdit::HighlightSpan> spans;
    spans.reserve(12);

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
        // Variables ${VAR} y expresiones generadoras $<...>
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

            Color col = CMakeTheme::TEXT_DEFAULT;
            if (k_control.count(lower))         col = CMakeTheme::CONTROL_FLOW;
            else if (k_keywords.count(word))    col = CMakeTheme::KEYWORD;
            else if (i < n && p_line[i] == '(') col = CMakeTheme::COMMAND;

            spans.push_back({ start, i - start, col });
            continue;
        }
        if (std::isdigit(static_cast<unsigned char>(c))) {
            size_t start = i++;
            while (i < n && (std::isdigit(static_cast<unsigned char>(p_line[i])) || p_line[i] == '.')) i++;
            spans.push_back({ start, i - start, CMakeTheme::NUMBER });
            continue;
        }
        i++;
    }

    return spans;
}

/*resaltado puzzle (.pzl / .pzs)*/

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

    // Formato clave = valor
    size_t eq = p_line.find('=', i);
    if (eq != String::npos) {
        spans.push_back({ i, eq - i, PuzzleTheme::PROPERTY });
        spans.push_back({ eq, 1, PuzzleTheme::OPERATOR });

        size_t v = eq + 1;
        while (v < n && std::isspace(static_cast<unsigned char>(p_line[v]))) v++;

        // Recorta espacios finales para detectar booleanos y tipos con precision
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

/*extraccion de simbolos (funciones / secciones)*/

std::vector<CodeHighlighter::SymbolEntry> CodeHighlighter::extract_symbols(Language p_lang, const String& p_full_text) {
    std::vector<SymbolEntry> symbols;
    if (p_lang == Language::PlainText || p_full_text.empty()) return symbols;

    // Recorre linea por linea sin duplicar el contenido completo en un istringstream
    size_t pos = 0;
    size_t line_idx = 0;
    const size_t total_len = p_full_text.size();

    while (pos <= total_len) {
        size_t nl = p_full_text.find('\n', pos);
        size_t end_pos = (nl == String::npos) ? total_len : nl;
        if (end_pos > pos && p_full_text[end_pos - 1] == '\r') {
            end_pos--;
        }

        size_t s = pos;
        while (s < end_pos && std::isspace(static_cast<unsigned char>(p_full_text[s]))) s++;

        if (s < end_pos) {
            String trimmed = p_full_text.substr(s, end_pos - s);

            if (p_lang == Language::Cpp) {
                // Detecta definiciones o declaraciones de funciones/metodos excluyendo flujo de control
                size_t paren = trimmed.find('(');
                if (paren != String::npos && paren > 0 &&
                    trimmed.rfind("//", 0) != 0 && trimmed.rfind("#", 0) != 0 &&
                    trimmed.rfind("if", 0) != 0 && trimmed.rfind("else", 0) != 0 &&
                    trimmed.rfind("for", 0) != 0 && trimmed.rfind("while", 0) != 0 &&
                    trimmed.rfind("switch", 0) != 0 && trimmed.rfind("catch", 0) != 0 &&
                    trimmed.rfind("return", 0) != 0) {

                    size_t name_end = paren;
                    while (name_end > 0 && std::isspace(static_cast<unsigned char>(trimmed[name_end - 1]))) name_end--;
                    size_t name_start = name_end;
                    while (name_start > 0 && (is_ident_char(trimmed[name_start - 1]) ||
                                              trimmed[name_start - 1] == ':' ||
                                              trimmed[name_start - 1] == '~')) {
                        name_start--;
                    }
                    if (name_end > name_start && (trimmed.find('{') != String::npos || trimmed.find(';') != String::npos)) {
                        symbols.push_back({ trimmed.substr(name_start, name_end - name_start), line_idx });
                    }
                }
            } else if (p_lang == Language::CMake) {
                String low = to_lower_str(trimmed);
                if (low.rfind("function(", 0) == 0 || low.rfind("macro(", 0) == 0 || low.rfind("project(", 0) == 0) {
                    symbols.push_back({ trimmed, line_idx });
                }
            } else if (p_lang == Language::Puzzle) {
                if (trimmed[0] == '[') {
                    symbols.push_back({ trimmed, line_idx });
                }
            }
        }

        if (nl == String::npos) break;
        pos = nl + 1;
        line_idx++;
    }

    return symbols;
}