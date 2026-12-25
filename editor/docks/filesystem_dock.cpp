// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/docks/filesystem_dock.h"
#include "editor/editor_theme.h"
#include "core/project_settings.h"
#include "core/class_db.h"
#include "classes/file_access.h"
#include "classes/interface/box_container.h"
#include "classes/interface/scroll_container.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/button.h"
#include "classes/interface/label.h"
#include "classes/interface/resource_picker.h"
#include "classes/resources/font_resource.h"
#include "globals/input/input.h"
#include <filesystem>
#include <algorithm>
#include <cmath>

namespace fs = std::filesystem;

/*ciclo de vida*/

FileSystemDock::FileSystemDock(const String& p_title)
    : EditorDock(p_title, "") {
    clear_placeholder();
    _build_ui();
}

void FileSystemDock::_build_ui() {
    if (!content_vbox) return;

    /*barra de navegacion*/

    nav_hbox = new HBoxContainer("FSNavHBox");
    nav_hbox->set_separation(4.0f);
    content_vbox->add_child(nav_hbox);

    btn_up = new Button("FSBtnUp");
    btn_up->set_text("^");
    btn_up->set_custom_minimum_size(Vector2(28.0f, 26.0f));
    apply_flat_button_style(btn_up, false);
    nav_hbox->add_child(btn_up);

    btn_refresh = new Button("FSBtnRefresh");
    btn_refresh->set_text("R");
    btn_refresh->set_custom_minimum_size(Vector2(28.0f, 26.0f));
    apply_flat_button_style(btn_refresh, false);
    nav_hbox->add_child(btn_refresh);

    lbl_path = new Label("FSLblPath");
    lbl_path->set_text("res://");
    lbl_path->set_font(FontResource::get_default_font(12));
    lbl_path->set_font_color(EditorTheme::TEXT_SECONDARY);
    lbl_path->set_vertical_alignment(Label::VALIGN_CENTER);
    lbl_path->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    nav_hbox->add_child(lbl_path);

    /*filtro de busqueda*/

    filter_edit = new LineEdit("FSFilterEdit");
    filter_edit->set_placeholder_text("Filtrar archivos...");
    filter_edit->set_style_normal(EditorTheme::input_normal());
    filter_edit->set_style_focus(EditorTheme::input_focus());
    filter_edit->set_style_read_only(EditorTheme::input_read_only());
    filter_edit->set_custom_minimum_size(Vector2(0.0f, 28.0f));
    content_vbox->add_child(filter_edit);

    /*lista desplazable de archivos*/

    list_scroll = new ScrollContainer("FSListScroll");
    list_scroll->set_horizontal_scroll_mode(ScrollContainer::ScrollMode::Disabled);
    content_vbox->add_child(list_scroll);

    list_vbox = new VBoxContainer("FSListVBox");
    list_vbox->set_separation(3.0f);
    list_scroll->add_child(list_vbox);

    /*eventos*/

    btn_up->set_on_pressed([this]()      { navigate_up(); });
    btn_refresh->set_on_pressed([this]() { refresh(); });

    filter_edit->connect("text_changed", [this](const std::vector<Variant>&) {
        _rebuild_list();
    });
}

/*navegacion y control*/

void FileSystemDock::set_root_dir(const String& p_abs_dir) {
    if (p_abs_dir.empty()) {
        root_dir.clear();
        current_dir.clear();
        _clear_list();
        return;
    }

    std::error_code ec;
    fs::path canon = fs::weakly_canonical(fs::path(p_abs_dir), ec);
    root_dir = ec ? p_abs_dir : canon.generic_string();
    navigate_to(root_dir);
}

