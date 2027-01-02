// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/docks/scene_tree_dock.h"
#include "editor/create_node_dialog.h"
#include "editor/code_highlighter.h"
#include "editor/editor_theme.h"
#include "editor/editor_undo_redo.h"
#include "editor/project_builder.h"
#include "core/class_db.h"
#include "classes/file_access.h"
#include "classes/spatial_2d.h"
#include "classes/resources/scene.h"
#include "classes/extra/file_dialog.h"
#include "classes/extra/accept_dialog.h"
#include "classes/interface/box_container.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/text_edit.h"
#include "classes/interface/button.h"
#include "classes/interface/label.h"
#include "classes/interface/tree.h"
#include "classes/interface/popup_menu.h"
#include "classes/resources/font_resource.h"
#include "globals/rendering_global/rendering_global.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <filesystem>

namespace fs = std::filesystem;

std::shared_ptr<Scene> SceneTreeDock::s_node_clipboard = nullptr;

/*ciclo de vida*/

SceneTreeDock::SceneTreeDock(const String& p_title)
    : EditorDock(p_title, "") {
    clear_placeholder();
    _build_ui();
    _build_context_menu();
    _register_commands();
    _update_empty_root_visibility();
    _update_toolbar_state();
}

SceneTreeDock::~SceneTreeDock() {
    _close_dialogs();
    // la propiedad de los arboles abiertos pertenece al viewport 2d
    scene_root = nullptr;
    selected_node = nullptr;
    selected_nodes.clear();
}

