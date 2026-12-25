// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "file_dialog.h"
#include "core/class_db.h"
#include "core/project_settings.h"
#include "classes/file_access.h"
#include "classes/resources/font_resource.h"

#include "classes/interface/interface.h"
#include "classes/interface/margin_container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/grid_container.h"
#include "classes/interface/panel_container.h"
#include "classes/interface/scroll_container.h"
#include "classes/interface/split_container.h"
#include "classes/interface/label.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/button.h"
#include "classes/interface/option_button.h"
#include "classes/interface/separator.h"

#include "licenses_generated/folder_icon.h"
#include "licenses_generated/file_icon.h"

#include <filesystem>
#include <algorithm>
#include <cctype>
#include <cmath>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace fs = std::filesystem;

/*utilidades de cadena*/

static String to_lower_ascii(const String& p_str) {
    String out = p_str;
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

/*ciclo de vida*/

FileDialog::FileDialog() : Window() {
    add_filter("*.*", "All Files (*.*)");

    std::error_code ec;
    current_dir = fs::current_path(ec).generic_string();
}

FileDialog::~FileDialog() {
    set_frame_callback(nullptr);
    delete ui_root;
    ui_root = nullptr;
}

bool FileDialog::popup(const Size2i& p_size, const Point2i& p_pos, const String& p_initial_dir) {
    if (!ui_built) {
        if (!initialize("FileDialog", p_size, p_pos, Window::Type::Editor)) {
            return false;
        }
        // Usa modo Disabled (1:1 nativo) para que al redimensionar quepan mas o menos archivos sin escalar el UI
        set_content_scale_mode(Viewport::StretchMode::Disabled);

        _build_ui();
        ui_built = true;

        set_frame_callback([this](double p_delta) {
            if (!ui_root) return;

            Vector2 vp = get_viewport_size();
            if (ui_root->get_size() != vp) {
                ui_root->set_size(vp);
            }

            RenderingGeometry& geom = get_rendering_geometry();
            geom.set_logical_viewport_size(vp);

            ui_root->propagate_process(static_cast<float>(p_delta));
            // Si el layout se reajusto, asienta los contenedores antes de dibujar el frame
            if (_update_responsive_layout()) {
                ui_root->propagate_process(0.0f);
            }

            geom.draw_rect(Rect2(0.0f, 0.0f, vp.x, vp.y), Color::from_hex("#10161E"), true);
            ui_root->propagate_draw(&geom);
        });
    }

    _update_mode_labels();

    // Prioriza la carpeta inicial explicita si existe y respeta el ambito permitido
    String start_dir;
    if (!p_initial_dir.empty()) {
        String resolved = _resolve_input_path(p_initial_dir);
        if (FileAccess::dir_exists(resolved) && _is_path_within_root(resolved)) {
            start_dir = resolved;
        }
    }
    if (start_dir.empty()) {
        start_dir = current_dir.empty() ? _get_effective_root() : current_dir;
    }
    if (start_dir.empty()) {
        std::error_code ec;
        start_dir = fs::current_path(ec).generic_string();
    }
    _navigate_to(start_dir, true);

    // Asienta el layout antes del primer render para evitar saltos visuales al abrir
    if (ui_root) {
        last_layout_size = Vector2(-1.0f, -1.0f);
        _update_responsive_layout();
        ui_root->propagate_process(0.0f);
        _update_responsive_layout();
        ui_root->propagate_process(0.0f);
    }

    return true;
}

void FileDialog::invalidate() {
    if (!ui_built) return;
    _refresh_entries();
    _rebuild_entry_widgets();
    _rebuild_sidebar();
    // Fuerza recalculo de layout tras reconstruir los widgets de la carpeta actual
    last_layout_size = Vector2(-1.0f, -1.0f);
    _update_responsive_layout();
}

/*construccion de interfaz*/

void FileDialog::_build_ui() {
    // Carga los iconos embebidos de carpeta y archivo una sola vez
    Texture2D* folder_tex = new Texture2D();
    folder_tex->load_from_memory(EmbeddedAssets::FOLDER_ICON_PNG, EmbeddedAssets::FOLDER_ICON_PNG_SIZE, true);
    icon_folder = Ref<Texture2D>(folder_tex);

    Texture2D* file_tex = new Texture2D();
    file_tex->load_from_memory(EmbeddedAssets::FILE_ICON_PNG, EmbeddedAssets::FILE_ICON_PNG_SIZE, true);
    icon_file = Ref<Texture2D>(file_tex);

    Vector2 vp = get_viewport_size();
    ui_root = new Interface("FileDialogRoot");
    ui_root->set_size(vp);
    ui_root->set_mouse_filter(Interface::MouseFilter::Ignore);

    root_margin = new MarginContainer("FDRootMargin");
    root_margin->set_anchors_preset(Interface::LayoutPreset::FullRect);
    root_margin->set_margins(16.0f, 12.0f, 16.0f, 12.0f);
    ui_root->add_child(root_margin);

    main_vbox = new VBoxContainer("FDMainVBox");
    main_vbox->set_separation(8.0f);
    root_margin->add_child(main_vbox);

    /*barra de navegacion superior*/

    nav_hbox = new HBoxContainer("FDNavHBox");
    nav_hbox->set_separation(6.0f);
    main_vbox->add_child(nav_hbox);

    btn_back = new Button("BtnBack");
    btn_back->set_text("<");
    btn_back->set_custom_minimum_size(Vector2(30.0f, 30.0f));
    nav_hbox->add_child(btn_back);

    btn_forward = new Button("BtnForward");
    btn_forward->set_text(">");
    btn_forward->set_custom_minimum_size(Vector2(30.0f, 30.0f));
    nav_hbox->add_child(btn_forward);

    btn_up = new Button("BtnUp");
    btn_up->set_text("^");
    btn_up->set_custom_minimum_size(Vector2(30.0f, 30.0f));
    nav_hbox->add_child(btn_up);

    Label* lbl_path = new Label("LblPath");
    lbl_path->set_text("Path:");
    lbl_path->set_font(FontResource::get_default_font(14));
    lbl_path->set_vertical_alignment(Label::VALIGN_CENTER);
    lbl_path->set_custom_minimum_size(Vector2(44.0f, 30.0f));
    nav_hbox->add_child(lbl_path);

    path_edit = new LineEdit("PathEdit");
    nav_hbox->add_child(path_edit);

    btn_refresh = new Button("BtnRefresh");
    btn_refresh->set_text("R");
    btn_refresh->set_custom_minimum_size(Vector2(32.0f, 30.0f));
    nav_hbox->add_child(btn_refresh);

    btn_favorite = new Button("BtnFavorite");
    btn_favorite->set_text("*");
    btn_favorite->set_custom_minimum_size(Vector2(32.0f, 30.0f));
    nav_hbox->add_child(btn_favorite);

    btn_new_dir = new Button("BtnNewDir");
    btn_new_dir->set_text("+Dir");
    btn_new_dir->set_custom_minimum_size(Vector2(54.0f, 30.0f));
    nav_hbox->add_child(btn_new_dir);

    /*cuerpo principal: barra lateral + explorador*/

    body_split = new HSplitContainer("FDBodySplit");
    body_split->set_split_offset(170.0f);
    main_vbox->add_child(body_split);

    // Panel lateral de favoritos y recientes
    side_vbox = new VBoxContainer("FDSideVBox");
    side_vbox->set_separation(6.0f);
    body_split->add_child(side_vbox);

    Label* lbl_fav = new Label("LblFavorites");
    lbl_fav->set_text("Favorites:");
    lbl_fav->set_font(FontResource::get_default_font(13));
    lbl_fav->set_custom_minimum_size(Vector2(100.0f, 22.0f));
    side_vbox->add_child(lbl_fav);

    fav_panel = new PanelContainer("FavPanel");
    side_vbox->add_child(fav_panel);

    favorites_box = new VBoxContainer("FavoritesBox");
    favorites_box->set_separation(4.0f);
    fav_panel->add_child(favorites_box);

    Label* lbl_rec = new Label("LblRecent");
    lbl_rec->set_text("Recent:");
    lbl_rec->set_font(FontResource::get_default_font(13));
    lbl_rec->set_custom_minimum_size(Vector2(100.0f, 22.0f));
    side_vbox->add_child(lbl_rec);

    rec_panel = new PanelContainer("RecPanel");
    side_vbox->add_child(rec_panel);

    recent_box = new VBoxContainer("RecentBox");
    recent_box->set_separation(4.0f);
    rec_panel->add_child(recent_box);

    // Columna derecha: barra de vista independiente y area de archivos
    files_column = new VBoxContainer("FDFilesColumn");
    files_column->set_separation(6.0f);
    body_split->add_child(files_column);

    view_bar = new Interface("FDViewBar");
    view_bar->set_mouse_filter(Interface::MouseFilter::Ignore);
    files_column->add_child(view_bar);

    lbl_dir_files = new Label("LblDirFiles");
    lbl_dir_files->set_text("Directories & Files:");
    lbl_dir_files->set_font(FontResource::get_default_font(13));
    lbl_dir_files->set_vertical_alignment(Label::VALIGN_CENTER);
    lbl_dir_files->set_custom_minimum_size(Vector2(100.0f, 26.0f));
    view_bar->add_child(lbl_dir_files);

    view_buttons_hbox = new HBoxContainer("FDViewButtonsHBox");
    view_buttons_hbox->set_separation(6.0f);
    view_bar->add_child(view_buttons_hbox);

    btn_hidden = new Button("BtnHidden");
    btn_hidden->set_text("Ocultos");
    btn_hidden->set_custom_minimum_size(Vector2(68.0f, 26.0f));
    view_buttons_hbox->add_child(btn_hidden);

    btn_mode_grid = new Button("BtnGrid");
    btn_mode_grid->set_text("Grid");
    btn_mode_grid->set_custom_minimum_size(Vector2(50.0f, 26.0f));
    view_buttons_hbox->add_child(btn_mode_grid);

    btn_mode_list = new Button("BtnList");
    btn_mode_list->set_text("List");
    btn_mode_list->set_custom_minimum_size(Vector2(50.0f, 26.0f));
    view_buttons_hbox->add_child(btn_mode_list);

    btn_sort = new Button("BtnSort");
    btn_sort->set_text("A-Z");
    btn_sort->set_custom_minimum_size(Vector2(48.0f, 26.0f));
    view_buttons_hbox->add_child(btn_sort);

    entries_panel = new PanelContainer("EntriesPanel");
    files_column->add_child(entries_panel);

    entries_scroll = new ScrollContainer("EntriesScroll");
    entries_scroll->set_horizontal_scroll_mode(ScrollContainer::ScrollMode::Disabled);
    entries_panel->add_child(entries_scroll);

    /*barra inferior de archivo y filtros*/

    file_hbox = new HBoxContainer("FDFileHBox");
    file_hbox->set_separation(8.0f);
    main_vbox->add_child(file_hbox);

    Label* lbl_file = new Label("LblFile");
    lbl_file->set_text("File:");
    lbl_file->set_font(FontResource::get_default_font(14));
    lbl_file->set_vertical_alignment(Label::VALIGN_CENTER);
    lbl_file->set_custom_minimum_size(Vector2(44.0f, 30.0f));
    file_hbox->add_child(lbl_file);

    file_edit = new LineEdit("FileEdit");
    file_hbox->add_child(file_edit);

    filter_option = new OptionButton("FilterOption");
    filter_option->set_custom_minimum_size(Vector2(220.0f, 30.0f));
    for (const auto& f : filters) {
        filter_option->add_item(f.label);
    }
    file_hbox->add_child(filter_option);

    /*botones de confirmacion y cancelacion*/

    actions_hbox = new HBoxContainer("FDActionsHBox");
    actions_hbox->set_separation(16.0f);
    actions_hbox->set_alignment(BoxContainer::AlignmentMode::Center);
    main_vbox->add_child(actions_hbox);

    btn_ok = new Button("BtnOK");
    btn_ok->set_text("Open");
    btn_ok->set_custom_minimum_size(Vector2(160.0f, 32.0f));
    actions_hbox->add_child(btn_ok);

    btn_cancel = new Button("BtnCancel");
    btn_cancel->set_text("Cancel");
    btn_cancel->set_custom_minimum_size(Vector2(120.0f, 32.0f));
    actions_hbox->add_child(btn_cancel);

    /*conexion de eventos*/

    btn_back->set_on_pressed([this]() {
        if (history_index > 0) {
            history_index--;
            _navigate_to(history[static_cast<size_t>(history_index)], false);
        }
    });

    btn_forward->set_on_pressed([this]() {
        if (history_index + 1 < static_cast<int>(history.size())) {
            history_index++;
            _navigate_to(history[static_cast<size_t>(history_index)], false);
        }
    });

    btn_up->set_on_pressed([this]() { _navigate_up(); });
    btn_refresh->set_on_pressed([this]() { invalidate(); });

    btn_favorite->set_on_pressed([this]() {
        add_favorite(current_dir);
    });

    btn_new_dir->set_on_pressed([this]() {
        String base = "NewFolder";
        String candidate = (fs::path(current_dir) / base).generic_string();
        int idx = 1;
        while (FileAccess::dir_exists(candidate)) {
            candidate = (fs::path(current_dir) / (base + "_" + std::to_string(idx++))).generic_string();
        }
        if (FileAccess::make_dir_recursive(candidate)) {
            invalidate();
        }
    });

    path_edit->connect("text_submitted", [this](const std::vector<Variant>&) {
        String resolved = _resolve_input_path(path_edit->get_text());
        if (FileAccess::dir_exists(resolved) && _is_path_within_root(resolved)) {
            _navigate_to(resolved, true);
        } else {
            path_edit->set_text(_format_display_path(current_dir));
        }
    });

    btn_hidden->set_on_pressed([this]() {
        set_show_hidden_files(!show_hidden_files);
    });

    btn_mode_grid->set_on_pressed([this]() { set_display_mode(DisplayMode::Thumbnails); });
    btn_mode_list->set_on_pressed([this]() { set_display_mode(DisplayMode::List); });

    btn_sort->set_on_pressed([this]() {
        sort_descending = !sort_descending;
        btn_sort->set_text(sort_descending ? "Z-A" : "A-Z");
        invalidate();
    });

    filter_option->set_on_item_selected([this](int p_idx) {
        active_filter_idx = p_idx;
        invalidate();
    });

    file_edit->connect("text_submitted", [this](const std::vector<Variant>&) {
        current_file = file_edit->get_text();
        _confirm_selection();
    });

    btn_ok->set_on_pressed([this]() { _confirm_selection(); });
    btn_cancel->set_on_pressed([this]() { _cancel_dialog(); });

    _update_responsive_layout();
}

/*layout adaptable*/

bool FileDialog::_update_responsive_layout() {
    if (!ui_root || !root_margin || !main_vbox) return false;

    Vector2 vp = get_viewport_size();
    float split_x = body_split ? std::floor(body_split->get_clamped_split_offset()) : 170.0f;
    if (vp.x <= 1.0f || vp.y <= 1.0f) return false;

    constexpr float MARGIN_X  = 32.0f;
    constexpr float MARGIN_Y  = 24.0f;
    constexpr float NAV_H     = 34.0f;
    constexpr float FILE_H    = 34.0f;
    constexpr float ACTIONS_H = 36.0f;
    constexpr float V_SEPS    = 28.0f;

    float content_w = std::floor(std::max(540.0f, vp.x - MARGIN_X));
    float content_h = std::floor(std::max(320.0f, vp.y - MARGIN_Y));
    float body_h    = std::floor(std::max(140.0f, content_h - NAV_H - FILE_H - ACTIONS_H - V_SEPS));

    // Mide solo el tamano minimo real de los controles fijos para evitar lecturas sucias antes del primer sort
    auto measure_fixed_row = [](HBoxContainer* p_box, Interface* p_expand_target, float p_sep) -> float {
        float total = 0.0f;
        size_t count = p_box->get_child_count();
        for (size_t i = 0; i < count; ++i) {
            Interface* child_ui = Object::cast_to<Interface>(p_box->get_child(i));
            if (!child_ui || child_ui == p_expand_target) continue;
            total += child_ui->get_minimum_size().x;
        }
        if (count > 1) {
            total += p_sep * static_cast<float>(count - 1);
        }
        return std::floor(total);
    };

    float path_w = std::floor(std::max(140.0f, content_w - measure_fixed_row(nav_hbox, path_edit, 6.0f)));
    float path_diff = std::abs(path_edit->get_custom_minimum_size().x - path_w);

    if (vp == last_layout_size && split_x == last_split_offset && path_diff < 1.0f) {
        return false;
    }

    last_layout_size = vp;
    last_split_offset = split_x;

    root_margin->set_size(vp);
    main_vbox->set_size(Vector2(content_w, content_h));

    // Barra superior: el campo Path absorbe el ancho restante disponible
    nav_hbox->set_custom_minimum_size(Vector2(content_w, NAV_H));
    nav_hbox->set_size(Vector2(content_w, NAV_H));
    path_edit->set_custom_minimum_size(Vector2(path_w, 30.0f));
    path_edit->set_size(Vector2(path_w, 30.0f));

    // Cuerpo central dividido entre barra lateral y explorador
    body_split->set_custom_minimum_size(Vector2(content_w, body_h));
    body_split->set_size(Vector2(content_w, body_h));

    // Mantiene minimos fijos independientes del ancho actual para permitir arrastre fluido
    constexpr float MIN_SIDE_W  = 140.0f;
    constexpr float MIN_RIGHT_W = 360.0f;
    float sep = body_split->get_dragger_thickness();

    side_vbox->set_custom_minimum_size(Vector2(MIN_SIDE_W, 120.0f));
    files_column->set_custom_minimum_size(Vector2(MIN_RIGHT_W, 120.0f));

    float max_side_w = std::max(MIN_SIDE_W, content_w - sep - MIN_RIGHT_W);
    float side_w     = std::floor(std::clamp(split_x, MIN_SIDE_W, max_side_w));
    float right_w    = std::floor(std::max(MIN_RIGHT_W, content_w - side_w - sep));

    side_vbox->set_size(Vector2(side_w, body_h));
    float side_panel_h = std::floor(std::max(56.0f, (body_h - 44.0f - 18.0f) * 0.5f));
    fav_panel->set_custom_minimum_size(Vector2(MIN_SIDE_W, side_panel_h));
    fav_panel->set_size(Vector2(side_w, side_panel_h));
    rec_panel->set_custom_minimum_size(Vector2(MIN_SIDE_W, side_panel_h));
    rec_panel->set_size(Vector2(side_w, side_panel_h));

    // Columna derecha: posiciona los botones de vista al borde derecho sin alterar el minimo de la columna
    files_column->set_size(Vector2(right_w, body_h));

    view_bar->set_custom_minimum_size(Vector2(MIN_RIGHT_W, 28.0f));
    view_bar->set_size(Vector2(right_w, 28.0f));

    float view_btns_w = measure_fixed_row(view_buttons_hbox, nullptr, 6.0f);
    view_buttons_hbox->set_size(Vector2(view_btns_w, 26.0f));
    view_buttons_hbox->set_position(Vector2(std::floor(std::max(0.0f, right_w - view_btns_w)), 1.0f));

    lbl_dir_files->set_position(Vector2(0.0f, 1.0f));
    lbl_dir_files->set_size(Vector2(std::floor(std::max(80.0f, right_w - view_btns_w - 8.0f)), 26.0f));

    // Acota el panel y el ScrollContainer con margen interior para mantener los items dentro del recuadro
    float entries_h = std::floor(std::max(100.0f, body_h - 28.0f - 6.0f));
    entries_panel->set_custom_minimum_size(Vector2(MIN_RIGHT_W, entries_h));
    entries_panel->set_size(Vector2(right_w, entries_h));

    Vector2 scroll_sz(std::floor(std::max(100.0f, right_w - 16.0f)), std::floor(std::max(80.0f, entries_h - 16.0f)));
    entries_scroll->set_custom_minimum_size(scroll_sz);
    entries_scroll->set_size(scroll_sz);

    // Ajusta dinamicamente las columnas del Grid (104px celda + 8px separacion) o el ancho de las filas en modo List
    if (entries_container) {
        if (GridContainer* grid = Object::cast_to<GridContainer>(entries_container)) {
            int cols = std::max(2, static_cast<int>((scroll_sz.x - 16.0f) / 112.0f));
            grid->set_columns(cols);
        } else if (display_mode == DisplayMode::List) {
            float row_w = std::floor(std::max(220.0f, scroll_sz.x - 24.0f));
            for (size_t i = 0; i < entries_container->get_child_count(); ++i) {
                if (Interface* item_ui = Object::cast_to<Interface>(entries_container->get_child(i))) {
                    item_ui->set_custom_minimum_size(Vector2(row_w, 28.0f));
                    item_ui->set_size(Vector2(row_w, 28.0f));
                }
            }
        }
    }

    // Barra inferior de archivo y selector de filtros
    file_hbox->set_custom_minimum_size(Vector2(content_w, FILE_H));
    file_hbox->set_size(Vector2(content_w, FILE_H));
    float file_edit_w = std::floor(std::max(140.0f, content_w - measure_fixed_row(file_hbox, file_edit, 8.0f)));
    file_edit->set_custom_minimum_size(Vector2(file_edit_w, 30.0f));
    file_edit->set_size(Vector2(file_edit_w, 30.0f));

    // Fila inferior de botones centrados
    actions_hbox->set_custom_minimum_size(Vector2(content_w, ACTIONS_H));
    actions_hbox->set_size(Vector2(content_w, ACTIONS_H));

    ui_root->queue_redraw();
    return true;
}

void FileDialog::_clear_children(Node* p_parent) {
    if (!p_parent) return;
    while (p_parent->get_child_count() > 0) {
        Node* child = p_parent->get_child(p_parent->get_child_count() - 1);
        p_parent->remove_child(child);
        delete child;
    }
}

/*propiedades y configuracion*/

void FileDialog::set_file_mode(FileMode p_mode) {
    file_mode = p_mode;
    _update_mode_labels();
}

void FileDialog::set_access(Access p_access) {
    access_mode = p_access;
    String root = _get_effective_root();
    if (!root.empty() && !_is_path_within_root(current_dir)) {
        _navigate_to(root, true);
    } else {
        invalidate();
    }
}

void FileDialog::set_display_mode(DisplayMode p_mode) {
    if (display_mode != p_mode) {
        display_mode = p_mode;
        if (ui_built) {
            _rebuild_entry_widgets();
            // Invalida el cache de layout para recalcular anchos y scroll en el nuevo modo
            last_layout_size = Vector2(-1.0f, -1.0f);
            _update_responsive_layout();
        }
    }
}

void FileDialog::set_sort_mode(SortMode p_mode) {
    if (sort_mode != p_mode) {
        sort_mode = p_mode;
        invalidate();
    }
}

void FileDialog::set_show_hidden_files(bool p_show) {
    if (show_hidden_files != p_show) {
        show_hidden_files = p_show;
        invalidate();
    }
}

void FileDialog::set_locked_root(const String& p_root_path) {
    if (p_root_path.empty()) {
        locked_root.clear();
        return;
    }
    std::error_code ec;
    fs::path p = fs::weakly_canonical(fs::path(_resolve_input_path(p_root_path)), ec);
    locked_root = ec ? p_root_path : p.generic_string();
    if (!_is_path_within_root(current_dir)) {
        _navigate_to(locked_root, true);
    }
}

void FileDialog::set_current_dir(const String& p_dir) {
    String resolved = _resolve_input_path(p_dir);
    if (FileAccess::dir_exists(resolved) && _is_path_within_root(resolved)) {
        _navigate_to(resolved, true);
    }
}

void FileDialog::set_current_file(const String& p_file) {
    current_file = p_file;
    if (file_edit) file_edit->set_text(current_file);
}

String FileDialog::get_current_path() const {
    if (current_file.empty()) return _format_display_path(current_dir);
    String full = (fs::path(current_dir) / fs::path(current_file)).generic_string();
    return _format_display_path(full);
}

void FileDialog::add_filter(const String& p_extension_pattern, const String& p_description) {
    FilterEntry f;
    f.pattern = to_lower_ascii(p_extension_pattern);
    f.label = p_description.empty() ? p_extension_pattern : p_description;
    filters.push_back(f);
    if (filter_option) {
        filter_option->add_item(f.label);
    }
}

void FileDialog::clear_filters() {
    filters.clear();
    active_filter_idx = 0;
    if (filter_option) filter_option->clear();
}

void FileDialog::add_favorite(const String& p_dir) {
    if (p_dir.empty()) return;
    if (std::find(favorites.begin(), favorites.end(), p_dir) == favorites.end()) {
        favorites.push_back(p_dir);
        if (ui_built) _rebuild_sidebar();
    }
}

void FileDialog::clear_favorites() {
    favorites.clear();
    if (ui_built) _rebuild_sidebar();
}

/*resolucion de rutas y bloqueo*/

String FileDialog::_get_effective_root() const {
    if (!locked_root.empty()) return locked_root;

    if (access_mode == Access::Resources) {
        const String& proj_dir = ProjectSettings::get().get_project_dir();
        if (!proj_dir.empty()) return proj_dir;
        std::error_code ec;
        return fs::current_path(ec).generic_string();
    }

    if (access_mode == Access::UserData) {
        return ProjectSettings::get().get_user_data_dir();
    }

    return "";
}

String FileDialog::_resolve_input_path(const String& p_raw) const {
    if (p_raw.rfind("res://", 0) == 0 || p_raw.rfind("user://", 0) == 0) {
        return ProjectSettings::get().resolve_path(p_raw);
    }
    return p_raw;
}

String FileDialog::_format_display_path(const String& p_abs_path) const {
    if (access_mode == Access::Resources) {
        String root = _get_effective_root();
        std::error_code ec;
        fs::path rel = fs::relative(fs::path(p_abs_path), fs::path(root), ec);
        if (!ec) {
            String rel_str = rel.generic_string();
            if (rel_str == "." || rel_str.empty()) return "res://";
            if (rel_str.rfind("..", 0) != 0) return "res://" + rel_str;
        }
    }
    return p_abs_path;
}

bool FileDialog::_is_path_within_root(const String& p_abs_path) const {
    String root = _get_effective_root();
    if (root.empty()) return true;

    std::error_code ec;
    fs::path abs_target = fs::weakly_canonical(fs::path(p_abs_path), ec);
    fs::path abs_root   = fs::weakly_canonical(fs::path(root), ec);
    if (ec) return false;

    fs::path rel = fs::relative(abs_target, abs_root, ec);
    if (ec) return false;
    String rel_str = rel.generic_string();
    return rel_str.rfind("..", 0) != 0;
}

bool FileDialog::_is_entry_hidden(const String& p_name, const String& p_full_path) const {
    if (!p_name.empty() && p_name[0] == '.') return true;
#if defined(_WIN32)
    DWORD attrs = GetFileAttributesA(p_full_path.c_str());
    if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_HIDDEN)) {
        return true;
    }
