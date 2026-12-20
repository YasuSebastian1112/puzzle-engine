// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/docks/editor_dock.h"
#include "editor/editor_theme.h"
#include "classes/interface/box_container.h"
#include "classes/interface/label.h"
#include "classes/resources/font_resource.h"
#include "core/class_db.h"
#include <algorithm>

/*ciclo de vida*/

EditorDock::EditorDock(const String& p_title, const String& p_placeholder)
    : PanelContainer(p_title) {
    set_panel_style(EditorTheme::dock_style());
    set_custom_minimum_size(Vector2(140.0f, 100.0f));

    content_vbox = new VBoxContainer("DockContentVBox");
    content_vbox->set_separation(6.0f);
    add_child(content_vbox);

    // Etiqueta temporal mientras el dock se construye paso a paso
    if (!p_placeholder.empty()) {
        placeholder_label = new Label("DockPlaceholder");
        placeholder_label->set_text(p_placeholder);
        placeholder_label->set_font(FontResource::get_default_font(13));
        placeholder_label->set_font_color(EditorTheme::TEXT_SECONDARY);
        placeholder_label->set_horizontal_alignment(Label::ALIGN_CENTER);
        placeholder_label->set_vertical_alignment(Label::VALIGN_CENTER);
        placeholder_label->set_custom_minimum_size(Vector2(120.0f, 36.0f));
        content_vbox->add_child(placeholder_label);
    }
}

Vector2 EditorDock::get_minimum_size() const {
    Vector2 min_sz = get_custom_minimum_size();
    return Vector2(std::max(min_sz.x, 120.0f), std::max(min_sz.y, 80.0f));
}

/*utilidades*/

void EditorDock::set_placeholder_text(const String& p_text) {
    if (placeholder_label) {
        placeholder_label->set_text(p_text);
    }
}

void EditorDock::clear_placeholder() {
    if (placeholder_label && content_vbox) {
        content_vbox->remove_child(placeholder_label);
        delete placeholder_label;
        placeholder_label = nullptr;
    }
}

/*registro de clase*/

void EditorDock::_bind_methods() {}