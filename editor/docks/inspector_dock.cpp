// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/docks/inspector_dock.h"
#include "editor/editor_theme.h"
#include "editor/editor_undo_redo.h"
#include "classes/interface/box_container.h"
#include "classes/interface/panel_container.h"
#include "classes/interface/scroll_container.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/label.h"
#include "classes/interface/button.h"
#include "classes/interface/check_box.h"
#include "classes/interface/spin_box.h"
#include "classes/interface/option_button.h"
#include "classes/interface/color_picker_button.h"
#include "classes/interface/resource_picker.h"
#include "classes/extra/file_dialog.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/style_box.h"
#include "classes/resources/texture.h"
#include "classes/resources/texture_2d.h"
#include "globals/rendering_global/rendering_global.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <memory>

/*previsualizacion visual de recursos en el sub-inspector*/

class ResourcePreviewWidget : public Interface {
    CLASS_TYPE(ResourcePreviewWidget, Interface);

public:
    Object* resource_obj = nullptr;

    ResourcePreviewWidget(const String& p_name = "ResourcePreview") : Interface(p_name) {
        set_custom_minimum_size(Vector2(100.0f, 64.0f));
    }

    virtual void _draw(RenderingGeometry* p_geometry) override {
        if (!p_geometry || !resource_obj) return;

        Rect2 rect = get_global_rect();
        Color mod  = get_global_modulate();
        if (rect.size.x <= 1.0f || rect.size.y <= 1.0f) return;

        p_geometry->push_clip_rect(rect);

        // para fuentes usa fondo oscuro liso; para stylebox y texture usa ajedrezado para notar transparencias
        if (FontResource* fnt = Object::cast_to<FontResource>(resource_obj)) {
            p_geometry->draw_rect(rect, Color(0.11f, 0.13f, 0.17f, 1.0f) * mod, true);

            String sample = "12AaBbCc";
            Vector2 ts = fnt->get_string_size(sample);
            fnt->draw_text(
                p_geometry,
                Vector2(
                    std::floor(rect.position.x + (rect.size.x - ts.x) * 0.5f),
                    std::floor(rect.position.y + (rect.size.y - ts.y) * 0.5f)
                ),
                sample,
                Color(0.95f, 0.96f, 0.98f, 1.0f) * mod
            );
        } else {
            constexpr float CELL = 8.0f;
            for (float y = rect.position.y; y < rect.position.y + rect.size.y; y += CELL) {
                int row = static_cast<int>((y - rect.position.y) / CELL);
                for (float x = rect.position.x; x < rect.position.x + rect.size.x; x += CELL) {
                    int col = static_cast<int>((x - rect.position.x) / CELL);
                    Color c = ((row + col) % 2 == 0)
                        ? Color(0.22f, 0.24f, 0.28f, 1.0f)
                        : Color(0.15f, 0.17f, 0.20f, 1.0f);
                    p_geometry->draw_rect(Rect2(x, y, CELL, CELL), c * mod, true);
                }
            }

            Rect2 inner(
                rect.position.x + 8.0f,
                rect.position.y + 8.0f,
                std::max(8.0f, rect.size.x - 16.0f),
                std::max(8.0f, rect.size.y - 16.0f)
            );

            if (StyleBox* sb = Object::cast_to<StyleBox>(resource_obj)) {
                sb->draw(p_geometry, inner, mod);
            } else if (Texture* tex = Object::cast_to<Texture>(resource_obj)) {
                if (tex->is_valid()) {
                    p_geometry->push_quad(
                        Vector2(inner.position.x, inner.position.y),
                        Vector2(inner.position.x + inner.size.x, inner.position.y),
                        Vector2(inner.position.x + inner.size.x, inner.position.y + inner.size.y),
                        Vector2(inner.position.x, inner.position.y + inner.size.y),
                        Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(1.0f, 1.0f), Vector2(0.0f, 1.0f),
                        Color::white() * mod,
                        tex->get_rid()
                    );
                }
            }
        }

        p_geometry->pop_clip_rect();
        p_geometry->draw_rect(rect, EditorTheme::BORDER_SUBTLE * mod, false, 1.0f);
    }
};

void ResourcePreviewWidget::_bind_methods() {}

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

    // barra de filtro con controles rapidos para expandir o colapsar todas las secciones
    filter_hbox = new HBoxContainer("InspFilterHBox");
    filter_hbox->set_separation(4.0f);
    content_vbox->add_child(filter_hbox);

    filter_edit = new LineEdit("InspFilterEdit");
    filter_edit->set_placeholder_text("Filtrar propiedades...");
    filter_edit->set_style_normal(EditorTheme::input_normal());
    filter_edit->set_style_focus(EditorTheme::input_focus());
    filter_edit->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    filter_hbox->add_child(filter_edit);

    btn_expand_all = new Button("InspBtnExpandAll");
    btn_expand_all->set_font(FontResource::get_default_font(12));
    btn_expand_all->set_text("+");
    btn_expand_all->set_custom_minimum_size(Vector2(24.0f, 26.0f));
    _style_small_button(btn_expand_all);
    filter_hbox->add_child(btn_expand_all);

    btn_collapse_all = new Button("InspBtnCollapseAll");
    btn_collapse_all->set_font(FontResource::get_default_font(12));
    btn_collapse_all->set_text("-");
    btn_collapse_all->set_custom_minimum_size(Vector2(24.0f, 26.0f));
    _style_small_button(btn_collapse_all);
    filter_hbox->add_child(btn_collapse_all);

    props_scroll = new ScrollContainer("InspPropsScroll");
    props_scroll->set_horizontal_scroll_mode(ScrollContainer::ScrollMode::Disabled);
    content_vbox->add_child(props_scroll);

    props_vbox = new VBoxContainer("InspPropsVBox");
    props_vbox->set_separation(4.0f);
    props_scroll->add_child(props_vbox);

    /*eventos*/

    filter_edit->connect("text_changed", [this](const std::vector<Variant>&) {
        _rebuild_inspector();
    });

    btn_expand_all->set_on_pressed([this]()   { expand_all_sections(); });
    btn_collapse_all->set_on_pressed([this]() { collapse_all_sections(); });
}

/*inspeccion de nodos*/

void InspectorDock::inspect_node(Node* p_node) {
    if (target_node == p_node) return;
    target_node = p_node;
    expanded_resources.clear();
    _rebuild_inspector();
}

void InspectorDock::refresh() {
    _rebuild_inspector();
}

void InspectorDock::expand_all_sections() {
    if (collapsed_sections.empty()) return;
    collapsed_sections.clear();
    _rebuild_inspector();
}

void InspectorDock::collapse_all_sections() {
    if (all_section_keys.empty()) return;
    for (const String& k : all_section_keys) {
        collapsed_sections.insert(k);
    }
    _rebuild_inspector();
}

/*construccion dinamica por clase, grupo y subgrupo desde classdb*/

