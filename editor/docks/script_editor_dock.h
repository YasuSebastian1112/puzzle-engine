// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "editor/docks/editor_dock.h"
#include "editor/code_highlighter.h"
#include "editor/code_workspace_index.h"
#include "editor/editor_commands.h"
#include <vector>

class HBoxContainer;
class VBoxContainer;
class HSplitContainer;
class VSplitContainer;
class ScrollContainer;
class LineEdit;
class TextEdit;
class Button;
class Label;
class CodeCompletionPopup;

class ScriptEditorDock : public EditorDock {
    CLASS_TYPE(ScriptEditorDock, EditorDock);

public:
    /*ciclo de vida*/
    ScriptEditorDock(const String& p_title = "Script");
    virtual ~ScriptEditorDock() override = default;

    virtual void _process(float p_delta) override;

    /*gestion de archivos, navegacion y busqueda*/
    bool open_file(const String& p_res_or_abs_path);
    bool open_file_at_line(const String& p_res_or_abs_path, size_t p_line, size_t p_col = 0);
    bool save_current();
    void save_all();
    void close_current();

    void switch_header_source();
    bool go_to_definition_at(size_t p_line, size_t p_col);
    void refresh_workspace_index();

    void find_next(bool p_reverse = false);
    void replace_current();
    void replace_all();
    void begin_rename_symbol();

private:
    /*estado de documento abierto*/
    struct OpenScript {
        String display_name;
        String res_path;
        String abs_path;
        String content;
        CodeHighlighter::Language language = CodeHighlighter::Language::PlainText;
        bool dirty = false;
        size_t caret_line = 0;
        size_t caret_col = 0;
    };

    /*nodos de interfaz*/
    HBoxContainer* toolbar_hbox = nullptr;
    Button* btn_save = nullptr;
    Button* btn_find = nullptr;
    Button* btn_rename_sym = nullptr;
    Button* btn_goto_def = nullptr;
    Button* btn_switch_pair = nullptr;
    Button* btn_close = nullptr;
    Button* btn_zoom_out = nullptr;
    Button* btn_zoom_in = nullptr;
    Label* lbl_active_file = nullptr;
    Label* lbl_caret_pos = nullptr;

    HSplitContainer* main_hsplit = nullptr;
    VSplitContainer* left_vsplit = nullptr;

    // panel izquierdo superior para lista de scripts abiertos
    VBoxContainer* scripts_vbox = nullptr;
    LineEdit* filter_scripts_edit = nullptr;
    ScrollContainer* scripts_scroll = nullptr;
    VBoxContainer* scripts_list_vbox = nullptr;

    // panel izquierdo inferior para outline de simbolos del archivo activo
    VBoxContainer* methods_vbox = nullptr;
    LineEdit* filter_methods_edit = nullptr;
    ScrollContainer* methods_scroll = nullptr;
    VBoxContainer* methods_list_vbox = nullptr;

    // panel derecho para barras auxiliares y editor de codigo
    VBoxContainer* editor_vbox = nullptr;

    HBoxContainer* find_hbox = nullptr;
    LineEdit* find_edit = nullptr;
    Button* btn_find_case = nullptr;
    Button* btn_find_word = nullptr;
    Label* lbl_find_count = nullptr;
    Button* btn_find_prev = nullptr;
    Button* btn_find_next = nullptr;
    Button* btn_find_close = nullptr;

    HBoxContainer* replace_hbox = nullptr;
    LineEdit* replace_edit = nullptr;
    Button* btn_replace_one = nullptr;
    Button* btn_replace_all = nullptr;

    HBoxContainer* rename_hbox = nullptr;
    Label* lbl_rename_from = nullptr;
    LineEdit* rename_edit = nullptr;
    Button* btn_rename_project = nullptr;
    Button* btn_rename_apply = nullptr;
    Button* btn_rename_cancel = nullptr;

    HBoxContainer* goto_hbox = nullptr;
    Label* lbl_goto_line = nullptr;
    LineEdit* goto_edit = nullptr;
    Button* btn_goto_go = nullptr;
    Button* btn_goto_close = nullptr;

    TextEdit* code_edit = nullptr;
    CodeCompletionPopup* completion_popup = nullptr;

    /*estado interno*/
    std::vector<OpenScript> open_scripts;
    std::vector<CodeHighlighter::SymbolEntry> doc_symbols;
    CodeWorkspaceIndex workspace_index;
    EditorCommands commands;

    int active_index = -1;
    int active_outline_symbol = -1;
    bool syncing_text = false;

    bool find_bar_visible = false;
    bool replace_bar_visible = false;
    bool rename_bar_visible = false;
    bool goto_bar_visible = false;

    bool find_case_sensitive = false;
    bool find_whole_word = false;
    bool rename_across_project = true;
    String rename_source_symbol;

    size_t last_completion_line = 0;
    size_t completion_replace_from = 0;
    size_t completion_replace_to   = 0;

    bool symbols_dirty = false;
    float symbols_refresh_timer = 0.0f;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);

    /*metodos internos*/
    void _build_ui();
    void _register_commands();
    void _update_responsive_layout();
    void _update_toolbar_state();
    void _update_caret_label();
    void _select_script(int p_index);
    void _sync_active_buffer();
    void _rebuild_scripts_list();
    void _rebuild_methods_list();

    void _toggle_find_bar(bool p_show, bool p_with_replace = false);
    void _update_find_match_count();
    void _toggle_rename_bar(bool p_show);
    void _apply_rename_symbol();
    void _toggle_goto_bar(bool p_show);
    void _apply_goto_line();

    void _update_completion_popup(bool p_force = false);
    void _hide_completion_popup();
    void _accept_completion(const String& p_insert_text);
};