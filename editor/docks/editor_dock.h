// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/panel_container.h"

class VBoxContainer;
class Label;

class EditorDock : public PanelContainer {
    CLASS_TYPE(EditorDock, PanelContainer);

public:
    /*ciclo de vida*/
    EditorDock(const String& p_title = "Dock", const String& p_placeholder = "");
    virtual ~EditorDock() override = default;

    /*utilidades*/
    VBoxContainer* get_content_box() const { return content_vbox; }
    void set_placeholder_text(const String& p_text);
    void clear_placeholder();

protected:
    /*nodos base*/
    VBoxContainer* content_vbox = nullptr;
    Label* placeholder_label = nullptr;
};