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
#include "classes/resources/font_resource.h"
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <cmath>

namespace fs = std::filesystem;

/*utilidades*/

static String to_lower_ascii(const String& p_str) {
    String out = p_str;
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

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
    _apply_flat_btn(btn_up, false);
    nav_hbox->add_child(btn_up);

    btn_refresh = new Button("FSBtnRefresh");
    btn_refresh->set_text("R");
    btn_refresh->set_custom_minimum_size(Vector2(28.0f, 26.0f));
    _apply_flat_btn(btn_refresh, false);
    nav_hbox->add_child(btn_refresh);

    lbl_path = new Label("FSLblPath");
    lbl_path->set_text("res://");
    lbl_path->set_font(FontResource::get_default_font(12));
    lbl_path->set_font_color(EditorTheme::TEXT_SECONDARY);
    lbl_path->set_vertical_alignment(Label::VALIGN_CENTER);
    lbl_path->set_custom_minimum_size(Vector2(80.0f, 26.0f));
    nav_hbox->add_child(lbl_path);

    /*filtro de busqueda*/

    filter_edit = new LineEdit("FSFilterEdit");
    filter_edit->set_placeholder_text("Filtrar archivos...");
    filter_edit->set_style_normal(EditorTheme::input_normal());
    filter_edit->set_style_focus(EditorTheme::input_focus());
    filter_edit->set_style_read_only(EditorTheme::input_read_only());
    filter_edit->set_custom_minimum_size(Vector2(120.0f, 28.0f));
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
    // Sincroniza con el proyecto activo si aun no se ha definido una raiz explicita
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

    if (lbl_path) {
        lbl_path->set_text(_to_res_path(current_dir));
    }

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
    if (lbl_path) {
        lbl_path->set_text(_to_res_path(current_dir));
    }

    _scan_current_dir();
    _rebuild_list();
}

void FileSystemDock::navigate_up() {
    if (current_dir.empty() || current_dir == root_dir) return;

    fs::path parent = fs::path(current_dir).parent_path();
    String parent_str = parent.generic_string();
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
        // Oculta archivos y carpetas ocultos (ej. .git)
        if (name.empty() || name[0] == '.') continue;

        Entry e;
        e.name      = name;
        e.full_path = item.path().generic_string();
        e.res_path  = _to_res_path(e.full_path);
        e.is_dir    = item.is_directory(ec);
        e.extension = e.is_dir ? "" : to_lower_ascii(item.path().extension().generic_string());
        entries.push_back(std::move(e));
    }

    // Carpetas primero y luego archivos ordenados alfabeticamente
    std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
        if (a.is_dir != b.is_dir) return a.is_dir > b.is_dir;
        return to_lower_ascii(a.name) < to_lower_ascii(b.name);
    });
}

void FileSystemDock::_clear_list() {
    if (!list_vbox) return;
    while (list_vbox->get_child_count() > 0) {
        Node* child = list_vbox->get_child(list_vbox->get_child_count() - 1);
        list_vbox->remove_child(child);
        delete child;
    }
}

void FileSystemDock::_rebuild_list() {
    _clear_list();
    if (!list_vbox || !list_scroll) return;

    String query = filter_edit ? to_lower_ascii(filter_edit->get_text()) : "";
    float row_w = std::floor(std::max(120.0f, list_scroll->get_size().x - 14.0f));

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
        btn->set_custom_minimum_size(Vector2(row_w, 26.0f));
        btn->set_size(Vector2(row_w, 26.0f));

        bool is_sel = (!entry.is_dir && entry.res_path == selected_path);
        _apply_flat_btn(btn, is_sel);

        Entry copy = entry;
        btn->set_on_pressed([this, copy]() {
            _on_entry_clicked(copy);
        });

        list_vbox->add_child(btn);
    }

    list_vbox->queue_sort();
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
    _rebuild_list();

    emit_signal("file_selected");
    if (on_file_selected_cb) on_file_selected_cb(selected_path);

    if (is_double_click) {
        double_click_timer = 0.0f;
        emit_signal("file_activated");
        if (on_file_activated_cb) on_file_activated_cb(selected_path);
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

    // Mantiene minimos pequenos en X para permitir encoger el dock libremente con el SplitContainer
    nav_hbox->set_custom_minimum_size(Vector2(0.0f, NAV_H));
    nav_hbox->set_size(Vector2(inner_w, NAV_H));

    float path_w = std::floor(std::max(24.0f, inner_w - 28.0f - 28.0f - 8.0f));
    lbl_path->set_custom_minimum_size(Vector2(0.0f, NAV_H));
    lbl_path->set_size(Vector2(path_w, NAV_H));

    filter_edit->set_custom_minimum_size(Vector2(0.0f, FILTER_H));
    filter_edit->set_size(Vector2(inner_w, FILTER_H));

    list_scroll->set_custom_minimum_size(Vector2(0.0f, scroll_h));
    list_scroll->set_size(Vector2(inner_w, scroll_h));

    // Reajusta el ancho de las filas visibles al nuevo ancho del dock
    float row_w = std::floor(std::max(60.0f, inner_w - 14.0f));
    for (size_t i = 0; i < list_vbox->get_child_count(); ++i) {
        if (Interface* item_ui = Object::cast_to<Interface>(list_vbox->get_child(i))) {
            item_ui->set_custom_minimum_size(Vector2(0.0f, 26.0f));
            item_ui->set_size(Vector2(row_w, 26.0f));
        }
    }

    content_vbox->queue_sort();
    queue_redraw();
}
/*procesamiento*/

void FileSystemDock::_process(float p_delta) {
    EditorDock::_process(p_delta);
    _update_responsive_layout();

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

void FileSystemDock::_apply_flat_btn(Button* p_btn, bool p_selected) {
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
    p_btn->set_style_focus(EditorTheme::button_focus());
}

/*registro de clase*/

void FileSystemDock::_bind_methods() {
    ClassDB::add_signal<FileSystemDock>("file_selected");
    ClassDB::add_signal<FileSystemDock>("file_activated");
}