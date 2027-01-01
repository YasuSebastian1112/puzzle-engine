// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/settings_dialog.h"
#include "editor/editor_theme.h"
#include "core/class_db.h"
#include "core/project_settings.h"
#include "globals/input/input.h"
#include "globals/rendering_global/rendering_global.h"
#include "classes/extra/file_dialog.h"
#include "classes/interface/interface.h"
#include "classes/interface/margin_container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/split_container.h"
#include "classes/interface/scroll_container.h"
#include "classes/interface/label.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/button.h"
#include "classes/interface/option_button.h"
#include "classes/interface/color_picker_button.h"
#include "classes/resources/font_resource.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <sstream>

/*utilidades internas*/

static String to_lower_sd(const String& p_str) {
    String out = p_str;
    for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

/*ciclo de vida*/

SettingsDialog::SettingsDialog() : Window() {}

SettingsDialog::~SettingsDialog() {
    set_frame_callback(nullptr);
    if (path_dialog) {
        RenderingGlobal::get().destroy_window(path_dialog);
        path_dialog.reset();
    }
    delete ui_root;
    ui_root = nullptr;
}

bool SettingsDialog::popup(ConfigSchema p_schema, const Size2i& p_size, const Point2i& p_pos) {
    schema = std::move(p_schema);
    dirty = false;
    search_query.clear();

    auto secs = schema.get_sections();
    active_section = secs.empty() ? "" : secs[0].first;

    if (!ui_built) {
        if (!initialize(schema.title, p_size, p_pos, Window::Type::Editor)) {
            return false;
        }

        set_min_size(Size2i(620, 420));
        set_content_scale_mode(Viewport::StretchMode::Disabled);

        set_title_bar_gradient(EditorTheme::SURFACE, EditorTheme::BG_DARKEST, true);
        set_title_bar_border_color(EditorTheme::BORDER_SUBTLE);
        set_title_bar_text_color(EditorTheme::TEXT_MAIN);
        set_title_bar_button_hover_color(EditorTheme::SURFACE_HOVER);

        _build_ui();
        ui_built = true;

        set_frame_callback([this](double p_delta) {
            if (!ui_root) return;

            if (path_dialog && path_dialog->should_close()) {
                path_dialog.reset();
            }

            if (Input::is_key_just_pressed(Key::Escape)) {
                close();
                return;
            }

            Vector2 vp = get_viewport_size();
            if (ui_root->get_size() != vp) {
                ui_root->set_size(vp);
            }

            RenderingGeometry& geom = get_rendering_geometry();
            geom.set_logical_viewport_size(vp);

            ui_root->propagate_process(static_cast<float>(p_delta));
            if (_update_responsive_layout()) {
                ui_root->propagate_process(0.0f);
            }

            geom.draw_rect(Rect2(Vector2::ZERO, vp), EditorTheme::BG_DARK, true);
            ui_root->propagate_draw(&geom);
        });
    } else {
        set_title(schema.title);
    }

    if (search_edit) search_edit->set_text("");
    if (status_label) {
        status_label->set_text("Sin cambios pendientes.");
        status_label->set_font_color(EditorTheme::TEXT_SECONDARY);
    }

    _rebuild_sections();
    _rebuild_fields();

    if (ui_root) {
        last_layout_size = Vector2(-1.0f, -1.0f);
        _update_responsive_layout();
        ui_root->propagate_process(0.0f);
    }

    return true;
}

/*construccion de interfaz*/

void SettingsDialog::_build_ui() {
    Vector2 vp = get_viewport_size();
    ui_root = new Interface("SettingsDialogRoot");
    ui_root->set_size(vp);
    ui_root->set_mouse_filter(Interface::MouseFilter::Ignore);

    root_margin = new MarginContainer("SDRootMargin");
    root_margin->set_anchors_preset(Interface::LayoutPreset::FullRect);
    root_margin->set_margins(14.0f, 12.0f, 14.0f, 12.0f);
    ui_root->add_child(root_margin);

    main_vbox = new VBoxContainer("SDMainVBox");
    main_vbox->set_separation(10.0f);
    root_margin->add_child(main_vbox);

    // barra de busqueda de configuraciones
    search_edit = new LineEdit("SDSearchEdit");
    search_edit->set_placeholder_text("Filtrar configuraciones...");
    search_edit->set_style_normal(EditorTheme::input_normal());
    search_edit->set_style_focus(EditorTheme::input_focus());
    main_vbox->add_child(search_edit);

    // cuerpo dividido: secciones a la izquierda, campos generados a la derecha
    body_split = new HSplitContainer("SDBodySplit");
    body_split->set_split_offset(190.0f);
    body_split->set_dragger_thickness(8.0f);
    main_vbox->add_child(body_split);

    sections_scroll = new ScrollContainer("SDSectionsScroll");
    sections_scroll->set_horizontal_scroll_mode(ScrollContainer::ScrollMode::Disabled);
    body_split->add_child(sections_scroll);

    sections_vbox = new VBoxContainer("SDSectionsVBox");
    sections_vbox->set_separation(4.0f);
    sections_scroll->add_child(sections_vbox);

    fields_scroll = new ScrollContainer("SDFieldsScroll");
    fields_scroll->set_horizontal_scroll_mode(ScrollContainer::ScrollMode::Disabled);
    body_split->add_child(fields_scroll);

    fields_vbox = new VBoxContainer("SDFieldsVBox");
    fields_vbox->set_separation(8.0f);
    fields_scroll->add_child(fields_vbox);

    // barra inferior con estado y botones
    footer_hbox = new HBoxContainer("SDFooterHBox");
    footer_hbox->set_separation(10.0f);
    main_vbox->add_child(footer_hbox);

    status_label = new Label("SDStatusLabel");
    status_label->set_font(FontResource::get_default_font(12));
    status_label->set_font_color(EditorTheme::TEXT_SECONDARY);
    status_label->set_vertical_alignment(Label::VALIGN_CENTER);
    footer_hbox->add_child(status_label);

    btn_save = new Button("SDBtnSave");
    btn_save->set_text("Guardar");
    btn_save->set_custom_minimum_size(Vector2(110.0f, 32.0f));
    _apply_btn_style(btn_save, true);
    footer_hbox->add_child(btn_save);

    btn_close = new Button("SDBtnClose");
    btn_close->set_text("Cerrar");
    btn_close->set_custom_minimum_size(Vector2(100.0f, 32.0f));
    _apply_btn_style(btn_close, false);
    footer_hbox->add_child(btn_close);

    /*eventos*/

    search_edit->connect("text_changed", [this](const std::vector<Variant>&) {
        search_query = to_lower_sd(search_edit->get_text());
        _rebuild_fields();
    });

    btn_save->set_on_pressed([this]() { _save_and_notify(); });
    btn_close->set_on_pressed([this]() { close(); });
}

/*generacion automatica de secciones y campos*/

void SettingsDialog::_rebuild_sections() {
    if (!sections_vbox) return;
    _clear_children(sections_vbox);

    float side_w = std::floor(std::max(140.0f, sections_scroll->get_size().x - 12.0f));
    for (const auto& [sec_id, sec_label] : schema.get_sections()) {
        Button* btn = new Button("Sec_" + sec_id);
        btn->set_text(sec_label);
        btn->set_font(FontResource::get_default_font(13));
        btn->set_custom_minimum_size(Vector2(side_w, 30.0f));
        _apply_btn_style(btn, sec_id == active_section);

        btn->set_on_pressed([this, sec_id]() {
            active_section = sec_id;
            _rebuild_sections();
            _rebuild_fields();
        });
        sections_vbox->add_child(btn);
    }
}

void SettingsDialog::_rebuild_fields() {
    if (!fields_vbox) return;
    _clear_children(fields_vbox);

    float area_w = std::floor(std::max(360.0f, fields_scroll->get_size().x - 18.0f));
    float label_w = std::floor(area_w * 0.44f);
    float ctrl_w  = std::floor(std::max(150.0f, area_w - label_w - 10.0f));

    for (const SettingDef& def : schema.items) {
        // si hay busqueda filtra en todas las secciones; si no, muestra solo la seccion activa
        if (!search_query.empty()) {
            bool match = (to_lower_sd(def.label).find(search_query) != String::npos) ||
                         (to_lower_sd(def.key).find(search_query) != String::npos) ||
                         (to_lower_sd(def.section_label).find(search_query) != String::npos);
            if (!match) continue;
        } else if (def.section != active_section) {
            continue;
        }

        String cur_val = schema.get_value
            ? schema.get_value(def.section, def.key, def.default_value)
            : def.default_value;

        HBoxContainer* row = new HBoxContainer("Row_" + def.section + "_" + def.key);
        row->set_separation(10.0f);
        row->set_custom_minimum_size(Vector2(area_w, 32.0f));
        fields_vbox->add_child(row);

        Label* lbl = new Label("Lbl_" + def.key);
        lbl->set_text(def.label);
        lbl->set_font(FontResource::get_default_font(13));
        lbl->set_font_color(EditorTheme::TEXT_MAIN);
        lbl->set_vertical_alignment(Label::VALIGN_CENTER);
        lbl->set_custom_minimum_size(Vector2(label_w, 30.0f));
        row->add_child(lbl);

        // instancia el widget correspondiente segun SettingType
        switch (def.type) {
            case SettingType::Bool: {
                bool checked = (cur_val == "true" || cur_val == "1");
                Button* toggle = new Button("Bool_" + def.key);
                toggle->set_text(checked ? "Activado" : "Desactivado");
                toggle->set_custom_minimum_size(Vector2(ctrl_w, 30.0f));
                _apply_btn_style(toggle, checked);

                toggle->set_on_pressed([this, def, toggle]() {
                    String now = schema.get_value(def.section, def.key, def.default_value);
                    bool next = !(now == "true" || now == "1");
                    schema.set_value(def.section, def.key, next ? "true" : "false");
                    toggle->set_text(next ? "Activado" : "Desactivado");
                    _apply_btn_style(toggle, next);
                    _mark_dirty();
                });
                row->add_child(toggle);
                break;
            }

            case SettingType::Enum: {
                OptionButton* opt = new OptionButton("Enum_" + def.key);
                opt->set_custom_minimum_size(Vector2(ctrl_w, 30.0f));
                int selected_idx = 0;
                for (size_t i = 0; i < def.enum_options.size(); ++i) {
                    opt->add_item(def.enum_options[i]);
                    if (def.enum_as_string && def.enum_options[i] == cur_val) {
                        selected_idx = static_cast<int>(i);
                    }
                }
                if (!def.enum_as_string) {
                    try { selected_idx = std::stoi(cur_val); } catch (...) { selected_idx = 0; }
                }
                if (selected_idx >= 0 && selected_idx < static_cast<int>(def.enum_options.size())) {
                    opt->select(selected_idx);
                }
                opt->set_on_item_selected([this, def](int p_idx) {
                    if (def.enum_as_string && p_idx >= 0 && p_idx < static_cast<int>(def.enum_options.size())) {
                        schema.set_value(def.section, def.key, def.enum_options[static_cast<size_t>(p_idx)]);
                    } else {
                        schema.set_value(def.section, def.key, std::to_string(p_idx));
                    }
                    _mark_dirty();
                });
                row->add_child(opt);
                break;
            }

            case SettingType::Color: {
                ColorPickerButton* picker = new ColorPickerButton("Col_" + def.key);
                picker->set_pick_color(_parse_color(cur_val));
                picker->set_custom_minimum_size(Vector2(ctrl_w, 30.0f));
                picker->connect("color_changed", [this, def, picker](const std::vector<Variant>&) {
                    schema.set_value(def.section, def.key, _format_color(picker->get_pick_color()));
                    _mark_dirty();
                });
                row->add_child(picker);
                break;
            }

            case SettingType::Vector2: {
                Vector2 v = _parse_vector2(cur_val);
                HBoxContainer* vec_box = new HBoxContainer("Vec_" + def.key);
                vec_box->set_separation(6.0f);
                vec_box->set_custom_minimum_size(Vector2(ctrl_w, 30.0f));
                row->add_child(vec_box);

                float half_w = std::floor(std::max(60.0f, (ctrl_w - 6.0f) * 0.5f));
                LineEdit* edit_x = new LineEdit("VecX_" + def.key);
                edit_x->set_text(std::to_string(v.x));
                edit_x->set_style_normal(EditorTheme::input_normal());
                edit_x->set_style_focus(EditorTheme::input_focus());
                edit_x->set_custom_minimum_size(Vector2(half_w, 30.0f));
                vec_box->add_child(edit_x);

                LineEdit* edit_y = new LineEdit("VecY_" + def.key);
                edit_y->set_text(std::to_string(v.y));
                edit_y->set_style_normal(EditorTheme::input_normal());
                edit_y->set_style_focus(EditorTheme::input_focus());
                edit_y->set_custom_minimum_size(Vector2(half_w, 30.0f));
                vec_box->add_child(edit_y);

                auto commit_vec = [this, def, edit_x, edit_y](const std::vector<Variant>&) {
                    schema.set_value(def.section, def.key, edit_x->get_text() + " " + edit_y->get_text());
                    _mark_dirty();
                };
                edit_x->connect("text_changed", commit_vec);
                edit_y->connect("text_changed", commit_vec);
                break;
            }

            case SettingType::FilePath:
            case SettingType::DirPath: {
                HBoxContainer* path_box = new HBoxContainer("PathBox_" + def.key);
                path_box->set_separation(6.0f);
                path_box->set_custom_minimum_size(Vector2(ctrl_w, 30.0f));
                row->add_child(path_box);

                float edit_w = std::floor(std::max(100.0f, ctrl_w - 42.0f));
                LineEdit* edit = new LineEdit("PathEdit_" + def.key);
                edit->set_text(cur_val);
                edit->set_style_normal(EditorTheme::input_normal());
                edit->set_style_focus(EditorTheme::input_focus());
                edit->set_custom_minimum_size(Vector2(edit_w, 30.0f));
                edit->connect("text_changed", [this, def, edit](const std::vector<Variant>&) {
                    schema.set_value(def.section, def.key, edit->get_text());
                    _mark_dirty();
                });
                path_box->add_child(edit);

                Button* browse = new Button("Browse_" + def.key);
                browse->set_text("...");
                browse->set_custom_minimum_size(Vector2(36.0f, 30.0f));
                _apply_btn_style(browse, false);
                browse->set_on_pressed([this, def, edit]() { _open_path_picker(def, edit); });
                path_box->add_child(browse);
                break;
            }

            case SettingType::Int:
            case SettingType::Float:
            case SettingType::String:
            default: {
                LineEdit* edit = new LineEdit("Edit_" + def.key);
                edit->set_text(cur_val);
                edit->set_style_normal(EditorTheme::input_normal());
                edit->set_style_focus(EditorTheme::input_focus());
                edit->set_custom_minimum_size(Vector2(ctrl_w, 30.0f));
                edit->connect("text_changed", [this, def, edit](const std::vector<Variant>&) {
                    schema.set_value(def.section, def.key, edit->get_text());
                    _mark_dirty();
                });
                row->add_child(edit);
                break;
            }
        }
    }

    ui_root->queue_redraw();
}

void SettingsDialog::_open_path_picker(const SettingDef& p_def, LineEdit* p_target_edit) {
    if (path_dialog) {
        RenderingGlobal::get().destroy_window(path_dialog);
        path_dialog.reset();
    }

    path_dialog = std::make_shared<FileDialog>();
    if (p_def.type == SettingType::DirPath) {
        path_dialog->set_access(FileDialog::Access::Filesystem);
        path_dialog->set_file_mode(FileDialog::FileMode::OpenDir);
        path_dialog->set_on_dir_selected([this, p_def, p_target_edit](const String& p_dir) {
            if (p_target_edit) p_target_edit->set_text(p_dir);
            schema.set_value(p_def.section, p_def.key, p_dir);
            _mark_dirty();
        });
    } else {
        path_dialog->set_access(FileDialog::Access::Resources);
        path_dialog->set_file_mode(FileDialog::FileMode::OpenFile);
        if (!p_def.file_filter.empty()) {
            path_dialog->clear_filters();
            path_dialog->add_filter(p_def.file_filter, p_def.file_filter);
        }
        path_dialog->set_on_file_selected([this, p_def, p_target_edit](const String& p_file) {
            String localized = ProjectSettings::get().localize_path(p_file);
            if (p_target_edit) p_target_edit->set_text(localized);
            schema.set_value(p_def.section, p_def.key, localized);
            _mark_dirty();
        });
    }

    Point2i pos = get_position();
    if (path_dialog->popup(Size2i(820, 500), Point2i(pos.x + 28, pos.y + 28))) {
        RenderingGlobal::get().register_window(path_dialog);
    }
}

/*layout adaptable*/

bool SettingsDialog::_update_responsive_layout() {
    if (!ui_root || !root_margin || !main_vbox || !body_split) return false;

    Vector2 vp = get_viewport_size();
    float split_x = std::floor(body_split->get_clamped_split_offset());
    if (vp.x <= 1.0f || vp.y <= 1.0f) return false;
    if (vp == last_layout_size && split_x == last_split_offset) return false;

    last_layout_size = vp;
    last_split_offset = split_x;

    float content_w = std::floor(std::max(540.0f, vp.x - 28.0f));
    float content_h = std::floor(std::max(340.0f, vp.y - 24.0f));
    float body_h    = std::floor(std::max(200.0f, content_h - 32.0f - 34.0f - 20.0f));

    root_margin->set_size(vp);
    main_vbox->set_size(Vector2(content_w, content_h));

    search_edit->set_custom_minimum_size(Vector2(content_w, 30.0f));
    body_split->set_custom_minimum_size(Vector2(content_w, body_h));

    float sep = body_split->get_dragger_thickness();
    float left_w  = std::floor(std::clamp(split_x, 140.0f, std::max(140.0f, content_w - sep - 320.0f)));
    float right_w = std::floor(std::max(320.0f, content_w - left_w - sep));

    sections_scroll->set_custom_minimum_size(Vector2(left_w, body_h));
    fields_scroll->set_custom_minimum_size(Vector2(right_w, body_h));

    footer_hbox->set_custom_minimum_size(Vector2(content_w, 34.0f));
    float status_w = std::floor(std::max(120.0f, content_w - 110.0f - 100.0f - 20.0f));
    status_label->set_custom_minimum_size(Vector2(status_w, 32.0f));

    _rebuild_sections();
    _rebuild_fields();
    ui_root->queue_redraw();
    return true;
}

/*estado y guardado*/

void SettingsDialog::_mark_dirty() {
    dirty = true;
    if (status_label) {
        status_label->set_text("Hay cambios sin guardar.");
        status_label->set_font_color(EditorTheme::DETAIL_YELLOW);
    }
}

void SettingsDialog::_save_and_notify() {
    bool ok = schema.save ? schema.save() : true;
    if (ok) {
        dirty = false;
        if (status_label) {
            status_label->set_text("Configuracion guardada correctamente.");
            status_label->set_font_color(EditorTheme::DETAIL_GREEN);
        }
        if (on_saved_cb) on_saved_cb();
    } else if (status_label) {
        status_label->set_text("Error al guardar la configuracion.");
        status_label->set_font_color(EditorTheme::DETAIL_RED);
    }
}

/*utilidades estaticas*/

void SettingsDialog::_clear_children(Node* p_parent) {
    if (!p_parent) return;
    while (p_parent->get_child_count() > 0) {
        Node* c = p_parent->get_child(p_parent->get_child_count() - 1);
        p_parent->remove_child(c);
        delete c;
    }
}

void SettingsDialog::_apply_btn_style(Button* p_btn, bool p_accent) {
    if (!p_btn) return;
    if (p_accent) {
        p_btn->set_style_normal(EditorTheme::make_flat(EditorTheme::ACCENT_DARK, EditorTheme::ACCENT_MID, 1.0f, 6.0f));
        p_btn->set_style_hover(EditorTheme::make_flat(EditorTheme::ACCENT_MID, EditorTheme::ACCENT_LIGHT, 1.0f, 6.0f));
        p_btn->set_style_pressed(EditorTheme::make_flat(EditorTheme::ACCENT_LIGHT, EditorTheme::TEXT_MAIN, 1.0f, 6.0f));
    } else {
        p_btn->set_style_normal(EditorTheme::button_normal());
        p_btn->set_style_hover(EditorTheme::button_hover());
        p_btn->set_style_pressed(EditorTheme::button_pressed());
    }
    p_btn->set_style_disabled(EditorTheme::button_disabled());
    p_btn->set_style_focus(EditorTheme::button_focus());
}

Color SettingsDialog::_parse_color(const String& p_str) {
    if (p_str.empty()) return Color::black();
    if (p_str[0] == '#') return Color::from_hex(p_str);
    std::istringstream ss(p_str);
    float r = 0.0f, g = 0.0f, b = 0.0f, a = 1.0f;
    if (ss >> r >> g >> b) {
        if (!(ss >> a)) a = 1.0f;
        return Color(r, g, b, a);
    }
    return Color::black();
}

String SettingsDialog::_format_color(const Color& p_col) {
    return std::to_string(p_col.r) + " " + std::to_string(p_col.g) + " " +
           std::to_string(p_col.b) + " " + std::to_string(p_col.a);
}

Vector2 SettingsDialog::_parse_vector2(const String& p_str) {
    std::istringstream ss(p_str);
    float x = 0.0f, y = 0.0f;
    if (ss >> x >> y) return Vector2(x, y);
    return Vector2::ZERO;
}

void SettingsDialog::_bind_methods() {}