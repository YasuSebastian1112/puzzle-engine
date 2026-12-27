// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/resource_picker.h"
#include "core/class_db.h"
#include "globals/input/input.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>

namespace fs = std::filesystem;

/*estado estatico de drag & drop*/

bool ResourcePicker::s_drag_active = false;
String ResourcePicker::s_dragged_res_path;

void ResourcePicker::begin_file_drag(const String& p_res_path) {
    if (p_res_path.empty()) return;
    s_drag_active = true;
    s_dragged_res_path = p_res_path;
}

void ResourcePicker::end_file_drag() {
    s_drag_active = false;
    s_dragged_res_path.clear();
}

/*ciclo de vida*/

ResourcePicker::ResourcePicker(const String& p_name) : Interface(p_name) {
    set_size(Vector2(180.0f, 26.0f));
    set_focus_mode(FocusMode::All);
    set_process_input(true);
}

Vector2 ResourcePicker::get_minimum_size() const {
    Vector2 custom = get_custom_minimum_size();
    return Vector2(std::max(80.0f, custom.x), std::max(24.0f, custom.y));
}

/*propiedades*/

void ResourcePicker::set_base_type(const String& p_base_type) {
    String next = p_base_type.empty() ? "Resource" : p_base_type;
    if (base_type != next) {
        base_type = std::move(next);
        if (is_popup_open()) _rebuild_menu_entries();
        queue_redraw();
    }
}

void ResourcePicker::set_resource_path(const String& p_path) {
    String next = (p_path == "null") ? "" : p_path;
    if (resource_path != next) {
        resource_path = std::move(next);
        queue_redraw();
        emit_signal("resource_changed");
        if (on_resource_changed_cb) on_resource_changed_cb(resource_path);
    }
}

void ResourcePicker::clear_resource() {
    if (!has_resource()) return;
    resource_path.clear();
    queue_redraw();
    emit_signal("resource_cleared");
    emit_signal("resource_changed");
    if (on_resource_changed_cb) on_resource_changed_cb("");
}

void ResourcePicker::set_editable(bool p_editable) {
    if (is_editable() != p_editable) {
        if (p_editable) {
            picker_flags |= FLAG_EDITABLE;
        } else {
            picker_flags &= static_cast<uint8_t>(~(FLAG_EDITABLE | FLAG_POPUP_OPEN | FLAG_DROP_HOVER | FLAG_DROP_INVALID));
            hovered_entry = -1;
        }
        queue_redraw();
    }
}

void ResourcePicker::set_allow_create(bool p_allow) {
    if (is_create_allowed() != p_allow) {
        if (p_allow) picker_flags |= FLAG_ALLOW_CREATE;
        else         picker_flags &= static_cast<uint8_t>(~FLAG_ALLOW_CREATE);
        queue_redraw();
    }
}

void ResourcePicker::set_allow_load(bool p_allow) {
    if (is_load_allowed() != p_allow) {
        if (p_allow) picker_flags |= FLAG_ALLOW_LOAD;
        else         picker_flags &= static_cast<uint8_t>(~FLAG_ALLOW_LOAD);
        queue_redraw();
    }
}

/*atajos sobre theme overrides*/

void ResourcePicker::set_font(const Ref<FontResource>& p_font) {
    if (p_font.is_valid()) add_theme_font_override("font", p_font);
    else                   remove_theme_font_override("font");
}

Ref<FontResource> ResourcePicker::get_font() const {
    return get_theme_font("font");
}

/*validacion de archivos compatibles y drag & drop*/