void InspectorDock::_rebuild_inspector() {
    layout_entries.clear();
    all_section_keys.clear();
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
        if (props_scroll) props_scroll->queue_sort();
        return;
    }

    String class_name = target_node->get_class_name();
    lbl_header->set_text(target_node->get_name() + "  (" + class_name + ")");
    lbl_header->set_font_color(EditorTheme::ACCENT_LIGHT);

    String query = filter_edit ? to_lower_ascii(filter_edit->get_text()) : "";
    float row_w = std::floor(std::max(160.0f, (props_scroll ? props_scroll->get_size().x : get_size().x) - 18.0f));
    current_row_w = row_w;
    last_scroll_y = props_scroll ? props_scroll->get_scroll_vertical() : 0.0f;

    syncing_ui = true;
    _build_object_sections(target_node, props_vbox, row_w, 0.0f, "", query);
    if (Interface* ui = Object::cast_to<Interface>(target_node)) {
        _build_theme_overrides_section(ui, props_vbox, row_w, query);
    }
    syncing_ui = false;

    // marca el ancho inicial con el que fueron construidas todas las filas
    for (LayoutEntry& e : layout_entries) {
        e.last_width = row_w;
    }

    props_vbox->queue_sort();
    if (props_scroll) props_scroll->queue_sort();
    queue_redraw();
}

void InspectorDock::_build_object_sections(
    Object* p_obj,
    VBoxContainer* p_target_vbox,
    float p_row_w,
    float p_margin_offset,
    const String& p_key_prefix,
    const String& p_query
) {
    if (!p_obj || !p_target_vbox) return;

    auto sections = ClassDB::get_singleton().get_property_info_list(p_obj->get_class_name());

    for (const auto& [section_class, props] : sections) {
        std::vector<const PropertyInfo*> visible_props;
        for (const auto& prop : props) {
            if (!has_usage(prop.usage, PropertyUsage::Editor)) continue;
            if (!p_query.empty() && to_lower_ascii(prop.name).find(p_query) == String::npos &&
                to_lower_ascii(prop.group).find(p_query) == String::npos) {
                continue;
            }
            visible_props.push_back(&prop);
        }

        if (visible_props.empty()) continue;

        String class_key = p_key_prefix + section_class;
        _add_class_header(p_target_vbox, section_class, p_row_w, p_margin_offset);

        String current_group;
        String current_subgroup;

        for (const PropertyInfo* prop : visible_props) {
            bool group_matches_class = (prop->group == section_class);

            if (prop->group != current_group) {
                current_group = prop->group;
                current_subgroup.clear();
                if (!current_group.empty() && !group_matches_class) {
                    _add_group_header(p_target_vbox, class_key + "::" + current_group, current_group, p_row_w, p_margin_offset, false);
                }
            }

            String group_key = class_key + "::" + current_group;
            if (!current_group.empty() && !group_matches_class && p_query.empty() && collapsed_sections.count(group_key) > 0) {
                continue;
            }

            if (prop->subgroup != current_subgroup) {
                current_subgroup = prop->subgroup;
                if (!current_subgroup.empty()) {
                    _add_group_header(p_target_vbox, group_key + "::" + current_subgroup, current_subgroup, p_row_w, p_margin_offset, true);
                }
            }

            String subgroup_key = group_key + "::" + current_subgroup;
            if (!current_subgroup.empty() && p_query.empty() && collapsed_sections.count(subgroup_key) > 0) {
                continue;
            }

            float indent = (!current_subgroup.empty()) ? 14.0f
                         : ((!current_group.empty() && !group_matches_class) ? 6.0f : 0.0f);
            _add_property_row(p_obj, *prop, p_target_vbox, p_row_w, p_margin_offset, indent, p_key_prefix);
        }
    }
}

/*seccion dinamica de theme overrides*/

void InspectorDock::_build_theme_overrides_section(
    Interface* p_ui,
    VBoxContainer* p_target_vbox,
    float p_row_w,
    const String& p_query
) {
    if (!p_ui || !p_target_vbox) return;

    const auto& db = ClassDB::get_singleton();
    std::vector<ThemeItemInfo> all_items = db.get_theme_item_list(p_ui->get_class_name());
    if (all_items.empty()) return;

    static constexpr std::array<ThemeItemType, 6> k_types = {
        ThemeItemType::Color,
        ThemeItemType::Constant,
        ThemeItemType::Font,
        ThemeItemType::FontSize,
        ThemeItemType::Icon,
        ThemeItemType::StyleBox
    };

    bool any_visible = false;
    for (const auto& item : all_items) {
        String grp_low = to_lower_ascii(ClassDB::get_theme_item_group_name(item.type));
        if (p_query.empty() || to_lower_ascii(item.name).find(p_query) != String::npos ||
            grp_low.find(p_query) != String::npos || String("theme overrides").find(p_query) != String::npos) {
            any_visible = true;
            break;
        }
    }
    if (!any_visible) return;

    const String root_key = "ThemeOverrides";
    _add_group_header(p_target_vbox, root_key, "Theme Overrides", p_row_w, 0.0f, false);
    if (p_query.empty() && collapsed_sections.count(root_key) > 0) {
        return;
    }

    for (ThemeItemType t : k_types) {
        String group_label = ClassDB::get_theme_item_group_name(t);
        String group_low   = to_lower_ascii(group_label);

        std::vector<const ThemeItemInfo*> group_items;
        for (const auto& item : all_items) {
            if (item.type != t) continue;
            if (!p_query.empty() && to_lower_ascii(item.name).find(p_query) == String::npos &&
                group_low.find(p_query) == String::npos && String("theme overrides").find(p_query) == String::npos) {
                continue;
            }
            group_items.push_back(&item);
        }

        if (group_items.empty()) continue;

        String sub_key = root_key + "::" + group_label;
        _add_group_header(p_target_vbox, sub_key, group_label, p_row_w, 0.0f, true);
        if (p_query.empty() && collapsed_sections.count(sub_key) > 0) {
            continue;
        }

        for (const ThemeItemInfo* item : group_items) {
            _add_theme_override_row(p_ui, *item, p_target_vbox, p_row_w);
        }
    }
}

