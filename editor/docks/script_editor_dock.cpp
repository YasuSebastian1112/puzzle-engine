// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/docks/script_editor_dock.h"
#include "editor/editor_theme.h"
#include "core/project_settings.h"
#include "core/class_db.h"
#include "classes/file_access.h"
#include "classes/interface/box_container.h"
#include "classes/interface/split_container.h"
#include "classes/interface/scroll_container.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/text_edit.h"
#include "classes/interface/button.h"
#include "classes/interface/label.h"
#include "classes/resources/font_resource.h"
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <cmath>

namespace fs = std::filesystem;

static String to_lower_se(const String& p_s) {
    String out = p_s;
    for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

/*ciclo de vida*/

ScriptEditorDock::ScriptEditorDock(const String& p_title)
    : EditorDock(p_title, "") {
    clear_placeholder();
    _build_ui();
    _register_commands();
}

void ScriptEditorDock::_build_ui() {
    if (!content_vbox) return;

    /*barra superior de acciones*/

    toolbar_hbox = new HBoxContainer("SEToolbarHBox");
    toolbar_hbox->set_separation(6.0f);
    content_vbox->add_child(toolbar_hbox);

    btn_save = new Button("SEBtnSave");
    btn_save->set_text("Guardar");
    btn_save->set_custom_minimum_size(Vector2(76.0f, 26.0f));
    _apply_flat_btn(btn_save, false);
    toolbar_hbox->add_child(btn_save);

    btn_find = new Button("SEBtnFind");
    btn_find->set_text("Buscar");
    btn_find->set_custom_minimum_size(Vector2(68.0f, 26.0f));
    _apply_flat_btn(btn_find, false);
    toolbar_hbox->add_child(btn_find);

    btn_close = new Button("SEBtnClose");
    btn_close->set_text("Cerrar");
    btn_close->set_custom_minimum_size(Vector2(66.0f, 26.0f));
    _apply_flat_btn(btn_close, false);
    toolbar_hbox->add_child(btn_close);

    lbl_active_file = new Label("SELblActiveFile");
    lbl_active_file->set_text("Sin archivo abierto");
    lbl_active_file->set_font(FontResource::get_default_font(13));
    lbl_active_file->set_font_color(EditorTheme::TEXT_SECONDARY);
    lbl_active_file->set_horizontal_alignment(Label::ALIGN_CENTER);
    lbl_active_file->set_vertical_alignment(Label::VALIGN_CENTER);
    toolbar_hbox->add_child(lbl_active_file);

    btn_zoom_out = new Button("SEBtnZoomOut");
    btn_zoom_out->set_text("A-");
    btn_zoom_out->set_custom_minimum_size(Vector2(32.0f, 26.0f));
    _apply_flat_btn(btn_zoom_out, false);
    toolbar_hbox->add_child(btn_zoom_out);

    btn_zoom_in = new Button("SEBtnZoomIn");
    btn_zoom_in->set_text("A+");
    btn_zoom_in->set_custom_minimum_size(Vector2(32.0f, 26.0f));
    _apply_flat_btn(btn_zoom_in, false);
    toolbar_hbox->add_child(btn_zoom_in);

    /*divisor principal: barra lateral izquierda | editor de codigo*/

    main_hsplit = new HSplitContainer("SEMainHSplit");
    main_hsplit->set_split_offset(200.0f);
    main_hsplit->set_dragger_thickness(8.0f);
    content_vbox->add_child(main_hsplit);

    left_vsplit = new VSplitContainer("SELeftVSplit");
    left_vsplit->set_split_offset(220.0f);
    left_vsplit->set_dragger_thickness(8.0f);
    left_vsplit->set_custom_minimum_size(Vector2(140.0f, 120.0f));
    main_hsplit->add_child(left_vsplit);

    // Panel de scripts abiertos
    scripts_vbox = new VBoxContainer("SEScriptsVBox");
    scripts_vbox->set_separation(4.0f);
    left_vsplit->add_child(scripts_vbox);

    filter_scripts_edit = new LineEdit("SEFilterScripts");
    filter_scripts_edit->set_placeholder_text("Filtrar Scripts...");
    filter_scripts_edit->set_style_normal(EditorTheme::input_normal());
    filter_scripts_edit->set_style_focus(EditorTheme::input_focus());
    filter_scripts_edit->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    scripts_vbox->add_child(filter_scripts_edit);

    scripts_scroll = new ScrollContainer("SEScriptsScroll");
    scripts_scroll->set_horizontal_scroll_mode(ScrollContainer::ScrollMode::Disabled);
    scripts_vbox->add_child(scripts_scroll);

    scripts_list_vbox = new VBoxContainer("SEScriptsListVBox");
    scripts_list_vbox->set_separation(2.0f);
    scripts_scroll->add_child(scripts_list_vbox);

    // Panel de metodos y secciones del archivo activo
    methods_vbox = new VBoxContainer("SEMethodsVBox");
    methods_vbox->set_separation(4.0f);
    left_vsplit->add_child(methods_vbox);

    filter_methods_edit = new LineEdit("SEFilterMethods");
    filter_methods_edit->set_placeholder_text("Filtrar Metodos...");
    filter_methods_edit->set_style_normal(EditorTheme::input_normal());
    filter_methods_edit->set_style_focus(EditorTheme::input_focus());
    filter_methods_edit->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    methods_vbox->add_child(filter_methods_edit);

    methods_scroll = new ScrollContainer("SEMethodsScroll");
    methods_scroll->set_horizontal_scroll_mode(ScrollContainer::ScrollMode::Disabled);
    methods_vbox->add_child(methods_scroll);

    methods_list_vbox = new VBoxContainer("SEMethodsListVBox");
    methods_list_vbox->set_separation(2.0f);
    methods_scroll->add_child(methods_list_vbox);

    /*zona derecha: buscador desplegable + TextEdit*/

    editor_vbox = new VBoxContainer("SEEditorVBox");
    editor_vbox->set_separation(4.0f);
    main_hsplit->add_child(editor_vbox);

    find_hbox = new HBoxContainer("SEFindHBox");
    find_hbox->set_separation(4.0f);
    find_hbox->set_visible(false);
    editor_vbox->add_child(find_hbox);

    find_edit = new LineEdit("SEFindEdit");
    find_edit->set_placeholder_text("Buscar en el archivo...");
    find_edit->set_style_normal(EditorTheme::input_normal());
    find_edit->set_style_focus(EditorTheme::input_focus());
    find_edit->set_custom_minimum_size(Vector2(180.0f, 26.0f));
    find_hbox->add_child(find_edit);

    btn_find_prev = new Button("SEBtnFindPrev");
    btn_find_prev->set_text("Anterior");
    btn_find_prev->set_custom_minimum_size(Vector2(74.0f, 26.0f));
    _apply_flat_btn(btn_find_prev, false);
    find_hbox->add_child(btn_find_prev);

    btn_find_next = new Button("SEBtnFindNext");
    btn_find_next->set_text("Siguiente");
    btn_find_next->set_custom_minimum_size(Vector2(80.0f, 26.0f));
    _apply_flat_btn(btn_find_next, false);
    find_hbox->add_child(btn_find_next);

    btn_find_close = new Button("SEBtnFindClose");
    btn_find_close->set_text("X");
    btn_find_close->set_custom_minimum_size(Vector2(26.0f, 26.0f));
    _apply_flat_btn(btn_find_close, false);
    find_hbox->add_child(btn_find_close);

    code_edit = new TextEdit("SECodeEdit");
    code_edit->set_draw_line_numbers(true);
    code_edit->set_highlight_current_line(true);
    code_edit->set_zoom_enabled(true);
    code_edit->set_placeholder_text("Abre un archivo (.cpp, .h, CMakeLists.txt, .pzs, .pzl) desde el Sistema de Archivos...");
    editor_vbox->add_child(code_edit);

    /*eventos*/

    btn_save->set_on_pressed([this]()     { save_current(); });
    btn_find->set_on_pressed([this]()     { _toggle_find_bar(!find_bar_visible); });
    btn_close->set_on_pressed([this]()    { close_current(); });
    btn_zoom_out->set_on_pressed([this]() { if (code_edit) code_edit->zoom_out(); });
    btn_zoom_in->set_on_pressed([this]()  { if (code_edit) code_edit->zoom_in(); });

    btn_find_prev->set_on_pressed([this]()  { find_next(true); });
    btn_find_next->set_on_pressed([this]()  { find_next(false); });
    btn_find_close->set_on_pressed([this]() { _toggle_find_bar(false); });
    find_edit->connect("text_submitted", [this](const std::vector<Variant>&) { find_next(false); });

    filter_scripts_edit->connect("text_changed", [this](const std::vector<Variant>&) { _rebuild_scripts_list(); });
    filter_methods_edit->connect("text_changed", [this](const std::vector<Variant>&) { _rebuild_methods_list(); });

    code_edit->connect("text_changed", [this](const std::vector<Variant>&) {
        if (syncing_text || active_index < 0 || active_index >= static_cast<int>(open_scripts.size())) return;
        OpenScript& doc = open_scripts[static_cast<size_t>(active_index)];
        doc.content = code_edit->get_text();
        if (!doc.dirty) {
            doc.dirty = true;
            lbl_active_file->set_text(doc.display_name + " *");
            _rebuild_scripts_list();
        }
        current_symbols = CodeHighlighter::extract_symbols(doc.language, doc.content);
        _rebuild_methods_list();
    });
}

void ScriptEditorDock::_register_commands() {
    commands.register_command("save_script",  Key::S, true, false, false, [this]() { save_current(); });
    commands.register_command("find_in_file", Key::F, true, false, false, [this]() { _toggle_find_bar(true); });
    commands.register_command("close_script", Key::W, true, false, false, [this]() { close_current(); });
}

/*gestion de archivos*/

String ScriptEditorDock::_resolve_abs_path(const String& p_path) {
    if (p_path.rfind("res://", 0) == 0) {
        String rel = p_path.substr(6);
        return (fs::path(ProjectSettings::get().get_project_dir()) / rel).generic_string();
    }
    return p_path;
}

bool ScriptEditorDock::open_file(const String& p_res_or_abs_path) {
    if (p_res_or_abs_path.empty()) return false;

    String abs_path = _resolve_abs_path(p_res_or_abs_path);
    if (!FileAccess::file_exists(abs_path)) return false;

    // Si el archivo ya esta abierto, simplemente cambia a su pestana
    for (size_t i = 0; i < open_scripts.size(); ++i) {
        if (open_scripts[i].abs_path == abs_path) {
            _select_script(static_cast<int>(i));
            return true;
        }
    }

    OpenScript doc;
    doc.abs_path     = abs_path;
    doc.res_path     = p_res_or_abs_path;
    doc.display_name = fs::path(abs_path).filename().generic_string();
    doc.content      = FileAccess::get_file_as_string(abs_path);
    doc.language     = CodeHighlighter::detect_language(abs_path);
    doc.dirty        = false;

    open_scripts.push_back(std::move(doc));
    _select_script(static_cast<int>(open_scripts.size()) - 1);
    return true;
}

void ScriptEditorDock::_sync_active_buffer() {
    if (active_index >= 0 && active_index < static_cast<int>(open_scripts.size()) && code_edit) {
        OpenScript& prev = open_scripts[static_cast<size_t>(active_index)];
        prev.content    = code_edit->get_text();
        prev.caret_line = code_edit->get_caret_line();
        prev.caret_col  = code_edit->get_caret_column();
    }
}

void ScriptEditorDock::_select_script(int p_index) {
    _sync_active_buffer();

    if (p_index < 0 || p_index >= static_cast<int>(open_scripts.size())) {
        active_index = -1;
        current_symbols.clear();
        syncing_text = true;
        code_edit->clear_syntax_highlighter();
        code_edit->set_text("");
        syncing_text = false;
        lbl_active_file->set_text("Sin archivo abierto");
        _rebuild_scripts_list();
        _rebuild_methods_list();
        return;
    }

    active_index = p_index;
    const OpenScript& doc = open_scripts[static_cast<size_t>(active_index)];
    CodeHighlighter::Language lang = doc.language;

    syncing_text = true;
    code_edit->set_syntax_highlighter([lang](size_t, const String& p_line) {
        return CodeHighlighter::highlight_line(lang, p_line);
    });
    code_edit->set_text(doc.content);
    code_edit->set_caret_line(doc.caret_line);
    code_edit->set_caret_column(doc.caret_col);
    syncing_text = false;

    lbl_active_file->set_text(doc.dirty ? (doc.display_name + " *") : doc.display_name);
    current_symbols = CodeHighlighter::extract_symbols(doc.language, doc.content);
    _rebuild_scripts_list();
    _rebuild_methods_list();
}

bool ScriptEditorDock::save_current() {
    if (active_index < 0 || active_index >= static_cast<int>(open_scripts.size())) return false;
    _sync_active_buffer();

    OpenScript& doc = open_scripts[static_cast<size_t>(active_index)];
    if (!FileAccess::store_string_atomic(doc.abs_path, doc.content)) return false;

    doc.dirty = false;
    lbl_active_file->set_text(doc.display_name);
    _rebuild_scripts_list();
    return true;
}

void ScriptEditorDock::close_current() {
    if (active_index < 0 || active_index >= static_cast<int>(open_scripts.size())) return;
    open_scripts.erase(open_scripts.begin() + active_index);
    int next = open_scripts.empty() ? -1 : std::min(active_index, static_cast<int>(open_scripts.size()) - 1);
    active_index = -1;
    _select_script(next);
}

void ScriptEditorDock::find_next(bool p_reverse) {
    if (!code_edit || !find_edit) return;
    String needle = to_lower_se(find_edit->get_text());
    if (needle.empty()) return;

    size_t total = code_edit->get_line_count();
    if (total == 0) return;

    size_t start_line = code_edit->get_caret_line();
    for (size_t step = 1; step <= total; ++step) {
        size_t idx = p_reverse
            ? (start_line + total - (step % total)) % total
            : (start_line + step) % total;

        String line_low = to_lower_se(code_edit->get_line(idx));
        size_t pos = line_low.find(needle);
        if (pos != String::npos) {
            code_edit->set_caret_line(idx);
            code_edit->set_caret_column(pos);
            code_edit->grab_focus();
            return;
        }
    }
}

void ScriptEditorDock::_toggle_find_bar(bool p_show) {
    find_bar_visible = p_show;
    if (find_hbox) find_hbox->set_visible(find_bar_visible);
    if (find_bar_visible && find_edit) find_edit->grab_focus();
    last_layout_size = Vector2(-1.0f, -1.0f);
    _update_responsive_layout();
}

/*listas laterales*/

void ScriptEditorDock::_clear_box(VBoxContainer* p_box) {
    if (!p_box) return;
    while (p_box->get_child_count() > 0) {
        Node* c = p_box->get_child(p_box->get_child_count() - 1);
        p_box->remove_child(c);
        delete c;
    }
}

void ScriptEditorDock::_rebuild_scripts_list() {
    _clear_box(scripts_list_vbox);
    if (!scripts_list_vbox || !scripts_scroll) return;

    String q = filter_scripts_edit ? to_lower_se(filter_scripts_edit->get_text()) : "";
    float row_w = std::floor(std::max(80.0f, scripts_scroll->get_size().x - 14.0f));

    for (size_t i = 0; i < open_scripts.size(); ++i) {
        const auto& doc = open_scripts[i];
        if (!q.empty() && to_lower_se(doc.display_name).find(q) == String::npos) continue;

        Button* btn = new Button("SEScriptItem_" + std::to_string(i));
        btn->set_font(FontResource::get_default_font(12));
        btn->set_text(doc.dirty ? (doc.display_name + " *") : doc.display_name);
        btn->set_custom_minimum_size(Vector2(0.0f, 24.0f));
        btn->set_size(Vector2(row_w, 24.0f));
        _apply_flat_btn(btn, static_cast<int>(i) == active_index);

        int idx = static_cast<int>(i);
        btn->set_on_pressed([this, idx]() { _select_script(idx); });
        scripts_list_vbox->add_child(btn);
    }
    scripts_list_vbox->queue_sort();
}

void ScriptEditorDock::_rebuild_methods_list() {
    _clear_box(methods_list_vbox);
    if (!methods_list_vbox || !methods_scroll) return;

    String q = filter_methods_edit ? to_lower_se(filter_methods_edit->get_text()) : "";
    float row_w = std::floor(std::max(80.0f, methods_scroll->get_size().x - 14.0f));

    for (size_t i = 0; i < current_symbols.size(); ++i) {
        const auto& sym = current_symbols[i];
        if (!q.empty() && to_lower_se(sym.name).find(q) == String::npos) continue;

        Button* btn = new Button("SEMethodItem_" + std::to_string(i));
        btn->set_font(FontResource::get_default_font(12));
        btn->set_text(sym.name);
        btn->set_custom_minimum_size(Vector2(0.0f, 22.0f));
        btn->set_size(Vector2(row_w, 22.0f));
        _apply_flat_btn(btn, false);

        size_t target_line = sym.line;
        btn->set_on_pressed([this, target_line]() {
            if (code_edit) {
                code_edit->set_caret_line(target_line);
                code_edit->grab_focus();
            }
        });
        methods_list_vbox->add_child(btn);
    }
    methods_list_vbox->queue_sort();
}

/*layout adaptable y procesamiento*/

void ScriptEditorDock::_update_responsive_layout() {
    if (!toolbar_hbox || !main_hsplit || !code_edit) return;

    Vector2 sz = get_size();
    if (sz.x <= 1.0f || sz.y <= 1.0f || sz == last_layout_size) return;
    last_layout_size = sz;

    constexpr float PAD = 20.0f;
    constexpr float BAR_H = 26.0f;

    float inner_w = std::floor(std::max(240.0f, sz.x - PAD));
    float inner_h = std::floor(std::max(140.0f, sz.y - PAD));
    float body_h  = std::floor(std::max(100.0f, inner_h - BAR_H - 6.0f));

    toolbar_hbox->set_custom_minimum_size(Vector2(0.0f, BAR_H));
    toolbar_hbox->set_size(Vector2(inner_w, BAR_H));

    float fixed_bar = 76.0f + 68.0f + 66.0f + 32.0f + 32.0f + (6.0f * 5.0f);
    float title_w = std::floor(std::max(60.0f, inner_w - fixed_bar));
    lbl_active_file->set_custom_minimum_size(Vector2(0.0f, BAR_H));
    lbl_active_file->set_size(Vector2(title_w, BAR_H));

    main_hsplit->set_custom_minimum_size(Vector2(0.0f, body_h));
    main_hsplit->set_size(Vector2(inner_w, body_h));

    // Ajusta scrolls laterales y el TextEdit derecho
    float left_w  = std::floor(std::max(120.0f, left_vsplit->get_size().x));
    float top_h   = std::floor(std::max(60.0f, scripts_vbox->get_size().y - 30.0f));
    float bot_h   = std::floor(std::max(60.0f, methods_vbox->get_size().y - 30.0f));

    filter_scripts_edit->set_size(Vector2(left_w, 26.0f));
    scripts_scroll->set_custom_minimum_size(Vector2(0.0f, top_h));
    scripts_scroll->set_size(Vector2(left_w, top_h));

    filter_methods_edit->set_size(Vector2(left_w, 26.0f));
    methods_scroll->set_custom_minimum_size(Vector2(0.0f, bot_h));
    methods_scroll->set_size(Vector2(left_w, bot_h));

    float right_w = std::floor(std::max(140.0f, editor_vbox->get_size().x));
    float find_h  = find_bar_visible ? 30.0f : 0.0f;
    float edit_h  = std::floor(std::max(80.0f, body_h - find_h));

    if (find_bar_visible) {
        find_hbox->set_custom_minimum_size(Vector2(0.0f, 26.0f));
        find_hbox->set_size(Vector2(right_w, 26.0f));
    }

    code_edit->set_custom_minimum_size(Vector2(0.0f, edit_h));
    code_edit->set_size(Vector2(right_w, edit_h));

    content_vbox->queue_sort();
    queue_redraw();
}

void ScriptEditorDock::_process(float p_delta) {
    EditorDock::_process(p_delta);
    _update_responsive_layout();

    if (is_visible_in_tree()) {
        commands.poll_shortcuts();
    }
}

void ScriptEditorDock::_apply_flat_btn(Button* p_btn, bool p_selected) {
    if (!p_btn) return;
    if (p_selected) {
        p_btn->set_style_normal(EditorTheme::make_flat(EditorTheme::ACCENT_DARK, EditorTheme::ACCENT_MID, 1.0f, 4.0f));
        p_btn->set_style_hover(EditorTheme::make_flat(EditorTheme::ACCENT_MID, EditorTheme::ACCENT_LIGHT, 1.0f, 4.0f));
        p_btn->set_style_pressed(EditorTheme::make_flat(EditorTheme::ACCENT_LIGHT, EditorTheme::TEXT_MAIN, 1.0f, 4.0f));
    } else {
        p_btn->set_style_normal(EditorTheme::make_flat(Color(0.0f, 0.0f, 0.0f, 0.0f), Color(0.0f, 0.0f, 0.0f, 0.0f), 0.0f, 4.0f));
        p_btn->set_style_hover(EditorTheme::make_flat(EditorTheme::SURFACE_HOVER, EditorTheme::BORDER_SUBTLE, 1.0f, 4.0f));
        p_btn->set_style_pressed(EditorTheme::make_flat(EditorTheme::SURFACE_ACTIVE, EditorTheme::ACCENT_MID, 1.0f, 4.0f));
    }
    p_btn->set_style_focus(EditorTheme::button_focus());
}

/*registro de clase*/

void ScriptEditorDock::_bind_methods() {}