void SceneTreeDock::_build_ui() {
    if (!content_vbox) return;

    toolbar_hbox = new HBoxContainer("STToolbarHBox");
    toolbar_hbox->set_separation(4.0f);
    content_vbox->add_child(toolbar_hbox);

    btn_add = new Button("STBtnAdd");
    btn_add->set_text("+");
    btn_add->set_custom_minimum_size(Vector2(28.0f, 26.0f));
    _apply_toolbar_btn(btn_add);
    toolbar_hbox->add_child(btn_add);

    btn_delete = new Button("STBtnDelete");
    btn_delete->set_text("-");
    btn_delete->set_custom_minimum_size(Vector2(28.0f, 26.0f));
    _apply_toolbar_btn(btn_delete);
    toolbar_hbox->add_child(btn_delete);

    btn_script = new Button("STBtnScript");
    btn_script->set_text("Scr");
    btn_script->set_custom_minimum_size(Vector2(42.0f, 26.0f));
    _apply_toolbar_btn(btn_script);
    toolbar_hbox->add_child(btn_script);

    btn_save = new Button("STBtnSave");
    btn_save->set_text("Guardar");
    btn_save->set_custom_minimum_size(Vector2(70.0f, 26.0f));
    _apply_toolbar_btn(btn_save);
    toolbar_hbox->add_child(btn_save);

    filter_edit = new LineEdit("STFilterEdit");
    filter_edit->set_placeholder_text("Filtrar nodos...");
    filter_edit->set_style_normal(EditorTheme::input_normal());
    filter_edit->set_style_focus(EditorTheme::input_focus());
    filter_edit->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    content_vbox->add_child(filter_edit);

    // panel rapido de creacion de nodo raiz cuando la escena esta vacia
    empty_root_box = new VBoxContainer("STEmptyRootBox");
    empty_root_box->set_separation(6.0f);
    content_vbox->add_child(empty_root_box);

    lbl_empty_root = new Label("STEmptyRootLabel");
    lbl_empty_root->set_text("Crear Nodo Raiz:");
    lbl_empty_root->set_font(FontResource::get_default_font(12));
    lbl_empty_root->set_font_color(EditorTheme::TEXT_SECONDARY);
    lbl_empty_root->set_vertical_alignment(Label::VALIGN_CENTER);
    lbl_empty_root->set_custom_minimum_size(Vector2(0.0f, 22.0f));
    empty_root_box->add_child(lbl_empty_root);

    auto make_root_btn = [this](const String& p_id, const String& p_text) {
        Button* b = new Button(p_id);
        b->set_font(FontResource::get_default_font(12));
        b->set_text(p_text);
        b->set_custom_minimum_size(Vector2(0.0f, 28.0f));
        _apply_toolbar_btn(b);
        empty_root_box->add_child(b);
        return b;
    };

    btn_root_2d    = make_root_btn("STBtnRoot2D",    "Escena 2D");
    btn_root_ui    = make_root_btn("STBtnRootUI",    "Interfaz de usuario");
    btn_root_other = make_root_btn("STBtnRootOther", "+ Otro Nodo");

    scene_tree = new Tree("STSceneTree");
    scene_tree->set_font(FontResource::get_default_font(13));
    scene_tree->set_row_height(24.0f);
    scene_tree->set_allow_rearrange(true);
    scene_tree->set_allow_rename(true);
    scene_tree->set_allow_delete(true);
    scene_tree->set_allow_multi_select(false);
    scene_tree->set_icon_alignment(Tree::IconAlignment::Left);
    content_vbox->add_child(scene_tree);

    /*eventos*/

    btn_add->set_on_pressed([this]()    { open_create_node_dialog(); });
    btn_delete->set_on_pressed([this]() { delete_selected_node(); });
    btn_save->set_on_pressed([this]()   { save_scene(); });
    btn_script->set_on_pressed([this]() {
        if (!selected_node) return;
        if (selected_node->has_script()) open_node_script(selected_node);
        else                             open_attach_script_dialog(selected_node);
    });

    btn_root_2d->set_on_pressed([this]()    { add_node_of_class("Node2D"); });
    btn_root_ui->set_on_pressed([this]()    { add_node_of_class("Interface"); });
    btn_root_other->set_on_pressed([this]() { open_create_node_dialog(); });

    filter_edit->connect("text_changed", [this](const std::vector<Variant>&) {
        _rebuild_tree();
    });

    scene_tree->set_on_item_selected([this](TreeItem* p_item) {
        selected_node = p_item ? static_cast<Node*>(p_item->get_metadata()) : nullptr;
        selected_nodes.clear();
        if (selected_node) selected_nodes.push_back(selected_node);
        _update_toolbar_state();
        if (on_node_selected_cb) on_node_selected_cb(selected_node);
    });

    scene_tree->set_on_multi_selected([this](const std::vector<TreeItem*>& p_items) {
        selected_nodes.clear();
        for (TreeItem* item : p_items) {
            if (Node* n = item ? static_cast<Node*>(item->get_metadata()) : nullptr) {
                selected_nodes.push_back(n);
            }
        }
        selected_node = selected_nodes.empty() ? nullptr : selected_nodes.back();
        _update_toolbar_state();
        if (on_nodes_selected_cb) on_nodes_selected_cb(selected_nodes);
    });

    scene_tree->set_on_item_rmb_selected([this](TreeItem* p_item, const Vector2& p_mouse_pos) {
        _open_context_menu(p_item, p_mouse_pos);
    });

    // renombrado inline directo desde el arbol con soporte undo y redo
    scene_tree->set_on_item_renamed([this](TreeItem* p_item, const String& p_new_name) {
        Node* node = p_item ? static_cast<Node*>(p_item->get_metadata()) : nullptr;
        if (!node || p_new_name.empty()) return;

        String old_name = node->get_name();
        Node* parent = node->get_parent();
        String unique = (parent && parent->find_child(p_new_name) && parent->find_child(p_new_name) != node)
            ? _make_unique_child_name(parent, p_new_name)
            : p_new_name;

        if (old_name == unique) return;

        auto apply_name = [this, node](const String& p_name) {
            if (!_is_node_in_subtree(scene_root, node)) return;
            node->set_name(p_name);
            scene_dirty = true;
            _rebuild_tree();
            _update_toolbar_state();
            if (on_scene_modified_cb) on_scene_modified_cb();
        };

        if (undo_redo && !undo_redo->is_executing()) {
            undo_redo->commit_action(
                "Renombrar " + old_name + " -> " + unique,
                [=]() { apply_name(unique); },
                [=]() { apply_name(old_name); }
            );
        } else {
            apply_name(unique);
        }
    });

    // reparentado de nodos al arrastrar y soltar dentro del arbol
    scene_tree->set_on_item_moved([this](TreeItem* p_item, TreeItem* p_target, Tree::DropMode p_mode) {
        Node* moved  = p_item   ? static_cast<Node*>(p_item->get_metadata())   : nullptr;
        Node* target = p_target ? static_cast<Node*>(p_target->get_metadata()) : nullptr;
        if (!moved || !target || moved == scene_root) return;

        Node* old_parent = moved->get_parent();
        Node* new_parent = (p_mode == Tree::DropMode::Into) ? target : target->get_parent();
        if (!old_parent || !new_parent || new_parent == moved || old_parent == new_parent) return;
        if (_is_node_in_subtree(moved, new_parent)) return;

        String old_name = moved->get_name();
        String new_name = _make_unique_child_name(new_parent, old_name);

        auto apply_reparent = [this, moved](Node* p_parent, const String& p_name) {
            if (!_is_node_in_subtree(scene_root, moved) || !_is_node_in_subtree(scene_root, p_parent)) return;
            moved->set_name(p_name);
            p_parent->add_child(moved);
            scene_dirty = true;
            _rebuild_tree();
            _update_toolbar_state();
            if (on_scene_modified_cb) on_scene_modified_cb();
        };

        if (undo_redo && !undo_redo->is_executing()) {
            undo_redo->commit_action(
                "Reparentar " + old_name,
                [=]() { apply_reparent(new_parent, new_name); },
                [=]() { apply_reparent(old_parent, old_name); }
            );
        } else {
            apply_reparent(new_parent, new_name);
        }
    });

    scene_tree->set_on_item_delete_requested([this](TreeItem* p_item) {
        Node* node = p_item ? static_cast<Node*>(p_item->get_metadata()) : nullptr;
        if (node) delete_node(node);
    });

    scene_tree->set_on_button_clicked([this](TreeItem* p_item, int p_btn_id) {
        _on_tree_button_clicked(p_item, p_btn_id);
    });
}

void SceneTreeDock::_build_context_menu() {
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

    context_menu = new PopupMenu("STContextMenu");
    context_menu->set_font(FontResource::get_default_font(12));
    context_menu->add_theme_stylebox_override("panel", s_popup_panel);
    context_menu->add_theme_stylebox_override("hover", s_popup_hover);
    context_menu->add_theme_color_override("font_color", EditorTheme::TEXT_MAIN);
    context_menu->add_theme_color_override("font_accelerator_color", EditorTheme::TEXT_SECONDARY);
    context_menu->set_on_id_pressed([this](int64_t p_id) { _on_context_action(p_id); });
    add_child(context_menu);
}

