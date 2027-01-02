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
#include "classes/interface/line_edit.h"
#include "classes/interface/button.h"
#include "classes/interface/label.h"
#include "classes/interface/popup_menu.h"
#include "classes/interface/resource_picker.h"
#include "classes/interface/tree.h"
#include "classes/resources/font_resource.h"
#include "globals/input/input.h"
#include "globals/rendering_global/rendering_global.h"
#include "platform/os.h"
#include <algorithm>
#include <cmath>
#include <filesystem>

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

    /*arbol jerarquico de archivos*/

    file_tree = new Tree("FSFileTree");
    file_tree->set_font(FontResource::get_default_font(12));
    file_tree->set_row_height(24.0f);
    file_tree->set_indent_size(16.0f);
    file_tree->set_icon_size(15.0f);
    file_tree->set_hide_root(false);
    file_tree->set_allow_rearrange(false);
    // mantiene allow_rename desactivado por defecto para que doble clic abra archivos en vez de renombrar
    file_tree->set_allow_rename(false);
    file_tree->set_allow_delete(true);
    file_tree->set_allow_multi_select(multi_select_enabled);
    file_tree->add_theme_stylebox_override("panel", EditorTheme::make_flat(EditorTheme::BG_DARKEST, EditorTheme::BORDER_SUBTLE, 1.0f, 2.0f));
    file_tree->add_theme_stylebox_override("selected", EditorTheme::make_flat(EditorTheme::ACCENT_DARK, EditorTheme::ACCENT_MID, 1.0f, 0.0f));
    file_tree->add_theme_stylebox_override("hovered", EditorTheme::make_flat(EditorTheme::SURFACE_HOVER, Color::transparent(), 0.0f, 0.0f));
    content_vbox->add_child(file_tree);

    /*eventos*/

    btn_up->set_on_pressed([this]()      { navigate_up(); });
    btn_refresh->set_on_pressed([this]() { refresh(); });

    filter_edit->connect("text_changed", [this](const std::vector<Variant>&) {
        _rebuild_tree();
    });

    file_tree->set_on_item_selected([this](TreeItem*) {
        _sync_selection_from_tree();
    });

    file_tree->set_on_multi_selected([this](const std::vector<TreeItem*>&) {
        _sync_selection_from_tree();
    });

    file_tree->set_on_item_activated([this](TreeItem* p_item) {
        if (!p_item || !p_item->get_metadata()) return;
        const Entry* e = static_cast<const Entry*>(p_item->get_metadata());
        if (e->is_dir) {
            p_item->set_collapsed(!p_item->is_collapsed());
            file_tree->queue_redraw();
        } else {
            emit_signal("file_activated");
            if (on_file_activated_cb) on_file_activated_cb(e->res_path);
        }
    });

    file_tree->set_on_item_rmb_selected([this](TreeItem* p_item, const Vector2& p_pos) {
        _open_context_menu(p_pos, p_item);
    });

    file_tree->set_on_item_renamed([this](TreeItem* p_item, const String& p_new_name) {
        file_tree->set_allow_rename(false);
        _commit_disk_rename(p_item, p_new_name);
    });

    file_tree->set_on_item_delete_requested([this](TreeItem* p_item) {
        if (!p_item || !p_item->get_metadata()) return;
        const Entry* e = static_cast<const Entry*>(p_item->get_metadata());
        if (e->full_path == root_dir) return;
        _request_delete_entry(e->full_path, e->name);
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

void FileSystemDock::_open_context_menu(const Vector2& p_mouse_pos, TreeItem* p_item) {
    if (!context_menu) return;

    context_target_item = p_item;
    context_target_full_path.clear();
    context_target_res_path.clear();
    context_target_is_dir = false;

    if (p_item && p_item->get_metadata()) {
        const Entry* e = static_cast<const Entry*>(p_item->get_metadata());
        context_target_full_path = e->full_path;
        context_target_res_path  = e->res_path;
        context_target_is_dir    = e->is_dir;
    }

    bool has_target = !context_target_full_path.empty();
    bool is_root    = (context_target_full_path == root_dir);

    context_menu->clear();

    if (has_target && !is_root) {
        context_menu->add_item(context_target_is_dir ? "Abrir carpeta" : "Abrir", CTX_OPEN);
        context_menu->add_separator();
    }

    context_menu->add_item("Nueva carpeta", CTX_NEW_FOLDER);
    context_menu->add_item("Nueva escena...", CTX_NEW_SCENE);
    context_menu->add_item("Nuevo script...", CTX_NEW_SCRIPT);
    context_menu->add_separator();

    if (has_target && !is_root) {
        context_menu->add_item("Renombrar...", CTX_RENAME, "F2");
        context_menu->add_item("Duplicar",     CTX_DUPLICATE);
        context_menu->add_item("Eliminar",     CTX_DELETE, "Supr");
        context_menu->add_separator();
    }

    context_menu->add_item("Mostrar en el explorador", CTX_SHOW_IN_EXPLORER);
    context_menu->add_item("Actualizar", CTX_REFRESH);
    context_menu->popup(Vector2(std::floor(p_mouse_pos.x), std::floor(p_mouse_pos.y)));
}

void FileSystemDock::_on_context_action(int64_t p_id) {
    switch (p_id) {
        case CTX_OPEN:
            if (context_target_is_dir && context_target_item) {
                context_target_item->set_collapsed(!context_target_item->is_collapsed());
                file_tree->queue_redraw();
            } else if (!context_target_res_path.empty()) {
                emit_signal("file_activated");
                if (on_file_activated_cb) on_file_activated_cb(context_target_res_path);
            }
            break;

        case CTX_SHOW_IN_EXPLORER: {
            String target = context_target_full_path.empty() ? current_dir : context_target_full_path;
            if (!target.empty()) {
                OS::get().shell_show_in_file_manager(target, context_target_full_path.empty() || context_target_is_dir);
            }
            break;
        }

        case CTX_NEW_FOLDER: {
            String parent_dir = _get_target_dir_for_creation();
            if (!context_target_full_path.empty()) {
                parent_dir = context_target_is_dir
                    ? context_target_full_path
                    : fs::path(context_target_full_path).parent_path().generic_string();
            }
            create_new_folder(parent_dir);
            break;
        }

        case CTX_NEW_SCENE:
            emit_signal("new_scene_requested");
            break;

        case CTX_NEW_SCRIPT: {
            String target_dir = _get_target_dir_for_creation();
            if (!context_target_full_path.empty()) {
                target_dir = context_target_is_dir
                    ? context_target_full_path
                    : fs::path(context_target_full_path).parent_path().generic_string();
            }
            emit_signal("new_script_requested");
            if (on_new_script_requested_cb) {
                on_new_script_requested_cb(_to_res_path(target_dir));
            }
            break;
        }

        case CTX_RENAME:
            if (context_target_item && context_target_full_path != root_dir) {
                _start_inline_rename(context_target_item);
            }
            break;

        case CTX_DUPLICATE:
            if (!context_target_full_path.empty() && context_target_full_path != root_dir) {
                _duplicate_entry(context_target_full_path);
            }
            break;

        case CTX_DELETE:
            if (!context_target_full_path.empty() && context_target_full_path != root_dir) {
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

/*creacion, renombrado, duplicado y eliminacion*/

String FileSystemDock::_get_target_dir_for_creation() const {
    if (file_tree) {
        if (TreeItem* sel = file_tree->get_selected()) {
            if (sel->get_metadata()) {
                const Entry* e = static_cast<const Entry*>(sel->get_metadata());
                return e->is_dir ? e->full_path : fs::path(e->full_path).parent_path().generic_string();
            }
        }
    }
    return current_dir.empty() ? root_dir : current_dir;
}

void FileSystemDock::create_new_folder(const String& p_parent_dir) {
    String base_dir = p_parent_dir.empty() ? _get_target_dir_for_creation() : p_parent_dir;
    if (base_dir.empty() || !_is_within_root(base_dir)) return;

    String base = "NuevaCarpeta";
    String candidate = (fs::path(base_dir) / base).generic_string();
    int idx = 1;
    while (FileAccess::dir_exists(candidate)) {
        candidate = (fs::path(base_dir) / (base + "_" + std::to_string(idx++))).generic_string();
    }

    if (FileAccess::make_dir_recursive(candidate)) {
        // asegura que la carpeta padre quede expandida y activa el renombrado inline al instante
        expanded_dirs.insert(base_dir);
        pending_rename_path = candidate;
        refresh();
    }
}

void FileSystemDock::begin_rename_selected() {
    if (!file_tree) return;
    TreeItem* sel = file_tree->get_selected();
    if (!sel || !sel->get_metadata()) return;
    const Entry* e = static_cast<const Entry*>(sel->get_metadata());
    if (e->full_path == root_dir) return;
    _start_inline_rename(sel);
}

void FileSystemDock::_start_inline_rename(TreeItem* p_item) {
    if (!file_tree || !p_item) return;
    file_tree->grab_focus();
    file_tree->select_item(p_item, false);
    file_tree->set_allow_rename(true);
    file_tree->begin_rename(p_item);
}

void FileSystemDock::_commit_disk_rename(TreeItem* p_item, const String& p_new_name) {
    if (!p_item || !p_item->get_metadata()) return;
    Entry* e = static_cast<Entry*>(p_item->get_metadata());

    if (!_is_valid_filename(p_new_name) || e->full_path == root_dir) {
        p_item->set_text(e->name);
        return;
    }

    fs::path old_path(e->full_path);
    fs::path new_path = old_path.parent_path() / fs::path(p_new_name);
    String new_abs = new_path.generic_string();

    if (!_is_within_root(new_abs) || fs::exists(new_path)) {
        p_item->set_text(e->name);
        return;
    }

    std::error_code ec;
    fs::rename(old_path, new_path, ec);
    if (ec) {
        p_item->set_text(e->name);
        return;
    }

    if (e->is_dir && expanded_dirs.erase(e->full_path) > 0) {
        expanded_dirs.insert(new_abs);
    }

    selected_path = _to_res_path(new_abs);
    selected_paths = { selected_path };
    emit_signal("rename_file_requested");
    refresh();
}

void FileSystemDock::_duplicate_entry(const String& p_abs_path) {
    if (p_abs_path.empty() || !_is_within_root(p_abs_path)) return;

    fs::path src(p_abs_path);
    fs::path parent = src.parent_path();
    String stem = src.stem().generic_string();
    String ext  = src.extension().generic_string();

    fs::path dst = parent / (stem + "_copia" + ext);
    int idx = 2;
    while (fs::exists(dst)) {
        dst = parent / (stem + "_copia_" + std::to_string(idx++) + ext);
    }

    std::error_code ec;
    fs::copy(src, dst, fs::copy_options::recursive, ec);
    if (!ec) {
        expanded_dirs.insert(parent.generic_string());
        pending_rename_path = dst.generic_string();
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
            expanded_dirs.erase(p_abs_path);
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
        if (file_tree) file_tree->clear();
        owned_entries.clear();
        return;
    }

    std::error_code ec;
    fs::path canon = fs::weakly_canonical(fs::path(p_abs_dir), ec);
    root_dir = ec ? p_abs_dir : canon.generic_string();
    expanded_dirs.insert(root_dir);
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
            expanded_dirs.clear();
            expanded_dirs.insert(root_dir);
        }
    }

    if (current_dir.empty() || !FileAccess::dir_exists(current_dir)) {
        current_dir = root_dir;
    }

    if (lbl_path) lbl_path->set_text(_to_res_path(current_dir));
    if (btn_up)   btn_up->set_disabled(current_dir.empty() || current_dir == root_dir);

    _rebuild_tree();
}

void FileSystemDock::navigate_to(const String& p_abs_dir) {
    if (p_abs_dir.empty()) return;

    std::error_code ec;
    fs::path canon = fs::weakly_canonical(fs::path(p_abs_dir), ec);
    String target = ec ? p_abs_dir : canon.generic_string();

    if (!FileAccess::dir_exists(target) || !_is_within_root(target)) return;

    current_dir = target;
    expanded_dirs.insert(current_dir);
    if (lbl_path) lbl_path->set_text(_to_res_path(current_dir));
    if (btn_up)   btn_up->set_disabled(current_dir == root_dir);

    _rebuild_tree();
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
    if (file_tree) {
        file_tree->set_allow_multi_select(p_enabled);
    }
}

void FileSystemDock::clear_selection() {
    selected_path.clear();
    selected_paths.clear();
    if (file_tree) file_tree->clear_selection();
}

void FileSystemDock::_sync_selection_from_tree() {
    if (!file_tree) return;

    selected_paths.clear();
    selected_path.clear();

    for (TreeItem* item : file_tree->get_selected_items()) {
        if (item && item->get_metadata()) {
            const Entry* e = static_cast<const Entry*>(item->get_metadata());
            selected_paths.push_back(e->res_path);
        }
    }

    if (TreeItem* cur = file_tree->get_selected()) {
        if (cur->get_metadata()) {
            const Entry* e = static_cast<const Entry*>(cur->get_metadata());
            selected_path = e->res_path;
            if (lbl_path) lbl_path->set_text(e->res_path);
        }
    }

    emit_signal("file_selected");
    if (on_file_selected_cb && !selected_path.empty()) on_file_selected_cb(selected_path);
    if (multi_select_enabled && on_files_selected_cb) on_files_selected_cb(selected_paths);
}

/*construccion del arbol*/

void FileSystemDock::_collect_expanded_state(TreeItem* p_item) {
    if (!p_item) return;
    if (p_item->get_metadata()) {
        const Entry* e = static_cast<const Entry*>(p_item->get_metadata());
        if (e->is_dir) {
            if (!p_item->is_collapsed()) expanded_dirs.insert(e->full_path);
            else                         expanded_dirs.erase(e->full_path);
        }
    }
    for (TreeItem* child : p_item->get_children()) {
        _collect_expanded_state(child);
    }
}

TreeItem* FileSystemDock::_find_item_by_abs_path(TreeItem* p_item, const String& p_abs_path) const {
    if (!p_item) return nullptr;
    if (p_item->get_metadata()) {
        const Entry* e = static_cast<const Entry*>(p_item->get_metadata());
        if (e->full_path == p_abs_path) return p_item;
    }
    for (TreeItem* child : p_item->get_children()) {
        if (TreeItem* found = _find_item_by_abs_path(child, p_abs_path)) return found;
    }
    return nullptr;
}

void FileSystemDock::_rebuild_tree() {
    if (!file_tree) return;

    // guarda que carpetas estaban abiertas antes de reconstruir
    if (file_tree->get_root()) {
        _collect_expanded_state(file_tree->get_root());
    }

    file_tree->clear();
    owned_entries.clear();
    context_target_item = nullptr;

    if (current_dir.empty() || !FileAccess::dir_exists(current_dir)) return;

    String query = filter_edit ? to_lower_ascii(filter_edit->get_text()) : "";

    Entry root_entry;
    root_entry.name      = _to_res_path(current_dir);
    root_entry.full_path = current_dir;
    root_entry.res_path  = root_entry.name;
    root_entry.is_dir    = true;
    owned_entries.push_back(root_entry);

    TreeItem* root_item = file_tree->create_item(nullptr);
    root_item->set_text(root_entry.name);
    root_item->set_icon(Ref<Texture>(EditorTheme::load_folder_icon()));
    root_item->set_icon_modulate(EditorTheme::DETAIL_YELLOW);
    root_item->set_editable(false);
    root_item->set_collapsed(false);
    root_item->set_metadata(&owned_entries.back());

    _populate_dir_recursive(current_dir, root_item, query);

    // si hay un renombrado pendiente (ej. recien creada una carpeta), lo inicia de inmediato
    if (!pending_rename_path.empty()) {
        String target = pending_rename_path;
        pending_rename_path.clear();
        if (TreeItem* new_item = _find_item_by_abs_path(root_item, target)) {
            _start_inline_rename(new_item);
        }
    }

    file_tree->queue_redraw();
}

void FileSystemDock::_populate_dir_recursive(const String& p_abs_dir, TreeItem* p_parent_item, const String& p_query) {
    std::vector<Entry> dir_entries;
    std::error_code ec;

    for (const auto& item : fs::directory_iterator(fs::path(p_abs_dir), fs::directory_options::skip_permission_denied, ec)) {
        String name = item.path().filename().generic_string();
        if (name.empty() || name[0] == '.') continue;

        Entry e;
        e.name      = name;
        e.full_path = item.path().generic_string();
        e.res_path  = _to_res_path(e.full_path);
        e.is_dir    = item.is_directory(ec);
        e.extension = e.is_dir ? "" : to_lower_ascii(item.path().extension().generic_string());
        dir_entries.push_back(std::move(e));
    }

    std::sort(dir_entries.begin(), dir_entries.end(), [](const Entry& a, const Entry& b) {
        if (a.is_dir != b.is_dir) return a.is_dir > b.is_dir;
        return to_lower_ascii(a.name) < to_lower_ascii(b.name);
    });

    Ref<Texture2D> folder_icon = EditorTheme::load_folder_icon();
    Ref<Texture2D> file_icon   = EditorTheme::load_file_icon();

    for (const auto& entry : dir_entries) {
        bool name_matches = p_query.empty() || (to_lower_ascii(entry.name).find(p_query) != String::npos);

        if (entry.is_dir) {
            owned_entries.push_back(entry);
            Entry* ptr = &owned_entries.back();

            TreeItem* dir_item = file_tree->create_item(p_parent_item);
            dir_item->set_text(ptr->name);
            dir_item->set_icon(Ref<Texture>(folder_icon));
            dir_item->set_icon_modulate(EditorTheme::DETAIL_YELLOW);
            dir_item->set_editable(true);
            dir_item->set_metadata(ptr);

            _populate_dir_recursive(ptr->full_path, dir_item, p_query);

            // oculta carpetas vacias que no coincidan con el filtro de busqueda
            if (!p_query.empty() && !name_matches && !dir_item->has_children()) {
                file_tree->remove_item(dir_item);
                continue;
            }

            bool is_expanded = !p_query.empty() || (expanded_dirs.find(ptr->full_path) != expanded_dirs.end());
            dir_item->set_collapsed(!is_expanded);
        } else if (name_matches) {
            owned_entries.push_back(entry);
            Entry* ptr = &owned_entries.back();

            TreeItem* file_item = file_tree->create_item(p_parent_item);
            file_item->set_text(ptr->name);
            file_item->set_icon(Ref<Texture>(file_icon));
            file_item->set_icon_modulate(_get_file_tint(ptr->extension));
            file_item->set_editable(true);
            file_item->set_metadata(ptr);
        }
    }
}

/*arrastre de recursos hacia el Inspector*/

void FileSystemDock::_update_file_drag() {
    if (!file_tree || file_tree->is_renaming()) return;

    Vector2 mouse_pos = Input::get_mouse_position();

    // detecta el inicio de pulsacion sobre un archivo seleccionado para preparar drag & drop
    if (Input::is_mouse_button_just_pressed(MouseButton::Left) && file_tree->get_global_rect().has_point(mouse_pos)) {
        if (TreeItem* sel = file_tree->get_selected()) {
            if (sel->get_metadata()) {
                const Entry* e = static_cast<const Entry*>(sel->get_metadata());
                if (!e->is_dir) {
                    tracking_drag = true;
                    pending_drag_path = e->res_path;
                    drag_start_pos = mouse_pos;
                    last_drag_mouse_pos = mouse_pos;
                }
            }
        }
    }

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
                last_drag_mouse_pos = mouse_pos;
                queue_redraw();
            }
        } else {
            tracking_drag = false;
            pending_drag_path.clear();
        }
    }

    if (ResourcePicker::is_file_dragging()) {
        if (mouse_pos != last_drag_mouse_pos) {
            last_drag_mouse_pos = mouse_pos;
            queue_redraw();
        }
        if (!Input::is_mouse_button_pressed(MouseButton::Left) &&
            !Input::is_mouse_button_just_released(MouseButton::Left)) {
            ResourcePicker::end_file_drag();
            queue_redraw();
        }
    }
}