#else
    (void)p_full_path;
#endif
    return false;
}

bool FileDialog::_matches_active_filter(const DirEntry& p_entry) const {
    if (p_entry.is_dir) return true;
    if (file_mode == FileMode::OpenDir) return false;
    if (filters.empty() || active_filter_idx < 0 || active_filter_idx >= static_cast<int>(filters.size())) return true;

    const String& pat = filters[static_cast<size_t>(active_filter_idx)].pattern;
    if (pat == "*.*" || pat == "*" || pat.empty()) return true;

    String entry_ext = to_lower_ascii(p_entry.extension);

    // Evalua uno o varios patrones separados por ';' o ',' (ej. "*.png;*.jpg;*.svg")
    size_t start = 0;
    while (start < pat.size()) {
        size_t sep = pat.find_first_of(";,", start);
        String token = (sep == String::npos) ? pat.substr(start) : pat.substr(start, sep - start);

        size_t dot = token.rfind('.');
        if (dot != String::npos) {
            String ext = token.substr(dot);
            while (!ext.empty() && std::isspace(static_cast<unsigned char>(ext.back()))) ext.pop_back();
            if (ext == ".*" || entry_ext == ext) return true;
        }

        if (sep == String::npos) break;
        start = sep + 1;
    }

    return false;
}

