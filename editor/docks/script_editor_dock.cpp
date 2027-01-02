// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/docks/script_editor_dock.h"
#include "editor/editor_theme.h"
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
#include "globals/input/input.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <sstream>
#include <unordered_set>

namespace fs = std::filesystem;

/*utilidades de analisis de texto*/

static bool is_ident_char_se(char p_c) {
    unsigned char uc = static_cast<unsigned char>(p_c);
    return std::isalnum(uc) != 0 || p_c == '_';
}

static bool is_ident_start_se(char p_c) {
    unsigned char uc = static_cast<unsigned char>(p_c);
    return std::isalpha(uc) != 0 || p_c == '_';
}

static String trim_se(const String& p_s) {
    size_t a = 0;
    while (a < p_s.size() && std::isspace(static_cast<unsigned char>(p_s[a]))) a++;
    size_t b = p_s.size();
    while (b > a && std::isspace(static_cast<unsigned char>(p_s[b - 1]))) b--;
    return p_s.substr(a, b - a);
}

/*popup flotante de autocompletado de codigo*/

struct CompletionItem {
    String label;
    String kind_tag;
    Color kind_color = Color::white();
};

class CodeCompletionPopup : public Interface {
    CLASS_TYPE(CodeCompletionPopup, Interface);

public:
    std::function<void(const String&)> on_accepted_cb;

    CodeCompletionPopup(const String& p_name = "CodeCompletionPopup") : Interface(p_name) {
        set_visible(false);
        set_top_level(true);
        set_process_input(true);
    }

    void show_items(const Vector2& p_pos, const std::vector<CompletionItem>& p_items) {
        items = p_items;
        if (items.empty()) {
            set_visible(false);
            return;
        }

        selected_index = 0;
        scroll_offset  = 0;

        size_t vis = std::min<size_t>(items.size(), MAX_VISIBLE);
        float w = 260.0f;
        float h = static_cast<float>(vis) * ROW_H + 8.0f;

        Vector2 vp = Interface::get_default_viewport_size();
        float x = std::clamp(std::floor(p_pos.x), 8.0f, std::max(8.0f, vp.x - w - 8.0f));
        float y = std::floor(p_pos.y + 2.0f);
        if (y + h > vp.y - 8.0f) {
            y = std::max(8.0f, std::floor(p_pos.y - h - 22.0f));
        }

        set_position(Vector2(x, y));
        set_size(Vector2(w, h));
        set_visible(true);
        queue_redraw();
    }

    void move_selection(int p_delta) {
        if (items.empty()) return;
        int n = static_cast<int>(items.size());
        selected_index = (selected_index + p_delta + n) % n;

        if (selected_index < scroll_offset) {
            scroll_offset = selected_index;
        } else if (selected_index >= scroll_offset + static_cast<int>(MAX_VISIBLE)) {
            scroll_offset = selected_index - static_cast<int>(MAX_VISIBLE) + 1;
        }
        queue_redraw();
    }

    String get_selected_label() const {
        if (selected_index >= 0 && selected_index < static_cast<int>(items.size())) {
            return items[static_cast<size_t>(selected_index)].label;
        }
        return "";
    }

    virtual void _input(const Variant& p_event) override {
        (void)p_event;
        if (!is_visible()) return;

        const Input::Event& ev = Input::get_current_event();
        if (ev.type == Input::EventType::MouseButton && ev.mouse_button == MouseButton::Left && ev.pressed) {
            Rect2 r = get_global_rect();
            Vector2 mp = Input::get_mouse_position();
            if (r.has_point(mp)) {
                int rel = static_cast<int>(std::floor((mp.y - (r.position.y + 4.0f)) / ROW_H));
                int idx = scroll_offset + rel;
                if (idx >= 0 && idx < static_cast<int>(items.size())) {
                    String chosen = items[static_cast<size_t>(idx)].label;
                    set_visible(false);
                    if (on_accepted_cb) on_accepted_cb(chosen);
                    Input::set_input_as_handled();
                }
            } else {
                set_visible(false);
            }
        }
    }

    virtual void _draw(RenderingGeometry* p_geometry) override {
        if (!p_geometry || !is_visible() || items.empty()) return;

        Rect2 rect = get_global_rect();
        Color mod  = get_global_modulate();
        p_geometry->draw_rect(rect, Color(0.09f, 0.11f, 0.15f, 0.98f) * mod, true);
        p_geometry->draw_rect(rect, EditorTheme::ACCENT_MID * mod, false, 1.0f);

        Ref<FontResource> font = FontResource::get_default_font(12);
        if (!font.is_valid()) return;

        float line_h = font->get_line_height();
        size_t vis = std::min<size_t>(items.size() - static_cast<size_t>(scroll_offset), MAX_VISIBLE);

        for (size_t i = 0; i < vis; ++i) {
            int idx = scroll_offset + static_cast<int>(i);
            const CompletionItem& it = items[static_cast<size_t>(idx)];
            float y = rect.position.y + 4.0f + static_cast<float>(i) * ROW_H;

            if (idx == selected_index) {
                p_geometry->draw_rect(Rect2(rect.position.x + 2.0f, y, rect.size.x - 4.0f, ROW_H),
                                      EditorTheme::ACCENT_DARK * mod, true);
            }

            float text_y = std::floor(y + (ROW_H - line_h) * 0.5f);
            font->draw_text(p_geometry, Vector2(std::floor(rect.position.x + 8.0f), text_y), it.kind_tag, it.kind_color * mod);
            font->draw_text(p_geometry, Vector2(std::floor(rect.position.x + 48.0f), text_y), it.label, EditorTheme::TEXT_MAIN * mod);
        }
    }

private:
    static constexpr float ROW_H = 22.0f;
    static constexpr size_t MAX_VISIBLE = 8;

