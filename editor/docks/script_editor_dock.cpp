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
#include <unordered_set>

namespace fs = std::filesystem;

/*utilidades internas*/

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

/*popup flotante de autocompletado*/

class CodeCompletionPopup : public Interface {
    CLASS_TYPE(CodeCompletionPopup, Interface);

public:
    std::function<void(const String&)> on_accepted_cb;

    CodeCompletionPopup(const String& p_name = "CodeCompletionPopup") : Interface(p_name) {
        set_visible(false);
        set_top_level(true);
        set_process_input(true);
    }

    void show_items(const Vector2& p_pos, const std::vector<CodeCompletionItem>& p_items) {
        items = p_items;
        if (items.empty()) {
            set_visible(false);
            return;
        }

        selected_index = 0;
        scroll_offset  = 0;

        Ref<FontResource> font = FontResource::get_default_font(12);
        float max_w = 290.0f;
        if (font.is_valid()) {
            size_t sample_n = std::min<size_t>(items.size(), 32);
            for (size_t i = 0; i < sample_n; ++i) {
                float lw = font->get_string_size(items[i].label).x;
                float dw = items[i].detail.empty() ? 0.0f : (font->get_string_size(items[i].detail).x + 18.0f);
                max_w = std::max(max_w, 64.0f + lw + dw + 18.0f);
            }
        }

        size_t vis = std::min<size_t>(items.size(), MAX_VISIBLE);
        float w = std::clamp(std::ceil(max_w), 290.0f, 480.0f);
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

    String get_selected_insert_text() const {
        if (selected_index >= 0 && selected_index < static_cast<int>(items.size())) {
            const auto& it = items[static_cast<size_t>(selected_index)];
            return it.insert_text.empty() ? it.label : it.insert_text;
        }
        return "";
    }

    virtual void _process(float p_delta) override {
        Interface::_process(p_delta);
        if (!is_visible() || items.size() <= MAX_VISIBLE) return;

        Vector2 wheel = Input::get_mouse_scroll();
        if (wheel.y != 0.0f && get_global_rect().has_point(Input::get_mouse_position())) {
            int max_off = std::max(0, static_cast<int>(items.size()) - static_cast<int>(MAX_VISIBLE));
            scroll_offset = std::clamp(scroll_offset - (wheel.y > 0.0f ? 2 : -2), 0, max_off);
            Input::set_input_as_handled();
            queue_redraw();
        }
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
                    const auto& it = items[static_cast<size_t>(idx)];
                    String chosen = it.insert_text.empty() ? it.label : it.insert_text;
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
        p_geometry->draw_rect(rect, Color(0.08f, 0.10f, 0.14f, 0.98f) * mod, true);
        p_geometry->draw_rect(rect, EditorTheme::ACCENT_MID * mod, false, 1.0f);

        Ref<FontResource> font = FontResource::get_default_font(12);
        if (!font.is_valid()) return;

        p_geometry->push_clip_rect(Rect2(rect.position.x + 1.0f, rect.position.y + 1.0f,
                                         std::max(0.0f, rect.size.x - 2.0f), std::max(0.0f, rect.size.y - 2.0f)));

        float line_h = font->get_line_height();
        size_t vis = std::min<size_t>(items.size() - static_cast<size_t>(scroll_offset), MAX_VISIBLE);

        for (size_t i = 0; i < vis; ++i) {
            int idx = scroll_offset + static_cast<int>(i);
            const CodeCompletionItem& it = items[static_cast<size_t>(idx)];
            float y = rect.position.y + 4.0f + static_cast<float>(i) * ROW_H;

            if (idx == selected_index) {
                p_geometry->draw_rect(Rect2(rect.position.x + 2.0f, y, rect.size.x - 4.0f, ROW_H),
                                      EditorTheme::ACCENT_DARK * mod, true);
            }

            float text_y = std::floor(y + (ROW_H - line_h) * 0.5f);
            font->draw_text(p_geometry, Vector2(std::floor(rect.position.x + 8.0f), text_y), it.kind_tag, it.kind_color * mod);
            font->draw_text(p_geometry, Vector2(std::floor(rect.position.x + 56.0f), text_y), it.label, EditorTheme::TEXT_MAIN * mod);

            if (!it.detail.empty()) {
                float lw = font->get_string_size(it.label).x;
                float dw = font->get_string_size(it.detail).x;
                float dx = rect.position.x + rect.size.x - dw - 12.0f;
                if (dx > rect.position.x + 68.0f + lw) {
                    font->draw_text(p_geometry, Vector2(std::floor(dx), text_y), it.detail, EditorTheme::TEXT_SECONDARY * mod);
                }
            }
        }

        if (items.size() > MAX_VISIBLE) {
            float track_h = rect.size.y - 8.0f;
            float thumb_h = std::max(16.0f, track_h * (static_cast<float>(MAX_VISIBLE) / static_cast<float>(items.size())));
            float max_off = static_cast<float>(items.size() - MAX_VISIBLE);
            float thumb_y = rect.position.y + 4.0f + (static_cast<float>(scroll_offset) / max_off) * (track_h - thumb_h);
            p_geometry->draw_rect(Rect2(rect.position.x + rect.size.x - 5.0f, std::floor(thumb_y), 3.0f, std::floor(thumb_h)),
                                  EditorTheme::ACCENT_MID * mod, true);
        }

        p_geometry->pop_clip_rect();
    }

private:
    static constexpr float ROW_H = 22.0f;
    static constexpr size_t MAX_VISIBLE = 10;

    std::vector<CodeCompletionItem> items;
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

    auto make_btn = [](HBoxContainer* p_parent, const String& p_id, const String& p_text, float p_w, bool p_accent = false) {
        Button* b = new Button(p_id);
        b->set_text(p_text);
        b->set_custom_minimum_size(Vector2(p_w, 26.0f));
        apply_flat_button_style(b, p_accent);
        p_parent->add_child(b);
        return b;
    };

    auto make_input = [](Interface* p_parent, const String& p_id, const String& p_placeholder, float p_min_w, bool p_expand) {
        LineEdit* le = new LineEdit(p_id);
        le->set_placeholder_text(p_placeholder);
        le->set_style_normal(EditorTheme::input_normal());
        le->set_style_focus(EditorTheme::input_focus());
        if (p_expand) le->set_h_size_flags(Interface::SizeFlags::ExpandFill);
        le->set_custom_minimum_size(Vector2(p_min_w, 26.0f));
        p_parent->add_child(le);
        return le;
    };

    /*barra superior de acciones*/

    toolbar_hbox = new HBoxContainer("SEToolbarHBox");
    toolbar_hbox->set_separation(6.0f);
    content_vbox->add_child(toolbar_hbox);

    btn_save        = make_btn(toolbar_hbox, "SEBtnSave",       "Guardar",   68.0f);
    btn_find        = make_btn(toolbar_hbox, "SEBtnFind",       "Buscar",    60.0f);
    btn_rename_sym  = make_btn(toolbar_hbox, "SEBtnRenameSym",  "Renombrar", 80.0f);
    btn_goto_def    = make_btn(toolbar_hbox, "SEBtnGotoDef",    "Ir Def",    54.0f);
    btn_switch_pair = make_btn(toolbar_hbox, "SEBtnSwitchPair", ".h/.cpp",   58.0f);
    btn_close       = make_btn(toolbar_hbox, "SEBtnClose",      "Cerrar",    58.0f);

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
    lbl_caret_pos->set_custom_minimum_size(Vector2(88.0f, 26.0f));
    toolbar_hbox->add_child(lbl_caret_pos);

    btn_zoom_out = make_btn(toolbar_hbox, "SEBtnZoomOut", "A-", 28.0f);
    btn_zoom_in  = make_btn(toolbar_hbox, "SEBtnZoomIn",  "A+", 28.0f);

    /*divisor principal y paneles laterales*/

    main_hsplit = new HSplitContainer("SEMainHSplit");
    main_hsplit->set_split_offset(210.0f);
    main_hsplit->set_dragger_thickness(8.0f);
    content_vbox->add_child(main_hsplit);

    left_vsplit = new VSplitContainer("SELeftVSplit");
    left_vsplit->set_split_offset(210.0f);
    left_vsplit->set_dragger_thickness(8.0f);
    left_vsplit->set_custom_minimum_size(Vector2(140.0f, 120.0f));
    main_hsplit->add_child(left_vsplit);

    // panel izquierdo superior para scripts abiertos
    scripts_vbox = new VBoxContainer("SEScriptsVBox");
    scripts_vbox->set_separation(4.0f);
    left_vsplit->add_child(scripts_vbox);

    filter_scripts_edit = make_input(scripts_vbox, "SEFilterScripts", "Filtrar Scripts...", 0.0f, false);

    scripts_scroll = new ScrollContainer("SEScriptsScroll");
    scripts_scroll->set_horizontal_scroll_mode(ScrollContainer::ScrollMode::Disabled);
    scripts_vbox->add_child(scripts_scroll);

    scripts_list_vbox = new VBoxContainer("SEScriptsListVBox");
    scripts_list_vbox->set_separation(2.0f);
    scripts_scroll->add_child(scripts_list_vbox);

    // panel izquierdo inferior para outline de simbolos
    methods_vbox = new VBoxContainer("SEMethodsVBox");
    methods_vbox->set_separation(4.0f);
    left_vsplit->add_child(methods_vbox);

    filter_methods_edit = make_input(methods_vbox, "SEFilterMethods", "Filtrar Simbolos...", 0.0f, false);

    methods_scroll = new ScrollContainer("SEMethodsScroll");
    methods_scroll->set_horizontal_scroll_mode(ScrollContainer::ScrollMode::Disabled);
    methods_vbox->add_child(methods_scroll);

    methods_list_vbox = new VBoxContainer("SEMethodsListVBox");
    methods_list_vbox->set_separation(2.0f);
    methods_scroll->add_child(methods_list_vbox);

    /*zona derecha para barras auxiliares y editor de codigo*/

    editor_vbox = new VBoxContainer("SEEditorVBox");
    editor_vbox->set_separation(4.0f);
    main_hsplit->add_child(editor_vbox);

    // barra de busqueda
    find_hbox = new HBoxContainer("SEFindHBox");
    find_hbox->set_separation(4.0f);
    find_hbox->set_visible(false);
    editor_vbox->add_child(find_hbox);

    find_edit     = make_input(find_hbox, "SEFindEdit", "Buscar en el archivo...", 120.0f, true);
    btn_find_case = make_btn(find_hbox, "SEBtnFindCase", "Aa",   32.0f, find_case_sensitive);
    btn_find_word = make_btn(find_hbox, "SEBtnFindWord", "[ab]", 40.0f, find_whole_word);

    lbl_find_count = new Label("SEFindCount");
    lbl_find_count->set_text("0/0");
    lbl_find_count->set_font(FontResource::get_default_font(12));
    lbl_find_count->set_font_color(EditorTheme::TEXT_SECONDARY);
    lbl_find_count->set_horizontal_alignment(Label::ALIGN_CENTER);
    lbl_find_count->set_vertical_alignment(Label::VALIGN_CENTER);
    lbl_find_count->set_custom_minimum_size(Vector2(54.0f, 26.0f));
    find_hbox->add_child(lbl_find_count);

    btn_find_prev  = make_btn(find_hbox, "SEBtnFindPrev",  "Ant", 44.0f);
    btn_find_next  = make_btn(find_hbox, "SEBtnFindNext",  "Sig", 44.0f);
    btn_find_close = make_btn(find_hbox, "SEBtnFindClose", "X",   26.0f);

    // barra de reemplazo
    replace_hbox = new HBoxContainer("SEReplaceHBox");
    replace_hbox->set_separation(4.0f);
    replace_hbox->set_visible(false);
    editor_vbox->add_child(replace_hbox);

    replace_edit    = make_input(replace_hbox, "SEReplaceEdit", "Reemplazar por...", 140.0f, true);
    btn_replace_one = make_btn(replace_hbox, "SEBtnReplaceOne", "Reemplazar", 88.0f);
    btn_replace_all = make_btn(replace_hbox, "SEBtnReplaceAll", "Todo",       56.0f);

    // barra de renombrado de simbolos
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

    rename_edit        = make_input(rename_hbox, "SERenameEdit", "Nuevo nombre del simbolo...", 120.0f, true);
    btn_rename_project = make_btn(rename_hbox, "SEBtnRenameProject", rename_across_project ? "Proyecto: Si" : "Solo archivo", 92.0f, rename_across_project);
    btn_rename_apply   = make_btn(rename_hbox, "SEBtnRenameApply",   "Aplicar",  68.0f, true);
    btn_rename_cancel  = make_btn(rename_hbox, "SEBtnRenameCancel",  "Cancelar", 72.0f);

    // barra ir a linea
    goto_hbox = new HBoxContainer("SEGotoHBox");
    goto_hbox->set_separation(6.0f);
    goto_hbox->set_visible(false);
    editor_vbox->add_child(goto_hbox);

    lbl_goto_line = new Label("SELblGotoLine");
    lbl_goto_line->set_text("Ir a linea:");
    lbl_goto_line->set_font(FontResource::get_default_font(12));
    lbl_goto_line->set_font_color(EditorTheme::ACCENT_LIGHT);
    lbl_goto_line->set_vertical_alignment(Label::VALIGN_CENTER);
    lbl_goto_line->set_custom_minimum_size(Vector2(110.0f, 26.0f));
    goto_hbox->add_child(lbl_goto_line);

    goto_edit      = make_input(goto_hbox, "SEGotoEdit", "Numero de linea (ej. 42 o 42:10)...", 120.0f, true);
    btn_goto_go    = make_btn(goto_hbox, "SEBtnGotoGo",    "Ir", 52.0f, true);
    btn_goto_close = make_btn(goto_hbox, "SEBtnGotoClose", "X",  26.0f);

    // editor de codigo principal
    code_edit = new TextEdit("SECodeEdit");
    code_edit->set_draw_line_numbers(true);
    code_edit->set_highlight_current_line(true);
    code_edit->set_draw_indent_guides(true);
    code_edit->set_highlight_word_occurrences(true);
    code_edit->set_zoom_enabled(true);
    code_edit->set_placeholder_text("Abre un archivo (.cpp, .h, CMakeLists.txt, .pzs, .pzl) | Ctrl+Clic o F12: Ir a definicion | F2: Renombrar | Alt+O: .h/.cpp");
    editor_vbox->add_child(code_edit);

    completion_popup = new CodeCompletionPopup("SECompletionPopup");
    completion_popup->on_accepted_cb = [this](const String& p_text) { _accept_completion(p_text); };
    add_child(completion_popup);

    /*eventos*/

    btn_save->set_on_pressed([this]()        { save_current(); });
    btn_find->set_on_pressed([this]()        { _toggle_find_bar(!find_bar_visible, false); });
    btn_rename_sym->set_on_pressed([this]()  { begin_rename_symbol(); });
    btn_goto_def->set_on_pressed([this]()    {
        if (code_edit) go_to_definition_at(code_edit->get_caret_line(), code_edit->get_caret_column());
    });
    btn_switch_pair->set_on_pressed([this]() { switch_header_source(); });
    btn_close->set_on_pressed([this]()       { close_current(); });
    btn_zoom_out->set_on_pressed([this]()    { if (code_edit) code_edit->zoom_out(); });
    btn_zoom_in->set_on_pressed([this]()     { if (code_edit) code_edit->zoom_in(); });

    btn_find_case->set_on_pressed([this]() {
        find_case_sensitive = !find_case_sensitive;
        apply_flat_button_style(btn_find_case, find_case_sensitive);
        _update_find_match_count();
    });
    btn_find_word->set_on_pressed([this]() {
        find_whole_word = !find_whole_word;
        apply_flat_button_style(btn_find_word, find_whole_word);
        _update_find_match_count();
    });
    btn_find_prev->set_on_pressed([this]()    { find_next(true); });
    btn_find_next->set_on_pressed([this]()    { find_next(false); });
    btn_find_close->set_on_pressed([this]()   { _toggle_find_bar(false, false); });
    btn_replace_one->set_on_pressed([this]()  { replace_current(); });
    btn_replace_all->set_on_pressed([this]()  { replace_all(); });

    btn_rename_project->set_on_pressed([this]() {
        rename_across_project = !rename_across_project;
        btn_rename_project->set_text(rename_across_project ? "Proyecto: Si" : "Solo archivo");
        apply_flat_button_style(btn_rename_project, rename_across_project);
    });
    btn_rename_apply->set_on_pressed([this]()  { _apply_rename_symbol(); });
    btn_rename_cancel->set_on_pressed([this]() { _toggle_rename_bar(false); });

    btn_goto_go->set_on_pressed([this]()    { _apply_goto_line(); });
    btn_goto_close->set_on_pressed([this]() { _toggle_goto_bar(false); });

    find_edit->connect("text_changed",      [this](const std::vector<Variant>&) { _update_find_match_count(); });
    find_edit->connect("text_submitted",    [this](const std::vector<Variant>&) { find_next(false); });
    replace_edit->connect("text_submitted", [this](const std::vector<Variant>&) { replace_current(); });
    rename_edit->connect("text_submitted",  [this](const std::vector<Variant>&) { _apply_rename_symbol(); });
    goto_edit->connect("text_submitted",    [this](const std::vector<Variant>&) { _apply_goto_line(); });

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

    // ctrl clic para abrir headers, recursos o ir a definicion
    code_edit->set_ctrl_click_callback([this](size_t p_line, size_t p_col) -> bool {
        return go_to_definition_at(p_line, p_col);
    });

    // intercepta atajos de codigo mientras el editor posee foco
    code_edit->set_key_interceptor([this](Key p_key, bool p_ctrl, bool p_shift, bool p_alt) -> bool {
        if (p_ctrl && !p_alt && p_key == Key::Space) {
            _update_completion_popup(true);
            return true;
        }
        if (p_ctrl && !p_alt && !p_shift && (p_key == Key::Slash || p_key == Key::K)) {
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
        if (!p_ctrl && !p_alt && !p_shift && p_key == Key::F12) {
            go_to_definition_at(code_edit->get_caret_line(), code_edit->get_caret_column());
            return true;
        }
        if (!p_ctrl && p_alt && !p_shift && p_key == Key::O) {
            switch_header_source();
            return true;
        }
        if (p_ctrl && !p_alt && !p_shift && p_key == Key::G) {
            _toggle_goto_bar(!goto_bar_visible);
            return true;
        }
        if (p_ctrl && !p_alt && !p_shift && p_key == Key::F) {
            _toggle_find_bar(true, false);
            return true;
        }
        if (p_ctrl && !p_alt && !p_shift && p_key == Key::H) {
            _toggle_find_bar(true, true);
            return true;
        }
        if (p_ctrl && !p_alt && p_key == Key::S) {
            if (p_shift) save_all();
            else         save_current();
            return true;
        }
        if (p_ctrl && !p_alt && !p_shift && p_key == Key::W) {
            close_current();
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
                String chosen = completion_popup->get_selected_insert_text();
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
    commands.register_command("save_script",          Key::S,   true,  false, false, [this]() { save_current(); });
    commands.register_command("save_all_scripts",     Key::S,   true,  true,  false, [this]() { save_all(); });
    commands.register_command("find_in_file",         Key::F,   true,  false, false, [this]() { _toggle_find_bar(true, false); });
    commands.register_command("replace_in_file",      Key::H,   true,  false, false, [this]() { _toggle_find_bar(true, true); });
    commands.register_command("goto_line",            Key::G,   true,  false, false, [this]() { _toggle_goto_bar(!goto_bar_visible); });
    commands.register_command("close_script",         Key::W,   true,  false, false, [this]() { close_current(); });
    commands.register_command("switch_header_source", Key::O,   false, false, true,  [this]() { switch_header_source(); });
    commands.register_command("goto_definition",      Key::F12, false, false, false, [this]() {
        if (code_edit) go_to_definition_at(code_edit->get_caret_line(), code_edit->get_caret_column());
    });
}

/*gestion de archivos y navegacion*/

void ScriptEditorDock::refresh_workspace_index() {
    workspace_index.invalidate();
    String hint = (active_index >= 0 && active_index < static_cast<int>(open_scripts.size()))
        ? open_scripts[static_cast<size_t>(active_index)].abs_path : "";
    workspace_index.ensure_indexed(hint);
}

bool ScriptEditorDock::open_file(const String& p_res_or_abs_path) {
    if (p_res_or_abs_path.empty()) return false;

    String resolved = resolve_res_path(p_res_or_abs_path);
    if (!FileAccess::file_exists(resolved)) return false;

    String abs_path = CodeWorkspaceIndex::normalize_path(resolved);
    workspace_index.ensure_indexed(abs_path);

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

bool ScriptEditorDock::open_file_at_line(const String& p_res_or_abs_path, size_t p_line, size_t p_col) {
    if (!open_file(p_res_or_abs_path)) return false;
    if (code_edit) {
        code_edit->set_caret_line(p_line);
        code_edit->set_caret_column(p_col);
        code_edit->center_viewport_to_caret();
        code_edit->grab_focus();
    }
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
    active_outline_symbol = -1;

    if (p_index < 0 || p_index >= static_cast<int>(open_scripts.size())) {
        active_index = -1;
        doc_symbols.clear();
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
    doc_symbols = CodeHighlighter::extract_symbols(doc.language, doc.content, true);
    _update_caret_label();
    _update_toolbar_state();
    _rebuild_scripts_list();
    _rebuild_methods_list();
    if (find_bar_visible) _update_find_match_count();
}

bool ScriptEditorDock::save_current() {
    if (active_index < 0 || active_index >= static_cast<int>(open_scripts.size())) return false;
    _sync_active_buffer();

    OpenScript& doc = open_scripts[static_cast<size_t>(active_index)];
    if (!FileAccess::store_string_atomic(doc.abs_path, doc.content)) return false;

    doc.dirty = false;
    lbl_active_file->set_text(doc.display_name);
    if (doc.language == CodeHighlighter::Language::Cpp) {
        workspace_index.reindex_file(doc.abs_path, doc.content);
    }
    _rebuild_scripts_list();
    return true;
}

void ScriptEditorDock::save_all() {
    _sync_active_buffer();
    for (OpenScript& doc : open_scripts) {
        if (!doc.dirty) continue;
        if (FileAccess::store_string_atomic(doc.abs_path, doc.content)) {
            doc.dirty = false;
            if (doc.language == CodeHighlighter::Language::Cpp) {
                workspace_index.reindex_file(doc.abs_path, doc.content);
            }
        }
    }
    if (active_index >= 0 && active_index < static_cast<int>(open_scripts.size())) {
        const auto& cur = open_scripts[static_cast<size_t>(active_index)];
        lbl_active_file->set_text(cur.dirty ? (cur.display_name + " *") : cur.display_name);
    }
    _rebuild_scripts_list();
}

void ScriptEditorDock::close_current() {
    if (active_index < 0 || active_index >= static_cast<int>(open_scripts.size())) return;
    open_scripts.erase(open_scripts.begin() + active_index);
    int next = open_scripts.empty() ? -1 : std::min(active_index, static_cast<int>(open_scripts.size()) - 1);
    active_index = -1;
    _select_script(next);
}

void ScriptEditorDock::switch_header_source() {
    if (active_index < 0 || active_index >= static_cast<int>(open_scripts.size())) return;
    const OpenScript& doc = open_scripts[static_cast<size_t>(active_index)];
    workspace_index.ensure_indexed(doc.abs_path);

    String pair_path = workspace_index.find_header_source_pair(doc.abs_path);
    if (!pair_path.empty()) {
        open_file(pair_path);
    }
}

bool ScriptEditorDock::go_to_definition_at(size_t p_line, size_t p_col) {
    if (!code_edit || active_index < 0 || active_index >= static_cast<int>(open_scripts.size())) return false;
    const OpenScript& doc = open_scripts[static_cast<size_t>(active_index)];
    workspace_index.ensure_indexed(doc.abs_path);

    DefinitionLocation loc = workspace_index.resolve_definition(code_edit, doc.abs_path, doc_symbols, p_line, p_col);
    if (!loc.valid) return false;

    if (loc.abs_path == doc.abs_path) {
        code_edit->set_caret_line(loc.line);
        code_edit->set_caret_column(loc.column);
        code_edit->center_viewport_to_caret();
        code_edit->grab_focus();
        return true;
    }
    return open_file_at_line(loc.abs_path, loc.line, loc.column);
}

/*busqueda, reemplazo, ir a linea y renombrado*/

void ScriptEditorDock::find_next(bool p_reverse) {
    if (!code_edit || !find_edit) return;
    String raw_needle = find_edit->get_text();
    if (raw_needle.empty()) return;

    String needle = find_case_sensitive ? raw_needle : to_lower_ascii(raw_needle);
    size_t total = code_edit->get_line_count();
    if (total == 0) return;

    auto find_in_line = [&](const String& p_line_text, size_t p_start_col, bool p_rev) -> size_t {
        String hay = find_case_sensitive ? p_line_text : to_lower_ascii(p_line_text);
        if (!p_rev) {
            size_t pos = p_start_col;
            while ((pos = hay.find(needle, pos)) != String::npos) {
                if (!find_whole_word) return pos;
                bool l_ok = (pos == 0) || !is_ident_char_se(p_line_text[pos - 1]);
                size_t ep = pos + raw_needle.size();
                bool r_ok = (ep >= p_line_text.size()) || !is_ident_char_se(p_line_text[ep]);
                if (l_ok && r_ok) return pos;
                pos++;
            }
        } else {
            size_t pos = p_start_col;
            while ((pos = hay.rfind(needle, pos)) != String::npos) {
                if (!find_whole_word) return pos;
                bool l_ok = (pos == 0) || !is_ident_char_se(p_line_text[pos - 1]);
                size_t ep = pos + raw_needle.size();
                bool r_ok = (ep >= p_line_text.size()) || !is_ident_char_se(p_line_text[ep]);
                if (l_ok && r_ok) return pos;
                if (pos == 0) break;
                pos--;
            }
        }
        return String::npos;
    };

    size_t cur_line = code_edit->get_caret_line();
    size_t cur_col  = code_edit->get_caret_column();
    String cur_str  = code_edit->get_line(cur_line);

    if (!p_reverse) {
        size_t pos = find_in_line(cur_str, cur_col, false);
        if (pos != String::npos) {
            code_edit->select_range(cur_line, pos, cur_line, pos + raw_needle.size());
            _update_find_match_count();
            return;
        }
    } else if (cur_col > raw_needle.size()) {
        size_t pos = find_in_line(cur_str, cur_col - raw_needle.size() - 1, true);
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

        String ln = code_edit->get_line(idx);
        if (ln.empty()) continue;
        size_t pos = p_reverse ? find_in_line(ln, ln.size(), true) : find_in_line(ln, 0, false);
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

    if (code_edit->has_selection()) {
        String sel = code_edit->get_selected_text();
        bool match = find_case_sensitive ? (sel == needle) : (to_lower_ascii(sel) == to_lower_ascii(needle));
        if (match) {
            code_edit->insert_text_at_caret(replace_edit->get_text());
        }
    }
    find_next(false);
}

void ScriptEditorDock::replace_all() {
    if (!code_edit || !find_edit || !replace_edit) return;
    String needle = find_edit->get_text();
    if (needle.empty()) return;

    code_edit->replace_all_text(needle, replace_edit->get_text(), find_case_sensitive, find_whole_word);
    _update_find_match_count();
}

void ScriptEditorDock::_update_find_match_count() {
    if (!lbl_find_count || !code_edit || !find_edit) return;
    String raw_needle = find_edit->get_text();
    if (!find_bar_visible || raw_needle.empty()) {
        code_edit->set_search_highlight("", find_case_sensitive, find_whole_word);
        lbl_find_count->set_text("0/0");
        return;
    }

    code_edit->set_search_highlight(raw_needle, find_case_sensitive, find_whole_word);
    String needle = find_case_sensitive ? raw_needle : to_lower_ascii(raw_needle);

    size_t total_matches = 0;
    size_t active_match  = 0;
    size_t caret_l = code_edit->get_caret_line();
    size_t caret_c = code_edit->get_caret_column();

    for (size_t i = 0; i < code_edit->get_line_count(); ++i) {
        String raw_line = code_edit->get_line(i);
        String hay = find_case_sensitive ? raw_line : to_lower_ascii(raw_line);
        size_t pos = 0;
        while ((pos = hay.find(needle, pos)) != String::npos) {
            bool ok = true;
            if (find_whole_word) {
                bool l_ok = (pos == 0) || !is_ident_char_se(raw_line[pos - 1]);
                size_t ep = pos + raw_needle.size();
                bool r_ok = (ep >= raw_line.size()) || !is_ident_char_se(raw_line[ep]);
                ok = l_ok && r_ok;
            }
            if (ok) {
                total_matches++;
                if (i < caret_l || (i == caret_l && pos + raw_needle.size() <= caret_c)) {
                    active_match = total_matches;
                }
                pos += raw_needle.size();
            } else {
                pos++;
            }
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
    } else if (code_edit) {
        code_edit->set_search_highlight("");
        code_edit->grab_focus();
    }
    last_layout_size = Vector2(-1.0f, -1.0f);
    _update_responsive_layout();
}

void ScriptEditorDock::_toggle_goto_bar(bool p_show) {
    goto_bar_visible = p_show && (active_index >= 0);
    if (goto_hbox) goto_hbox->set_visible(goto_bar_visible);

    if (goto_bar_visible && goto_edit && code_edit) {
        lbl_goto_line->set_text("Ir a linea (1-" + std::to_string(code_edit->get_line_count()) + "):");
        goto_edit->set_text(std::to_string(code_edit->get_caret_line() + 1));
        goto_edit->grab_focus();
        goto_edit->select_all();
    } else if (!p_show && code_edit) {
        code_edit->grab_focus();
    }
    last_layout_size = Vector2(-1.0f, -1.0f);
    _update_responsive_layout();
}

void ScriptEditorDock::_apply_goto_line() {
    if (!code_edit || !goto_edit) {
        _toggle_goto_bar(false);
        return;
    }

    String raw = trim_se(goto_edit->get_text());
    if (!raw.empty()) {
        size_t target_line = 0;
        size_t target_col  = 0;
        size_t colon = raw.find(':');
        try {
            int ln = std::stoi(colon == String::npos ? raw : raw.substr(0, colon));
            target_line = (ln > 1) ? static_cast<size_t>(ln - 1) : 0;
            if (colon != String::npos && colon + 1 < raw.size()) {
                int cl = std::stoi(raw.substr(colon + 1));
                target_col = (cl > 1) ? static_cast<size_t>(cl - 1) : 0;
            }
            code_edit->set_caret_line(target_line);
            code_edit->set_caret_column(target_col);
            code_edit->center_viewport_to_caret();
        } catch (...) {}
    }

    _toggle_goto_bar(false);
    code_edit->grab_focus();
}

void ScriptEditorDock::begin_rename_symbol() {
    if (!code_edit || active_index < 0) return;
    String word = code_edit->get_word_under_caret();
    if (word.empty() || !is_ident_start_se(word[0]) || CodeHighlighter::is_cpp_keyword(word)) return;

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
    if (!code_edit || !rename_edit || rename_source_symbol.empty() || active_index < 0) {
        _toggle_rename_bar(false);
        return;
    }

    String next_name = trim_se(rename_edit->get_text());
    bool valid = !next_name.empty() && is_ident_start_se(next_name[0]) && !CodeHighlighter::is_cpp_keyword(next_name);
    for (char c : next_name) {
        if (!is_ident_char_se(c)) { valid = false; break; }
    }

    if (valid && next_name != rename_source_symbol) {
        // reemplaza primero en el documento activo preservando historial undo
        code_edit->replace_all_identifier(rename_source_symbol, next_name);
        OpenScript& active_doc = open_scripts[static_cast<size_t>(active_index)];
        active_doc.content = code_edit->get_text();

        // propaga al resto de scripts abiertos y archivos cpp del proyecto si esta activo
        if (rename_across_project) {
            workspace_index.ensure_indexed(active_doc.abs_path);
            std::unordered_set<String> open_paths;
            open_paths.insert(active_doc.abs_path);

            for (size_t i = 0; i < open_scripts.size(); ++i) {
                if (static_cast<int>(i) == active_index) continue;
                OpenScript& other = open_scripts[i];
                open_paths.insert(other.abs_path);
                if (other.language != CodeHighlighter::Language::Cpp) continue;

                size_t cnt = 0;
                String updated = TextEdit::replace_identifier_in_code(other.content, rename_source_symbol, next_name, &cnt);
                if (cnt > 0) {
                    other.content = std::move(updated);
                    other.dirty   = true;
                    workspace_index.reindex_file(other.abs_path, other.content);
                }
            }

            const String& proj_dir = workspace_index.get_project_dir();
            if (!proj_dir.empty()) {
                for (const String& code_path : workspace_index.get_code_files()) {
                    if (open_paths.count(code_path)) continue;
                    if (code_path.rfind(proj_dir, 0) != 0) continue;

                    String raw = FileAccess::get_file_as_string(code_path);
                    if (raw.empty() || raw.find(rename_source_symbol) == String::npos) continue;

                    size_t cnt = 0;
                    String updated = TextEdit::replace_identifier_in_code(raw, rename_source_symbol, next_name, &cnt);
                    if (cnt > 0 && FileAccess::store_string_atomic(code_path, updated)) {
                        workspace_index.reindex_file(code_path, updated);
                    }
                }
            }
            _rebuild_scripts_list();
        }

        doc_symbols = CodeHighlighter::extract_symbols(active_doc.language, active_doc.content, true);
        if (active_doc.language == CodeHighlighter::Language::Cpp) {
            workspace_index.reindex_file(active_doc.abs_path, active_doc.content);
        }
        _rebuild_methods_list();
    }

    rename_source_symbol.clear();
    _toggle_rename_bar(false);
    code_edit->grab_focus();
}

/*autocompletado*/

void ScriptEditorDock::_update_completion_popup(bool p_force) {
    if (!code_edit || !completion_popup || !code_edit->has_focus() || active_index < 0) return;

    const OpenScript& doc = open_scripts[static_cast<size_t>(active_index)];
    workspace_index.ensure_indexed(doc.abs_path);

    CodeCompletionResult res = workspace_index.build_completions(code_edit, doc.language, doc.abs_path, doc_symbols, p_force);
    if (res.items.empty()) {
        _hide_completion_popup();
        return;
    }

    last_completion_line    = code_edit->get_caret_line();
    completion_replace_from = res.replace_from;
    completion_replace_to   = res.replace_to;
    completion_popup->show_items(code_edit->get_caret_screen_position(), res.items);
}

void ScriptEditorDock::_hide_completion_popup() {
    if (completion_popup) completion_popup->set_visible(false);
}

void ScriptEditorDock::_accept_completion(const String& p_insert_text) {
    if (!code_edit || p_insert_text.empty()) return;

    size_t line = code_edit->get_caret_line();
    if (line == last_completion_line && completion_replace_to >= completion_replace_from) {
        code_edit->replace_range_in_line(line, completion_replace_from, completion_replace_to, p_insert_text);
    } else {
        code_edit->replace_word_prefix_at_caret(p_insert_text);
    }
    _hide_completion_popup();
    code_edit->grab_focus();
}

/*estado de barra superior y listas laterales*/

void ScriptEditorDock::_update_toolbar_state() {
    bool has_doc = (active_index >= 0 && active_index < static_cast<int>(open_scripts.size()));
    bool is_cpp  = has_doc && (open_scripts[static_cast<size_t>(active_index)].language == CodeHighlighter::Language::Cpp);

    if (btn_save)        btn_save->set_disabled(!has_doc);
    if (btn_find)        btn_find->set_disabled(!has_doc);
    if (btn_rename_sym)  btn_rename_sym->set_disabled(!has_doc);
    if (btn_goto_def)    btn_goto_def->set_disabled(!has_doc);
    if (btn_switch_pair) btn_switch_pair->set_disabled(!is_cpp);
    if (btn_close)       btn_close->set_disabled(!has_doc);
}

void ScriptEditorDock::_update_caret_label() {
    if (!lbl_caret_pos || !code_edit) return;
    size_t cl = code_edit->get_caret_line();
    size_t cc = code_edit->get_caret_column();

    lbl_caret_pos->set_text("Ln " + std::to_string(cl + 1) + ", Col " + std::to_string(cc + 1));

    int best_sym = -1;
    for (size_t i = 0; i < doc_symbols.size(); ++i) {
        if (doc_symbols[i].line <= cl) best_sym = static_cast<int>(i);
        else                           break;
    }
    if (best_sym != active_outline_symbol) {
        active_outline_symbol = best_sym;
        _rebuild_methods_list();
    }
}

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

    for (size_t i = 0; i < doc_symbols.size(); ++i) {
        const auto& sym = doc_symbols[i];
        if (!q.empty() && to_lower_ascii(sym.name).find(q) == String::npos) continue;

        String prefix = "[fn] ";
        if (sym.kind == CodeHighlighter::SymbolKind::Variable)      prefix = "[var] ";
        else if (sym.kind == CodeHighlighter::SymbolKind::Class ||
                 sym.kind == CodeHighlighter::SymbolKind::Struct)   prefix = "[cls] ";
        else if (sym.kind == CodeHighlighter::SymbolKind::Enum)     prefix = "[enm] ";
        else if (sym.kind == CodeHighlighter::SymbolKind::Macro)    prefix = "[mac] ";
        else if (sym.kind == CodeHighlighter::SymbolKind::Section)  prefix = "[sec] ";

        Button* btn = new Button("SEMethodItem_" + std::to_string(i));
        btn->set_font(FontResource::get_default_font(12));
        btn->set_text(prefix + sym.name);
        btn->set_custom_minimum_size(Vector2(0.0f, 22.0f));
        btn->set_size(Vector2(row_w, 22.0f));
        apply_flat_button_style(btn, static_cast<int>(i) == active_outline_symbol);

        size_t target_line = sym.line;
        btn->set_on_pressed([this, target_line]() {
            if (code_edit) {
                code_edit->set_caret_line(target_line);
                code_edit->center_viewport_to_caret();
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

    float inner_w = std::floor(std::max(260.0f, sz.x - PAD));
    float inner_h = std::floor(std::max(140.0f, sz.y - PAD));
    float body_h  = std::floor(std::max(100.0f, inner_h - BAR_H - 6.0f));

    toolbar_hbox->set_custom_minimum_size(Vector2(0.0f, BAR_H));
    toolbar_hbox->set_size(Vector2(inner_w, BAR_H));

    // reserva ancho fijo para controles de la barra superior y reparte el resto al titulo
    float fixed_bar = 68.0f + 60.0f + 80.0f + 54.0f + 58.0f + 58.0f + 88.0f + 28.0f + 28.0f + (6.0f * 9.0f);
    float title_w = std::floor(std::max(48.0f, inner_w - fixed_bar));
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
                  + (rename_bar_visible ? 30.0f : 0.0f)
                  + (goto_bar_visible ? 30.0f : 0.0f);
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
    if (goto_bar_visible) {
        goto_hbox->set_custom_minimum_size(Vector2(0.0f, 26.0f));
        goto_hbox->set_size(Vector2(right_w, 26.0f));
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
            const OpenScript& doc = open_scripts[static_cast<size_t>(active_index)];
            doc_symbols = CodeHighlighter::extract_symbols(doc.language, doc.content, true);
            _rebuild_methods_list();
        }
    }

    if (is_visible_in_tree()) {
        if (Input::is_key_just_pressed(Key::Escape)) {
            if (completion_popup && completion_popup->is_visible()) _hide_completion_popup();
            else if (goto_bar_visible)   _toggle_goto_bar(false);
            else if (rename_bar_visible) _toggle_rename_bar(false);
            else if (find_bar_visible)   _toggle_find_bar(false, false);
        }

        Interface* focused = Interface::get_focused_node();
        bool typing = (focused && Object::cast_to<LineEdit>(focused) != nullptr)
                   || (code_edit && code_edit->has_focus());
        if (!typing) {
            commands.poll_shortcuts();
        }
    }
}

/*registro de clase*/

void ScriptEditorDock::_bind_methods() {}