/*exploracion y render de entradas*/

void FileDialog::_refresh_entries() {
    entries.clear();
    if (current_dir.empty()) return;

    std::error_code ec;
    for (const auto& item : fs::directory_iterator(fs::path(current_dir), fs::directory_options::skip_permission_denied, ec)) {
        String name = item.path().filename().generic_string();
        String full = item.path().generic_string();

        if (!show_hidden_files && _is_entry_hidden(name, full)) {
            continue;
        }

        DirEntry e;
        e.name = name;
        e.full_path = full;
        e.is_dir = item.is_directory(ec);
        e.extension = e.is_dir ? "" : item.path().extension().generic_string();
        auto ftime = item.last_write_time(ec);
        e.modified_time = ec ? 0 : static_cast<int64_t>(ftime.time_since_epoch().count());

        if (_matches_active_filter(e)) {
            entries.push_back(std::move(e));
        }
    }

    // Ordena siempre carpetas primero y luego archivos segun criterio activo
    std::sort(entries.begin(), entries.end(), [this](const DirEntry& a, const DirEntry& b) {
        if (a.is_dir != b.is_dir) return a.is_dir > b.is_dir;

        bool less = false;
        switch (sort_mode) {
            case SortMode::Type:
                less = (to_lower_ascii(a.extension) != to_lower_ascii(b.extension))
                    ? (to_lower_ascii(a.extension) < to_lower_ascii(b.extension))
                    : (to_lower_ascii(a.name) < to_lower_ascii(b.name));
                break;
            case SortMode::Modified:
                less = a.modified_time < b.modified_time;
                break;
            case SortMode::Name:
            default:
                less = to_lower_ascii(a.name) < to_lower_ascii(b.name);
                break;
        }
        return sort_descending ? !less : less;
    });
}

