// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/docks/editor_dock.h"
#include "editor/editor_theme.h"
#include "core/project_settings.h"
#include "core/class_db.h"
#include "classes/interface/box_container.h"
#include "classes/interface/button.h"
#include "classes/interface/label.h"
#include "classes/resources/font_resource.h"
#include <filesystem>
#include <algorithm>
#include <cctype>

namespace fs = std::filesystem;

/*ciclo de vida*/

EditorDock::EditorDock(const String& p_title, const String& p_placeholder)
    : PanelContainer(p_title) {
    set_panel_style(EditorTheme::dock_style());
    set_custom_minimum_size(Vector2(140.0f, 100.0f));

    // Contenedor vertical raiz donde cada dock derivado inserta su barra y contenido
    content_vbox = new VBoxContainer("DockContentVBox");
    content_vbox->set_separation(6.0f);
    add_child(content_vbox);

    // Etiqueta temporal opcional para docks aun en construccion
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

/*utilidades publicas*/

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

/*utilidades compartidas*/

String EditorDock::to_lower_ascii(const String& p_str) {
    String out = p_str;
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

String EditorDock::resolve_res_path(const String& p_path) {
    // Convierte rutas virtuales res:// a rutas absolutas dentro del proyecto activo
    if (p_path.rfind("res://", 0) == 0) {
        const String& proj_dir = ProjectSettings::get().get_project_dir();
        if (!proj_dir.empty()) {
            return (fs::path(proj_dir) / p_path.substr(6)).generic_string();
        }
    }
    return p_path;
}

void EditorDock::clear_container_children(Node* p_container) {
    if (!p_container) return;
    // Elimina de atras hacia adelante para evitar desplazamientos innecesarios en el vector de hijos
    while (p_container->get_child_count() > 0) {
        Node* child = p_container->get_child(p_container->get_child_count() - 1);
        p_container->remove_child(child);
        delete child;
    }
}

void EditorDock::apply_flat_button_style(Button* p_btn, bool p_selected) {
    if (!p_btn) return;
    if (p_selected) {
        p_btn->set_style_normal(EditorTheme::make_flat(EditorTheme::ACCENT_DARK, EditorTheme::ACCENT_MID, 1.0f, 4.0f));
        p_btn->set_style_hover(EditorTheme::make_flat(EditorTheme::ACCENT_MID, EditorTheme::ACCENT_LIGHT, 1.0f, 4.0f));
        p_btn->set_style_pressed(EditorTheme::make_flat(EditorTheme::ACCENT_LIGHT, EditorTheme::TEXT_MAIN, 1.0f, 4.0f));
    } else {
        p_btn->set_style_normal(EditorTheme::make_flat(Color(0.0f, 0.0f, 0.0f, 0.0f), Color(0.0f, 0.0f, 0.0f, 0.0f), 0.0f, 4.0f));
        p_btn->set_style_hover(EditorTheme::make_flat(EditorTheme::SURFACE_HOVER, EditorTheme::BORDER_SUBTLE, 1.0f, 4.0f));
        p_btn->set_style_pressed(EditorTheme::make_flat(EditorTheme::SURFACE_ACTIVE, EditorTheme::ACCENT_MID, 1.0f, 4.0f));
    }
    p_btn->set_style_disabled(EditorTheme::button_disabled());
    p_btn->set_style_focus(EditorTheme::button_focus());
}

/*registro de clase*/

void EditorDock::_bind_methods() {}