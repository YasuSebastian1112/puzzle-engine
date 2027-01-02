// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "editor/code_highlighter.h"
#include <cstdint>
#include <unordered_map>
#include <vector>

/*item de sugerencia para el popup de autocompletado*/

struct CodeCompletionItem {
    String label;
    String insert_text;
    String detail;
    String kind_tag;
    Color kind_color = Color::white();
    int score = 0;
};

/*resultado de una consulta de autocompletado contextual*/

struct CodeCompletionResult {
    size_t replace_from = 0;
    size_t replace_to = 0;
    std::vector<CodeCompletionItem> items;
};

/*simbolo indexado a nivel de proyecto y motor*/

struct WorkspaceSymbol {
    String name;
    String owner_class;
    String detail;
    String abs_path;
    CodeHighlighter::SymbolKind kind = CodeHighlighter::SymbolKind::Function;
    size_t line = 0;
};

/*destino resuelto para ir a definicion*/

struct DefinitionLocation {
    String abs_path;
    size_t line = 0;
    size_t column = 0;
    bool valid = false;
};

/*indice de workspace, rutas, headers, herencia e inferencia ligera*/

class CodeWorkspaceIndex {
public:
    /*ciclo de vida e indexado*/
    void ensure_indexed(const String& p_hint_abs_path = "");
    void invalidate();
    void reindex_file(const String& p_abs_path, const String& p_content);

    /*consultas de archivos y rutas*/
    const String& get_project_dir() const                   { return indexed_project_dir; }
    const std::vector<String>& get_code_files() const       { return code_files; }
    const std::vector<String>& get_include_paths() const    { return include_paths; }
    const std::vector<String>& get_res_paths() const        { return res_paths; }

    String resolve_include_or_res_path(const String& p_raw_path, const String& p_current_file_abs) const;
    String find_header_source_pair(const String& p_current_file_abs) const;

    /*navegacion e inferencia de tipos*/
    String find_enclosing_class(
        const TextEdit* p_edit,
        const std::vector<CodeHighlighter::SymbolEntry>& p_doc_symbols,
        size_t p_line
    ) const;

    String infer_expression_type(
        const TextEdit* p_edit,
        const std::vector<CodeHighlighter::SymbolEntry>& p_doc_symbols,
        const String& p_expr,
        size_t p_caret_line
    ) const;

    DefinitionLocation resolve_definition(
        const TextEdit* p_edit,
        const String& p_current_file_abs,
        const std::vector<CodeHighlighter::SymbolEntry>& p_doc_symbols,
        size_t p_line,
        size_t p_col
    ) const;

    /*generacion de sugerencias de autocompletado*/
    CodeCompletionResult build_completions(
        const TextEdit* p_edit,
        CodeHighlighter::Language p_lang,
        const String& p_current_file_abs,
        const std::vector<CodeHighlighter::SymbolEntry>& p_doc_symbols,
        bool p_force
    ) const;

    /*utilidades de archivos*/
    static String normalize_path(const String& p_path);
    static bool is_header_ext(const String& p_ext_low);
    static bool is_source_ext(const String& p_ext_low);
    static bool is_text_openable(const String& p_ext_low, const String& p_filename_low);

private:
    /*estado interno del indice*/
    bool indexed = false;
    String indexed_project_dir;

    std::vector<String> include_roots;
    std::vector<String> code_files;
    std::vector<String> include_paths;
    std::vector<String> res_paths;
    std::vector<WorkspaceSymbol> symbols;
    std::unordered_map<String, String> class_parent_map;

    /*metodos internos*/
    void _add_include_root(const String& p_dir);
    void _scan_directory_tree(const String& p_root, bool p_is_project_root);
    bool _is_owner_compatible(const String& p_target_owner, const String& p_symbol_owner) const;
    String _resolve_parent_class(const String& p_class_name) const;
};