void FileSystemDock::refresh() {
    // Sincroniza automaticamente con la carpeta del proyecto activo en ProjectSettings
    const String& proj_dir = ProjectSettings::get().get_project_dir();
    if (!proj_dir.empty()) {
        std::error_code ec;
        fs::path canon = fs::weakly_canonical(fs::path(proj_dir), ec);
        String resolved = ec ? proj_dir : canon.generic_string();
        if (root_dir != resolved) {
            root_dir = resolved;
            current_dir = root_dir;
        }
    }

    if (current_dir.empty() || !FileAccess::dir_exists(current_dir)) {
        current_dir = root_dir;
    }

    if (lbl_path) lbl_path->set_text(_to_res_path(current_dir));
    if (btn_up)   btn_up->set_disabled(current_dir.empty() || current_dir == root_dir);

    _scan_current_dir();
    _rebuild_list();
}

void FileSystemDock::navigate_to(const String& p_abs_dir) {
    if (p_abs_dir.empty()) return;

    std::error_code ec;
    fs::path canon = fs::weakly_canonical(fs::path(p_abs_dir), ec);
    String target = ec ? p_abs_dir : canon.generic_string();

    if (!FileAccess::dir_exists(target) || !_is_within_root(target)) return;

    current_dir = target;
    if (lbl_path) lbl_path->set_text(_to_res_path(current_dir));
    if (btn_up)   btn_up->set_disabled(current_dir == root_dir);

    _scan_current_dir();
    _rebuild_list();
}

void FileSystemDock::navigate_up() {
    if (current_dir.empty() || current_dir == root_dir) return;

    String parent_str = fs::path(current_dir).parent_path().generic_string();
    if (!parent_str.empty() && _is_within_root(parent_str)) {
        navigate_to(parent_str);
    }
}

/*exploracion y render de lista*/

void FileSystemDock::_scan_current_dir() {
    entries.clear();
    if (current_dir.empty()) return;

    std::error_code ec;
    for (const auto& item : fs::directory_iterator(fs::path(current_dir), fs::directory_options::skip_permission_denied, ec)) {
        String name = item.path().filename().generic_string();
        if (name.empty() || name[0] == '.') continue;

        Entry e;
        e.name      = name;
        e.full_path = item.path().generic_string();
        e.res_path  = _to_res_path(e.full_path);
        e.is_dir    = item.is_directory(ec);
        e.extension = e.is_dir ? "" : to_lower_ascii(item.path().extension().generic_string());
        entries.push_back(std::move(e));
    }

    std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
        if (a.is_dir != b.is_dir) return a.is_dir > b.is_dir;
        return to_lower_ascii(a.name) < to_lower_ascii(b.name);
    });
}

void FileSystemDock::_clear_list() {
    visible_rows.clear();
    clear_container_children(list_vbox);
}

void FileSystemDock::_rebuild_list() {
    _clear_list();
    if (!list_vbox || !list_scroll) return;

    String query = filter_edit ? to_lower_ascii(filter_edit->get_text()) : "";
    float row_w = std::floor(std::max(60.0f, list_scroll->get_size().x - 14.0f));

    Ref<Texture2D> folder_icon = EditorTheme::load_folder_icon();
    Ref<Texture2D> file_icon   = EditorTheme::load_file_icon();

    for (const auto& entry : entries) {
        if (!query.empty() && to_lower_ascii(entry.name).find(query) == String::npos) {
            continue;
        }

        Button* btn = new Button("FSEntry_" + entry.name);
        btn->set_font(FontResource::get_default_font(12));
        btn->set_text(entry.name);
        btn->set_icon(entry.is_dir ? Ref<Texture>(folder_icon) : Ref<Texture>(file_icon));
        btn->set_icon_modulate(entry.is_dir ? EditorTheme::DETAIL_YELLOW : _get_file_tint(entry.extension));
        btn->set_icon_layout(Button::IconLayout::Left);
        btn->set_icon_size(Vector2(16.0f, 16.0f));
        btn->set_custom_minimum_size(Vector2(0.0f, 26.0f));
        btn->set_size(Vector2(row_w, 26.0f));

        bool is_sel = (!entry.is_dir && entry.res_path == selected_path);
        apply_flat_button_style(btn, is_sel);

        Entry copy = entry;
        btn->set_on_pressed([this, copy]() {
            if (drag_started_this_press) return;
            _on_entry_clicked(copy);
        });

        list_vbox->add_child(btn);
        visible_rows.push_back({ btn, entry.res_path, entry.is_dir });
    }

    list_vbox->queue_sort();
    queue_redraw();
}