void InspectorDock::_add_theme_override_row(
    Interface* p_ui,
    const ThemeItemInfo& p_item,
    VBoxContainer* p_target_vbox,
    float p_row_w
) {
    if (!p_ui || !p_target_vbox) return;

    const String item_name = p_item.name;
    const String res_key   = String("ThemeOv::") + ClassDB::get_theme_override_prefix(p_item.type) + item_name;

    bool has_override = false;
    switch (p_item.type) {
        case ThemeItemType::Color:    has_override = p_ui->has_theme_color_override(item_name);     break;
        case ThemeItemType::Constant: has_override = p_ui->has_theme_constant_override(item_name);  break;
        case ThemeItemType::Font:     has_override = p_ui->has_theme_font_override(item_name);      break;
        case ThemeItemType::FontSize: has_override = p_ui->has_theme_font_size_override(item_name); break;
        case ThemeItemType::Icon:     has_override = p_ui->has_theme_icon_override(item_name);      break;
        case ThemeItemType::StyleBox: has_override = p_ui->has_theme_stylebox_override(item_name);  break;
    }

    constexpr float CHECK_W = 22.0f;
    float avail_w  = std::max(110.0f, p_row_w - CHECK_W - 12.0f);
    float label_w  = std::floor(avail_w * 0.42f);
    float editor_w = std::floor(std::max(80.0f, avail_w - label_w));

    HBoxContainer* row = new HBoxContainer("InspThemeRow_" + res_key);
    row->set_separation(6.0f);
    row->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    row->set_size(Vector2(p_row_w, 26.0f));

    CheckBox* toggle_cb = new CheckBox("InspThemeCB_" + res_key);
    toggle_cb->set_text("");
    toggle_cb->set_box_size(14.0f);
    toggle_cb->set_button_pressed(has_override);
    toggle_cb->set_custom_minimum_size(Vector2(CHECK_W, 26.0f));
    toggle_cb->set_size(Vector2(CHECK_W, 26.0f));
    toggle_cb->set_on_toggled([this, p_ui, p_item, item_name, res_key](bool p_enabled) {
        if (syncing_ui || !p_ui) return;

        if (p_enabled) {
            switch (p_item.type) {
                case ThemeItemType::Color:
                    p_ui->add_theme_color_override(item_name, p_ui->get_theme_color(item_name));
                    break;
                case ThemeItemType::Constant:
                    p_ui->add_theme_constant_override(item_name, p_ui->get_theme_constant(item_name));
                    break;
                case ThemeItemType::Font:
                    p_ui->add_theme_font_override(item_name, p_ui->get_theme_font(item_name));
                    break;
                case ThemeItemType::FontSize:
                    p_ui->add_theme_font_size_override(item_name, p_ui->get_theme_font_size(item_name));
                    break;
                case ThemeItemType::Icon:
                    p_ui->add_theme_icon_override(item_name, p_ui->get_theme_icon(item_name));
                    break;
                case ThemeItemType::StyleBox: {
                    Ref<StyleBox> cur = p_ui->get_theme_stylebox(item_name);
                    if (!cur.is_valid()) cur = Ref<StyleBox>(new StyleBoxFlat());
                    p_ui->add_theme_stylebox_override(item_name, cur);
                    break;
                }
            }
        } else {
            switch (p_item.type) {
                case ThemeItemType::Color:    p_ui->remove_theme_color_override(item_name);     break;
                case ThemeItemType::Constant: p_ui->remove_theme_constant_override(item_name);  break;
                case ThemeItemType::Font:     p_ui->remove_theme_font_override(item_name);      break;
                case ThemeItemType::FontSize: p_ui->remove_theme_font_size_override(item_name); break;
                case ThemeItemType::Icon:     p_ui->remove_theme_icon_override(item_name);      break;
                case ThemeItemType::StyleBox: p_ui->remove_theme_stylebox_override(item_name);  break;
            }
            expanded_resources.erase(res_key);
        }

        _notify_target_modified(item_name);
        _rebuild_inspector();
    });
    row->add_child(toggle_cb);

    Label* name_lbl = new Label("InspThemeLbl_" + res_key);
    name_lbl->set_text(_prettify_name(item_name));
    name_lbl->set_font(FontResource::get_default_font(12));
    name_lbl->set_font_color(has_override ? EditorTheme::TEXT_MAIN : EditorTheme::TEXT_SECONDARY);
    name_lbl->set_vertical_alignment(Label::VALIGN_CENTER);
    name_lbl->set_custom_minimum_size(Vector2(label_w, 26.0f));
    name_lbl->set_size(Vector2(label_w, 26.0f));
    row->add_child(name_lbl);

    Interface* editor = nullptr;
    Object* resolved_res_obj = nullptr;

    switch (p_item.type) {
        case ThemeItemType::Color: {
            ColorPickerButton* cpb = new ColorPickerButton("InspThemeCol_" + res_key);
            cpb->set_edit_alpha(true);
            cpb->set_pick_color(p_ui->get_theme_color(item_name));
            cpb->set_custom_minimum_size(Vector2(editor_w, 26.0f));
            cpb->set_size(Vector2(editor_w, 26.0f));
            cpb->set_on_color_changed([this, p_ui, item_name](Color p_c) {
                if (syncing_ui || !p_ui) return;
                bool had_ov = p_ui->has_theme_color_override(item_name);
                Color old_c = p_ui->get_theme_color(item_name);
                if (had_ov && old_c == p_c) return;

                auto apply_col = [this, p_ui, item_name](bool p_set, Color p_val, bool p_rebuild) {
                    if (p_set) p_ui->add_theme_color_override(item_name, p_val);
                    else       p_ui->remove_theme_color_override(item_name);
                    _notify_target_modified(item_name);
                    if (p_rebuild) _queue_rebuild();
                };

                if (undo_redo && !undo_redo->is_executing()) {
                    apply_col(true, p_c, !had_ov);
                    undo_redo->commit_action(
                        "Override Color " + _prettify_name(item_name),
                        [=]() { apply_col(true, p_c, true); },
                        [=]() { apply_col(had_ov, old_c, true); },
                        false
                    );
                } else {
                    apply_col(true, p_c, !had_ov);
                }
            });
            editor = cpb;
            break;
        }

        case ThemeItemType::Constant:
        case ThemeItemType::FontSize: {
            bool is_font_size = (p_item.type == ThemeItemType::FontSize);
            SpinBox* sb = new SpinBox("InspThemeInt_" + res_key);
            sb->set_font(FontResource::get_default_font(12));
            sb->set_min(is_font_size ? 1.0 : -10000.0);
            sb->set_max(is_font_size ? 256.0 : 10000.0);
            sb->set_step(1.0);
            sb->set_rounded(true);
            sb->set_value(is_font_size ? p_ui->get_theme_font_size(item_name) : p_ui->get_theme_constant(item_name));
            sb->set_custom_minimum_size(Vector2(editor_w, 26.0f));
            sb->set_size(Vector2(editor_w, 26.0f));
            sb->set_on_value_changed([this, p_ui, item_name, is_font_size](double p_val) {
                if (syncing_ui || !p_ui) return;
                int v = static_cast<int>(std::round(p_val));
                bool had_ov = is_font_size ? p_ui->has_theme_font_size_override(item_name) : p_ui->has_theme_constant_override(item_name);
                int old_v   = is_font_size ? p_ui->get_theme_font_size(item_name) : p_ui->get_theme_constant(item_name);
                if (had_ov && old_v == v) return;

                auto apply_int = [this, p_ui, item_name, is_font_size](bool p_set, int p_v, bool p_rebuild) {
                    if (p_set) {
                        if (is_font_size) p_ui->add_theme_font_size_override(item_name, p_v);
                        else              p_ui->add_theme_constant_override(item_name, p_v);
                    } else {
                        if (is_font_size) p_ui->remove_theme_font_size_override(item_name);
                        else              p_ui->remove_theme_constant_override(item_name);
                    }
                    _notify_target_modified(item_name);
                    if (p_rebuild) _queue_rebuild();
                };

                if (undo_redo && !undo_redo->is_executing()) {
                    apply_int(true, v, !had_ov);
                    undo_redo->commit_action(
                        "Override " + _prettify_name(item_name),
                        [=]() { apply_int(true, v, true); },
                        [=]() { apply_int(had_ov, old_v, true); },
                        false
                    );
                } else {
                    apply_int(true, v, !had_ov);
                }
            });
            editor = sb;
            break;
        }

        case ThemeItemType::Font:
        case ThemeItemType::Icon:
        case ThemeItemType::StyleBox: {
            String base_type = (p_item.type == ThemeItemType::Font)     ? "FontResource"
                             : (p_item.type == ThemeItemType::Icon)     ? "Texture"
                                                                        : "StyleBox";

            String display_path;
            if (p_item.type == ThemeItemType::Font) {
                Ref<FontResource> f = p_ui->get_theme_font(item_name);
                if (f.is_valid()) {
                    resolved_res_obj = f.ptr();
                    display_path = f->get_path().empty() ? "<FontResource>" : f->get_path();
                }
            } else if (p_item.type == ThemeItemType::Icon) {
                Ref<Texture> tex = p_ui->get_theme_icon(item_name);
                if (tex.is_valid()) {
                    resolved_res_obj = tex.ptr();
                    display_path = tex->get_path().empty() ? ("<" + String(tex->get_class_name()) + ">") : tex->get_path();
                }
            } else {
                Ref<StyleBox> sb = p_ui->get_theme_stylebox(item_name);
                if (sb.is_valid()) {
                    resolved_res_obj = sb.ptr();
                    display_path = sb->get_path().empty() ? ("<" + String(sb->get_class_name()) + ">") : sb->get_path();
                }
            }

            ResourcePicker* rp = new ResourcePicker("InspThemeRes_" + res_key);
            rp->set_font(FontResource::get_default_font(12));
            rp->set_base_type(base_type);
            rp->set_allow_load(p_item.type != ThemeItemType::StyleBox);
            rp->set_resource_path(display_path);
            rp->set_custom_minimum_size(Vector2(editor_w, 26.0f));
            rp->set_size(Vector2(editor_w, 26.0f));

            rp->set_on_inspect_requested([this, res_key]() {
                if (expanded_resources.count(res_key)) expanded_resources.erase(res_key);
                else                                   expanded_resources.insert(res_key);
                _rebuild_inspector();
            });

            rp->set_on_resource_created([this, p_ui, p_item, item_name, res_key](const String& p_res_cls) {
                if (syncing_ui || !p_ui) return;
                Object* inst = ClassDB::get_singleton().instantiate(p_res_cls);
                if (!inst) return;

                bool applied = false;
                if (p_item.type == ThemeItemType::StyleBox) {
                    if (StyleBox* sb = Object::cast_to<StyleBox>(inst)) {
                        p_ui->add_theme_stylebox_override(item_name, Ref<StyleBox>(sb));
                        applied = true;
                    }
                } else if (p_item.type == ThemeItemType::Icon) {
                    if (Texture* tex = Object::cast_to<Texture>(inst)) {
                        p_ui->add_theme_icon_override(item_name, Ref<Texture>(tex));
                        applied = true;
                    }
                }

                if (!applied) {
                    delete inst;
                    return;
                }

                expanded_resources.insert(res_key);
                _notify_target_modified(item_name);
                _rebuild_inspector();
            });

            auto apply_loaded_path = [this, p_ui, p_item, item_name, res_key](const String& p_path) {
                if (syncing_ui || !p_ui) return;

                if (p_path.empty()) {
                    if (p_item.type == ThemeItemType::Font)      p_ui->remove_theme_font_override(item_name);
                    else if (p_item.type == ThemeItemType::Icon) p_ui->remove_theme_icon_override(item_name);
                    else                                         p_ui->remove_theme_stylebox_override(item_name);
                    expanded_resources.erase(res_key);
                } else {
                    String resolved = resolve_res_path(p_path);
                    if (p_item.type == ThemeItemType::Font) {
                        uint32_t sz = static_cast<uint32_t>(std::max(1, p_ui->get_theme_font_size("font_size")));
                        Ref<FontResource> fnt = FontResource::load_cached(resolved, sz);
                        if (fnt.is_valid()) p_ui->add_theme_font_override(item_name, fnt);
                    } else if (p_item.type == ThemeItemType::Icon) {
                        Ref<Texture2D> tex = Texture2D::load_cached(resolved, true);
                        if (tex.is_valid()) p_ui->add_theme_icon_override(item_name, Ref<Texture>(tex));
                    }
                }

                _notify_target_modified(item_name);
                _rebuild_inspector();
            };

            rp->set_on_resource_changed(apply_loaded_path);

            rp->set_on_load_requested([this, base_type, apply_loaded_path]() {
                if (syncing_ui) return;
                _open_file_dialog_for_type(base_type, apply_loaded_path);
            });

            editor = rp;
            break;
        }
    }

    if (editor) {
        row->add_child(editor);
        p_target_vbox->add_child(row);
        layout_entries.push_back({ LayoutEntryKind::ThemeRow, row, name_lbl, editor, 0.0f, 0.0f, PropertyType::Nil });

        if (resolved_res_obj && expanded_resources.count(res_key) > 0) {
            _add_resource_sub_inspector(resolved_res_obj, p_target_vbox, std::max(140.0f, p_row_w - 6.0f), 6.0f, res_key + "::");
        }
    } else {
        delete row;
    }
}

