// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/docks/inspector_dock.h"
#include "editor/editor_theme.h"
#include "classes/interface/box_container.h"
#include "classes/interface/scroll_container.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/label.h"
#include "classes/interface/button.h"
#include "classes/interface/check_box.h"
#include "classes/interface/spin_box.h"
#include "classes/interface/option_button.h"
#include "classes/interface/color_picker_button.h"
#include "classes/interface/resource_picker.h"
#include "classes/resources/font_resource.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <memory>

/*ciclo de vida*/

InspectorDock::InspectorDock(const String& p_title)
    : EditorDock(p_title, "") {
    clear_placeholder();
    _build_ui();
    _rebuild_inspector();
}

void InspectorDock::_build_ui() {
    if (!content_vbox) return;
    content_vbox->set_separation(6.0f);

    lbl_header = new Label("InspHeaderLabel");
    lbl_header->set_text("Sin nodo seleccionado");
    lbl_header->set_font(FontResource::get_default_font(13));
    lbl_header->set_font_color(EditorTheme::TEXT_MAIN);
    lbl_header->set_vertical_alignment(Label::VALIGN_CENTER);
    lbl_header->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    content_vbox->add_child(lbl_header);

    filter_edit = new LineEdit("InspFilterEdit");
    filter_edit->set_placeholder_text("Filtrar propiedades...");
    filter_edit->set_style_normal(EditorTheme::input_normal());
    filter_edit->set_style_focus(EditorTheme::input_focus());
    filter_edit->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    content_vbox->add_child(filter_edit);

    props_scroll = new ScrollContainer("InspPropsScroll");
    props_scroll->set_horizontal_scroll_mode(ScrollContainer::ScrollMode::Disabled);
    content_vbox->add_child(props_scroll);

    props_vbox = new VBoxContainer("InspPropsVBox");
    props_vbox->set_separation(4.0f);
    props_scroll->add_child(props_vbox);

    filter_edit->connect("text_changed", [this](const std::vector<Variant>&) {
        _rebuild_inspector();
    });
}

/*inspeccion de nodos*/

void InspectorDock::inspect_node(Node* p_node) {
    if (target_node == p_node) return;
    target_node = p_node;
    _rebuild_inspector();
}

void InspectorDock::refresh() {
    _rebuild_inspector();
}

/*construccion dinamica por clase, grupo y subgrupo desde ClassDB*/

