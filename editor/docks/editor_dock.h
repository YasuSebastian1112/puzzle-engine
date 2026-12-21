// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/panel_container.h"

class VBoxContainer;
class Button;
class Label;

class EditorDock : public PanelContainer {
    CLASS_TYPE(EditorDock, PanelContainer);

public:
    /*ciclo de vida*/
    EditorDock(const String& p_title = "Dock", const String& p_placeholder = "");
    virtual ~EditorDock() override = default;

    // Evita que los hijos inflen el tamano minimo del dock y bloqueen los SplitContainer
    virtual Vector2 get_minimum_size() const override;
    virtual bool clips_children() const override { return true; }

    /*utilidades publicas*/
    VBoxContainer* get_content_box() const { return content_vbox; }
    void set_placeholder_text(const String& p_text);
    void clear_placeholder();

protected:
    /*nodos base*/
    VBoxContainer* content_vbox = nullptr;
    Label* placeholder_label = nullptr;

    /*utilidades compartidas para todos los docks derivados*/
    static String to_lower_ascii(const String& p_str);
    static String resolve_res_path(const String& p_path);
    static void clear_container_children(Node* p_container);
    static void apply_flat_button_style(Button* p_btn, bool p_selected = false);
};