void SceneTreeDock::_open_context_menu(TreeItem* p_item, const Vector2& p_mouse_pos) {
    if (!context_menu) return;

    context_target_item = p_item;
    Node* target_node = p_item ? static_cast<Node*>(p_item->get_metadata()) : nullptr;
    bool has_node   = (target_node != nullptr);
    bool is_root    = (target_node != nullptr && target_node == scene_root);
    bool has_script = (target_node != nullptr && target_node->has_script());
    bool has_clip   = (s_node_clipboard != nullptr);

    context_menu->clear();
    context_menu->add_item(has_node ? "Anadir nodo hijo..." : "Anadir nodo...", CTX_ADD_CHILD, "Ctrl+A");
    context_menu->add_separator();

    if (has_node) {
        if (has_script) {
            context_menu->add_item("Abrir script",       CTX_OPEN_SCRIPT);
            context_menu->add_item("Cambiar script...",  CTX_ATTACH_SCRIPT);
            context_menu->add_item("Quitar script",      CTX_DETACH_SCRIPT);
        } else {
            context_menu->add_item("Adjuntar script...", CTX_ATTACH_SCRIPT);
        }
        context_menu->add_separator();
    }

    int idx_rename = static_cast<int>(context_menu->get_item_count());
    context_menu->add_item("Renombrar", CTX_RENAME,    "F2");
    context_menu->add_item("Duplicar",  CTX_DUPLICATE, "Ctrl+D");
    context_menu->add_item("Copiar",    CTX_COPY,      "Ctrl+C");
    context_menu->add_item("Pegar",     CTX_PASTE,     "Ctrl+V");
    context_menu->add_separator();
    int idx_delete = static_cast<int>(context_menu->get_item_count());
    context_menu->add_item("Eliminar",  CTX_DELETE,    "Supr");

    context_menu->set_item_disabled(idx_rename,     !has_node);
    context_menu->set_item_disabled(idx_rename + 1, !has_node || is_root);
    context_menu->set_item_disabled(idx_rename + 2, !has_node);
    context_menu->set_item_disabled(idx_rename + 3, !has_clip);
    context_menu->set_item_disabled(idx_delete,     !has_node);

    context_menu->popup(Vector2(std::floor(p_mouse_pos.x), std::floor(p_mouse_pos.y)));
}

void SceneTreeDock::_on_context_action(int64_t p_id) {
    Node* target_node = (context_target_item && context_target_item->get_metadata())
        ? static_cast<Node*>(context_target_item->get_metadata())
        : selected_node;

    switch (p_id) {
        case CTX_ADD_CHILD:
            open_create_node_dialog();
            break;
        case CTX_ATTACH_SCRIPT:
            open_attach_script_dialog(target_node);
            break;
        case CTX_OPEN_SCRIPT:
            open_node_script(target_node);
            break;
        case CTX_DETACH_SCRIPT:
            detach_node_script(target_node);
            break;
        case CTX_RENAME:
            if (scene_tree && context_target_item) {
                scene_tree->begin_rename(context_target_item);
            }
            break;
        case CTX_DUPLICATE:
            duplicate_selected_node();
            break;
        case CTX_COPY:
            copy_selected_node();
            break;
        case CTX_PASTE:
            paste_node();
            break;
        case CTX_DELETE:
            delete_selected_node();
            break;
        default:
            break;
    }
}

void SceneTreeDock::_register_commands() {
    commands.register_command("save_scene",     Key::S, true, false, false, [this]() { save_scene(); });
    commands.register_command("save_scene_as",  Key::S, true, true,  false, [this]() { open_save_scene_dialog(); });
    commands.register_command("add_node",       Key::A, true, false, false, [this]() { open_create_node_dialog(); });
    commands.register_command("duplicate_node", Key::D, true, false, false, [this]() { duplicate_selected_node(); });
    commands.register_command("copy_node",      Key::C, true, false, false, [this]() { copy_selected_node(); });
    commands.register_command("paste_node",     Key::V, true, false, false, [this]() { paste_node(); });
}

/*utilidades internas*/

String SceneTreeDock::_to_snake_filename(const String& p_name) {
    String out;
    out.reserve(p_name.size() + 4);
    for (size_t i = 0; i < p_name.size(); ++i) {
        unsigned char c = static_cast<unsigned char>(p_name[i]);
        if (std::isalnum(c)) {
            if (std::isupper(c) && !out.empty() && out.back() != '_') {
                out.push_back('_');
            }
            out.push_back(static_cast<char>(std::tolower(c)));
        } else if (!out.empty() && out.back() != '_') {
            out.push_back('_');
        }
    }
    while (!out.empty() && out.back() == '_') out.pop_back();
    return out.empty() ? String("script") : out;
}

String SceneTreeDock::_extract_class_name_from_header(const String& p_abs_path, const String& p_fallback_stem) {
    String content = FileAccess::get_file_as_string(p_abs_path);
    if (!content.empty()) {
        auto syms = CodeHighlighter::extract_symbols(CodeHighlighter::Language::Cpp, content, false);
        for (const auto& s : syms) {
            if (s.kind == CodeHighlighter::SymbolKind::Class || s.kind == CodeHighlighter::SymbolKind::Struct) {
                if (!s.short_name.empty()) return s.short_name;
            }
        }
    }
    return ProjectBuilder::sanitize_class_name(p_fallback_stem);
}

bool SceneTreeDock::_is_node_in_subtree(Node* p_root, Node* p_target) {
    if (!p_root || !p_target) return false;
    if (p_root == p_target) return true;
    for (size_t i = 0; i < p_root->get_child_count(); ++i) {
        if (_is_node_in_subtree(p_root->get_child(i), p_target)) return true;
    }
    return false;
}

size_t SceneTreeDock::_count_descendants(Node* p_node) {
    if (!p_node) return 0;
    size_t total = p_node->get_child_count();
    for (size_t i = 0; i < p_node->get_child_count(); ++i) {
        total += _count_descendants(p_node->get_child(i));
    }
    return total;
}

String SceneTreeDock::_make_unique_child_name(Node* p_parent, const String& p_base_name) {
    if (!p_parent || !p_parent->find_child(p_base_name)) return p_base_name;
    int idx = 2;
    while (p_parent->find_child(p_base_name + std::to_string(idx))) {
        idx++;
    }
    return p_base_name + std::to_string(idx);
}

/*gestion de escena, nodos y scripts*/