void FileDialog::_rebuild_entry_widgets() {
    if (!entries_scroll) return;
    _clear_children(entries_scroll);

    float scroll_w = std::max(280.0f, entries_scroll->get_size().x);

    if (display_mode == DisplayMode::Thumbnails) {
        GridContainer* grid = new GridContainer("EntriesGrid");
        int cols = std::max(2, static_cast<int>((scroll_w - 16.0f) / 112.0f));
        grid->set_columns(cols);
        grid->set_h_separation(8.0f);
        grid->set_v_separation(8.0f);
        entries_container = grid;
    } else {
        VBoxContainer* list = new VBoxContainer("EntriesList");
        list->set_separation(4.0f);
        entries_container = list;
    }

    entries_container->set_position(Vector2(0.0f, 0.0f));
    entries_scroll->add_child(entries_container);

    float list_row_w = std::floor(std::max(220.0f, scroll_w - 24.0f));
    const Color folder_tint = Color::from_hex("#E5B84B"); // EditorTheme::DETAIL_YELLOW
    const Color file_tint   = Color::from_hex("#9EB0C4"); // EditorTheme::TEXT_SECONDARY

    for (const auto& entry : entries) {
        Button* btn = new Button("Entry_" + entry.name);
        btn->set_font(FontResource::get_default_font(12));
        btn->set_icon(entry.is_dir ? Ref<Texture>(icon_folder) : Ref<Texture>(icon_file));
        btn->set_icon_modulate(entry.is_dir ? folder_tint : file_tint);

        if (display_mode == DisplayMode::Thumbnails) {
            // Icono arriba y nombre truncado abajo para mantener celdas compactas y uniformes
            String display_name = entry.name;
            if (display_name.size() > 12) {
                display_name = display_name.substr(0, 9) + "...";
            }
            btn->set_icon_layout(Button::IconLayout::Top);
            btn->set_icon_size(Vector2(34.0f, 34.0f));
            btn->set_text(display_name);
            btn->set_custom_minimum_size(Vector2(104.0f, 76.0f));
        } else {
            // Icono a la izquierda y nombre completo en vista de lista
            btn->set_icon_layout(Button::IconLayout::Left);
            btn->set_icon_size(Vector2(18.0f, 18.0f));
            btn->set_text(entry.name);
            btn->set_custom_minimum_size(Vector2(list_row_w, 28.0f));
        }

        DirEntry copy = entry;
        btn->set_on_pressed([this, copy]() {
            if (copy.is_dir) {
                _navigate_to(copy.full_path, true);
            } else {
                set_current_file(copy.name);
            }
        });

        entries_container->add_child(btn);
    }
}

