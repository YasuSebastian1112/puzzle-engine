// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "globals/rendering_global/window.h"
#include "classes/resources/texture_2d.h"
#include <vector>
#include <functional>

class Node;
class Interface;
class MarginContainer;
class VBoxContainer;
class HBoxContainer;
class HSplitContainer;
class PanelContainer;
class ScrollContainer;
class GridContainer;
class Label;
class LineEdit;
class Button;
class OptionButton;

class FileDialog : public Window {
    CLASS_TYPE(FileDialog, Window);

public:
    /*tipos y enums*/

    // Modo de seleccion del dialogo
    enum class FileMode {
        OpenFile,
        OpenDir,
        OpenAny,
        SaveFile
    };

    // Ambito de acceso permitido en el sistema de archivos
    enum class Access {
        Resources,
        UserData,
        Filesystem
    };

    // Disposicion visual de los elementos del directorio
    enum class DisplayMode {
        Thumbnails,
        List
    };

    // Criterio de ordenamiento para carpetas y archivos
    enum class SortMode {
        Name,
        Type,
        Modified
    };

    /*ciclo de vida*/
    FileDialog();
    virtual ~FileDialog() override;

    // Abre el dialogo permitiendo indicar opcionalmente la carpeta inicial
    bool popup(
        const Size2i& p_size = Size2i(900, 560),
        const Point2i& p_pos = Point2i(180, 110),
        const String& p_initial_dir = ""
    );
    void invalidate();

    /*propiedades y configuracion*/
    void set_file_mode(FileMode p_mode);
    FileMode get_file_mode() const { return file_mode; }

    void set_access(Access p_access);
    Access get_access() const { return access_mode; }

    void set_display_mode(DisplayMode p_mode);
    DisplayMode get_display_mode() const { return display_mode; }

    void set_sort_mode(SortMode p_mode);
    SortMode get_sort_mode() const { return sort_mode; }

    void set_show_hidden_files(bool p_show);
    bool is_showing_hidden_files() const { return show_hidden_files; }

    void set_locked_root(const String& p_root_path);
    const String& get_locked_root() const { return locked_root; }

    void set_current_dir(const String& p_dir);
    const String& get_current_dir() const { return current_dir; }

    void set_current_file(const String& p_file);
    const String& get_current_file() const { return current_file; }

    String get_current_path() const;

    /*filtros y accesos rapidos*/
    void add_filter(const String& p_extension_pattern, const String& p_description = "");
    void clear_filters();

    void add_favorite(const String& p_dir);
    void clear_favorites();

    /*callbacks de respuesta*/
    void set_on_file_selected(std::function<void(const String&)> p_cb) { on_file_selected_cb = std::move(p_cb); }
    void set_on_dir_selected(std::function<void(const String&)> p_cb)  { on_dir_selected_cb = std::move(p_cb); }
    void set_on_canceled(std::function<void()> p_cb)                   { on_canceled_cb = std::move(p_cb); }

private:
    /*estructuras internas*/
    struct DirEntry {
        String name;
        String full_path;
        String extension;
        int64_t modified_time = 0;
        bool is_dir = false;
    };

    struct FilterEntry {
        String pattern;
        String label;
    };

    /*estado de navegacion*/
    FileMode file_mode = FileMode::OpenFile;
    Access access_mode = Access::Filesystem;
    DisplayMode display_mode = DisplayMode::Thumbnails;
    SortMode sort_mode = SortMode::Name;

    String current_dir;
    String current_file;
    String locked_root;

    std::vector<FilterEntry> filters;
    std::vector<String> history;
    std::vector<String> favorites;
    std::vector<String> recent_dirs;
    std::vector<DirEntry> entries;

    int active_filter_idx = 0;
    int history_index = -1;
    bool show_hidden_files = false;
    bool sort_descending = false;
    bool ui_built = false;

    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);
    float last_split_offset = -1.0f;

    std::function<void(const String&)> on_file_selected_cb;
    std::function<void(const String&)> on_dir_selected_cb;
    std::function<void()> on_canceled_cb;

    /*recursos internos*/
    Ref<Texture2D> icon_folder;
    Ref<Texture2D> icon_file;

    /*nodos de interfaz internos*/
    Interface* ui_root = nullptr;
    MarginContainer* root_margin = nullptr;
    VBoxContainer* main_vbox = nullptr;

    HBoxContainer* nav_hbox = nullptr;
    Button* btn_back = nullptr;
    Button* btn_forward = nullptr;
    Button* btn_up = nullptr;
    LineEdit* path_edit = nullptr;
    Button* btn_refresh = nullptr;
    Button* btn_favorite = nullptr;
    Button* btn_new_dir = nullptr;

    HSplitContainer* body_split = nullptr;
    VBoxContainer* side_vbox = nullptr;
    PanelContainer* fav_panel = nullptr;
    PanelContainer* rec_panel = nullptr;
    VBoxContainer* favorites_box = nullptr;
    VBoxContainer* recent_box = nullptr;

    VBoxContainer* files_column = nullptr;
    Interface* view_bar = nullptr;
    Label* lbl_dir_files = nullptr;
    HBoxContainer* view_buttons_hbox = nullptr;
    Button* btn_hidden = nullptr;
    Button* btn_mode_grid = nullptr;
    Button* btn_mode_list = nullptr;
    Button* btn_sort = nullptr;

    PanelContainer* entries_panel = nullptr;
    ScrollContainer* entries_scroll = nullptr;
    Interface* entries_container = nullptr;

    HBoxContainer* file_hbox = nullptr;
    LineEdit* file_edit = nullptr;
    OptionButton* filter_option = nullptr;

    HBoxContainer* actions_hbox = nullptr;
    Button* btn_ok = nullptr;
    Button* btn_cancel = nullptr;

    /*metodos internos*/
    void _build_ui();
    bool _update_responsive_layout();
    void _clear_children(Node* p_parent);
    void _refresh_entries();
    void _rebuild_entry_widgets();
    void _rebuild_sidebar();
    void _update_mode_labels();

    String _get_effective_root() const;
    String _resolve_input_path(const String& p_raw) const;
    String _format_display_path(const String& p_abs_path) const;
    bool _is_path_within_root(const String& p_abs_path) const;
    bool _matches_active_filter(const DirEntry& p_entry) const;
    bool _is_entry_hidden(const String& p_name, const String& p_full_path) const;

    void _navigate_to(const String& p_dir, bool p_record_history = true);
    void _navigate_up();
    void _confirm_selection();
    void _cancel_dialog();
};