String ResourcePicker::_extract_extension_lower(const String& p_path) {
    String ext = fs::path(p_path).extension().generic_string();
    for (char& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return ext;
}

std::vector<String> ResourcePicker::get_extensions_for_type(const String& p_base_type) {
    const auto& db = ClassDB::get_singleton();

    if (p_base_type == "Texture" || p_base_type == "Texture2D" || db.is_parent_class(p_base_type, "Texture")) {
        return { ".png", ".jpg", ".jpeg", ".bmp", ".tga", ".svg" };
    }
    if (p_base_type == "FontResource" || db.is_parent_class(p_base_type, "FontResource")) {
        return { ".ttf", ".otf" };
    }
    if (p_base_type == "Scene" || db.is_parent_class(p_base_type, "Scene")) {
        return { ".pzs" };
    }
    return {};
}

bool ResourcePicker::can_accept_file(const String& p_res_path) const {
    if (!is_editable() || p_res_path.empty()) return false;

    String ext = _extract_extension_lower(p_res_path);
    if (ext.empty()) return false;

    std::vector<String> allowed = get_extensions_for_type(base_type);
    if (!allowed.empty()) {
        return std::find(allowed.begin(), allowed.end(), ext) != allowed.end();
    }
    return base_type == "Resource";
}

bool ResourcePicker::try_drop_file(const String& p_res_path) {
    if (!can_accept_file(p_res_path)) return false;

    // copia la ruta antes de end_file_drag(), ya que p_res_path puede referenciar a s_dragged_res_path
    String dropped_path = p_res_path;

    picker_flags &= static_cast<uint8_t>(~(FLAG_DROP_HOVER | FLAG_DROP_INVALID | FLAG_POPUP_OPEN));
    hovered_entry = -1;
    end_file_drag();

    emit_signal("file_dropped");
    if (on_file_dropped_cb) on_file_dropped_cb(dropped_path);
    set_resource_path(dropped_path);
    return true;
}

/*construccion del menu desplegable desde classdb*/

void ResourcePicker::_rebuild_menu_entries() {
    menu_entries.clear();
    const auto& db = ClassDB::get_singleton();

    // opciones de creacion para el tipo base y sus subclases instanciables
    if (is_create_allowed()) {
        if (db.can_instantiate(base_type)) {
            menu_entries.push_back({ EntryKind::CreateClass, "Nuevo " + base_type, base_type });
        }
        std::vector<String> sub_classes = db.get_inheriters_from_class(base_type);
        for (const String& cls : sub_classes) {
            if (db.can_instantiate(cls)) {
                menu_entries.push_back({ EntryKind::CreateClass, "Nuevo " + cls, cls });
            }
        }
    }

    // opcion de carga desde disco manejada mediante filedialog
    if (is_load_allowed()) {
        menu_entries.push_back({ EntryKind::LoadFile, "Cargar...", "" });
    }

    // opcion para limpiar el recurso actual
    if (has_resource()) {
        menu_entries.push_back({ EntryKind::Clear, "Limpiar", "" });
    }
}

void ResourcePicker::_activate_entry(int p_index) {
    if (p_index < 0 || p_index >= static_cast<int>(menu_entries.size())) return;

    const MenuEntry entry = menu_entries[static_cast<size_t>(p_index)];
    picker_flags &= static_cast<uint8_t>(~FLAG_POPUP_OPEN);
    hovered_entry = -1;
    queue_redraw();

    switch (entry.kind) {
        case EntryKind::CreateClass:
            resource_path = "<" + entry.class_name + ">";
            emit_signal("resource_created");
            if (on_resource_created_cb) on_resource_created_cb(entry.class_name);
            break;

        case EntryKind::LoadFile:
            emit_signal("load_requested");
            if (on_load_requested_cb) on_load_requested_cb();
            break;

        case EntryKind::Clear:
            clear_resource();
            break;
    }
}

String ResourcePicker::_get_display_label() const {
    if (!has_resource()) return "<vacio>";
    if (resource_path.front() == '<') return resource_path;
    return fs::path(resource_path).filename().generic_string();
}

Rect2 ResourcePicker::_get_popup_rect(const Rect2& p_btn_rect) const {
    float popup_w = std::max(p_btn_rect.size.x, 190.0f);
    float popup_h = static_cast<float>(menu_entries.size()) * item_height + 4.0f;

    // evita salirse por el borde derecho cuando el control vive en el inspectordock
    float px = p_btn_rect.position.x;
    if (px + popup_w > 1180.0f && p_btn_rect.position.x + p_btn_rect.size.x > popup_w) {
        px = p_btn_rect.position.x + p_btn_rect.size.x - popup_w;
    }

    return Rect2(std::floor(px), std::floor(p_btn_rect.position.y + p_btn_rect.size.y + 2.0f), popup_w, popup_h);
}

bool ResourcePicker::has_overlay_point(const Vector2& p_point) const {
    if (!is_popup_open() || menu_entries.empty()) return false;
    return _get_popup_rect(get_global_rect()).has_point(p_point);
}

/*entrada dirigida por eventos*/

void ResourcePicker::_process(float p_delta) {
    Interface::_process(p_delta);

    // solo actua durante un arrastre activo (costo cero en reposo)
    if (!s_drag_active || !is_editable() || !is_visible_in_tree()) return;

    if (Input::is_mouse_button_just_released(MouseButton::Left)) {
        Rect2 rect = get_global_rect();
        Vector2 mouse_pos = Input::get_mouse_position();
        if (rect.has_point(mouse_pos) && can_accept_file(s_dragged_res_path)) {
            try_drop_file(s_dragged_res_path);
            return;
        }
    }
}

void ResourcePicker::_input(const Variant& p_event) {
    (void)p_event;

    if (!is_editable() || !is_visible_in_tree()) {
        if (picker_flags & (FLAG_POPUP_OPEN | FLAG_DROP_HOVER | FLAG_DROP_INVALID)) {
            picker_flags &= static_cast<uint8_t>(~(FLAG_POPUP_OPEN | FLAG_DROP_HOVER | FLAG_DROP_INVALID));
            hovered_entry = -1;
            queue_redraw();
        }
        return;
    }

    const Input::Event& ev = Input::get_current_event();
    Rect2 rect = get_global_rect();
    Vector2 mouse_pos = Input::get_mouse_position();

    // drag & drop de archivos arrastrados desde filesystemdock u otro origen
    if (s_drag_active) {
        bool inside      = rect.has_point(mouse_pos);
        bool valid_now   = inside && can_accept_file(s_dragged_res_path);
        bool invalid_now = inside && !valid_now;

        bool was_valid   = (picker_flags & FLAG_DROP_HOVER) != 0;
        bool was_invalid = (picker_flags & FLAG_DROP_INVALID) != 0;

        if (valid_now != was_valid || invalid_now != was_invalid) {
            if (valid_now)   picker_flags |= FLAG_DROP_HOVER;
            else             picker_flags &= static_cast<uint8_t>(~FLAG_DROP_HOVER);

            if (invalid_now) picker_flags |= FLAG_DROP_INVALID;
            else             picker_flags &= static_cast<uint8_t>(~FLAG_DROP_INVALID);

            queue_redraw();
        }

        if (valid_now && ev.type == Input::EventType::MouseButton &&
            ev.mouse_button == MouseButton::Left && !ev.pressed) {
            if (try_drop_file(s_dragged_res_path)) {
                Input::set_input_as_handled();
            }
            return;
        }
    } else if (picker_flags & (FLAG_DROP_HOVER | FLAG_DROP_INVALID)) {
        picker_flags &= static_cast<uint8_t>(~(FLAG_DROP_HOVER | FLAG_DROP_INVALID));
        queue_redraw();
    }

    if (is_popup_open()) {
        Rect2 popup_r = _get_popup_rect(rect);

        // actualiza la opcion resaltada y redibuja solo cuando cambia de fila
        if (ev.type == Input::EventType::MouseMotion) {
            int next_hover = -1;
            if (popup_r.has_point(mouse_pos)) {
                int idx = static_cast<int>((mouse_pos.y - (popup_r.position.y + 2.0f)) / item_height);
                next_hover = std::clamp(idx, 0, std::max(0, static_cast<int>(menu_entries.size()) - 1));
            }
            if (next_hover != hovered_entry) {
                hovered_entry = next_hover;
                queue_redraw();
            }
            return;
        }

        // clic izquierdo: activa la opcion o cierra el menu desplegado
        if (ev.type == Input::EventType::MouseButton && ev.mouse_button == MouseButton::Left && ev.pressed) {
            if (popup_r.has_point(mouse_pos)) {
                int idx = static_cast<int>((mouse_pos.y - (popup_r.position.y + 2.0f)) / item_height);
                int target = std::clamp(idx, 0, std::max(0, static_cast<int>(menu_entries.size()) - 1));
                _activate_entry(target);
                Input::set_input_as_handled();
            } else {
                picker_flags &= static_cast<uint8_t>(~FLAG_POPUP_OPEN);
                hovered_entry = -1;
                queue_redraw();
                if (rect.has_point(mouse_pos)) {
                    Input::set_input_as_handled();
                }
            }
            return;
        }

        // escape cierra el menu
        if (ev.type == Input::EventType::Key && ev.pressed && ev.key == Key::Escape) {
            picker_flags &= static_cast<uint8_t>(~FLAG_POPUP_OPEN);
            hovered_entry = -1;
            queue_redraw();
            Input::set_input_as_handled();
        }
        return;
    }

    // clic izquierdo: el cuerpo alterna el sub-inspector si hay recurso; la flecha derecha abre el menu
    if (ev.type == Input::EventType::MouseButton && ev.mouse_button == MouseButton::Left &&
        ev.pressed && !Input::is_input_handled() && is_mouse_hovered()) {
        grab_focus();
        float sep_x = rect.position.x + rect.size.x - 22.0f;
        bool clicked_arrow = (mouse_pos.x >= sep_x);

        if (has_resource() && !clicked_arrow && on_inspect_requested_cb) {
            on_inspect_requested_cb();
            Input::set_input_as_handled();
            return;
        }

        _rebuild_menu_entries();
        if (!menu_entries.empty()) {
            picker_flags |= FLAG_POPUP_OPEN;
            hovered_entry = -1;
            queue_redraw();
            Input::set_input_as_handled();
        }
    }
}

/*renderizado del boton y del overlay*/

void ResourcePicker::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod  = get_global_modulate();
    bool drop_valid   = (picker_flags & FLAG_DROP_HOVER) != 0;
    bool drop_invalid = (picker_flags & FLAG_DROP_INVALID) != 0;

    Ref<StyleBox> normal_sb = get_theme_stylebox("normal");
    if (normal_sb.is_valid() && !drop_valid && !drop_invalid) {
        normal_sb->draw(p_geometry, rect, mod);
    } else {
        Color bg_col     = is_editable() ? Color(0.11f, 0.13f, 0.17f, 1.0f) : Color(0.09f, 0.09f, 0.11f, 0.7f);
        Color border_col = drop_valid    ? Color(0.24f, 0.82f, 0.48f, 1.0f)
                         : drop_invalid  ? Color(0.88f, 0.28f, 0.28f, 1.0f)
                         : has_focus()   ? Color(0.24f, 0.62f, 0.96f, 1.0f)
                         : is_mouse_hovered() ? Color(0.42f, 0.48f, 0.58f, 1.0f)
                         : Color(0.28f, 0.32f, 0.40f, 1.0f);

        p_geometry->draw_rect(rect, bg_col * mod, true);
        p_geometry->draw_rect(rect, border_col * mod, false, (drop_valid || drop_invalid || has_focus()) ? 1.5f : 1.0f);
    }

    if (has_focus() && !drop_valid && !drop_invalid) {
        Ref<StyleBox> focus_sb = get_theme_stylebox("focus");
        if (focus_sb.is_valid()) {
            focus_sb->draw(p_geometry, rect, mod);
        }
    }

    // separador vertical y flecha desplegable a la derecha
    float arrow_w = 22.0f;
    float sep_x = rect.position.x + rect.size.x - arrow_w;
    p_geometry->draw_line(Vector2(sep_x, rect.position.y + 3.0f), Vector2(sep_x, rect.position.y + rect.size.y - 3.0f),
                          Color(0.24f, 0.28f, 0.36f, 1.0f) * mod, 1.0f);

    Ref<FontResource> active_font = get_theme_font("font");
    if (active_font.is_valid()) {
        String label = drop_valid   ? ("Soltar: " + fs::path(s_dragged_res_path).filename().generic_string())
                     : drop_invalid ? "Tipo incompatible"
                     : _get_display_label();
        Vector2 txt_sz = active_font->get_string_size(label);
        float text_y = std::floor(rect.position.y + (rect.size.y - txt_sz.y) * 0.5f);

        Color text_col = drop_valid     ? Color(0.40f, 0.95f, 0.62f, 1.0f)
                       : drop_invalid   ? Color(0.95f, 0.45f, 0.45f, 1.0f)
                       : has_resource() ? (has_theme_color_override("font_color") ? get_theme_color("font_color") : Color(0.92f, 0.94f, 0.98f, 1.0f))
                       : Color(0.55f, 0.60f, 0.68f, 1.0f);

        active_font->draw_text(p_geometry, Vector2(std::floor(rect.position.x + 8.0f), text_y), label, text_col * mod);

        String arrow = is_popup_open() ? "^" : "v";
        Vector2 arr_sz = active_font->get_string_size(arrow);
        active_font->draw_text(
            p_geometry,
            Vector2(std::floor(sep_x + (arrow_w - arr_sz.x) * 0.5f), std::floor(rect.position.y + (rect.size.y - arr_sz.y) * 0.5f)),
            arrow,
            Color(0.75f, 0.80f, 0.88f, 1.0f) * mod
        );
    }
}