void InspectorDock::_rebuild_inspector() {
    clear_container_children(props_vbox);
    if (!props_vbox || !lbl_header) return;

    if (!target_node) {
        lbl_header->set_text("Sin nodo seleccionado");
        lbl_header->set_font_color(EditorTheme::TEXT_SECONDARY);

        Label* empty_lbl = new Label("InspEmptyLabel");
        empty_lbl->set_text("Selecciona un nodo en el arbol de Escena\npara editar sus propiedades.");
        empty_lbl->set_font(FontResource::get_default_font(12));
        empty_lbl->set_font_color(EditorTheme::TEXT_SECONDARY);
        empty_lbl->set_horizontal_alignment(Label::ALIGN_CENTER);
        empty_lbl->set_custom_minimum_size(Vector2(0.0f, 48.0f));
        props_vbox->add_child(empty_lbl);
        props_vbox->queue_sort();
        return;
    }

    String class_name = target_node->get_class_name();
    lbl_header->set_text(target_node->get_name() + "  (" + class_name + ")");
    lbl_header->set_font_color(EditorTheme::ACCENT_LIGHT);

    String query = filter_edit ? to_lower_ascii(filter_edit->get_text()) : "";
    float row_w = std::floor(std::max(160.0f, (props_scroll ? props_scroll->get_size().x : get_size().x) - 18.0f));

    auto sections = ClassDB::get_singleton().get_property_info_list(class_name);

    syncing_ui = true;
    for (const auto& [section_class, props] : sections) {
        std::vector<const PropertyInfo*> visible_props;
        for (const auto& prop : props) {
            if (!has_usage(prop.usage, PropertyUsage::Editor)) continue;
            if (!query.empty() && to_lower_ascii(prop.name).find(query) == String::npos &&
                to_lower_ascii(prop.group).find(query) == String::npos) {
                continue;
            }
            visible_props.push_back(&prop);
        }

        if (visible_props.empty()) continue;

        // Recuadro principal de clase (ej. Button, Interface, Node)
        _add_class_header(section_class, row_w);

        bool class_collapsed = query.empty() && (collapsed_sections.count(section_class) > 0);
        if (class_collapsed) continue;

        String current_group;
        String current_subgroup;

        for (const PropertyInfo* prop : visible_props) {
            // Cabecera desplegable de grupo (ej. Layout, Theme Overrides)
            if (prop->group != current_group) {
                current_group = prop->group;
                current_subgroup.clear();
                if (!current_group.empty()) {
                    _add_group_header(section_class + "::" + current_group, current_group, row_w, false);
                }
            }

            String group_key = section_class + "::" + current_group;
            if (!current_group.empty() && query.empty() && collapsed_sections.count(group_key) > 0) {
                continue;
            }

            // Cabecera desplegable de subgrupo (ej. Transform, Fonts, Styles)
            if (prop->subgroup != current_subgroup) {
                current_subgroup = prop->subgroup;
                if (!current_subgroup.empty()) {
                    _add_group_header(group_key + "::" + current_subgroup, current_subgroup, row_w, true);
                }
            }

            String subgroup_key = group_key + "::" + current_subgroup;
            if (!current_subgroup.empty() && query.empty() && collapsed_sections.count(subgroup_key) > 0) {
                continue;
            }

            float indent = (!current_subgroup.empty()) ? 14.0f : (!current_group.empty() ? 6.0f : 0.0f);
            _add_property_row(*prop, row_w, indent);
        }
    }
    syncing_ui = false;

    props_vbox->queue_sort();
    queue_redraw();
}

void InspectorDock::_add_class_header(const String& p_class_name, float p_row_w) {
    bool is_collapsed = (collapsed_sections.count(p_class_name) > 0);

    Button* header_btn = new Button("InspClass_" + p_class_name);
    header_btn->set_font(FontResource::get_default_font(12));
    header_btn->set_text((is_collapsed ? ">  " : "v  ") + p_class_name);
    header_btn->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    header_btn->set_size(Vector2(p_row_w, 26.0f));
    _style_class_button(header_btn);

    header_btn->set_on_pressed([this, p_class_name]() {
        if (collapsed_sections.count(p_class_name)) collapsed_sections.erase(p_class_name);
        else                                        collapsed_sections.insert(p_class_name);
        _rebuild_inspector();
    });

    props_vbox->add_child(header_btn);
}

void InspectorDock::_add_group_header(const String& p_key, const String& p_label, float p_row_w, bool p_is_subgroup) {
    bool is_collapsed = (collapsed_sections.count(p_key) > 0);

    Button* grp_btn = new Button("InspGrp_" + p_key);
    grp_btn->set_font(FontResource::get_default_font(12));
    String prefix = p_is_subgroup ? (is_collapsed ? "   > " : "   v ") : (is_collapsed ? "> " : "v ");
    grp_btn->set_text(prefix + p_label);
    grp_btn->set_custom_minimum_size(Vector2(0.0f, 22.0f));
    grp_btn->set_size(Vector2(p_row_w, 22.0f));
    _style_group_button(grp_btn, p_is_subgroup);

    grp_btn->set_on_pressed([this, p_key]() {
        if (collapsed_sections.count(p_key)) collapsed_sections.erase(p_key);
        else                                 collapsed_sections.insert(p_key);
        _rebuild_inspector();
    });

    props_vbox->add_child(grp_btn);
}