void SceneTreeDock::set_scene_context(Node* p_root, Node* p_selected, const String& p_res_path, bool p_dirty) {
    scene_root = p_root;
    selected_node = p_selected;
    selected_nodes.clear();
    if (selected_node) selected_nodes.push_back(selected_node);
    current_scene_res_path = p_res_path;
    scene_dirty = p_dirty;
    _rebuild_tree();
    _update_empty_root_visibility();
    _update_toolbar_state();
}

void SceneTreeDock::new_empty_scene() {
    Node* old_root = scene_root;
    scene_root = nullptr;
    selected_node = nullptr;
    selected_nodes.clear();
    current_scene_res_path.clear();
    scene_dirty = false;

    if (on_node_selected_cb) on_node_selected_cb(nullptr);
    if (on_scene_modified_cb) on_scene_modified_cb();

    delete old_root;
    _rebuild_tree();
    _update_empty_root_visibility();
    _update_toolbar_state();
}

bool SceneTreeDock::load_scene(const String& p_res_path) {
    String abs_path = resolve_res_path(p_res_path);
    Ref<Scene> scene = Scene::load(abs_path);
    if (!scene.is_valid()) return false;

    Node* inst = scene->instantiate();
    if (!inst) return false;

    Node* old_root = scene_root;
    scene_root = inst;
    selected_node = scene_root;
    selected_nodes.clear();
    if (selected_node) selected_nodes.push_back(selected_node);
    current_scene_res_path = p_res_path;
    scene_dirty = false;

    if (on_node_selected_cb) on_node_selected_cb(selected_node);
    if (on_scene_modified_cb) on_scene_modified_cb();

    delete old_root;
    _rebuild_tree();
    _update_empty_root_visibility();
    _update_toolbar_state();
    return true;
}

bool SceneTreeDock::_save_scene_to_res_path(const String& p_res_path) {
    if (!scene_root || p_res_path.empty()) return false;

    String target_path = p_res_path;
    if (target_path.size() < 4 || to_lower_ascii(target_path.substr(target_path.size() - 4)) != ".pzs") {
        target_path += ".pzs";
    }

    Scene packed;
    if (!packed.pack(scene_root)) return false;

    String abs_path = resolve_res_path(target_path);
    if (!packed.save_to_file(abs_path)) return false;

    current_scene_res_path = target_path;
    scene_dirty = false;
    _update_toolbar_state();
    if (on_scene_modified_cb) on_scene_modified_cb();
    return true;
}

bool SceneTreeDock::save_scene() {
    if (!scene_root) {
        _show_info_dialog("Escena vacia", "No se puede guardar una escena sin nodo raiz.");
        return false;
    }

    if (current_scene_res_path.empty()) {
        open_save_scene_dialog();
        return false;
    }

    return _save_scene_to_res_path(current_scene_res_path);
}

void SceneTreeDock::open_save_scene_dialog() {
    if (!scene_root) {
        _show_info_dialog("Escena vacia", "No se puede guardar una escena sin nodo raiz.");
        return;
    }

    if (active_save_dialog) {
        RenderingGlobal::get().destroy_window(active_save_dialog);
        active_save_dialog.reset();
    }

    String suggested = to_lower_ascii(scene_root->get_name());
    if (suggested.empty()) suggested = "escena";
    suggested += ".pzs";

    active_save_dialog = std::make_shared<FileDialog>();
    active_save_dialog->set_file_mode(FileDialog::FileMode::SaveFile);
    active_save_dialog->set_access(FileDialog::Access::Resources);
    active_save_dialog->clear_filters();
    active_save_dialog->add_filter("*.pzs", "Escena de Puzzle (*.pzs)");

    active_save_dialog->set_on_file_selected([this](const String& p_selected_path) {
        _save_scene_to_res_path(p_selected_path);
    });

    if (active_save_dialog->popup(Size2i(860, 520), Point2i(200, 120), "res://")) {
        active_save_dialog->set_title("Guardar escena como...");
        active_save_dialog->set_current_file(suggested);
        active_save_dialog->set_title_bar_gradient(EditorTheme::SURFACE_HOVER, EditorTheme::BG_DARKEST, true);
        active_save_dialog->set_title_bar_border_color(EditorTheme::BORDER_SUBTLE);
        active_save_dialog->set_title_bar_text_color(EditorTheme::TEXT_MAIN);
        active_save_dialog->set_title_bar_button_hover_color(EditorTheme::SURFACE_ACTIVE);
        RenderingGlobal::get().register_window(active_save_dialog);
    }
}

void SceneTreeDock::open_attach_script_dialog(Node* p_node) {
    Node* target = p_node ? p_node : selected_node;
    if (!target || !_is_node_in_subtree(scene_root, target)) return;

    if (active_script_dialog) {
        RenderingGlobal::get().destroy_window(active_script_dialog);
        active_script_dialog.reset();
    }

    String suggested = _to_snake_filename(target->get_name()) + ".h";

    active_script_dialog = std::make_shared<FileDialog>();
    active_script_dialog->set_file_mode(FileDialog::FileMode::SaveFile);
    active_script_dialog->set_access(FileDialog::Access::Resources);
    active_script_dialog->clear_filters();
    active_script_dialog->add_filter("*.h", "Script C++ de Puzzle (*.h)");

    active_script_dialog->set_on_file_selected([this, target](const String& p_selected_path) {
        _attach_script_file_to_node(target, p_selected_path);
    });

    if (active_script_dialog->popup(Size2i(860, 520), Point2i(200, 120), "res://")) {
        active_script_dialog->set_title("Adjuntar o crear script para '" + target->get_name() + "'");
        active_script_dialog->set_current_file(suggested);
        active_script_dialog->set_title_bar_gradient(EditorTheme::SURFACE_HOVER, EditorTheme::BG_DARKEST, true);
        active_script_dialog->set_title_bar_border_color(EditorTheme::BORDER_SUBTLE);
        active_script_dialog->set_title_bar_text_color(EditorTheme::TEXT_MAIN);
        active_script_dialog->set_title_bar_button_hover_color(EditorTheme::SURFACE_ACTIVE);
        RenderingGlobal::get().register_window(active_script_dialog);
    }
}

