// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/text_edit.h"
#include <vector>

class CodeHighlighter {
public:
    /*tipos y enums*/

    // Lenguajes soportados actualmente por el resaltador del editor
    enum class Language {
        PlainText,
        Cpp,
        CMake,
        Puzzle
    };

    // Simbolo navegable (funcion, metodo o seccion) para el panel izquierdo de ScriptEditorDock
    struct SymbolEntry {
        String name;
        size_t line = 0;
    };

    /*deteccion y analisis*/
    static Language detect_language(const String& p_path);
    static std::vector<TextEdit::HighlightSpan> highlight_line(Language p_lang, const String& p_line);
    static std::vector<SymbolEntry> extract_symbols(Language p_lang, const String& p_full_text);

private:
    static std::vector<TextEdit::HighlightSpan> _highlight_cpp(const String& p_line);
    static std::vector<TextEdit::HighlightSpan> _highlight_cmake(const String& p_line);
    static std::vector<TextEdit::HighlightSpan> _highlight_puzzle(const String& p_line);
};