void FileDialog::_rebuild_sidebar() {
    if (!favorites_box || !recent_box) return;
    _clear_children(favorites_box);
    _clear_children(recent_box);

    // Usa un ancho minimo fijo para que los elementos laterales no bloqueen el arrastre del divisor
    for (const auto& fav : favorites) {
        Button* btn = new Button("FavItem");
        String label = fs::path(fav).filename().generic_string();
        if (label.empty()) label = fav;
        btn->set_text(label);
        btn->set_custom_minimum_size(Vector2(100.0f, 26.0f));
        btn->set_on_pressed([this, fav]() { _navigate_to(fav, true); });
        favorites_box->add_child(btn);
    }

    for (const auto& rec : recent_dirs) {
        Button* btn = new Button("RecItem");
        String label = fs::path(rec).filename().generic_string();
        if (label.empty()) label = rec;
        btn->set_text(label);
        btn->set_custom_minimum_size(Vector2(100.0f, 26.0f));
        btn->set_on_pressed([this, rec]() { _navigate_to(rec, true); });
        recent_box->add_child(btn);
    }
}

void FileDialog::_update_mode_labels() {
    switch (file_mode) {
        case FileMode::OpenFile:
            set_title("Open a File");
            if (btn_ok) btn_ok->set_text("Open");
            break;
        case FileMode::OpenDir:
            set_title("Select a Directory");
            if (btn_ok) btn_ok->set_text("Select Current Folder");
            break;
        case FileMode::OpenAny:
            set_title("Open File or Directory");
            if (btn_ok) btn_ok->set_text("Open");
            break;
        case FileMode::SaveFile:
            set_title("Save a File");
            if (btn_ok) btn_ok->set_text("Save");
            break;
    }
}