void FileSystemDock::_update_selection_visuals() {
    for (const auto& row : visible_rows) {
        if (row.button) {
            bool is_sel = (!row.is_dir && row.res_path == selected_path);
            apply_flat_button_style(row.button, is_sel);
        }
    }
    queue_redraw();
}

void FileSystemDock::_on_entry_clicked(const Entry& p_entry) {
    if (p_entry.is_dir) {
        navigate_to(p_entry.full_path);
        return;
    }

    bool is_double_click = (last_clicked_path == p_entry.res_path && double_click_timer > 0.0f);
    last_clicked_path = p_entry.res_path;
    double_click_timer = 0.35f;

    selected_path = p_entry.res_path;
    _update_selection_visuals();

    emit_signal("file_selected");
    if (on_file_selected_cb) on_file_selected_cb(selected_path);

    if (is_double_click) {
        double_click_timer = 0.0f;
        emit_signal("file_activated");
        if (on_file_activated_cb) on_file_activated_cb(selected_path);
    }
}

/*arrastre de recursos hacia el Inspector*/

void FileSystemDock::_update_file_drag() {
    Vector2 mouse_pos = Input::get_mouse_position();

    // Detecta el inicio de pulsacion sobre un archivo visible para preparar drag & drop
    if (Input::is_mouse_button_just_pressed(MouseButton::Left) && list_scroll && list_scroll->get_global_rect().has_point(mouse_pos)) {
        drag_started_this_press = false;
        for (const auto& row : visible_rows) {
            if (!row.is_dir && row.button && row.button->get_global_rect().has_point(mouse_pos)) {
                tracking_drag = true;
                pending_drag_path = row.res_path;
                drag_start_pos = mouse_pos;
                last_drag_mouse_pos = mouse_pos;
                break;
            }
        }
    }

    // Cancelacion inmediata con Escape durante el arrastre
    if (ResourcePicker::is_file_dragging() && Input::is_key_just_pressed(Key::Escape)) {
        ResourcePicker::end_file_drag();
        tracking_drag = false;
        pending_drag_path.clear();
        queue_redraw();
        return;
    }

    if (tracking_drag) {
        if (Input::is_mouse_button_pressed(MouseButton::Left)) {
            if (!ResourcePicker::is_file_dragging() && (mouse_pos - drag_start_pos).length_squared() >= 25.0f) {
                ResourcePicker::begin_file_drag(pending_drag_path);
                drag_started_this_press = true;
                last_drag_mouse_pos = mouse_pos;
                queue_redraw();
            }
        } else {
            tracking_drag = false;
            pending_drag_path.clear();
        }
    }

    // Redibuja el overlay flotante solo cuando el cursor se mueve durante el arrastre
    if (ResourcePicker::is_file_dragging()) {
        if (mouse_pos != last_drag_mouse_pos) {
            last_drag_mouse_pos = mouse_pos;
            queue_redraw();
        }

        // Finaliza el arrastre global un frame despues de soltar para que ResourcePicker procese el drop
        if (!Input::is_mouse_button_pressed(MouseButton::Left) &&
            !Input::is_mouse_button_just_released(MouseButton::Left)) {
            ResourcePicker::end_file_drag();
            drag_started_this_press = false;
            queue_redraw();
        }
    } else if (!Input::is_mouse_button_pressed(MouseButton::Left)) {
        drag_started_this_press = false;
    }
}

/*layout adaptable*/

