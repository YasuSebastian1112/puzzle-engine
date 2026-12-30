// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "editor/docks/editor_dock.h"
#include "core/class_db.h"
#include <cstdint>
#include <functional>
#include <unordered_set>
#include <vector>

class VBoxContainer;
class HBoxContainer;
class ScrollContainer;
class LineEdit;
class Label;
class Button;
class EditorUndoRedo;

class InspectorDock : public EditorDock {
    CLASS_TYPE(InspectorDock, EditorDock);

public:
    /*ciclo de vida*/
    InspectorDock(const String& p_title = "Inspector");
    virtual ~InspectorDock() override = default;

    virtual void _process(float p_delta) override;

    /*inspeccion de nodos*/
    void set_undo_redo(EditorUndoRedo* p_undo_redo) { undo_redo = p_undo_redo; }
    void inspect_node(Node* p_node);
    void refresh();
    Node* get_inspected_node() const { return target_node; }

    void expand_all_sections();
    void collapse_all_sections();

    /*callbacks*/
    void set_on_property_changed(std::function<void(Node*, const String&)> p_cb) {
        on_property_changed_cb = std::move(p_cb);
    }
    void set_on_load_resource_requested(std::function<void(Object*, const String&, const String&)> p_cb) {
        on_load_resource_requested_cb = std::move(p_cb);
    }

private:
    /*registro ligero para reflow perezoso sin reconstruir widgets*/
    enum class LayoutEntryKind : uint8_t {
        ClassBanner,
        GroupButton,
        PropertyRow,
        ThemeRow,
        SubPanel,
        Preview
    };

    struct LayoutEntry {
        LayoutEntryKind kind = LayoutEntryKind::PropertyRow;
        Interface* root = nullptr;
        Interface* label = nullptr;
        Interface* editor = nullptr;
        float indent = 0.0f;
        float margin_offset = 0.0f;
        PropertyType prop_type = PropertyType::Nil;
        float last_width = -1.0f;
    };

    /*nodos de interfaz*/
    Label* lbl_header = nullptr;
    HBoxContainer* filter_hbox = nullptr;
    LineEdit* filter_edit = nullptr;
    Button* btn_expand_all = nullptr;
    Button* btn_collapse_all = nullptr;
    ScrollContainer* props_scroll = nullptr;
    VBoxContainer* props_vbox = nullptr;

    /*estado interno*/
    Node* target_node = nullptr;
    EditorUndoRedo* undo_redo = nullptr;
    bool syncing_ui = false;
    bool pending_rebuild = false;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);
    float current_row_w = 0.0f;
    float last_scroll_y = -1.0f;

    // entradas activas para ajustar anchos solo en filas visibles al redimensionar o hacer scroll
    std::vector<LayoutEntry> layout_entries;
    // registro de todas las claves de secciones visibles para soportar Colapsar Todo
    std::vector<String> all_section_keys;

    // claves de grupos ("Clase::Grupo") y subgrupos colapsados
    std::unordered_set<String> collapsed_sections;
    // claves de propiedades de recurso cuyo sub-inspector esta desplegado
    std::unordered_set<String> expanded_resources;

    std::function<void(Node*, const String&)> on_property_changed_cb;
    std::function<void(Object*, const String&, const String&)> on_load_resource_requested_cb;

    /*metodos internos*/
    void _build_ui();
    void _queue_rebuild();
    void _rebuild_inspector();
    void _update_responsive_layout();
    void _reflow_layout(float p_row_w);

    void _build_object_sections(Object* p_obj, VBoxContainer* p_target_vbox, float p_row_w, float p_margin_offset, const String& p_key_prefix, const String& p_query);
    void _build_theme_overrides_section(Interface* p_ui, VBoxContainer* p_target_vbox, float p_row_w, const String& p_query);
    void _add_theme_override_row(Interface* p_ui, const ThemeItemInfo& p_item, VBoxContainer* p_target_vbox, float p_row_w);

    void _add_class_header(VBoxContainer* p_target_vbox, const String& p_class_name, float p_row_w, float p_margin_offset);
    void _add_group_header(VBoxContainer* p_target_vbox, const String& p_key, const String& p_label, float p_row_w, float p_margin_offset, bool p_is_subgroup);
    void _add_property_row(Object* p_obj, const PropertyInfo& p_prop, VBoxContainer* p_target_vbox, float p_row_w, float p_margin_offset, float p_indent, const String& p_key_prefix);
    void _add_resource_sub_inspector(Object* p_res_obj, VBoxContainer* p_target_vbox, float p_row_w, float p_margin_offset, const String& p_key_prefix);
    Interface* _create_editor_widget(Object* p_obj, const PropertyInfo& p_prop, float p_editor_w, const String& p_key_prefix);

    void _open_file_dialog_for_type(const String& p_base_type, std::function<void(const String&)> p_on_selected);
    void _open_resource_file_dialog(Object* p_obj, const String& p_prop_name, const String& p_base_type);
    void _apply_property(Object* p_obj, const String& p_prop_name, const std::vector<String>& p_args, bool p_record_undo = true);
    void _commit_property_undo(Object* p_obj, const String& p_prop_name, const std::vector<String>& p_old_args, const std::vector<String>& p_new_args);
    void _notify_target_modified(const String& p_prop_name);

    static String _prettify_name(const String& p_snake);
    static double _parse_double(const std::vector<String>& p_args, size_t p_idx, double p_default = 0.0);
    static void _style_group_button(Button* p_btn, bool p_is_subgroup);
    static void _style_small_button(Button* p_btn);
};