    std::vector<CompletionItem> items;
    int selected_index = 0;
    int scroll_offset  = 0;
};

void CodeCompletionPopup::_bind_methods() {}

/*ciclo de vida*/

ScriptEditorDock::ScriptEditorDock(const String& p_title)
    : EditorDock(p_title, "") {
    clear_placeholder();
    _build_ui();
    _register_commands();
    _update_toolbar_state();
}

void ScriptEditorDock::_build_ui() {
    if (!content_vbox) return;

    /*barra superior de acciones*/

    toolbar_hbox = new HBoxContainer("SEToolbarHBox");
    toolbar_hbox->set_separation(6.0f);
    content_vbox->add_child(toolbar_hbox);

    btn_save = new Button("SEBtnSave");
    btn_save->set_text("Guardar");
    btn_save->set_custom_minimum_size(Vector2(74.0f, 26.0f));
    apply_flat_button_style(btn_save, false);
    toolbar_hbox->add_child(btn_save);

    btn_find = new Button("SEBtnFind");
    btn_find->set_text("Buscar");
    btn_find->set_custom_minimum_size(Vector2(66.0f, 26.0f));
    apply_flat_button_style(btn_find, false);
    toolbar_hbox->add_child(btn_find);

    btn_rename_sym = new Button("SEBtnRenameSym");
    btn_rename_sym->set_text("Renombrar");
    btn_rename_sym->set_custom_minimum_size(Vector2(82.0f, 26.0f));
    apply_flat_button_style(btn_rename_sym, false);
    toolbar_hbox->add_child(btn_rename_sym);

    btn_close = new Button("SEBtnClose");
    btn_close->set_text("Cerrar");
    btn_close->set_custom_minimum_size(Vector2(64.0f, 26.0f));
    apply_flat_button_style(btn_close, false);
    toolbar_hbox->add_child(btn_close);

    lbl_active_file = new Label("SELblActiveFile");
    lbl_active_file->set_text("Sin archivo abierto");
    lbl_active_file->set_font(FontResource::get_default_font(13));
    lbl_active_file->set_font_color(EditorTheme::TEXT_SECONDARY);
    lbl_active_file->set_horizontal_alignment(Label::ALIGN_CENTER);
    lbl_active_file->set_vertical_alignment(Label::VALIGN_CENTER);
    toolbar_hbox->add_child(lbl_active_file);

    lbl_caret_pos = new Label("SELblCaretPos");
    lbl_caret_pos->set_text("Ln 1, Col 1");
    lbl_caret_pos->set_font(FontResource::get_default_font(12));
    lbl_caret_pos->set_font_color(EditorTheme::TEXT_SECONDARY);
    lbl_caret_pos->set_horizontal_alignment(Label::ALIGN_RIGHT);
    lbl_caret_pos->set_vertical_alignment(Label::VALIGN_CENTER);
    lbl_caret_pos->set_custom_minimum_size(Vector2(86.0f, 26.0f));
    toolbar_hbox->add_child(lbl_caret_pos);

    btn_zoom_out = new Button("SEBtnZoomOut");
    btn_zoom_out->set_text("A-");
    btn_zoom_out->set_custom_minimum_size(Vector2(30.0f, 26.0f));
    apply_flat_button_style(btn_zoom_out, false);
    toolbar_hbox->add_child(btn_zoom_out);

    btn_zoom_in = new Button("SEBtnZoomIn");
    btn_zoom_in->set_text("A+");
    btn_zoom_in->set_custom_minimum_size(Vector2(30.0f, 26.0f));
    apply_flat_button_style(btn_zoom_in, false);
    toolbar_hbox->add_child(btn_zoom_in);

    /*divisor principal: barra lateral izquierda | editor de codigo*/

    main_hsplit = new HSplitContainer("SEMainHSplit");
    main_hsplit->set_split_offset(210.0f);
    main_hsplit->set_dragger_thickness(8.0f);
    content_vbox->add_child(main_hsplit);

    left_vsplit = new VSplitContainer("SELeftVSplit");
    left_vsplit->set_split_offset(210.0f);
    left_vsplit->set_dragger_thickness(8.0f);
    left_vsplit->set_custom_minimum_size(Vector2(140.0f, 120.0f));
    main_hsplit->add_child(left_vsplit);

    // panel izquierdo superior: lista de scripts abiertos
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

    // panel izquierdo inferior: clases, funciones y variables del archivo activo
    methods_vbox = new VBoxContainer("SEMethodsVBox");
    methods_vbox->set_separation(4.0f);
    left_vsplit->add_child(methods_vbox);

    filter_methods_edit = new LineEdit("SEFilterMethods");
    filter_methods_edit->set_placeholder_text("Filtrar Simbolos...");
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

    /*zona derecha: buscar/reemplazar + renombrar simbolo + TextEdit*/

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
    find_edit->set_h_size_flags(Interface::SizeFlags::ExpandFill);
    find_edit->set_custom_minimum_size(Vector2(140.0f, 26.0f));
    find_hbox->add_child(find_edit);

    lbl_find_count = new Label("SEFindCount");
    lbl_find_count->set_text("0/0");
    lbl_find_count->set_font(FontResource::get_default_font(12));
    lbl_find_count->set_font_color(EditorTheme::TEXT_SECONDARY);
    lbl_find_count->set_horizontal_alignment(Label::ALIGN_CENTER);
    lbl_find_count->set_vertical_alignment(Label::VALIGN_CENTER);
    lbl_find_count->set_custom_minimum_size(Vector2(54.0f, 26.0f));
    find_hbox->add_child(lbl_find_count);

    btn_find_prev = new Button("SEBtnFindPrev");
    btn_find_prev->set_text("Ant");
    btn_find_prev->set_custom_minimum_size(Vector2(48.0f, 26.0f));
    apply_flat_button_style(btn_find_prev, false);
    find_hbox->add_child(btn_find_prev);

    btn_find_next = new Button("SEBtnFindNext");
    btn_find_next->set_text("Sig");
    btn_find_next->set_custom_minimum_size(Vector2(48.0f, 26.0f));
    apply_flat_button_style(btn_find_next, false);
    find_hbox->add_child(btn_find_next);

    btn_find_close = new Button("SEBtnFindClose");
    btn_find_close->set_text("X");
    btn_find_close->set_custom_minimum_size(Vector2(26.0f, 26.0f));
    apply_flat_button_style(btn_find_close, false);
    find_hbox->add_child(btn_find_close);

    replace_hbox = new HBoxContainer("SEReplaceHBox");
    replace_hbox->set_separation(4.0f);
    replace_hbox->set_visible(false);
    editor_vbox->add_child(replace_hbox);

    replace_edit = new LineEdit("SEReplaceEdit");
    replace_edit->set_placeholder_text("Reemplazar por...");
    replace_edit->set_style_normal(EditorTheme::input_normal());
    replace_edit->set_style_focus(EditorTheme::input_focus());
    replace_edit->set_h_size_flags(Interface::SizeFlags::ExpandFill);
    replace_edit->set_custom_minimum_size(Vector2(140.0f, 26.0f));
    replace_hbox->add_child(replace_edit);

    btn_replace_one = new Button("SEBtnReplaceOne");
    btn_replace_one->set_text("Reemplazar");
    btn_replace_one->set_custom_minimum_size(Vector2(88.0f, 26.0f));
    apply_flat_button_style(btn_replace_one, false);
    replace_hbox->add_child(btn_replace_one);

    btn_replace_all = new Button("SEBtnReplaceAll");
    btn_replace_all->set_text("Todo");
    btn_replace_all->set_custom_minimum_size(Vector2(56.0f, 26.0f));
    apply_flat_button_style(btn_replace_all, false);
    replace_hbox->add_child(btn_replace_all);

    rename_hbox = new HBoxContainer("SERenameHBox");
    rename_hbox->set_separation(6.0f);
    rename_hbox->set_visible(false);
    editor_vbox->add_child(rename_hbox);

    lbl_rename_from = new Label("SELblRenameFrom");
    lbl_rename_from->set_text("Renombrar:");
    lbl_rename_from->set_font(FontResource::get_default_font(12));
    lbl_rename_from->set_font_color(EditorTheme::DETAIL_YELLOW);
    lbl_rename_from->set_vertical_alignment(Label::VALIGN_CENTER);
    lbl_rename_from->set_custom_minimum_size(Vector2(140.0f, 26.0f));
    rename_hbox->add_child(lbl_rename_from);

    rename_edit = new LineEdit("SERenameEdit");
    rename_edit->set_placeholder_text("Nuevo nombre del simbolo...");
    rename_edit->set_style_normal(EditorTheme::input_normal());
    rename_edit->set_style_focus(EditorTheme::input_focus());
    rename_edit->set_h_size_flags(Interface::SizeFlags::ExpandFill);
    rename_edit->set_custom_minimum_size(Vector2(140.0f, 26.0f));
    rename_hbox->add_child(rename_edit);

    btn_rename_apply = new Button("SEBtnRenameApply");
    btn_rename_apply->set_text("Aplicar");
    btn_rename_apply->set_custom_minimum_size(Vector2(70.0f, 26.0f));
    apply_flat_button_style(btn_rename_apply, true);
    rename_hbox->add_child(btn_rename_apply);

    btn_rename_cancel = new Button("SEBtnRenameCancel");
    btn_rename_cancel->set_text("Cancelar");
    btn_rename_cancel->set_custom_minimum_size(Vector2(74.0f, 26.0f));
    apply_flat_button_style(btn_rename_cancel, false);
    rename_hbox->add_child(btn_rename_cancel);

    code_edit = new TextEdit("SECodeEdit");
    code_edit->set_draw_line_numbers(true);
    code_edit->set_highlight_current_line(true);
    code_edit->set_zoom_enabled(true);
    code_edit->set_placeholder_text("Abre un archivo (.cpp, .h, CMakeLists.txt, .pzs, .pzl) desde el Sistema de Archivos...");
    editor_vbox->add_child(code_edit);

    completion_popup = new CodeCompletionPopup("SECompletionPopup");
    completion_popup->on_accepted_cb = [this](const String& p_text) { _accept_completion(p_text); };
    add_child(completion_popup);

    /*eventos*/

    btn_save->set_on_pressed([this]()       { save_current(); });
    btn_find->set_on_pressed([this]()       { _toggle_find_bar(!find_bar_visible, false); });
    btn_rename_sym->set_on_pressed([this]() { begin_rename_symbol(); });
    btn_close->set_on_pressed([this]()      { close_current(); });
    btn_zoom_out->set_on_pressed([this]()   { if (code_edit) code_edit->zoom_out(); });
    btn_zoom_in->set_on_pressed([this]()    { if (code_edit) code_edit->zoom_in(); });

    btn_find_prev->set_on_pressed([this]()    { find_next(true); });
    btn_find_next->set_on_pressed([this]()    { find_next(false); });
    btn_find_close->set_on_pressed([this]()   { _toggle_find_bar(false, false); });
    btn_replace_one->set_on_pressed([this]()  { replace_current(); });
    btn_replace_all->set_on_pressed([this]()  { replace_all(); });
    btn_rename_apply->set_on_pressed([this]() { _apply_rename_symbol(); });
    btn_rename_cancel->set_on_pressed([this](){ _toggle_rename_bar(false); });

    find_edit->connect("text_changed", [this](const std::vector<Variant>&) { _update_find_match_count(); });
    find_edit->connect("text_submitted", [this](const std::vector<Variant>&) { find_next(false); });
    replace_edit->connect("text_submitted", [this](const std::vector<Variant>&) { replace_current(); });
    rename_edit->connect("text_submitted", [this](const std::vector<Variant>&) { _apply_rename_symbol(); });

    filter_scripts_edit->connect("text_changed", [this](const std::vector<Variant>&) { _rebuild_scripts_list(); });
    filter_methods_edit->connect("text_changed", [this](const std::vector<Variant>&) { _rebuild_methods_list(); });

    main_hsplit->connect("dragged", [this](const std::vector<Variant>&) {
        last_layout_size = Vector2(-1.0f, -1.0f);
        _update_responsive_layout();
    });
    left_vsplit->connect("dragged", [this](const std::vector<Variant>&) {
        last_layout_size = Vector2(-1.0f, -1.0f);
        _update_responsive_layout();
    });

    // intercepta teclas para autocompletado, comentar lineas (Ctrl+/) y renombrar simbolo (F2)
    code_edit->set_key_interceptor([this](Key p_key, bool p_ctrl, bool p_shift, bool p_alt) -> bool {
        if (p_ctrl && !p_alt && p_key == Key::Space) {
            _update_completion_popup(true);
            return true;
        }
        if (p_ctrl && !p_alt && !p_shift && p_key == Key::Slash) {
            if (active_index >= 0 && active_index < static_cast<int>(open_scripts.size())) {
                const auto lang = open_scripts[static_cast<size_t>(active_index)].language;
                code_edit->toggle_comment(lang == CodeHighlighter::Language::Cpp ? "//" : "#");
                return true;
            }
        }
        if (!p_ctrl && !p_alt && !p_shift && p_key == Key::F2) {
            begin_rename_symbol();
            return true;
        }
        if (completion_popup && completion_popup->is_visible()) {
            if (p_key == Key::Up) {
                completion_popup->move_selection(-1);
                return true;
            }
            if (p_key == Key::Down) {
                completion_popup->move_selection(1);
                return true;
            }
            if (p_key == Key::Enter || p_key == Key::Tab) {
                String chosen = completion_popup->get_selected_label();
                if (!chosen.empty()) _accept_completion(chosen);
                return true;
            }
            if (p_key == Key::Escape) {
                _hide_completion_popup();
                return true;
            }
        }
        return false;
    });

    code_edit->connect("caret_changed", [this](const std::vector<Variant>&) {
        _update_caret_label();
        if (completion_popup && completion_popup->is_visible() &&
            code_edit->get_caret_line() != last_completion_line) {
            _hide_completion_popup();
        }
    });

    code_edit->connect("focus_exited", [this](const std::vector<Variant>&) {
        _hide_completion_popup();
    });

    code_edit->connect("text_changed", [this](const std::vector<Variant>&) {
        if (syncing_text || active_index < 0 || active_index >= static_cast<int>(open_scripts.size())) return;
        OpenScript& doc = open_scripts[static_cast<size_t>(active_index)];
        doc.content = code_edit->get_text();
        if (!doc.dirty) {
            doc.dirty = true;
            lbl_active_file->set_text(doc.display_name + " *");
            _rebuild_scripts_list();
        }
        symbols_dirty = true;
        symbols_refresh_timer = 0.25f;
        _update_completion_popup(false);
        if (find_bar_visible) _update_find_match_count();
    });
}