void FileSystemDock::_update_responsive_layout() {
    if (!content_vbox || !nav_hbox || !filter_edit || !list_scroll) return;

    Vector2 sz = get_size();
    if (sz.x <= 1.0f || sz.y <= 1.0f || sz == last_layout_size) return;
    last_layout_size = sz;

    constexpr float PAD_X    = 20.0f;
    constexpr float PAD_Y    = 20.0f;
    constexpr float NAV_H    = 26.0f;
    constexpr float FILTER_H = 28.0f;
    constexpr float V_SEPS   = 12.0f;

    float inner_w  = std::floor(std::max(80.0f, sz.x - PAD_X));
    float inner_h  = std::floor(std::max(80.0f, sz.y - PAD_Y));
    float scroll_h = std::floor(std::max(40.0f, inner_h - NAV_H - FILTER_H - V_SEPS));

    nav_hbox->set_custom_minimum_size(Vector2(0.0f, NAV_H));
    nav_hbox->set_size(Vector2(inner_w, NAV_H));

    float path_w = std::floor(std::max(24.0f, inner_w - 28.0f - 28.0f - 8.0f));
    lbl_path->set_custom_minimum_size(Vector2(0.0f, NAV_H));
    lbl_path->set_size(Vector2(path_w, NAV_H));

    filter_edit->set_custom_minimum_size(Vector2(0.0f, FILTER_H));
    filter_edit->set_size(Vector2(inner_w, FILTER_H));

    list_scroll->set_custom_minimum_size(Vector2(0.0f, scroll_h));
    list_scroll->set_size(Vector2(inner_w, scroll_h));

    float row_w = std::floor(std::max(60.0f, inner_w - 14.0f));
    for (const auto& row : visible_rows) {
        if (row.button) {
            row.button->set_size(Vector2(row_w, 26.0f));
        }
    }

    content_vbox->queue_sort();
    queue_redraw();
}

/*procesamiento*/

void FileSystemDock::_process(float p_delta) {
    EditorDock::_process(p_delta);
    _update_responsive_layout();
    _update_file_drag();

    if (double_click_timer > 0.0f) {
        double_click_timer = std::max(0.0f, double_click_timer - p_delta);
    }
}

/*utilidades internas*/

String FileSystemDock::_to_res_path(const String& p_abs_path) const {
    if (root_dir.empty()) return p_abs_path;

    std::error_code ec;
    fs::path rel = fs::relative(fs::path(p_abs_path), fs::path(root_dir), ec);
    if (!ec) {
        String rel_str = rel.generic_string();
        if (rel_str == "." || rel_str.empty()) return "res://";
        if (rel_str.rfind("..", 0) != 0) return "res://" + rel_str;
    }
    return p_abs_path;
}

bool FileSystemDock::_is_within_root(const String& p_abs_path) const {
    if (root_dir.empty()) return true;

    std::error_code ec;
    fs::path abs_target = fs::weakly_canonical(fs::path(p_abs_path), ec);
    fs::path abs_root   = fs::weakly_canonical(fs::path(root_dir), ec);
    if (ec) return false;

    fs::path rel = fs::relative(abs_target, abs_root, ec);
    if (ec) return false;
    return rel.generic_string().rfind("..", 0) != 0;
}

Color FileSystemDock::_get_file_tint(const String& p_ext) {
    if (p_ext == ".pzs" || p_ext == ".pzl") return EditorTheme::ACCENT_LIGHT;
    if (p_ext == ".cpp" || p_ext == ".h" || p_ext == ".hpp" || p_ext == ".wc") return EditorTheme::DETAIL_GREEN;
    if (p_ext == ".png" || p_ext == ".jpg" || p_ext == ".svg") return EditorTheme::DETAIL_YELLOW;
    return EditorTheme::TEXT_SECONDARY;
}

/*registro de clase*/

void FileSystemDock::_bind_methods() {
    ClassDB::add_signal<FileSystemDock>("file_selected",  {}, "FileSystem");
    ClassDB::add_signal<FileSystemDock>("file_activated", {}, "FileSystem");
}