void InspectorDock::_add_class_header(VBoxContainer* p_target_vbox, const String& p_class_name, float p_row_w, float p_margin_offset) {
    static Ref<StyleBox> class_banner_style = EditorTheme::make_flat(
        Color(0.15f, 0.18f, 0.24f, 1.0f),
        EditorTheme::BORDER_SUBTLE,
        1.0f,
        4.0f
    );

    PanelContainer* banner = new PanelContainer("InspClassBanner_" + p_class_name);
    banner->set_panel_style(class_banner_style);
    banner->set_custom_minimum_size(Vector2(p_row_w, 26.0f));
    banner->set_size(Vector2(p_row_w, 26.0f));

    Label* lbl = new Label("InspClassLbl_" + p_class_name);
    lbl->set_text(p_class_name);
    lbl->set_font(FontResource::get_default_font(12));
    lbl->set_font_color(EditorTheme::TEXT_MAIN);
    lbl->set_horizontal_alignment(Label::ALIGN_CENTER);
    lbl->set_vertical_alignment(Label::VALIGN_CENTER);
    lbl->set_custom_minimum_size(Vector2(std::max(80.0f, p_row_w - 8.0f), 22.0f));
    banner->add_child(lbl);

    p_target_vbox->add_child(banner);
    layout_entries.push_back({ LayoutEntryKind::ClassBanner, banner, lbl, nullptr, 0.0f, p_margin_offset, PropertyType::Nil });
}

void InspectorDock::_add_group_header(VBoxContainer* p_target_vbox, const String& p_key, const String& p_label, float p_row_w, float p_margin_offset, bool p_is_subgroup) {
    all_section_keys.push_back(p_key);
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

    p_target_vbox->add_child(grp_btn);
    layout_entries.push_back({ LayoutEntryKind::GroupButton, grp_btn, nullptr, nullptr, 0.0f, p_margin_offset, PropertyType::Nil });
}