void SceneTreeDock::_attach_script_file_to_node(Node* p_node, const String& p_res_path) {
    if (!p_node || !_is_node_in_subtree(scene_root, p_node) || p_res_path.empty()) return;

    String target_res = p_res_path;
    fs::path p_obj(target_res);
    String ext_low = to_lower_ascii(p_obj.extension().generic_string());
    if (ext_low == ".cpp" || ext_low == ".cc" || ext_low == ".cxx") {
        p_obj.replace_extension(".h");
        target_res = p_obj.generic_string();
    } else if (ext_low != ".h" && ext_low != ".hpp") {
        target_res += ".h";
    }

    String abs_header = resolve_res_path(target_res);
    String stem = fs::path(abs_header).stem().generic_string();
    String class_name;

    if (FileAccess::file_exists(abs_header)) {
        class_name = _extract_class_name_from_header(abs_header, stem);
    } else {
        class_name = ProjectBuilder::sanitize_class_name(stem);
        String err;
        if (!ProjectBuilder::create_script_files(abs_header, class_name, p_node->get_class_name(), err)) {
            _show_info_dialog("Error al crear script", err);
            return;
        }
    }

    String old_path  = p_node->get_script_path();
    String old_class = p_node->get_script_class();

    auto apply_script = [this, p_node](const String& p_path, const String& p_cls) {
        if (!_is_node_in_subtree(scene_root, p_node)) return;
        p_node->set_script(p_path, p_cls);
        scene_dirty = true;
        _rebuild_tree();
        _update_toolbar_state();
        if (on_scene_modified_cb) on_scene_modified_cb();
    };

    if (undo_redo && !undo_redo->is_executing()) {
        undo_redo->commit_action(
            "Adjuntar script " + class_name,
            [=]() { apply_script(target_res, class_name); },
            [=]() { apply_script(old_path, old_class); }
        );
    } else {
        apply_script(target_res, class_name);
    }

    if (on_script_open_requested_cb) {
        on_script_open_requested_cb(target_res);
    }
}

void SceneTreeDock::open_node_script(Node* p_node) {
    Node* target = p_node ? p_node : selected_node;
    if (!target || !target->has_script()) return;

    const String& spath = target->get_script_path();
    if (!spath.empty() && on_script_open_requested_cb) {
        on_script_open_requested_cb(spath);
    }
}

void SceneTreeDock::detach_node_script(Node* p_node) {
    Node* target = p_node ? p_node : selected_node;
    if (!target || !_is_node_in_subtree(scene_root, target) || !target->has_script()) return;

    String old_path  = target->get_script_path();
    String old_class = target->get_script_class();

    auto apply_script = [this, target](const String& p_path, const String& p_cls) {
        if (!_is_node_in_subtree(scene_root, target)) return;
        target->set_script(p_path, p_cls);
        scene_dirty = true;
        _rebuild_tree();
        _update_toolbar_state();
        if (on_scene_modified_cb) on_scene_modified_cb();
    };

    if (undo_redo && !undo_redo->is_executing()) {
        undo_redo->commit_action(
            "Quitar script de " + target->get_name(),
            [=]() { apply_script("", ""); },
            [=]() { apply_script(old_path, old_class); }
        );
    } else {
        apply_script("", "");
    }
}

void SceneTreeDock::_show_info_dialog(const String& p_title, const String& p_message) {
    if (active_confirm_dialog) {
        RenderingGlobal::get().destroy_window(active_confirm_dialog);
        active_confirm_dialog.reset();
    }

    active_confirm_dialog = std::make_shared<AcceptDialog>();
    active_confirm_dialog->set_dialog_title(p_title);
    active_confirm_dialog->set_dialog_text(p_message);
    active_confirm_dialog->set_ok_button_text("Entendido");
    active_confirm_dialog->set_cancel_button_visible(false);

    if (active_confirm_dialog->popup(Size2i(420, 165), Point2i(360, 260))) {
        active_confirm_dialog->set_title_bar_gradient(EditorTheme::SURFACE_HOVER, EditorTheme::BG_DARKEST, true);
        active_confirm_dialog->set_title_bar_border_color(EditorTheme::BORDER_SUBTLE);
        active_confirm_dialog->set_title_bar_text_color(EditorTheme::TEXT_MAIN);
        active_confirm_dialog->set_title_bar_button_hover_color(EditorTheme::SURFACE_ACTIVE);
        RenderingGlobal::get().register_window(active_confirm_dialog);
    }
}

void SceneTreeDock::_close_dialogs() {
    if (active_create_dialog) {
        RenderingGlobal::get().destroy_window(active_create_dialog);
        active_create_dialog.reset();
    }
    if (active_save_dialog) {
        RenderingGlobal::get().destroy_window(active_save_dialog);
        active_save_dialog.reset();
    }
    if (active_script_dialog) {
        RenderingGlobal::get().destroy_window(active_script_dialog);
        active_script_dialog.reset();
    }
    if (active_confirm_dialog) {
        RenderingGlobal::get().destroy_window(active_confirm_dialog);
        active_confirm_dialog.reset();
    }
}