void InspectorDock::_add_property_row(const PropertyInfo& p_prop, float p_row_w, float p_indent) {
    float avail_w  = std::max(120.0f, p_row_w - p_indent);
    float label_w  = std::floor(avail_w * 0.42f);
    float editor_w = std::floor(std::max(80.0f, avail_w - label_w - 6.0f));

    Interface* editor = _create_editor_widget(p_prop, editor_w);
    if (!editor) return;

    float row_h = std::max(26.0f, editor->get_custom_minimum_size().y);

    HBoxContainer* row = new HBoxContainer("InspRow_" + p_prop.name);
    row->set_separation(6.0f);
    row->set_custom_minimum_size(Vector2(0.0f, row_h));
    row->set_size(Vector2(p_row_w, row_h));

    Label* name_lbl = new Label("InspLbl_" + p_prop.name);
    String pad_str(static_cast<size_t>(p_indent > 0.0f ? (p_indent > 8.0f ? 3 : 1) : 0), ' ');
    name_lbl->set_text(pad_str + _prettify_name(p_prop.name));
    name_lbl->set_font(FontResource::get_default_font(12));
    name_lbl->set_font_color(EditorTheme::TEXT_SECONDARY);
    name_lbl->set_vertical_alignment(Label::VALIGN_CENTER);
    name_lbl->set_custom_minimum_size(Vector2(label_w + p_indent, row_h));
    name_lbl->set_size(Vector2(label_w + p_indent, row_h));
    row->add_child(name_lbl);

    row->add_child(editor);
    props_vbox->add_child(row);
}

/*fabrica de editores por tipo de propiedad*/