/*layout adaptable*/

void FileSystemDock::_update_responsive_layout() {
    if (!content_vbox || !nav_hbox || !filter_edit || !file_tree) return;

    Vector2 sz = get_size();
    if (sz.x <= 1.0f || sz.y <= 1.0f || sz == last_layout_size) return;
    last_layout_size = sz;

    constexpr float PAD_X    = 20.0f;
    constexpr float PAD_Y    = 20.0f;
    constexpr float NAV_H    = 26.0f;
    constexpr float FILTER_H = 28.0f;
    constexpr float V_SEPS   = 12.0f;

    float inner_w = std::floor(std::max(80.0f, sz.x - PAD_X));
    float inner_h = std::floor(std::max(80.0f, sz.y - PAD_Y));
    float tree_h  = std::floor(std::max(40.0f, inner_h - NAV_H - FILTER_H - V_SEPS));

    nav_hbox->set_custom_minimum_size(Vector2(0.0f, NAV_H));
    nav_hbox->set_size(Vector2(inner_w, NAV_H));

    float path_w = std::floor(std::max(24.0f, inner_w - 28.0f - 28.0f - 8.0f));
    lbl_path->set_custom_minimum_size(Vector2(0.0f, NAV_H));
    lbl_path->set_size(Vector2(path_w, NAV_H));

    filter_edit->set_custom_minimum_size(Vector2(0.0f, FILTER_H));
    filter_edit->set_size(Vector2(inner_w, FILTER_H));

    file_tree->set_custom_minimum_size(Vector2(inner_w, tree_h));
    file_tree->set_size(Vector2(inner_w, tree_h));

    content_vbox->queue_sort();
    queue_redraw();
}

/*procesamiento*/

void FileSystemDock::_process(float p_delta) {
    EditorDock::_process(p_delta);
    _update_responsive_layout();
    _update_file_drag();

    // desactiva allow_rename al terminar o cancelar una edicion inline para restaurar el doble clic
    if (file_tree && !file_tree->is_renaming() && file_tree->is_rename_allowed()) {
        file_tree->set_allow_rename(false);
    }

    // atajo F2 para renombrar el archivo o carpeta seleccionado
    if (file_tree && file_tree->has_focus() && !file_tree->is_renaming() && Input::is_key_just_pressed(Key::F2)) {
        begin_rename_selected();
    }

    if (active_confirm_dialog && active_confirm_dialog->should_close()) {
        active_confirm_dialog.reset();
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

bool FileSystemDock::_is_valid_filename(const String& p_name) {
    if (p_name.empty() || p_name == "." || p_name == "..") return false;
    for (char c : p_name) {
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' ||
            c == '"' || c == '<' || c == '>' || c == '|') {
            return false;
        }
    }
    return true;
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