void SceneTreeDock::open_create_node_dialog() {
    if (active_create_dialog) {
        RenderingGlobal::get().destroy_window(active_create_dialog);
        active_create_dialog.reset();
    }

    active_create_dialog = std::make_shared<CreateNodeDialog>();
    active_create_dialog->set_on_node_selected([this](const String& p_class_name) {
        add_node_of_class(p_class_name);
    });

    if (active_create_dialog->popup(Size2i(760, 520), Point2i(240, 140))) {
        active_create_dialog->set_title_bar_gradient(EditorTheme::SURFACE_HOVER, EditorTheme::BG_DARKEST, true);
        active_create_dialog->set_title_bar_border_color(EditorTheme::BORDER_SUBTLE);
        active_create_dialog->set_title_bar_text_color(EditorTheme::TEXT_MAIN);
        active_create_dialog->set_title_bar_button_hover_color(EditorTheme::SURFACE_ACTIVE);
        RenderingGlobal::get().register_window(active_create_dialog);
    }
}

void SceneTreeDock::add_node_of_class(const String& p_class_name) {
    Object* raw = ClassDB::get_singleton().instantiate(p_class_name);
    Node* new_node = Object::cast_to<Node>(raw);
    if (!new_node) {
        delete raw;
        return;
    }

    if (!scene_root) {
        new_node->set_name(p_class_name);
        scene_root = new_node;
    } else {
        Node* parent = selected_node ? selected_node : scene_root;
        new_node->set_name(_make_unique_child_name(parent, p_class_name));
        parent->add_child(new_node);
    }

    selected_node = new_node;
    selected_nodes = { new_node };
    scene_dirty = true;
    _rebuild_tree();
    _update_empty_root_visibility();
    _update_toolbar_state();

    if (on_node_selected_cb) on_node_selected_cb(selected_node);
    if (on_scene_modified_cb) on_scene_modified_cb();
}

void SceneTreeDock::duplicate_selected_node() {
    if (!selected_node || selected_node == scene_root) return;

    Node* parent = selected_node->get_parent();
    if (!parent) return;

    Scene packed;
    if (!packed.pack(selected_node)) return;

    Node* dup = packed.instantiate();
    if (!dup) return;

    dup->set_name(_make_unique_child_name(parent, selected_node->get_name()));
    parent->add_child(dup);

    selected_node = dup;
    selected_nodes = { dup };
    scene_dirty = true;
    _rebuild_tree();
    _update_toolbar_state();

    if (on_node_selected_cb) on_node_selected_cb(selected_node);
    if (on_scene_modified_cb) on_scene_modified_cb();
}

void SceneTreeDock::copy_selected_node() {
    if (!selected_node) return;

    auto clip = std::make_shared<Scene>();
    if (clip->pack(selected_node)) {
        s_node_clipboard = clip;
    }
}

void SceneTreeDock::paste_node() {
    if (!s_node_clipboard) return;

    Node* inst = s_node_clipboard->instantiate();
    if (!inst) return;

    if (!scene_root) {
        scene_root = inst;
    } else {
        Node* parent = selected_node ? selected_node : scene_root;
        inst->set_name(_make_unique_child_name(parent, inst->get_name()));
        parent->add_child(inst);
    }

    selected_node = inst;
    selected_nodes = { inst };
    scene_dirty = true;
    _rebuild_tree();
    _update_empty_root_visibility();
    _update_toolbar_state();

    if (on_node_selected_cb) on_node_selected_cb(selected_node);
    if (on_scene_modified_cb) on_scene_modified_cb();
}

void SceneTreeDock::delete_selected_node() {
    delete_node(selected_node);
}

void SceneTreeDock::delete_node(Node* p_node) {
    if (!p_node || !_is_node_in_subtree(scene_root, p_node)) return;

    if (active_confirm_dialog) {
        RenderingGlobal::get().destroy_window(active_confirm_dialog);
        active_confirm_dialog.reset();
    }

    size_t child_count = _count_descendants(p_node);
    String msg;
    if (p_node == scene_root) {
        msg = "Eliminar el nodo raiz '" + p_node->get_name() + "'? La escena quedara vacia.";
    } else if (child_count > 0) {
        msg = "Eliminar '" + p_node->get_name() + "' y sus " + std::to_string(child_count) + " nodo(s) hijo(s)?";
    } else {
        msg = "Eliminar el nodo '" + p_node->get_name() + "'?";
    }

    active_confirm_dialog = std::make_shared<AcceptDialog>();
    active_confirm_dialog->set_dialog_title("Eliminar nodo");
    active_confirm_dialog->set_dialog_text(msg);
    active_confirm_dialog->set_ok_button_text("Eliminar");
    active_confirm_dialog->set_cancel_button_text("Cancelar");
    active_confirm_dialog->set_cancel_button_visible(true);
    active_confirm_dialog->set_on_confirmed([this, p_node]() {
        _delete_node_immediate(p_node);
    });

    if (active_confirm_dialog->popup(Size2i(440, 170), Point2i(360, 260))) {
        active_confirm_dialog->set_title_bar_gradient(EditorTheme::SURFACE_HOVER, EditorTheme::BG_DARKEST, true);
        active_confirm_dialog->set_title_bar_border_color(EditorTheme::BORDER_SUBTLE);
        active_confirm_dialog->set_title_bar_text_color(EditorTheme::TEXT_MAIN);
        active_confirm_dialog->set_title_bar_button_hover_color(EditorTheme::SURFACE_ACTIVE);
        RenderingGlobal::get().register_window(active_confirm_dialog);
    }
}