/*navegacion y confirmacion*/

void FileDialog::_navigate_to(const String& p_dir, bool p_record_history) {
    std::error_code ec;
    fs::path abs_dir = fs::weakly_canonical(fs::path(p_dir), ec);
    String target = ec ? p_dir : abs_dir.generic_string();

    if (!FileAccess::dir_exists(target) || !_is_path_within_root(target)) return;

    current_dir = target;
    if (path_edit) path_edit->set_text(_format_display_path(current_dir));

    if (p_record_history) {
        if (history_index + 1 < static_cast<int>(history.size())) {
            history.resize(static_cast<size_t>(history_index + 1));
        }
        if (history.empty() || history.back() != current_dir) {
            history.push_back(current_dir);
            history_index = static_cast<int>(history.size()) - 1;
        }
    }

    // Mantiene un listado breve de directorios visitados recientemente
    if (std::find(recent_dirs.begin(), recent_dirs.end(), current_dir) == recent_dirs.end()) {
        recent_dirs.insert(recent_dirs.begin(), current_dir);
        if (recent_dirs.size() > 6) recent_dirs.pop_back();
    }

    invalidate();
}

void FileDialog::_navigate_up() {
    fs::path parent = fs::path(current_dir).parent_path();
    String parent_str = parent.generic_string();
    if (parent_str.empty() || parent_str == current_dir) return;

    if (_is_path_within_root(parent_str)) {
        _navigate_to(parent_str, true);
    }
}