void InspectorDock::_add_property_row(
    Object* p_obj,
    const PropertyInfo& p_prop,
    VBoxContainer* p_target_vbox,
    float p_row_w,
    float p_margin_offset,
    float p_indent,
    const String& p_key_prefix
) {
    float avail_w  = std::max(120.0f, p_row_w - p_indent);
    float label_w  = std::floor(avail_w * 0.42f);
    float editor_w = std::floor(std::max(80.0f, avail_w - label_w - 6.0f));

    Interface* editor = _create_editor_widget(p_obj, p_prop, editor_w, p_key_prefix);
    if (!editor) return;

    float row_h = std::max(26.0f, editor->get_custom_minimum_size().y);

    HBoxContainer* row = new HBoxContainer("InspRow_" + p_key_prefix + p_prop.name);
    row->set_separation(6.0f);
    row->set_custom_minimum_size(Vector2(0.0f, row_h));
    row->set_size(Vector2(p_row_w, row_h));

    Label* name_lbl = new Label("InspLbl_" + p_key_prefix + p_prop.name);
    String pad_str(static_cast<size_t>(p_indent > 0.0f ? (p_indent > 8.0f ? 3 : 1) : 0), ' ');
    name_lbl->set_text(pad_str + _prettify_name(p_prop.name));
    name_lbl->set_font(FontResource::get_default_font(12));
    name_lbl->set_font_color(EditorTheme::TEXT_SECONDARY);
    name_lbl->set_vertical_alignment(Label::VALIGN_CENTER);
    name_lbl->set_custom_minimum_size(Vector2(label_w + p_indent, row_h));
    name_lbl->set_size(Vector2(label_w + p_indent, row_h));
    row->add_child(name_lbl);

    row->add_child(editor);
    p_target_vbox->add_child(row);
    layout_entries.push_back({ LayoutEntryKind::PropertyRow, row, name_lbl, editor, p_indent, p_margin_offset, p_prop.type });

    if (p_prop.type == PropertyType::Resource) {
        String res_key = p_key_prefix + p_prop.name;
        if (expanded_resources.count(res_key) > 0) {
            Object* res_obj = ClassDB::get_singleton().get_property_object(p_obj, p_obj->get_class_name(), p_prop.name);
            if (res_obj) {
                float next_margin = p_margin_offset + 6.0f;
                _add_resource_sub_inspector(res_obj, p_target_vbox, std::max(140.0f, p_row_w - 6.0f), next_margin, res_key + "::");
            }
        }
    }
}

void InspectorDock::_add_resource_sub_inspector(
    Object* p_res_obj,
    VBoxContainer* p_target_vbox,
    float p_row_w,
    float p_margin_offset,
    const String& p_key_prefix
) {
    if (!p_res_obj || !p_target_vbox) return;

    static Ref<StyleBox> sub_panel_style = EditorTheme::make_flat(
        Color(0.085f, 0.10f, 0.135f, 1.0f),
        EditorTheme::ACCENT_MID,
        1.0f,
        6.0f
    );

    PanelContainer* sub_panel = new PanelContainer("InspSubRes_" + p_key_prefix);
    sub_panel->set_panel_style(sub_panel_style);
    sub_panel->set_custom_minimum_size(Vector2(p_row_w, 32.0f));
    p_target_vbox->add_child(sub_panel);
    layout_entries.push_back({ LayoutEntryKind::SubPanel, sub_panel, nullptr, nullptr, 0.0f, p_margin_offset, PropertyType::Nil });

    VBoxContainer* sub_vbox = new VBoxContainer("InspSubResVBox_" + p_key_prefix);
    sub_vbox->set_separation(4.0f);
    sub_panel->add_child(sub_vbox);

    float inner_margin = p_margin_offset + 16.0f;
    float inner_w = std::max(120.0f, p_row_w - 16.0f);

    bool can_preview = Object::cast_to<StyleBox>(p_res_obj) != nullptr
                    || Object::cast_to<Texture>(p_res_obj) != nullptr
                    || Object::cast_to<FontResource>(p_res_obj) != nullptr;
    if (can_preview) {
        ResourcePreviewWidget* preview = new ResourcePreviewWidget("InspSubPreview_" + p_key_prefix);
        preview->resource_obj = p_res_obj;
        preview->set_custom_minimum_size(Vector2(inner_w, 64.0f));
        preview->set_size(Vector2(inner_w, 64.0f));
        sub_vbox->add_child(preview);
        layout_entries.push_back({ LayoutEntryKind::Preview, preview, nullptr, nullptr, 0.0f, inner_margin, PropertyType::Nil });
    }

    _build_object_sections(p_res_obj, sub_vbox, inner_w, inner_margin, p_key_prefix, "");

    sub_vbox->queue_sort();
    sub_panel->queue_sort();
}

/*fabrica de editores por tipo de propiedad*/