void SceneTreeDock::_delete_node_immediate(Node* p_node) {
    if (!p_node || !_is_node_in_subtree(scene_root, p_node)) return;

    if (p_node == scene_root) {
        scene_root = nullptr;
        selected_node = nullptr;
        selected_nodes.clear();
    } else {
        selected_nodes.erase(
            std::remove_if(selected_nodes.begin(), selected_nodes.end(),
                [p_node](Node* n) { return _is_node_in_subtree(p_node, n); }),
            selected_nodes.end()
        );
        if (_is_node_in_subtree(p_node, selected_node)) {
            selected_node = p_node->get_parent();
            if (selected_node && selected_nodes.empty()) {
                selected_nodes.push_back(selected_node);
            }
        }
    }

    if (on_node_selected_cb) on_node_selected_cb(selected_node);
    if (on_scene_modified_cb) on_scene_modified_cb();

    delete p_node;
    scene_dirty = (scene_root != nullptr);
    _rebuild_tree();
    _update_empty_root_visibility();
    _update_toolbar_state();
}

/*seleccion simple y multiple*/

void SceneTreeDock::set_multi_select_enabled(bool p_enabled) {
    if (scene_tree) {
        scene_tree->set_allow_multi_select(p_enabled);
    }
}

bool SceneTreeDock::is_multi_select_enabled() const {
    return scene_tree ? scene_tree->is_multi_select_allowed() : false;
}

void SceneTreeDock::select_node(Node* p_node) {
    if (selected_node == p_node && selected_nodes.size() <= 1) return;
    selected_node = p_node;
    selected_nodes.clear();
    if (selected_node) selected_nodes.push_back(selected_node);
    _rebuild_tree();
    _update_toolbar_state();
    if (on_node_selected_cb) on_node_selected_cb(selected_node);
}

void SceneTreeDock::select_nodes(const std::vector<Node*>& p_nodes) {
    selected_nodes = p_nodes;
    selected_node = selected_nodes.empty() ? nullptr : selected_nodes.back();
    _rebuild_tree();
    _update_toolbar_state();
    if (on_node_selected_cb) on_node_selected_cb(selected_node);
}

void SceneTreeDock::clear_selection() {
    selected_node = nullptr;
    selected_nodes.clear();
    if (scene_tree) scene_tree->clear_selection();
    _update_toolbar_state();
    if (on_node_selected_cb) on_node_selected_cb(nullptr);
}

void SceneTreeDock::refresh_tree(bool p_mark_dirty) {
    if (p_mark_dirty) {
        scene_dirty = true;
    }
    _rebuild_tree();
    _update_empty_root_visibility();
    _update_toolbar_state();
}

void SceneTreeDock::_on_tree_button_clicked(TreeItem* p_item, int p_btn_id) {
    Node* node = p_item ? static_cast<Node*>(p_item->get_metadata()) : nullptr;
    if (!node) return;

    if (p_btn_id == BTN_OPEN_SCRIPT) {
        open_node_script(node);
    } else if (p_btn_id == BTN_TOGGLE_VISIBLE) {
        Interface* ui = Object::cast_to<Interface>(node);
        Spatial2D* sp = Object::cast_to<Spatial2D>(node);
        if (!ui && !sp) return;

        bool old_vis = ui ? ui->is_visible() : sp->is_visible();
        bool new_vis = !old_vis;

        auto apply_vis = [this, node](bool p_vis) {
            if (!_is_node_in_subtree(scene_root, node)) return;
            if (Interface* n_ui = Object::cast_to<Interface>(node))      n_ui->set_visible(p_vis);
            else if (Spatial2D* n_sp = Object::cast_to<Spatial2D>(node)) n_sp->set_visible(p_vis);
            scene_dirty = true;
            _rebuild_tree();
            _update_toolbar_state();
            if (on_scene_modified_cb) on_scene_modified_cb();
        };

        if (undo_redo && !undo_redo->is_executing()) {
            undo_redo->commit_action(
                (new_vis ? "Mostrar " : "Ocultar ") + node->get_name(),
                [=]() { apply_vis(new_vis); },
                [=]() { apply_vis(old_vis); }
            );
        } else {
            apply_vis(new_vis);
        }
    } else if (p_btn_id == BTN_TOGGLE_LOCK) {
        bool old_lock = node->is_editor_locked();
        bool new_lock = !old_lock;

        auto apply_lock = [this, node](bool p_lock) {
            if (!_is_node_in_subtree(scene_root, node)) return;
            node->set_editor_locked(p_lock);
            scene_dirty = true;
            _rebuild_tree();
            _update_toolbar_state();
            if (on_scene_modified_cb) on_scene_modified_cb();
        };

        if (undo_redo && !undo_redo->is_executing()) {
            undo_redo->commit_action(
                (new_lock ? "Bloquear " : "Desbloquear ") + node->get_name(),
                [=]() { apply_lock(new_lock); },
                [=]() { apply_lock(old_lock); }
            );
        } else {
            apply_lock(new_lock);
        }
    } else if (p_btn_id == BTN_DELETE_NODE) {
        delete_node(node);
    }
}

/*construccion del arbol visual*/