void ResourcePicker::_draw_overlay(RenderingGeometry* p_geometry) {
    if (!p_geometry || !is_popup_open() || menu_entries.empty()) return;

    Rect2 rect    = get_global_rect();
    Color mod     = get_global_modulate();
    Rect2 popup_r = _get_popup_rect(rect);

    Ref<StyleBox> popup_sb = get_theme_stylebox("popup_panel");
    if (popup_sb.is_valid()) {
        popup_sb->draw(p_geometry, popup_r, mod);
    } else {
        p_geometry->draw_rect(popup_r, Color(0.11f, 0.12f, 0.16f, 0.98f) * mod, true);
        p_geometry->draw_rect(popup_r, Color(0.32f, 0.52f, 0.84f, 1.0f) * mod, false, 1.0f);
    }

    Ref<FontResource> active_font = get_theme_font("font");

    for (size_t i = 0; i < menu_entries.size(); ++i) {
        const MenuEntry& entry = menu_entries[i];
        Rect2 row_r(popup_r.position.x + 2.0f, popup_r.position.y + 2.0f + static_cast<float>(i) * item_height,
                    popup_r.size.x - 4.0f, item_height);

        if (static_cast<int>(i) == hovered_entry) {
            p_geometry->draw_rect(row_r, Color(0.20f, 0.44f, 0.76f, 1.0f) * mod, true);
        }

        if (active_font.is_valid()) {
            Vector2 ts = active_font->get_string_size(entry.label);
            Color col = (entry.kind == EntryKind::Clear)    ? Color(0.95f, 0.45f, 0.45f, 1.0f)
                      : (entry.kind == EntryKind::LoadFile) ? Color(0.65f, 0.85f, 1.00f, 1.0f)
                      : Color(0.92f, 0.94f, 0.98f, 1.0f);

            active_font->draw_text(
                p_geometry,
                Vector2(std::floor(row_r.position.x + 8.0f), std::floor(row_r.position.y + (row_r.size.y - ts.y) * 0.5f)),
                entry.label,
                col * mod
            );
        }
    }
}