Interface* InspectorDock::_create_editor_widget(const PropertyInfo& p_prop, float p_editor_w) {
    if (!target_node) return nullptr;

    const auto& db = ClassDB::get_singleton();
    String class_name = target_node->get_class_name();
    std::vector<String> args = db.get_property_args(target_node, class_name, p_prop.name);
    String prop_name = p_prop.name;
    bool read_only = has_usage(p_prop.usage, PropertyUsage::ReadOnly);

    switch (p_prop.type) {
        case PropertyType::Bool: {
            CheckBox* cb = new CheckBox("InspCB_" + prop_name);
            cb->set_text("Activado");
            cb->set_font(FontResource::get_default_font(12));
            cb->set_box_size(16.0f);
            cb->set_disabled(read_only);
            cb->set_custom_minimum_size(Vector2(p_editor_w, 26.0f));
            cb->set_size(Vector2(p_editor_w, 26.0f));
            bool current = (!args.empty() && (args[0] == "true" || args[0] == "1"));
            cb->set_button_pressed(current);

            cb->set_on_toggled([this, prop_name](bool p_val) {
                _apply_property(prop_name, { p_val ? "true" : "false" });
            });
            return cb;
        }

        case PropertyType::Int:
        case PropertyType::Float: {
            bool is_int = (p_prop.type == PropertyType::Int);
            SpinBox* sb = new SpinBox("InspSB_" + prop_name);
            sb->set_font(FontResource::get_default_font(12));
            sb->set_min(-100000.0);
            sb->set_max(100000.0);
            sb->set_step(is_int ? 1.0 : 0.1);
            sb->set_rounded(is_int);
            sb->set_editable(!read_only);
            sb->set_value(_parse_double(args, 0, 0.0));
            sb->set_custom_minimum_size(Vector2(p_editor_w, 26.0f));
            sb->set_size(Vector2(p_editor_w, 26.0f));

            sb->set_on_value_changed([this, prop_name, is_int](double p_val) {
                String s = is_int ? std::to_string(static_cast<int64_t>(std::round(p_val))) : std::to_string(p_val);
                _apply_property(prop_name, { s });
            });
            return sb;
        }

        case PropertyType::String: {
            LineEdit* le = new LineEdit("InspLE_" + prop_name);
            le->set_style_normal(EditorTheme::input_normal());
            le->set_style_focus(EditorTheme::input_focus());
            le->set_editable(!read_only);
            le->set_text(args.empty() ? "" : args[0]);
            le->set_custom_minimum_size(Vector2(p_editor_w, 26.0f));
            le->set_size(Vector2(p_editor_w, 26.0f));

            le->connect("text_changed", [this, prop_name, le](const std::vector<Variant>&) {
                _apply_property(prop_name, { le->get_text() });
            });
            le->connect("text_submitted", [this, prop_name, le](const std::vector<Variant>&) {
                _apply_property(prop_name, { le->get_text() });
            });
            return le;
        }

        case PropertyType::Vector2:
        case PropertyType::Vector2i: {
            bool is_int = (p_prop.type == PropertyType::Vector2i);
            VBoxContainer* vec_box = new VBoxContainer("InspVec_" + prop_name);
            vec_box->set_separation(3.0f);
            vec_box->set_custom_minimum_size(Vector2(p_editor_w, 55.0f));
            vec_box->set_size(Vector2(p_editor_w, 55.0f));

            auto state = std::make_shared<std::pair<double, double>>(
                _parse_double(args, 0, 0.0),
                _parse_double(args, 1, 0.0)
            );

            auto make_axis = [&](const String& p_axis, double p_init, bool p_is_x) {
                SpinBox* sb = new SpinBox("InspVec_" + prop_name + "_" + p_axis);
                sb->set_font(FontResource::get_default_font(12));
                sb->set_prefix(p_axis + ": ");
                sb->set_min(-100000.0);
                sb->set_max(100000.0);
                sb->set_step(1.0);
                sb->set_rounded(is_int);
                sb->set_editable(!read_only);
                sb->set_value(p_init);
                sb->set_custom_minimum_size(Vector2(p_editor_w, 26.0f));
                sb->set_size(Vector2(p_editor_w, 26.0f));

                sb->set_on_value_changed([this, prop_name, is_int, state, p_is_x](double p_val) {
                    if (p_is_x) state->first = p_val;
                    else        state->second = p_val;

                    String sx = is_int ? std::to_string(static_cast<int64_t>(std::round(state->first)))  : std::to_string(state->first);
                    String sy = is_int ? std::to_string(static_cast<int64_t>(std::round(state->second))) : std::to_string(state->second);
                    _apply_property(prop_name, { sx, sy });
                });
                return sb;
            };

            vec_box->add_child(make_axis("X", state->first, true));
            vec_box->add_child(make_axis("Y", state->second, false));
            return vec_box;
        }

        case PropertyType::Rect2: {
            VBoxContainer* rect_box = new VBoxContainer("InspRect_" + prop_name);
            rect_box->set_separation(3.0f);
            rect_box->set_custom_minimum_size(Vector2(p_editor_w, 55.0f));
            rect_box->set_size(Vector2(p_editor_w, 55.0f));

            auto state = std::make_shared<std::vector<double>>(std::vector<double>{
                _parse_double(args, 0, 0.0), _parse_double(args, 1, 0.0),
                _parse_double(args, 2, 0.0), _parse_double(args, 3, 0.0)
            });

            float half_w = std::floor(std::max(44.0f, (p_editor_w - 4.0f) * 0.5f));
            auto make_comp = [&](const String& p_lbl, size_t p_idx) {
                SpinBox* sb = new SpinBox("InspRect_" + prop_name + "_" + p_lbl);
                sb->set_font(FontResource::get_default_font(11));
                sb->set_prefix(p_lbl + ":");
                sb->set_step(1.0);
                sb->set_editable(!read_only);
                sb->set_value((*state)[p_idx]);
                sb->set_custom_minimum_size(Vector2(half_w, 26.0f));
                sb->set_size(Vector2(half_w, 26.0f));

                sb->set_on_value_changed([this, prop_name, state, p_idx](double p_val) {
                    (*state)[p_idx] = p_val;
                    _apply_property(prop_name, {
                        std::to_string((*state)[0]), std::to_string((*state)[1]),
                        std::to_string((*state)[2]), std::to_string((*state)[3])
                    });
                });
                return sb;
            };

            HBoxContainer* row_pos = new HBoxContainer("InspRectPos_" + prop_name);
            row_pos->set_separation(4.0f);
            row_pos->add_child(make_comp("X", 0));
            row_pos->add_child(make_comp("Y", 1));

            HBoxContainer* row_sz = new HBoxContainer("InspRectSz_" + prop_name);
            row_sz->set_separation(4.0f);
            row_sz->add_child(make_comp("W", 2));
            row_sz->add_child(make_comp("H", 3));

            rect_box->add_child(row_pos);
            rect_box->add_child(row_sz);
            return rect_box;
        }

        case PropertyType::Color: {
            ColorPickerButton* cpb = new ColorPickerButton("InspColor_" + prop_name);
            cpb->set_edit_alpha(p_prop.hint != PropertyHint::ColorNoAlpha);
            cpb->set_disabled(read_only);
            cpb->set_pick_color(Color(
                static_cast<float>(_parse_double(args, 0, 1.0)),
                static_cast<float>(_parse_double(args, 1, 1.0)),
                static_cast<float>(_parse_double(args, 2, 1.0)),
                static_cast<float>(_parse_double(args, 3, 1.0))
            ));
            cpb->set_custom_minimum_size(Vector2(p_editor_w, 26.0f));
            cpb->set_size(Vector2(p_editor_w, 26.0f));

            cpb->set_on_color_changed([this, prop_name](Color p_c) {
                _apply_property(prop_name, {
                    std::to_string(p_c.r), std::to_string(p_c.g),
                    std::to_string(p_c.b), std::to_string(p_c.a)
                });
            });
            return cpb;
        }

        case PropertyType::Enum: {
            if (!p_prop.hint_string.empty()) {
                OptionButton* ob = new OptionButton("InspEnum_" + prop_name);
                ob->set_font(FontResource::get_default_font(12));
                ob->set_disabled(read_only);
                ob->populate_from_enum(class_name, p_prop.hint_string);
                ob->set_custom_minimum_size(Vector2(p_editor_w, 26.0f));
                ob->set_size(Vector2(p_editor_w, 26.0f));

                int64_t cur_val = static_cast<int64_t>(std::round(_parse_double(args, 0, 0.0)));
                for (int i = 0; i < ob->get_item_count(); ++i) {
                    if (ob->get_item_id(i) == cur_val) {
                        ob->select(i);
                        break;
                    }
                }

                ob->set_on_item_selected([this, prop_name, ob](int p_idx) {
                    _apply_property(prop_name, { std::to_string(ob->get_item_id(p_idx)) });
                });
                return ob;
            }

            SpinBox* sb = new SpinBox("InspEnumInt_" + prop_name);
            sb->set_font(FontResource::get_default_font(12));
            sb->set_min(0.0);
            sb->set_max(64.0);
            sb->set_step(1.0);
            sb->set_rounded(true);
            sb->set_editable(!read_only);
            sb->set_value(_parse_double(args, 0, 0.0));
            sb->set_custom_minimum_size(Vector2(p_editor_w, 26.0f));
            sb->set_size(Vector2(p_editor_w, 26.0f));

            sb->set_on_value_changed([this, prop_name](double p_val) {
                _apply_property(prop_name, { std::to_string(static_cast<int64_t>(std::round(p_val))) });
            });
            return sb;
        }

        case PropertyType::Resource:
        default: {
            ResourcePicker* rp = new ResourcePicker("InspRes_" + prop_name);
            rp->set_font(FontResource::get_default_font(12));
            rp->set_base_type(p_prop.hint_string.empty() ? "Resource" : p_prop.hint_string);
            rp->set_editable(!read_only);
            rp->set_resource_path((!args.empty() && args[0] != "null") ? args[0] : "");
            rp->set_custom_minimum_size(Vector2(p_editor_w, 26.0f));
            rp->set_size(Vector2(p_editor_w, 26.0f));

            rp->set_on_resource_changed([this, prop_name](const String& p_path) {
                if (p_path.empty()) {
                    _apply_property(prop_name, { "null" });
                } else {
                    _apply_property(prop_name, { resolve_res_path(p_path) });
                }
            });
            return rp;
        }
    }
}

