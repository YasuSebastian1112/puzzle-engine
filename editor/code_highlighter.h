// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/text_edit.h"
#include <cstdint>
#include <vector>

class CodeHighlighter {
public:
    /*tipos y enums*/

    // lenguajes soportados por el resaltador y extractor del editor
    enum class Language : uint8_t {
        PlainText,
        Cpp,
        CMake,
        Puzzle
    };

    enum class SymbolKind : uint8_t {
        Class,
        Struct,
        Enum,
        Function,
        Variable,
        Macro,
        Section
    };

    // simbolo unificado para outline, indexador de workspace y autocompletado
    struct SymbolEntry {
        String name;
        String short_name;
        String owner_class;
        String detail;
        SymbolKind kind = SymbolKind::Function;
        size_t line = 0;
    };

    /*deteccion y analisis*/
    static Language detect_language(const String& p_path);
    static std::vector<TextEdit::HighlightSpan> highlight_line(Language p_lang, const String& p_line);
    static std::vector<SymbolEntry> extract_symbols(Language p_lang, const String& p_full_text, bool p_include_variables = true);

    /*utilidades compartidas de analisis*/
    static String strip_type_qualifiers(String p_type);
    static bool is_cpp_keyword(const String& p_word);

private:
    static std::vector<TextEdit::HighlightSpan> _highlight_cpp(const String& p_line);
    static std::vector<TextEdit::HighlightSpan> _highlight_cmake(const String& p_line);
    static std::vector<TextEdit::HighlightSpan> _highlight_puzzle(const String& p_line);
};