/*registro de clase*/

void ResourcePicker::_bind_methods() {
    ClassDB::add_property_group<ResourcePicker>("Resource");
    ClassDB::add_property("base_type",     &ResourcePicker::set_base_type,     &ResourcePicker::get_base_type);
    ClassDB::add_property("resource_path", &ResourcePicker::set_resource_path, &ResourcePicker::get_resource_path);

    ClassDB::add_property_group<ResourcePicker>("Behavior");
    ClassDB::add_property("editable",      &ResourcePicker::set_editable,      &ResourcePicker::is_editable);
    ClassDB::add_property("allow_create",  &ResourcePicker::set_allow_create,  &ResourcePicker::is_create_allowed);
    ClassDB::add_property("allow_load",    &ResourcePicker::set_allow_load,    &ResourcePicker::is_load_allowed);

    // elementos de tema de resourcepicker
    ClassDB::bind_theme_color<ResourcePicker>("font_color");
    ClassDB::bind_theme_font<ResourcePicker>("font");
    ClassDB::bind_theme_font_size<ResourcePicker>("font_size");
    ClassDB::bind_theme_stylebox<ResourcePicker>("normal");
    ClassDB::bind_theme_stylebox<ResourcePicker>("focus");
    ClassDB::bind_theme_stylebox<ResourcePicker>("popup_panel");

    ClassDB::bind_method("clear_resource", &ResourcePicker::clear_resource, "Resource");

    ClassDB::add_signal<ResourcePicker>("resource_changed", {}, "Resource");
    ClassDB::add_signal<ResourcePicker>("resource_created", {}, "Resource");
    ClassDB::add_signal<ResourcePicker>("resource_cleared", {}, "Resource");
    ClassDB::add_signal<ResourcePicker>("file_dropped",     {}, "Input");
    ClassDB::add_signal<ResourcePicker>("load_requested",   {}, "Input");
}