Interface* InspectorDock::_create_editor_widget(
    Object* p_obj,
    const PropertyInfo& p_prop,
    float p_editor_w,
    const String& p_key_prefix
) {
    if (!p_obj) return nullptr;

    const auto& db = ClassDB::get_singleton();
    String class_name = p_obj->get_class_name();
    std::vector<String> args = db.get_property_args(p_obj, class_name, p_prop.name);
    String prop_name = p_prop.name;
    bool read_only = has_usage(p_prop.usage, PropertyUsage::ReadOnly);

    switch (p_prop.type) {
        case PropertyType::Bool: {
            CheckBox* cb = new CheckBox("InspCB_" + p_key_prefix + prop_name);
            cb->set_text("Activado");
            cb->set_font(FontResource::get_default_font(12));
            cb->set_box_size(16.0f);
            cb->set_disabled(read_only);
            cb->set_custom_minimum_size(Vector2(p_editor_w, 26.0f));
            cb->set_size(Vector2(p_editor_w, 26.0f));
            bool current = (!args.empty() && (args[0] == "true" || args[0] == "1"));
            cb->set_button_pressed(current);

            cb->set_on_toggled([this, p_obj, prop_name](bool p_val) {
                _apply_property(p_obj, prop_name, { p_val ? "true" : "false" });
            });
            return cb;
        }

        case PropertyType::Int:
        case PropertyType::Float: {
            bool is_int = (p_prop.type == PropertyType::Int);
            SpinBox* sb = new SpinBox("InspSB_" + p_key_prefix + prop_name);
            sb->set_font(FontResource::get_default_font(12));
            sb->set_min(-100000.0);
            sb->set_max(100000.0);
            sb->set_step(is_int ? 1.0 : 0.1);
            sb->set_rounded(is_int);
            sb->set_editable(!read_only);
            sb->set_value(_parse_double(args, 0, 0.0));
            sb->set_custom_minimum_size(Vector2(p_editor_w, 26.0f));
            sb->set_size(Vector2(p_editor_w, 26.0f));

            sb->set_on_value_changed([this, p_obj, prop_name, is_int](double p_val) {
                String s = is_int ? std::to_string(static_cast<int64_t>(std::round(p_val))) : std::to_string(p_val);
                _apply_property(p_obj, prop_name, { s });
            });
            return sb;
        }

        case PropertyType::String: {
            LineEdit* le = new LineEdit("InspLE_" + p_key_prefix + prop_name);
            le->set_style_normal(EditorTheme::input_normal());
            le->set_style_focus(EditorTheme::input_focus());
            le->set_editable(!read_only);
            String initial_text = args.empty() ? "" : args[0];
            le->set_text(initial_text);
            le->set_custom_minimum_size(Vector2(p_editor_w, 26.0f));
            le->set_size(Vector2(p_editor_w, 26.0f));

            // agrupa la edicion de texto en un unico paso del historial al confirmar o salir del campo
            auto committed_text = std::make_shared<String>(initial_text);

            le->connect("text_changed", [this, p_obj, prop_name, le](const std::vector<Variant>&) {
                _apply_property(p_obj, prop_name, { le->get_text() }, false);
            });

            auto commit_text_edit = [this, p_obj, prop_name, le, committed_text]() {
                if (syncing_ui || !p_obj) return;
                String current = le->get_text();
                if (current == *committed_text) return;
                String prev = *committed_text;
                *committed_text = current;
                _apply_property(p_obj, prop_name, { current }, false);
                _commit_property_undo(p_obj, prop_name, { prev }, { current });
            };

            le->connect("text_submitted", [commit_text_edit](const std::vector<Variant>&) {
                commit_text_edit();
            });
            le->connect("focus_exited", [commit_text_edit](const std::vector<Variant>&) {
                commit_text_edit();
            });
            return le;
        }

        case PropertyType::Vector2:
        case PropertyType::Vector2i: {
            bool is_int = (p_prop.type == PropertyType::Vector2i);
            VBoxContainer* vec_box = new VBoxContainer("InspVec_" + p_key_prefix + prop_name);
            vec_box->set_separation(3.0f);
            vec_box->set_custom_minimum_size(Vector2(p_editor_w, 55.0f));
            vec_box->set_size(Vector2(p_editor_w, 55.0f));

            auto state = std::make_shared<std::pair<double, double>>(
                _parse_double(args, 0, 0.0),
                _parse_double(args, 1, 0.0)
            );

            auto make_axis = [&](const String& p_axis, double p_init, bool p_is_x) {
                SpinBox* sb = new SpinBox("InspVec_" + p_key_prefix + prop_name + "_" + p_axis);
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

                sb->set_on_value_changed([this, p_obj, prop_name, is_int, state, p_is_x](double p_val) {
                    if (p_is_x) state->first = p_val;
                    else        state->second = p_val;

                    String sx = is_int ? std::to_string(static_cast<int64_t>(std::round(state->first)))  : std::to_string(state->first);
                    String sy = is_int ? std::to_string(static_cast<int64_t>(std::round(state->second))) : std::to_string(state->second);
                    _apply_property(p_obj, prop_name, { sx, sy });
                });
                return sb;
            };

            vec_box->add_child(make_axis("X", state->first, true));
            vec_box->add_child(make_axis("Y", state->second, false));
            return vec_box;
        }

        case PropertyType::Rect2: {
            VBoxContainer* rect_box = new VBoxContainer("InspRect_" + p_key_prefix + prop_name);
            rect_box->set_separation(3.0f);
            rect_box->set_custom_minimum_size(Vector2(p_editor_w, 55.0f));
            rect_box->set_size(Vector2(p_editor_w, 55.0f));

            auto state = std::make_shared<std::vector<double>>(std::vector<double>{
                _parse_double(args, 0, 0.0), _parse_double(args, 1, 0.0),
                _parse_double(args, 2, 0.0), _parse_double(args, 3, 0.0)
            });

            float half_w = std::floor(std::max(44.0f, (p_editor_w - 4.0f) * 0.5f));
            auto make_comp = [&](const String& p_lbl, size_t p_idx) {
                SpinBox* sb = new SpinBox("InspRect_" + p_key_prefix + prop_name + "_" + p_lbl);
                sb->set_font(FontResource::get_default_font(11));
                sb->set_prefix(p_lbl + ":");
                sb->set_step(1.0);
                sb->set_editable(!read_only);
                sb->set_value((*state)[p_idx]);
                sb->set_custom_minimum_size(Vector2(half_w, 26.0f));
                sb->set_size(Vector2(half_w, 26.0f));

                sb->set_on_value_changed([this, p_obj, prop_name, state, p_idx](double p_val) {
                    (*state)[p_idx] = p_val;
                    _apply_property(p_obj, prop_name, {
                        std::to_string((*state)[0]), std::to_string((*state)[1]),
                        std::to_string((*state)[2]), std::to_string((*state)[3])
                    });
                });
                return sb;
            };

            HBoxContainer* row_pos = new HBoxContainer("InspRectPos_" + p_key_prefix + prop_name);
            row_pos->set_separation(4.0f);
            row_pos->add_child(make_comp("X", 0));
            row_pos->add_child(make_comp("Y", 1));

            HBoxContainer* row_sz = new HBoxContainer("InspRectSz_" + p_key_prefix + prop_name);
            row_sz->set_separation(4.0f);
            row_sz->add_child(make_comp("W", 2));
            row_sz->add_child(make_comp("H", 3));

            rect_box->add_child(row_pos);
            rect_box->add_child(row_sz);
            return rect_box;
        }

        case PropertyType::Color: {
            ColorPickerButton* cpb = new ColorPickerButton("InspColor_" + p_key_prefix + prop_name);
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

            cpb->set_on_color_changed([this, p_obj, prop_name](Color p_c) {
                _apply_property(p_obj, prop_name, {
                    std::to_string(p_c.r), std::to_string(p_c.g),
                    std::to_string(p_c.b), std::to_string(p_c.a)
                });
            });
            return cpb;
        }

        case PropertyType::Enum: {
            if (!p_prop.hint_string.empty()) {
                OptionButton* ob = new OptionButton("InspEnum_" + p_key_prefix + prop_name);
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

                ob->set_on_item_selected([this, p_obj, prop_name, ob](int p_idx) {
                    _apply_property(p_obj, prop_name, { std::to_string(ob->get_item_id(p_idx)) });
                });
                return ob;
            }

            SpinBox* sb = new SpinBox("InspEnumInt_" + p_key_prefix + prop_name);
            sb->set_font(FontResource::get_default_font(12));
            sb->set_min(0.0);
            sb->set_max(64.0);
            sb->set_step(1.0);
            sb->set_rounded(true);
            sb->set_editable(!read_only);
            sb->set_value(_parse_double(args, 0, 0.0));
            sb->set_custom_minimum_size(Vector2(p_editor_w, 26.0f));
            sb->set_size(Vector2(p_editor_w, 26.0f));

            sb->set_on_value_changed([this, p_obj, prop_name](double p_val) {
                _apply_property(p_obj, prop_name, { std::to_string(static_cast<int64_t>(std::round(p_val))) });
            });
            return sb;
        }

        case PropertyType::Resource:
        default: {
            String res_key   = p_key_prefix + prop_name;
            String base_type = p_prop.hint_string.empty() ? "Resource" : p_prop.hint_string;
            Object* live_res = db.get_property_object(p_obj, class_name, prop_name);
            String display_path = (!args.empty() && args[0] != "null") ? args[0] : "";
            if (display_path.empty() && live_res) {
                display_path = "<" + String(live_res->get_class_name()) + ">";
            }

            ResourcePicker* rp = new ResourcePicker("InspRes_" + res_key);
            rp->set_font(FontResource::get_default_font(12));
            rp->set_base_type(base_type);
            rp->set_editable(!read_only);
            rp->set_resource_path(display_path);
            rp->set_custom_minimum_size(Vector2(p_editor_w, 26.0f));
            rp->set_size(Vector2(p_editor_w, 26.0f));

            rp->set_on_inspect_requested([this, res_key]() {
                if (expanded_resources.count(res_key)) expanded_resources.erase(res_key);
                else                                   expanded_resources.insert(res_key);
                _rebuild_inspector();
            });

            rp->set_on_resource_created([this, p_obj, prop_name, res_key](const String& p_res_cls) {
                if (syncing_ui || !p_obj) return;
                Object* inst = ClassDB::get_singleton().instantiate(p_res_cls);
                if (inst) {
                    if (!ClassDB::get_singleton().set_property_object(p_obj, p_obj->get_class_name(), prop_name, inst)) {
                        delete inst;
                        return;
                    }
                    expanded_resources.insert(res_key);
                    _notify_target_modified(prop_name);
                    _rebuild_inspector();
                }
            });

            rp->set_on_load_requested([this, p_obj, prop_name, base_type]() {
                if (syncing_ui || !p_obj) return;
                if (on_load_resource_requested_cb) {
                    on_load_resource_requested_cb(p_obj, prop_name, base_type);
                } else {
                    _open_resource_file_dialog(p_obj, prop_name, base_type);
                }
            });

            rp->set_on_resource_changed([this, p_obj, prop_name, res_key](const String& p_path) {
                if (syncing_ui || !p_obj) return;
                if (p_path.empty()) {
                    ClassDB::get_singleton().set_property_object(p_obj, p_obj->get_class_name(), prop_name, nullptr);
                    expanded_resources.erase(res_key);
                    _notify_target_modified(prop_name);
                    _rebuild_inspector();
                } else {
                    _apply_property(p_obj, prop_name, { resolve_res_path(p_path) });
                    _rebuild_inspector();
                }
            });

            return rp;
        }
    }
}

