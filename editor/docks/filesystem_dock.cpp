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
#include "classes/extra/accept_dialog.h"
#include "classes/interface/box_container.h"
#include "classes/interface/scroll_container.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/button.h"
#include "classes/interface/label.h"
#include "classes/interface/popup_menu.h"
#include "classes/interface/resource_picker.h"
#include "classes/resources/font_resource.h"
#include "globals/input/input.h"
#include "globals/rendering_global/rendering_global.h"
#include "platform/os.h"
#include <filesystem>
#include <algorithm>
#include <cmath>

namespace fs = std::filesystem;

/*ciclo de vida*/

FileSystemDock::FileSystemDock(const String& p_title)
    : EditorDock(p_title, "") {
    clear_placeholder();
    _build_ui();
    _build_context_menu();
}

FileSystemDock::~FileSystemDock() {
    if (active_confirm_dialog) {
        RenderingGlobal::get().destroy_window(active_confirm_dialog);
        active_confirm_dialog.reset();
    }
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

void FileSystemDock::_build_context_menu() {
    static Ref<StyleBox> s_popup_panel = EditorTheme::make_flat(
        Color(0.095f, 0.112f, 0.148f, 0.98f),
        EditorTheme::BORDER_SUBTLE,
        1.0f,
        6.0f
    );
    static Ref<StyleBox> s_popup_hover = EditorTheme::make_flat(
        EditorTheme::ACCENT_DARK,
        EditorTheme::ACCENT_MID,
        1.0f,
        4.0f
    );

    context_menu = new PopupMenu("FSContextMenu");
    context_menu->set_font(FontResource::get_default_font(12));
    context_menu->add_theme_stylebox_override("panel", s_popup_panel);
    context_menu->add_theme_stylebox_override("hover", s_popup_hover);
    context_menu->add_theme_color_override("font_color", EditorTheme::TEXT_MAIN);
    context_menu->add_theme_color_override("font_accelerator_color", EditorTheme::TEXT_SECONDARY);
    context_menu->set_on_id_pressed([this](int64_t p_id) { _on_context_action(p_id); });
    add_child(context_menu);
}

void FileSystemDock::_update_context_menu_input() {
    if (!is_visible_in_tree() || !list_scroll || !context_menu) return;
    if (!Input::is_mouse_button_just_pressed(MouseButton::Right)) return;

    Vector2 mouse_pos = Input::get_mouse_position();
    if (!list_scroll->get_global_rect().has_point(mouse_pos)) return;

    context_target_full_path.clear();
    context_target_res_path.clear();
    context_target_is_dir = false;

    for (const auto& row : visible_rows) {
        if (row.button && row.button->get_global_rect().has_point(mouse_pos)) {
            context_target_full_path = row.full_path;
            context_target_res_path  = row.res_path;
            context_target_is_dir    = row.is_dir;

            if (!row.is_dir && !_is_path_selected(row.res_path)) {
                selected_path = row.res_path;
                selected_paths = { row.res_path };
                _update_selection_visuals();
            }
            break;
        }
    }

    _open_context_menu(mouse_pos);
}

void FileSystemDock::_open_context_menu(const Vector2& p_mouse_pos) {
    if (!context_menu) return;

    bool has_target = !context_target_full_path.empty();
    context_menu->clear();

    if (has_target) {
        context_menu->add_item(context_target_is_dir ? "Abrir carpeta" : "Abrir", CTX_OPEN);
        context_menu->add_separator();
    }

    context_menu->add_item("Nueva carpeta", CTX_NEW_FOLDER);
    context_menu->add_item("Nueva escena...", CTX_NEW_SCENE);
    context_menu->add_item("Nuevo script...", CTX_NEW_SCRIPT);
    context_menu->add_separator();

    if (has_target) {
        context_menu->add_item("Renombrar...", CTX_RENAME);
        context_menu->add_item("Eliminar",     CTX_DELETE);
        context_menu->add_separator();
    }

    context_menu->add_item("Mostrar en el explorador", CTX_SHOW_IN_EXPLORER);
    context_menu->add_item("Actualizar", CTX_REFRESH);
    context_menu->popup(Vector2(std::floor(p_mouse_pos.x), std::floor(p_mouse_pos.y)));
}

void FileSystemDock::_on_context_action(int64_t p_id) {
    switch (p_id) {
        case CTX_OPEN:
            if (context_target_is_dir) {
                navigate_to(context_target_full_path);
            } else if (!context_target_res_path.empty()) {
                emit_signal("file_activated");
                if (on_file_activated_cb) on_file_activated_cb(context_target_res_path);
            }
            break;
        case CTX_SHOW_IN_EXPLORER: {
            String target = context_target_full_path.empty() ? current_dir : context_target_full_path;
            if (!target.empty()) {
                OS::get().shell_show_in_file_manager(target, context_target_full_path.empty());
            }
            break;
        }
        case CTX_NEW_FOLDER:
            create_new_folder();
            break;

        case CTX_NEW_SCENE:
            emit_signal("new_scene_requested");
            break;

        case CTX_NEW_SCRIPT:
            emit_signal("new_script_requested");
            break;

        case CTX_RENAME:
            emit_signal("rename_file_requested");
            break;

        case CTX_DELETE:
            if (!context_target_full_path.empty()) {
                String name = fs::path(context_target_full_path).filename().generic_string();
                _request_delete_entry(context_target_full_path, name);
            }
            break;

        case CTX_REFRESH:
            refresh();
            break;

        default:
            break;
    }
}

void FileSystemDock::create_new_folder() {
    if (current_dir.empty()) return;

    String base = "NuevaCarpeta";
    String candidate = (fs::path(current_dir) / base).generic_string();
    int idx = 1;
    while (FileAccess::dir_exists(candidate)) {
        candidate = (fs::path(current_dir) / (base + "_" + std::to_string(idx++))).generic_string();
    }

    if (FileAccess::make_dir_recursive(candidate)) {
        refresh();
    }
}

void FileSystemDock::_request_delete_entry(const String& p_abs_path, const String& p_display_name) {
    if (p_abs_path.empty() || !_is_within_root(p_abs_path)) return;

    if (active_confirm_dialog) {
        RenderingGlobal::get().destroy_window(active_confirm_dialog);
        active_confirm_dialog.reset();
    }

    active_confirm_dialog = std::make_shared<AcceptDialog>();
    active_confirm_dialog->set_dialog_title("Eliminar archivo");
    active_confirm_dialog->set_dialog_text("¿Eliminar permanentemente '" + p_display_name + "'?");
    active_confirm_dialog->set_ok_button_text("Eliminar");
    active_confirm_dialog->set_cancel_button_text("Cancelar");
    active_confirm_dialog->set_cancel_button_visible(true);

    active_confirm_dialog->set_on_confirmed([this, p_abs_path]() {
        std::error_code ec;
        fs::remove_all(fs::path(p_abs_path), ec);
        if (!ec) {
            refresh();
        }
    });

    if (active_confirm_dialog->popup(Size2i(440, 170), Point2i(360, 260))) {
        active_confirm_dialog->set_title_bar_gradient(EditorTheme::SURFACE_HOVER, EditorTheme::BG_DARKEST, true);
        active_confirm_dialog->set_title_bar_border_color(EditorTheme::BORDER_SUBTLE);
        active_confirm_dialog->set_title_bar_text_color(EditorTheme::TEXT_MAIN);
        active_confirm_dialog->set_title_bar_button_hover_color(EditorTheme::SURFACE_ACTIVE);
        RenderingGlobal::get().register_window(active_confirm_dialog);
    }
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
    // sincroniza automaticamente con la carpeta del proyecto activo en ProjectSettings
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

/*seleccion simple y multiple*/

void FileSystemDock::set_multi_select_enabled(bool p_enabled) {
    if (multi_select_enabled == p_enabled) return;
    multi_select_enabled = p_enabled;

    if (!multi_select_enabled && selected_paths.size() > 1) {
        selected_paths.clear();
        if (!selected_path.empty()) selected_paths.push_back(selected_path);
        _update_selection_visuals();
    }
}

void FileSystemDock::clear_selection() {
    selected_path.clear();
    selected_paths.clear();
    _update_selection_visuals();
}

bool FileSystemDock::_is_path_selected(const String& p_res_path) const {
    return std::find(selected_paths.begin(), selected_paths.end(), p_res_path) != selected_paths.end();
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

        bool is_sel = (!entry.is_dir && _is_path_selected(entry.res_path));
        apply_flat_button_style(btn, is_sel);

        Entry copy = entry;
        btn->set_on_pressed([this, copy]() {
            if (drag_started_this_press) return;
            _on_entry_clicked(copy);
        });

        list_vbox->add_child(btn);
        visible_rows.push_back({ btn, entry.full_path, entry.res_path, entry.is_dir });
    }

    list_vbox->queue_sort();
    queue_redraw();
}

void FileSystemDock::_update_selection_visuals() {
    for (const auto& row : visible_rows) {
        if (row.button) {
            bool is_sel = (!row.is_dir && _is_path_selected(row.res_path));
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

    bool is_double_click = (!Input::is_ctrl_pressed() && last_clicked_path == p_entry.res_path && double_click_timer > 0.0f);
    last_clicked_path = p_entry.res_path;
    double_click_timer = 0.35f;

    if (multi_select_enabled && Input::is_ctrl_pressed()) {
        auto it = std::find(selected_paths.begin(), selected_paths.end(), p_entry.res_path);
        if (it != selected_paths.end()) {
            selected_paths.erase(it);
            selected_path = selected_paths.empty() ? "" : selected_paths.back();
        } else {
            selected_paths.push_back(p_entry.res_path);
            selected_path = p_entry.res_path;
        }
    } else {
        selected_path = p_entry.res_path;
        selected_paths = { p_entry.res_path };
    }

    _update_selection_visuals();

    emit_signal("file_selected");
    if (on_file_selected_cb) on_file_selected_cb(selected_path);
    if (multi_select_enabled && on_files_selected_cb) {
        on_files_selected_cb(selected_paths);
    }

    if (is_double_click) {
        double_click_timer = 0.0f;
        emit_signal("file_activated");
        if (on_file_activated_cb) on_file_activated_cb(selected_path);
    }
}

/*arrastre de recursos hacia el Inspector*/

void FileSystemDock::_update_file_drag() {
    Vector2 mouse_pos = Input::get_mouse_position();

    // detecta el inicio de pulsacion sobre un archivo visible para preparar drag & drop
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

    // cancelacion inmediata con Escape durante el arrastre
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

    // redibuja el overlay flotante solo cuando el cursor se mueve durante el arrastre
    if (ResourcePicker::is_file_dragging()) {
        if (mouse_pos != last_drag_mouse_pos) {
            last_drag_mouse_pos = mouse_pos;
            queue_redraw();
        }

        // finaliza el arrastre global un frame despues de soltar para que ResourcePicker procese el drop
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
    _update_context_menu_input();

    if (active_confirm_dialog && active_confirm_dialog->should_close()) {
        active_confirm_dialog.reset();
    }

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
    ClassDB::add_signal<FileSystemDock>("file_selected",         {}, "FileSystem");
    ClassDB::add_signal<FileSystemDock>("file_activated",        {}, "FileSystem");
    ClassDB::add_signal<FileSystemDock>("new_scene_requested",   {}, "FileSystem");
    ClassDB::add_signal<FileSystemDock>("new_script_requested",  {}, "FileSystem");
    ClassDB::add_signal<FileSystemDock>("rename_file_requested", {}, "FileSystem");
}