// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "editor/docks/editor_dock.h"
#include "editor/code_highlighter.h"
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

class ScriptEditorDock : public EditorDock {
    CLASS_TYPE(ScriptEditorDock, EditorDock);

public:
    /*ciclo de vida*/
    ScriptEditorDock(const String& p_title = "Script");
    virtual ~ScriptEditorDock() override = default;

    virtual void _process(float p_delta) override;

    /*gestion de archivos*/
    bool open_file(const String& p_res_or_abs_path);
    bool save_current();
    void close_current();
    void find_next(bool p_reverse = false);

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
    Button* btn_close = nullptr;
    Button* btn_zoom_out = nullptr;
    Button* btn_zoom_in = nullptr;
    Label* lbl_active_file = nullptr;

    HSplitContainer* main_hsplit = nullptr;
    VSplitContainer* left_vsplit = nullptr;

    // Panel izquierdo superior: lista de scripts abiertos
    VBoxContainer* scripts_vbox = nullptr;
    LineEdit* filter_scripts_edit = nullptr;
    ScrollContainer* scripts_scroll = nullptr;
    VBoxContainer* scripts_list_vbox = nullptr;

    // Panel izquierdo inferior: metodos / simbolos del script activo
    VBoxContainer* methods_vbox = nullptr;
    LineEdit* filter_methods_edit = nullptr;
    ScrollContainer* methods_scroll = nullptr;
    VBoxContainer* methods_list_vbox = nullptr;

    // Panel derecho: barra de busqueda + TextEdit
    VBoxContainer* editor_vbox = nullptr;
    HBoxContainer* find_hbox = nullptr;
    LineEdit* find_edit = nullptr;
    Button* btn_find_prev = nullptr;
    Button* btn_find_next = nullptr;
    Button* btn_find_close = nullptr;
    TextEdit* code_edit = nullptr;

    /*estado interno*/
    std::vector<OpenScript> open_scripts;
    std::vector<CodeHighlighter::SymbolEntry> current_symbols;
    int active_index = -1;
    bool syncing_text = false;
    bool find_bar_visible = false;

    // Debounce para evitar re-escanear simbolos en cada pulsacion de tecla
    bool symbols_dirty = false;
    float symbols_refresh_timer = 0.0f;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);

    EditorCommands commands;

    /*metodos internos*/
    void _build_ui();
    void _register_commands();
    void _update_responsive_layout();
    void _update_toolbar_state();
    void _select_script(int p_index);
    void _sync_active_buffer();
    void _rebuild_scripts_list();
    void _rebuild_methods_list();
    void _toggle_find_bar(bool p_show);
};