/*dialogo de carga y aplicacion de cambios*/

void InspectorDock::_open_file_dialog_for_type(const String& p_base_type, std::function<void(const String&)> p_on_selected) {
    if (!target_node || !p_on_selected) return;

    auto dlg = std::make_shared<FileDialog>();
    dlg->set_file_mode(FileDialog::FileMode::OpenFile);
    dlg->set_access(FileDialog::Access::Resources);
    dlg->clear_filters();

    std::vector<String> exts = ResourcePicker::get_extensions_for_type(p_base_type);
    if (!exts.empty()) {
        String combined;
        for (size_t i = 0; i < exts.size(); ++i) {
            if (i > 0) combined += ";";
            combined += "*" + exts[i];
        }
        dlg->add_filter(combined, p_base_type + " (" + combined + ")");
        for (const String& ext : exts) {
            dlg->add_filter("*" + ext, "*" + ext);
        }
    }
    dlg->add_filter("*.*", "Todos los archivos (*.*)");

    Node* expected_target = target_node;
    dlg->set_on_file_selected([this, expected_target, cb = std::move(p_on_selected)](const String& p_selected_path) {
        if (!target_node || target_node != expected_target || p_selected_path.empty()) return;
        cb(p_selected_path);
    });

    if (dlg->popup(Size2i(860, 520), Point2i(200, 120), "res://")) {
        RenderingGlobal::get().register_window(dlg);
    }
}

void InspectorDock::_open_resource_file_dialog(Object* p_obj, const String& p_prop_name, const String& p_base_type) {
    if (!p_obj) return;
    _open_file_dialog_for_type(p_base_type, [this, p_obj, p_prop_name](const String& p_selected_path) {
        _apply_property(p_obj, p_prop_name, { resolve_res_path(p_selected_path) });
        _rebuild_inspector();
    });
}

void InspectorDock::_notify_target_modified(const String& p_prop_name) {
    if (Interface* ui = Object::cast_to<Interface>(target_node)) {
        ui->queue_redraw();
    }
    queue_redraw();

    if (on_property_changed_cb) {
        on_property_changed_cb(target_node, p_prop_name);
    }
}

void InspectorDock::_commit_property_undo(
    Object* p_obj,
    const String& p_prop_name,
    const std::vector<String>& p_old_args,
    const std::vector<String>& p_new_args
) {
    if (!undo_redo || undo_redo->is_executing() || !p_obj || p_old_args == p_new_args) return;

    String cls = p_obj->get_class_name();
    auto apply_vals = [this, p_obj, cls, p_prop_name](const std::vector<String>& p_vals) {
        ClassDB::get_singleton().set_property(p_obj, cls, p_prop_name, p_vals);
        if (p_obj == target_node && p_prop_name == "name" && lbl_header) {
            lbl_header->set_text(target_node->get_name() + "  (" + target_node->get_class_name() + ")");
        }
        _notify_target_modified(p_prop_name);
        _queue_rebuild();
    };

    // p_execute_now = false porque el cambio ya fue aplicado sobre el objeto
    undo_redo->commit_action(
        "Editar " + _prettify_name(p_prop_name),
        [=]() { apply_vals(p_new_args); },
        [=]() { apply_vals(p_old_args); },
        false
    );
}

void InspectorDock::_apply_property(Object* p_obj, const String& p_prop_name, const std::vector<String>& p_args, bool p_record_undo) {
    if (syncing_ui || !p_obj) return;

    auto& db = ClassDB::get_singleton();
    String cls = p_obj->get_class_name();
    std::vector<String> old_args = p_record_undo ? db.get_property_args(p_obj, cls, p_prop_name) : std::vector<String>{};
    if (p_record_undo && old_args == p_args) return;

    db.set_property(p_obj, cls, p_prop_name, p_args);

    if (p_obj == target_node && p_prop_name == "name" && lbl_header) {
        lbl_header->set_text(target_node->get_name() + "  (" + target_node->get_class_name() + ")");
    }

    _notify_target_modified(p_prop_name);

    if (p_record_undo) {
        _commit_property_undo(p_obj, p_prop_name, old_args, p_args);
    }
}

/*layout adaptable y reflow en sitio (sin reconstruir widgets)*/