void FileDialog::_confirm_selection() {
    if (file_edit) current_file = file_edit->get_text();

    if (file_mode == FileMode::OpenDir) {
        String out_dir = _format_display_path(current_dir);
        emit_signal("dir_selected");
        if (on_dir_selected_cb) on_dir_selected_cb(out_dir);
        close();
        return;
    }

    if (current_file.empty() && file_mode != FileMode::OpenAny) return;

    String full = get_current_path();
    emit_signal("file_selected");
    if (on_file_selected_cb) on_file_selected_cb(full);
    close();
}

void FileDialog::_cancel_dialog() {
    emit_signal("canceled");
    if (on_canceled_cb) on_canceled_cb();
    close();
}

/*registro de clase*/

void FileDialog::_bind_methods() {
    ClassDB::add_property("file_mode",         &FileDialog::set_file_mode,         &FileDialog::get_file_mode);
    ClassDB::add_property("access",            &FileDialog::set_access,            &FileDialog::get_access);
    ClassDB::add_property("display_mode",      &FileDialog::set_display_mode,      &FileDialog::get_display_mode);
    ClassDB::add_property("sort_mode",         &FileDialog::set_sort_mode,         &FileDialog::get_sort_mode);
    ClassDB::add_property("show_hidden_files", &FileDialog::set_show_hidden_files, &FileDialog::is_showing_hidden_files);
    ClassDB::add_property("locked_root",       &FileDialog::set_locked_root,       &FileDialog::get_locked_root);
    ClassDB::add_property("current_dir",       &FileDialog::set_current_dir,       &FileDialog::get_current_dir);
    ClassDB::add_property("current_file",      &FileDialog::set_current_file,      &FileDialog::get_current_file);

    ClassDB::bind_enum_constant<FileDialog>("FileMode", "OpenFile", FileMode::OpenFile);
    ClassDB::bind_enum_constant<FileDialog>("FileMode", "OpenDir",  FileMode::OpenDir);
    ClassDB::bind_enum_constant<FileDialog>("FileMode", "OpenAny",  FileMode::OpenAny);
    ClassDB::bind_enum_constant<FileDialog>("FileMode", "SaveFile", FileMode::SaveFile);

    ClassDB::bind_enum_constant<FileDialog>("Access", "Resources",  Access::Resources);
    ClassDB::bind_enum_constant<FileDialog>("Access", "UserData",   Access::UserData);
    ClassDB::bind_enum_constant<FileDialog>("Access", "Filesystem", Access::Filesystem);

    ClassDB::bind_enum_constant<FileDialog>("DisplayMode", "Thumbnails", DisplayMode::Thumbnails);
    ClassDB::bind_enum_constant<FileDialog>("DisplayMode", "List",       DisplayMode::List);

    ClassDB::add_signal<FileDialog>("file_selected");
    ClassDB::add_signal<FileDialog>("dir_selected");
    ClassDB::add_signal<FileDialog>("canceled");
}