void InspectorDock::_apply_property(const String& p_prop_name, const std::vector<String>& p_args) {
    if (syncing_ui || !target_node) return;

    ClassDB::get_singleton().set_property(target_node, target_node->get_class_name(), p_prop_name, p_args);

    if (p_prop_name == "name" && lbl_header) {
        lbl_header->set_text(target_node->get_name() + "  (" + target_node->get_class_name() + ")");
    }

    if (on_property_changed_cb) {
        on_property_changed_cb(target_node, p_prop_name);
    }
}

/*layout adaptable y procesamiento*/

void InspectorDock::_update_responsive_layout() {
    if (!lbl_header || !filter_edit || !props_scroll) return;

    Vector2 sz = get_size();
    if (sz.x <= 1.0f || sz.y <= 1.0f || sz == last_layout_size) return;
    last_layout_size = sz;

    float inner_w  = std::floor(std::max(140.0f, sz.x - 20.0f));
    float inner_h  = std::floor(std::max(100.0f, sz.y - 20.0f));
    float scroll_h = std::floor(std::max(40.0f,  inner_h - 26.0f - 26.0f - 12.0f));

    lbl_header->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    lbl_header->set_size(Vector2(inner_w, 26.0f));

    filter_edit->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    filter_edit->set_size(Vector2(inner_w, 26.0f));

    props_scroll->set_custom_minimum_size(Vector2(0.0f, scroll_h));
    props_scroll->set_size(Vector2(inner_w, scroll_h));

    _rebuild_inspector();
    content_vbox->queue_sort();
}