void SceneTreeDock::_populate_tree_recursive(Node* p_node, TreeItem* p_parent_item, const String& p_filter) {
    if (!p_node || !scene_tree) return;

    bool matches = p_filter.empty() || to_lower_ascii(p_node->get_name()).find(p_filter) != String::npos;
    TreeItem* item = p_parent_item;

    if (matches || p_node == scene_root) {
        item = scene_tree->create_item(p_parent_item);
        item->set_text(p_node->get_name());
        item->set_metadata(p_node);

        // boton rapido para abrir el script adjunto al nodo
        if (p_node->has_script()) {
            item->add_button(BTN_OPEN_SCRIPT, Ref<Texture>(), "S", EditorTheme::DETAIL_GREEN);
        }

        // botones rapidos de visibilidad, candado y eliminacion
        if (Interface* ui = Object::cast_to<Interface>(p_node)) {
            Color vis_col = ui->is_visible() ? EditorTheme::TEXT_MAIN : Color(0.45f, 0.48f, 0.55f, 0.55f);
            item->add_button(BTN_TOGGLE_VISIBLE, Ref<Texture>(), ui->is_visible() ? "O" : "-", vis_col);
        } else if (Spatial2D* sp = Object::cast_to<Spatial2D>(p_node)) {
            Color vis_col = sp->is_visible() ? EditorTheme::TEXT_MAIN : Color(0.45f, 0.48f, 0.55f, 0.55f);
            item->add_button(BTN_TOGGLE_VISIBLE, Ref<Texture>(), sp->is_visible() ? "O" : "-", vis_col);
        }

        Color lock_col = p_node->is_editor_locked() ? Color(0.95f, 0.35f, 0.35f, 1.0f) : Color(0.55f, 0.60f, 0.68f, 0.65f);
        item->add_button(BTN_TOGGLE_LOCK, Ref<Texture>(), "L", lock_col);
        item->add_button(BTN_DELETE_NODE, Ref<Texture>(), "x", Color(0.75f, 0.40f, 0.40f, 0.85f));

        if (std::find(selected_nodes.begin(), selected_nodes.end(), p_node) != selected_nodes.end()) {
            scene_tree->select_item(item, scene_tree->is_multi_select_allowed());
        }
    }

    for (size_t i = 0; i < p_node->get_child_count(); ++i) {
        _populate_tree_recursive(p_node->get_child(i), item, p_filter);
    }
}

void SceneTreeDock::_rebuild_tree() {
    if (!scene_tree) return;
    scene_tree->clear();
    if (!scene_root) return;

    String filter = filter_edit ? to_lower_ascii(filter_edit->get_text()) : "";
    _populate_tree_recursive(scene_root, nullptr, filter);
}

void SceneTreeDock::_update_empty_root_visibility() {
    bool is_empty = (scene_root == nullptr);
    if (empty_root_box) empty_root_box->set_visible(is_empty);
    if (scene_tree)     scene_tree->set_visible(!is_empty);
    if (content_vbox)   content_vbox->queue_sort();
}

void SceneTreeDock::_update_toolbar_state() {
    if (btn_delete) btn_delete->set_disabled(selected_node == nullptr);
    if (btn_script) {
        btn_script->set_disabled(selected_node == nullptr);
        btn_script->set_text((selected_node && selected_node->has_script()) ? "Ver" : "Scr");
    }
    if (btn_save) {
        btn_save->set_disabled(scene_root == nullptr);
        btn_save->set_text(scene_dirty ? "Guardar *" : "Guardar");
    }
}

/*layout y procesamiento*/

void SceneTreeDock::_update_responsive_layout() {
    if (!toolbar_hbox || !filter_edit || !scene_tree) return;

    Vector2 sz = get_size();
    if (sz.x <= 1.0f || sz.y <= 1.0f || sz == last_layout_size) return;
    last_layout_size = sz;

    float inner_w = std::floor(std::max(100.0f, sz.x - 20.0f));
    float inner_h = std::floor(std::max(80.0f,  sz.y - 20.0f));
    float tree_h  = std::floor(std::max(40.0f,  inner_h - 26.0f - 26.0f - 12.0f));

    toolbar_hbox->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    toolbar_hbox->set_size(Vector2(inner_w, 26.0f));

    filter_edit->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    filter_edit->set_size(Vector2(inner_w, 26.0f));

    if (empty_root_box) {
        empty_root_box->set_custom_minimum_size(Vector2(0.0f, tree_h));
        empty_root_box->set_size(Vector2(inner_w, tree_h));
        if (lbl_empty_root) lbl_empty_root->set_size(Vector2(inner_w, 22.0f));
        if (btn_root_2d)    btn_root_2d->set_size(Vector2(inner_w, 28.0f));
        if (btn_root_ui)    btn_root_ui->set_size(Vector2(inner_w, 28.0f));
        if (btn_root_other) btn_root_other->set_size(Vector2(inner_w, 28.0f));
        empty_root_box->queue_sort();
    }

    scene_tree->set_custom_minimum_size(Vector2(0.0f, tree_h));
    scene_tree->set_size(Vector2(inner_w, tree_h));

    content_vbox->queue_sort();
    queue_redraw();
}

void SceneTreeDock::_process(float p_delta) {
    EditorDock::_process(p_delta);
    _update_responsive_layout();

    if (active_create_dialog && active_create_dialog->should_close()) {
        active_create_dialog.reset();
    }
    if (active_save_dialog && active_save_dialog->should_close()) {
        active_save_dialog.reset();
    }
    if (active_script_dialog && active_script_dialog->should_close()) {
        active_script_dialog.reset();
    }
    if (active_confirm_dialog && active_confirm_dialog->should_close()) {
        active_confirm_dialog.reset();
    }

    // no intercepta atajos en modo script ni al escribir en line edit o text edit
    Interface* focused = Interface::get_focused_node();
    bool typing = (focused && (Object::cast_to<LineEdit>(focused) != nullptr ||
                               Object::cast_to<TextEdit>(focused) != nullptr))
               || (scene_tree && scene_tree->is_renaming());
    if (shortcuts_enabled && is_visible_in_tree() && !typing) {
        commands.poll_shortcuts();
    }
}

void SceneTreeDock::_apply_toolbar_btn(Button* p_btn) {
    if (!p_btn) return;
    p_btn->set_style_normal(EditorTheme::button_normal());
    p_btn->set_style_hover(EditorTheme::button_hover());
    p_btn->set_style_pressed(EditorTheme::button_pressed());
    p_btn->set_style_disabled(EditorTheme::button_disabled());
    p_btn->set_style_focus(EditorTheme::button_focus());
}

void SceneTreeDock::_bind_methods() {}