void ScriptEditorDock::_register_commands() {
    commands.register_command("save_script",     Key::S, true, false, false, [this]() { save_current(); });
    commands.register_command("find_in_file",    Key::F, true, false, false, [this]() { _toggle_find_bar(true, false); });
    commands.register_command("replace_in_file", Key::H, true, false, false, [this]() { _toggle_find_bar(true, true); });
    commands.register_command("close_script",    Key::W, true, false, false, [this]() { close_current(); });
}

/*gestion de archivos*/

bool ScriptEditorDock::open_file(const String& p_res_or_abs_path) {
    if (p_res_or_abs_path.empty()) return false;

    String abs_path = resolve_res_path(p_res_or_abs_path);
    if (!FileAccess::file_exists(abs_path)) return false;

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
    _hide_completion_popup();
    symbols_dirty = false;

    if (p_index < 0 || p_index >= static_cast<int>(open_scripts.size())) {
        active_index = -1;
        parsed_symbols.clear();
        syncing_text = true;
        code_edit->clear_syntax_highlighter();
        code_edit->clear();
        syncing_text = false;
        lbl_active_file->set_text("Sin archivo abierto");
        _update_caret_label();
        _update_toolbar_state();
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
    code_edit->clear_undo_history();
    code_edit->set_caret_line(doc.caret_line);
    code_edit->set_caret_column(doc.caret_col);
    syncing_text = false;

    lbl_active_file->set_text(doc.dirty ? (doc.display_name + " *") : doc.display_name);
    _parse_document_symbols(doc);
    _update_caret_label();
    _update_toolbar_state();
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

/*busqueda, reemplazo y renombrado de simbolos*/

void ScriptEditorDock::find_next(bool p_reverse) {
    if (!code_edit || !find_edit) return;
    String raw_needle = find_edit->get_text();
    String needle = to_lower_ascii(raw_needle);
    if (needle.empty()) return;

    size_t total = code_edit->get_line_count();
    if (total == 0) return;

    size_t cur_line = code_edit->get_caret_line();
    size_t cur_col  = code_edit->get_caret_column();

    String cur_low = to_lower_ascii(code_edit->get_line(cur_line));
    if (!p_reverse) {
        size_t pos = cur_low.find(needle, cur_col);
        if (pos != String::npos) {
            code_edit->select_range(cur_line, pos, cur_line, pos + raw_needle.size());
            _update_find_match_count();
            return;
        }
    } else if (cur_col > raw_needle.size()) {
        size_t pos = cur_low.rfind(needle, cur_col - raw_needle.size() - 1);
        if (pos != String::npos) {
            code_edit->select_range(cur_line, pos, cur_line, pos + raw_needle.size());
            _update_find_match_count();
            return;
        }
    }

    for (size_t step = 1; step <= total; ++step) {
        size_t idx = p_reverse
            ? (cur_line + total - (step % total)) % total
            : (cur_line + step) % total;

        String line_low = to_lower_ascii(code_edit->get_line(idx));
        size_t pos = p_reverse ? line_low.rfind(needle) : line_low.find(needle);
        if (pos != String::npos) {
            code_edit->select_range(idx, pos, idx, pos + raw_needle.size());
            _update_find_match_count();
            return;
        }
    }
}

void ScriptEditorDock::replace_current() {
    if (!code_edit || !find_edit || !replace_edit) return;
    String needle = find_edit->get_text();
    if (needle.empty()) return;

    if (code_edit->has_selection() && to_lower_ascii(code_edit->get_selected_text()) == to_lower_ascii(needle)) {
        code_edit->insert_text_at_caret(replace_edit->get_text());
    }
    find_next(false);
}

void ScriptEditorDock::replace_all() {
    if (!code_edit || !find_edit || !replace_edit) return;
    String needle = find_edit->get_text();
    if (needle.empty()) return;

    code_edit->replace_all_text(needle, replace_edit->get_text(), false);
    _update_find_match_count();
}

void ScriptEditorDock::_update_find_match_count() {
    if (!lbl_find_count || !code_edit || !find_edit) return;
    String needle = to_lower_ascii(find_edit->get_text());
    if (needle.empty()) {
        lbl_find_count->set_text("0/0");
        return;
    }

    size_t total_matches = 0;
    size_t active_match  = 0;
    size_t caret_l = code_edit->get_caret_line();
    size_t caret_c = code_edit->get_caret_column();

    for (size_t i = 0; i < code_edit->get_line_count(); ++i) {
        String low = to_lower_ascii(code_edit->get_line(i));
        size_t pos = 0;
        while ((pos = low.find(needle, pos)) != String::npos) {
            total_matches++;
            if (i < caret_l || (i == caret_l && pos + needle.size() <= caret_c)) {
                active_match = total_matches;
            }
            pos += needle.size();
        }
    }
    lbl_find_count->set_text(std::to_string(active_match) + "/" + std::to_string(total_matches));
}

void ScriptEditorDock::_toggle_find_bar(bool p_show, bool p_with_replace) {
    find_bar_visible    = p_show;
    replace_bar_visible = p_show && p_with_replace;
    if (find_hbox)    find_hbox->set_visible(find_bar_visible);
    if (replace_hbox) replace_hbox->set_visible(replace_bar_visible);

    if (find_bar_visible && find_edit) {
        if (code_edit && code_edit->has_selection()) {
            String sel = code_edit->get_selected_text();
            if (sel.find('\n') == String::npos) find_edit->set_text(sel);
        }
        find_edit->grab_focus();
        find_edit->select_all();
        _update_find_match_count();
    }
    last_layout_size = Vector2(-1.0f, -1.0f);
    _update_responsive_layout();
}

void ScriptEditorDock::begin_rename_symbol() {
    if (!code_edit || active_index < 0) return;
    String word = code_edit->get_word_under_caret();
    if (word.empty() || !is_ident_start_se(word[0])) return;

    rename_source_symbol = word;
    if (lbl_rename_from) lbl_rename_from->set_text("Renombrar '" + word + "':");
    if (rename_edit) {
        rename_edit->set_text(word);
        rename_edit->select_all();
    }
    _hide_completion_popup();
    _toggle_rename_bar(true);
    if (rename_edit) rename_edit->grab_focus();
}

void ScriptEditorDock::_toggle_rename_bar(bool p_show) {
    rename_bar_visible = p_show;
    if (rename_hbox) rename_hbox->set_visible(rename_bar_visible);
    last_layout_size = Vector2(-1.0f, -1.0f);
    _update_responsive_layout();
}

void ScriptEditorDock::_apply_rename_symbol() {
    if (!code_edit || !rename_edit || rename_source_symbol.empty()) {
        _toggle_rename_bar(false);
        return;
    }

    String next_name = trim_se(rename_edit->get_text());
    bool valid = !next_name.empty() && is_ident_start_se(next_name[0]);
    for (char c : next_name) {
        if (!is_ident_char_se(c)) { valid = false; break; }
    }

    if (valid && next_name != rename_source_symbol) {
        code_edit->replace_all_identifier(rename_source_symbol, next_name);
    }

    rename_source_symbol.clear();
    _toggle_rename_bar(false);
    code_edit->grab_focus();
}

/*deteccion de clases, funciones y variables + autocompletado*/

void ScriptEditorDock::_parse_document_symbols(const OpenScript& p_doc) {
    parsed_symbols.clear();
    std::unordered_set<String> seen;

    for (const auto& s : CodeHighlighter::extract_symbols(p_doc.language, p_doc.content)) {
        String clean = trim_se(s.name);
        if (!clean.empty() && seen.insert("F:" + clean).second) {
            parsed_symbols.push_back({ clean, ParsedSymbolKind::Function, s.line });
        }
    }

    if (p_doc.language == CodeHighlighter::Language::Cpp) {
        static const std::unordered_set<String> k_ignored = {
            "return", "if", "else", "for", "while", "switch", "case", "break",
            "continue", "public", "private", "protected", "using", "namespace",
            "delete", "new", "sizeof", "typedef", "virtual", "override", "const", "static"
        };

        std::istringstream in(p_doc.content);
        String raw;
        size_t line_idx = 0;

        while (std::getline(in, raw)) {
            String line = trim_se(raw);
            if (!line.empty() && line.rfind("//", 0) != 0 && line[0] != '#') {
                if (line.rfind("class ", 0) == 0 || line.rfind("struct ", 0) == 0) {
                    size_t pos = line.find(' ') + 1;
                    while (pos < line.size() && std::isspace(static_cast<unsigned char>(line[pos]))) pos++;
                    size_t end = pos;
                    while (end < line.size() && is_ident_char_se(line[end])) end++;
                    if (end > pos) {
                        String cname = line.substr(pos, end - pos);
                        if (seen.insert("C:" + cname).second) {
                            parsed_symbols.push_back({ cname, ParsedSymbolKind::Class, line_idx });
                        }
                    }
                } else if (line.find('(') == String::npos && line.find(';') != String::npos) {
                    size_t cut = line.find('=');
                    if (cut == String::npos) cut = line.find(';');
                    String left = trim_se(line.substr(0, cut));
                    size_t end = left.size();
                    while (end > 0 && is_ident_char_se(left[end - 1])) end--;
                    String vname = left.substr(end);
                    String before = trim_se(left.substr(0, end));

                    if (!vname.empty() && is_ident_start_se(vname[0]) && !before.empty() &&
                        k_ignored.find(vname) == k_ignored.end() &&
                        seen.insert("V:" + vname).second) {
                        parsed_symbols.push_back({ vname, ParsedSymbolKind::Variable, line_idx });
                    }
                }
            }
            line_idx++;
        }
    }
}

void ScriptEditorDock::_update_completion_popup(bool p_force) {
    if (!code_edit || !completion_popup || !code_edit->has_focus() || active_index < 0) return;

    const OpenScript& doc = open_scripts[static_cast<size_t>(active_index)];
    if (doc.language != CodeHighlighter::Language::Cpp) {
        _hide_completion_popup();
        return;
    }

    String line = code_edit->get_line(code_edit->get_caret_line());
    size_t col  = std::min(code_edit->get_caret_column(), line.size());
    String before_caret = line.substr(0, col);

    // ignora comentarios de linea y literales de cadena/caracter
    bool in_string = false;
    bool in_char   = false;
    for (size_t i = 0; i < before_caret.size(); ++i) {
        char c = before_caret[i];
        if (!in_string && !in_char && c == '/' && i + 1 < before_caret.size() && before_caret[i + 1] == '/') {
            _hide_completion_popup();
            return;
        }
        if (c == '\\' && (in_string || in_char)) { i++; continue; }
        if (c == '"' && !in_char)    in_string = !in_string;
        if (c == '\'' && !in_string) in_char   = !in_char;
    }
    if (in_string || in_char) {
        _hide_completion_popup();
        return;
    }

    String prefix = code_edit->get_word_prefix_at_caret();
    if (!p_force && prefix.size() < 2) {
        _hide_completion_popup();
        return;
    }

    String low_prefix = to_lower_ascii(prefix);
    std::vector<CompletionItem> matches;
    std::unordered_set<String> seen;

    auto push_if_match = [&](const String& p_word, const String& p_tag, const Color& p_col) {
        if (p_word.empty() || p_word == prefix) return;
        if (!low_prefix.empty() && to_lower_ascii(p_word).rfind(low_prefix, 0) != 0) return;
        if (seen.insert(p_word).second) {
            matches.push_back({ p_word, p_tag, p_col });
        }
    };

    // directivas de preprocesador (#include, #define, #pragma, etc.)
    String trimmed_before = trim_se(before_caret);
    if (!trimmed_before.empty() && trimmed_before[0] == '#') {
        if (trimmed_before.find(' ') == String::npos && trimmed_before.find('\t') == String::npos) {
            static const char* k_preproc[] = {
                "include", "define", "pragma", "ifdef", "ifndef", "endif", "if", "else", "elif", "undef"
            };
            for (const char* pp : k_preproc) {
                push_if_match(pp, "[#]", EditorTheme::DETAIL_YELLOW);
            }
        }
        if (matches.empty()) {
            _hide_completion_popup();
        } else {
            last_completion_line = code_edit->get_caret_line();
            completion_popup->show_items(code_edit->get_caret_screen_position(), matches);
        }
        return;
    }

    // simbolos locales del archivo activo
    for (const auto& sym : parsed_symbols) {
        String tag = "[fn]";
        Color col  = EditorTheme::ACCENT_LIGHT;
        if (sym.kind == ParsedSymbolKind::Variable)   { tag = "[var]"; col = EditorTheme::DETAIL_GREEN; }
        else if (sym.kind == ParsedSymbolKind::Class) { tag = "[cls]"; col = EditorTheme::DETAIL_YELLOW; }
        push_if_match(sym.name, tag, col);
    }

    // palabras clave estandar de C++
    static const char* k_cpp_keywords[] = {
        "auto", "bool", "break", "case", "class", "const", "constexpr", "continue",
        "default", "delete", "double", "else", "enum", "false", "float", "for",
        "if", "inline", "int", "namespace", "new", "nullptr", "override", "private",
        "protected", "public", "return", "size_t", "static", "struct", "switch",
        "template", "this", "true", "typename", "using", "virtual", "void", "while"
    };
    for (const char* kw : k_cpp_keywords) {
        push_if_match(kw, "[kw]", EditorTheme::TEXT_SECONDARY);
    }

    if (matches.empty()) {
        _hide_completion_popup();
        return;
    }

    last_completion_line = code_edit->get_caret_line();
    completion_popup->show_items(code_edit->get_caret_screen_position(), matches);
}

void ScriptEditorDock::_hide_completion_popup() {
    if (completion_popup) completion_popup->set_visible(false);
}

void ScriptEditorDock::_accept_completion(const String& p_text) {
    if (!code_edit || p_text.empty()) return;
    code_edit->replace_word_prefix_at_caret(p_text);
    _hide_completion_popup();
    code_edit->grab_focus();
}

void ScriptEditorDock::_update_toolbar_state() {
    bool has_doc = (active_index >= 0 && active_index < static_cast<int>(open_scripts.size()));
    if (btn_save)       btn_save->set_disabled(!has_doc);
    if (btn_rename_sym) btn_rename_sym->set_disabled(!has_doc);
    if (btn_close)      btn_close->set_disabled(!has_doc);
}

void ScriptEditorDock::_update_caret_label() {
    if (!lbl_caret_pos || !code_edit) return;
    lbl_caret_pos->set_text(
        "Ln " + std::to_string(code_edit->get_caret_line() + 1) +
        ", Col " + std::to_string(code_edit->get_caret_column() + 1)
    );
}

/*listas laterales*/

void ScriptEditorDock::_rebuild_scripts_list() {
    clear_container_children(scripts_list_vbox);
    if (!scripts_list_vbox || !scripts_scroll) return;

    String q = filter_scripts_edit ? to_lower_ascii(filter_scripts_edit->get_text()) : "";
    float row_w = std::floor(std::max(80.0f, scripts_scroll->get_size().x - 14.0f));

    for (size_t i = 0; i < open_scripts.size(); ++i) {
        const auto& doc = open_scripts[i];
        if (!q.empty() && to_lower_ascii(doc.display_name).find(q) == String::npos) continue;

        Button* btn = new Button("SEScriptItem_" + std::to_string(i));
        btn->set_font(FontResource::get_default_font(12));
        btn->set_text(doc.dirty ? (doc.display_name + " *") : doc.display_name);
        btn->set_custom_minimum_size(Vector2(0.0f, 24.0f));
        btn->set_size(Vector2(row_w, 24.0f));
        apply_flat_button_style(btn, static_cast<int>(i) == active_index);

        int idx = static_cast<int>(i);
        btn->set_on_pressed([this, idx]() { _select_script(idx); });
        scripts_list_vbox->add_child(btn);
    }
    scripts_list_vbox->queue_sort();
}

void ScriptEditorDock::_rebuild_methods_list() {
    clear_container_children(methods_list_vbox);
    if (!methods_list_vbox || !methods_scroll) return;

    String q = filter_methods_edit ? to_lower_ascii(filter_methods_edit->get_text()) : "";
    float row_w = std::floor(std::max(80.0f, methods_scroll->get_size().x - 14.0f));

    for (size_t i = 0; i < parsed_symbols.size(); ++i) {
        const auto& sym = parsed_symbols[i];
        if (!q.empty() && to_lower_ascii(sym.name).find(q) == String::npos) continue;

        String prefix = "[fn] ";
        if (sym.kind == ParsedSymbolKind::Variable) prefix = "[var] ";
        else if (sym.kind == ParsedSymbolKind::Class) prefix = "[cls] ";

        Button* btn = new Button("SEMethodItem_" + std::to_string(i));
        btn->set_font(FontResource::get_default_font(12));
        btn->set_text(prefix + sym.name);
        btn->set_custom_minimum_size(Vector2(0.0f, 22.0f));
        btn->set_size(Vector2(row_w, 22.0f));
        apply_flat_button_style(btn, false);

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

    constexpr float PAD   = 20.0f;
    constexpr float BAR_H = 26.0f;

    float inner_w = std::floor(std::max(240.0f, sz.x - PAD));
    float inner_h = std::floor(std::max(140.0f, sz.y - PAD));
    float body_h  = std::floor(std::max(100.0f, inner_h - BAR_H - 6.0f));

    toolbar_hbox->set_custom_minimum_size(Vector2(0.0f, BAR_H));
    toolbar_hbox->set_size(Vector2(inner_w, BAR_H));

    float fixed_bar = 74.0f + 66.0f + 82.0f + 64.0f + 86.0f + 30.0f + 30.0f + (6.0f * 7.0f);
    float title_w = std::floor(std::max(60.0f, inner_w - fixed_bar));
    lbl_active_file->set_custom_minimum_size(Vector2(0.0f, BAR_H));
    lbl_active_file->set_size(Vector2(title_w, BAR_H));

    main_hsplit->set_custom_minimum_size(Vector2(0.0f, body_h));
    main_hsplit->set_size(Vector2(inner_w, body_h));

    float left_w = std::floor(std::max(120.0f, left_vsplit->get_size().x));
    float top_h  = std::floor(std::max(60.0f, scripts_vbox->get_size().y - 30.0f));
    float bot_h  = std::floor(std::max(60.0f, methods_vbox->get_size().y - 30.0f));

    filter_scripts_edit->set_size(Vector2(left_w, 26.0f));
    scripts_scroll->set_custom_minimum_size(Vector2(0.0f, top_h));
    scripts_scroll->set_size(Vector2(left_w, top_h));

    filter_methods_edit->set_size(Vector2(left_w, 26.0f));
    methods_scroll->set_custom_minimum_size(Vector2(0.0f, bot_h));
    methods_scroll->set_size(Vector2(left_w, bot_h));

    float right_w = std::floor(std::max(140.0f, editor_vbox->get_size().x));
    float bars_h  = (find_bar_visible ? 30.0f : 0.0f)
                  + (replace_bar_visible ? 30.0f : 0.0f)
                  + (rename_bar_visible ? 30.0f : 0.0f);
    float edit_h  = std::floor(std::max(80.0f, body_h - bars_h));

    if (find_bar_visible) {
        find_hbox->set_custom_minimum_size(Vector2(0.0f, 26.0f));
        find_hbox->set_size(Vector2(right_w, 26.0f));
    }
    if (replace_bar_visible) {
        replace_hbox->set_custom_minimum_size(Vector2(0.0f, 26.0f));
        replace_hbox->set_size(Vector2(right_w, 26.0f));
    }
    if (rename_bar_visible) {
        rename_hbox->set_custom_minimum_size(Vector2(0.0f, 26.0f));
        rename_hbox->set_size(Vector2(right_w, 26.0f));
    }

    code_edit->set_custom_minimum_size(Vector2(0.0f, edit_h));
    code_edit->set_size(Vector2(right_w, edit_h));

    content_vbox->queue_sort();
    queue_redraw();
}

void ScriptEditorDock::_process(float p_delta) {
    EditorDock::_process(p_delta);
    _update_responsive_layout();

    if (symbols_dirty && active_index >= 0 && active_index < static_cast<int>(open_scripts.size())) {
        symbols_refresh_timer -= p_delta;
        if (symbols_refresh_timer <= 0.0f) {
            symbols_dirty = false;
            _parse_document_symbols(open_scripts[static_cast<size_t>(active_index)]);
            _rebuild_methods_list();
        }
    }

    if (is_visible_in_tree()) {
        if (Input::is_key_just_pressed(Key::Escape)) {
            if (completion_popup && completion_popup->is_visible()) _hide_completion_popup();
            else if (rename_bar_visible) _toggle_rename_bar(false);
            else if (find_bar_visible)   _toggle_find_bar(false, false);
        }
        commands.poll_shortcuts();
    }
}

/*registro de clase*/

void ScriptEditorDock::_bind_methods() {}