void InspectorDock::_reflow_layout(float p_row_w) {
    current_row_w = p_row_w;

    Rect2 view_r = props_scroll ? props_scroll->get_global_rect() : get_global_rect();
    const float view_top = view_r.position.y - 40.0f;
    const float view_bot = view_r.position.y + view_r.size.y + 40.0f;

    for (LayoutEntry& e : layout_entries) {
        if (!e.root || e.last_width == p_row_w) continue;

        // difiere el reflow de filas fuera de la vista hasta que entren al scroll
        if (e.kind == LayoutEntryKind::PropertyRow || e.kind == LayoutEntryKind::ThemeRow) {
            Rect2 rr = e.root->get_global_rect();
            if (rr.position.y + rr.size.y < view_top || rr.position.y > view_bot) {
                continue;
            }
        }

        e.last_width = p_row_w;
        float w = std::floor(std::max(120.0f, p_row_w - e.margin_offset));

        switch (e.kind) {
            case LayoutEntryKind::ClassBanner: {
                e.root->set_custom_minimum_size(Vector2(w, 26.0f));
                e.root->set_size(Vector2(w, 26.0f));
                if (e.label) {
                    e.label->set_custom_minimum_size(Vector2(std::max(80.0f, w - 8.0f), 22.0f));
                }
                break;
            }

            case LayoutEntryKind::GroupButton: {
                e.root->set_size(Vector2(w, 22.0f));
                break;
            }

            case LayoutEntryKind::SubPanel: {
                e.root->set_custom_minimum_size(Vector2(w, 32.0f));
                break;
            }

            case LayoutEntryKind::Preview: {
                e.root->set_custom_minimum_size(Vector2(w, 64.0f));
                e.root->set_size(Vector2(w, 64.0f));
                break;
            }

            case LayoutEntryKind::ThemeRow: {
                constexpr float CHECK_W = 22.0f;
                float avail_w  = std::max(110.0f, w - CHECK_W - 12.0f);
                float label_w  = std::floor(avail_w * 0.42f);
                float editor_w = std::floor(std::max(80.0f, avail_w - label_w));

                e.root->set_size(Vector2(w, 26.0f));
                if (e.label) {
                    e.label->set_custom_minimum_size(Vector2(label_w, 26.0f));
                    e.label->set_size(Vector2(label_w, 26.0f));
                }
                if (e.editor) {
                    e.editor->set_custom_minimum_size(Vector2(editor_w, 26.0f));
                    e.editor->set_size(Vector2(editor_w, 26.0f));
                }
                break;
            }

            case LayoutEntryKind::PropertyRow: {
                float avail_w  = std::max(120.0f, w - e.indent);
                float label_w  = std::floor(avail_w * 0.42f);
                float editor_w = std::floor(std::max(80.0f, avail_w - label_w - 6.0f));
                float row_h    = e.root->get_custom_minimum_size().y;

                e.root->set_size(Vector2(w, row_h));
                if (e.label) {
                    e.label->set_custom_minimum_size(Vector2(label_w + e.indent, row_h));
                    e.label->set_size(Vector2(label_w + e.indent, row_h));
                }
                if (e.editor) {
                    float ed_h = e.editor->get_custom_minimum_size().y;
                    e.editor->set_custom_minimum_size(Vector2(editor_w, ed_h));
                    e.editor->set_size(Vector2(editor_w, ed_h));

                    // ajusta tambien los spinbox hijos en propiedades compuestas (vector2 y rect2)
                    if (e.prop_type == PropertyType::Vector2 || e.prop_type == PropertyType::Vector2i) {
                        for (size_t i = 0; i < e.editor->get_child_count(); ++i) {
                            if (Interface* axis = Object::cast_to<Interface>(e.editor->get_child(i))) {
                                axis->set_custom_minimum_size(Vector2(editor_w, 26.0f));
                                axis->set_size(Vector2(editor_w, 26.0f));
                            }
                        }
                    } else if (e.prop_type == PropertyType::Rect2) {
                        float half_w = std::floor(std::max(44.0f, (editor_w - 4.0f) * 0.5f));
                        for (size_t r = 0; r < e.editor->get_child_count(); ++r) {
                            Node* sub_row = e.editor->get_child(r);
                            for (size_t c = 0; c < sub_row->get_child_count(); ++c) {
                                if (Interface* comp = Object::cast_to<Interface>(sub_row->get_child(c))) {
                                    comp->set_custom_minimum_size(Vector2(half_w, 26.0f));
                                    comp->set_size(Vector2(half_w, 26.0f));
                                }
                            }
                        }
                    }
                }
                break;
            }
        }
    }
}

void InspectorDock::_update_responsive_layout() {
    if (!lbl_header || !filter_hbox || !filter_edit || !props_scroll) return;

    Vector2 sz = get_size();
    if (sz.x <= 1.0f || sz.y <= 1.0f || sz == last_layout_size) return;

    bool width_changed = (std::abs(sz.x - last_layout_size.x) > 0.5f);
    last_layout_size = sz;

    float inner_w  = std::floor(std::max(140.0f, sz.x - 20.0f));
    float inner_h  = std::floor(std::max(100.0f, sz.y - 20.0f));
    float scroll_h = std::floor(std::max(40.0f,  inner_h - 26.0f - 26.0f - 12.0f));
    float filter_w = std::floor(std::max(80.0f,  inner_w - 56.0f));

    lbl_header->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    lbl_header->set_size(Vector2(inner_w, 26.0f));

    filter_hbox->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    filter_hbox->set_size(Vector2(inner_w, 26.0f));
    filter_edit->set_custom_minimum_size(Vector2(filter_w, 26.0f));
    filter_edit->set_size(Vector2(filter_w, 26.0f));
    filter_hbox->queue_sort();

    props_scroll->set_custom_minimum_size(Vector2(0.0f, scroll_h));
    props_scroll->set_size(Vector2(inner_w, scroll_h));

    // ajusta anchos en sitio sin destruir ni reinstanciar controles
    if (width_changed && !layout_entries.empty()) {
        float row_w = std::floor(std::max(160.0f, inner_w - 18.0f));
        _reflow_layout(row_w);
        if (props_vbox) props_vbox->queue_sort();
    }

    props_scroll->queue_sort();
    content_vbox->queue_sort();
}

void InspectorDock::_queue_rebuild() {
    pending_rebuild = true;
}

void InspectorDock::_process(float p_delta) {
    if (pending_rebuild) {
        pending_rebuild = false;
        _rebuild_inspector();
    }

    EditorDock::_process(p_delta);
    _update_responsive_layout();

    if (props_scroll && current_row_w > 0.0f) {
        float sy = props_scroll->get_scroll_vertical();
        if (sy != last_scroll_y) {
            last_scroll_y = sy;
            _reflow_layout(current_row_w);
        }
    }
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

void InspectorDock::_style_group_button(Button* p_btn, bool p_is_subgroup) {
    if (!p_btn) return;

    // estilos compartidos para evitar asignaciones en heap por cada grupo del inspector
    static Ref<StyleBox> s_grp_normal = EditorTheme::make_flat(Color(0.12f, 0.14f, 0.19f, 1.0f), EditorTheme::BORDER_SUBTLE, 1.0f, 2.0f);
    static Ref<StyleBox> s_sub_normal = EditorTheme::make_flat(Color(0.10f, 0.12f, 0.16f, 1.0f), EditorTheme::BORDER_SUBTLE, 1.0f, 2.0f);
    static Ref<StyleBox> s_grp_hover  = EditorTheme::make_flat(EditorTheme::SURFACE_HOVER, EditorTheme::BORDER_SUBTLE, 1.0f, 2.0f);
    static Ref<StyleBox> s_grp_press  = EditorTheme::make_flat(EditorTheme::SURFACE_ACTIVE, EditorTheme::ACCENT_MID, 1.0f, 2.0f);

    p_btn->set_style_normal(p_is_subgroup ? s_sub_normal : s_grp_normal);
    p_btn->set_style_hover(s_grp_hover);
    p_btn->set_style_pressed(s_grp_press);
    p_btn->set_style_focus(EditorTheme::button_focus());
}

void InspectorDock::_style_small_button(Button* p_btn) {
    if (!p_btn) return;
    p_btn->set_style_normal(EditorTheme::button_normal());
    p_btn->set_style_hover(EditorTheme::button_hover());
    p_btn->set_style_pressed(EditorTheme::button_pressed());
    p_btn->set_style_focus(EditorTheme::button_focus());
}

/*registro de clase*/

void InspectorDock::_bind_methods() {}