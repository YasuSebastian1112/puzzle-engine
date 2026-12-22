// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "editor/docks/editor_dock.h"
#include "core/class_db.h"
#include <functional>
#include <unordered_set>
#include <vector>

class VBoxContainer;
class HBoxContainer;
class ScrollContainer;
class LineEdit;
class Label;
class Button;

class InspectorDock : public EditorDock {
    CLASS_TYPE(InspectorDock, EditorDock);

public:
    /*ciclo de vida*/
    InspectorDock(const String& p_title = "Inspector");
    virtual ~InspectorDock() override = default;

    virtual void _process(float p_delta) override;

    /*inspeccion de nodos*/
    void inspect_node(Node* p_node);
    void refresh();
    Node* get_inspected_node() const { return target_node; }

    /*callbacks*/
    void set_on_property_changed(std::function<void(Node*, const String&)> p_cb) {
        on_property_changed_cb = std::move(p_cb);
    }

private:
    /*nodos de interfaz*/
    Label* lbl_header = nullptr;
    LineEdit* filter_edit = nullptr;
    ScrollContainer* props_scroll = nullptr;
    VBoxContainer* props_vbox = nullptr;

    /*estado interno*/
    Node* target_node = nullptr;
    bool syncing_ui = false;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);

    // Claves de clases, grupos ("Clase::Grupo") y subgrupos colapsados
    std::unordered_set<String> collapsed_sections;

    std::function<void(Node*, const String&)> on_property_changed_cb;

    /*metodos internos*/
    void _build_ui();
    void _rebuild_inspector();
    void _update_responsive_layout();

    void _add_class_header(const String& p_class_name, float p_row_w);
    void _add_group_header(const String& p_key, const String& p_label, float p_row_w, bool p_is_subgroup);
    void _add_property_row(const PropertyInfo& p_prop, float p_row_w, float p_indent);
    Interface* _create_editor_widget(const PropertyInfo& p_prop, float p_editor_w);

    void _apply_property(const String& p_prop_name, const std::vector<String>& p_args);

    static String _prettify_name(const String& p_snake);
    static double _parse_double(const std::vector<String>& p_args, size_t p_idx, double p_default = 0.0);
    static void _style_class_button(Button* p_btn);
    static void _style_group_button(Button* p_btn, bool p_is_subgroup);
};