void InspectorDock::_process(float p_delta) {
    EditorDock::_process(p_delta);
    _update_responsive_layout();
}

/*utilidades de formato y estilo*/

String InspectorDock::_prettify_name(const String& p_snake) {
    String out;
    out.reserve(p_snake.size());
    bool cap_next = true;
    for (char c : p_snake) {
        if (c == '_') {
            out.push_back(' ');
            cap_next = true;
        } else if (cap_next) {
            out.push_back(static_cast<char>(std::toupper(static_cast<unsigned char>(c))));
            cap_next = false;
        } else {
            out.push_back(c);
        }
    }
    return out;
}

double InspectorDock::_parse_double(const std::vector<String>& p_args, size_t p_idx, double p_default) {
    if (p_idx >= p_args.size()) return p_default;
    try { return std::stod(p_args[p_idx]); } catch (...) { return p_default; }
}

void InspectorDock::_style_class_button(Button* p_btn) {
    if (!p_btn) return;
    p_btn->set_style_normal(EditorTheme::make_flat(Color(0.16f, 0.20f, 0.28f, 1.0f), EditorTheme::ACCENT_MID, 1.0f, 4.0f));
    p_btn->set_style_hover(EditorTheme::make_flat(EditorTheme::SURFACE_HOVER, EditorTheme::ACCENT_LIGHT, 1.0f, 4.0f));
    p_btn->set_style_pressed(EditorTheme::make_flat(EditorTheme::ACCENT_DARK, EditorTheme::ACCENT_LIGHT, 1.0f, 4.0f));
    p_btn->set_style_focus(EditorTheme::button_focus());
}

void InspectorDock::_style_group_button(Button* p_btn, bool p_is_subgroup) {
    if (!p_btn) return;
    Color bg = p_is_subgroup ? Color(0.10f, 0.12f, 0.16f, 1.0f) : Color(0.12f, 0.14f, 0.19f, 1.0f);
    p_btn->set_style_normal(EditorTheme::make_flat(bg, EditorTheme::BORDER_SUBTLE, 1.0f, 2.0f));
    p_btn->set_style_hover(EditorTheme::make_flat(EditorTheme::SURFACE_HOVER, EditorTheme::BORDER_SUBTLE, 1.0f, 2.0f));
    p_btn->set_style_pressed(EditorTheme::make_flat(EditorTheme::SURFACE_ACTIVE, EditorTheme::ACCENT_MID, 1.0f, 2.0f));
    p_btn->set_style_focus(EditorTheme::button_focus());
}

/*registro de clase*/

void InspectorDock::_bind_methods() {}