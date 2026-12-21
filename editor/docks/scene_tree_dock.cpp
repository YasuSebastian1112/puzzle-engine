// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/docks/scene_tree_dock.h"
#include "editor/create_node_dialog.h"
#include "editor/editor_theme.h"
#include "core/class_db.h"
#include "classes/resources/scene.h"
#include "classes/interface/box_container.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/button.h"
#include "classes/interface/tree.h"
#include "classes/resources/font_resource.h"
#include "globals/rendering_global/rendering_global.h"
#include <algorithm>
#include <cmath>

/*ciclo de vida*/

SceneTreeDock::SceneTreeDock(const String& p_title)
    : EditorDock(p_title, "") {
    clear_placeholder();
    _build_ui();
    _register_commands();
    _update_toolbar_state();
}

SceneTreeDock::~SceneTreeDock() {
    _close_dialog();
    delete scene_root;
    scene_root = nullptr;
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

    btn_save = new Button("STBtnSave");
    btn_save->set_text("Guardar");
    btn_save->set_custom_minimum_size(Vector2(74.0f, 26.0f));
    _apply_toolbar_btn(btn_save);
    toolbar_hbox->add_child(btn_save);

    filter_edit = new LineEdit("STFilterEdit");
    filter_edit->set_placeholder_text("Filtrar nodos...");
    filter_edit->set_style_normal(EditorTheme::input_normal());
    filter_edit->set_style_focus(EditorTheme::input_focus());
    filter_edit->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    content_vbox->add_child(filter_edit);

    scene_tree = new Tree("STSceneTree");
    scene_tree->set_font(FontResource::get_default_font(13));
    scene_tree->set_row_height(24.0f);
    content_vbox->add_child(scene_tree);

    /*eventos*/

    btn_add->set_on_pressed([this]()    { open_create_node_dialog(); });
    btn_delete->set_on_pressed([this]() { delete_selected_node(); });
    btn_save->set_on_pressed([this]()   { save_scene(); });

    filter_edit->connect("text_changed", [this](const std::vector<Variant>&) {
        _rebuild_tree();
    });

    scene_tree->set_on_item_selected([this](TreeItem* p_item) {
        selected_node = p_item ? static_cast<Node*>(p_item->get_metadata()) : nullptr;
        _update_toolbar_state();
        if (on_node_selected_cb) on_node_selected_cb(selected_node);
    });
}

void SceneTreeDock::_register_commands() {
    commands.register_command("save_scene",  Key::S,      true,  false, false, [this]() { save_scene(); });
    commands.register_command("add_node",    Key::A,      true,  false, false, [this]() { open_create_node_dialog(); });
    commands.register_command("delete_node", Key::Delete, false, false, false, [this]() {
        // Evita borrar nodos accidentalmente si el foco esta fuera del arbol
        if (scene_tree && scene_tree->has_focus()) {
            delete_selected_node();
        }
    });
}

/*gestion de escena y nodos*/

String SceneTreeDock::_make_unique_child_name(Node* p_parent, const String& p_base_name) {
    if (!p_parent || !p_parent->find_child(p_base_name)) return p_base_name;
    int idx = 2;
    while (p_parent->find_child(p_base_name + std::to_string(idx))) {
        idx++;
    }
    return p_base_name + std::to_string(idx);
}

void SceneTreeDock::new_empty_scene() {
    Node* old_root = scene_root;
    scene_root = nullptr;
    selected_node = nullptr;
    current_scene_res_path.clear();
    scene_dirty = false;

    // Notifica antes de liberar la memoria para que el Viewport2D suelte el puntero antiguo
    if (on_node_selected_cb) on_node_selected_cb(nullptr);
    if (on_scene_modified_cb) on_scene_modified_cb();

    delete old_root;
    _rebuild_tree();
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
    current_scene_res_path = p_res_path;
    scene_dirty = false;

    // Actualiza listeners antes de destruir la escena anterior
    if (on_node_selected_cb) on_node_selected_cb(selected_node);
    if (on_scene_modified_cb) on_scene_modified_cb();

    delete old_root;
    _rebuild_tree();
    _update_toolbar_state();
    return true;
}

bool SceneTreeDock::save_scene() {
    if (!scene_root) return false;

    // Si la escena aun no tiene ruta asignada, guarda por defecto en main.pzs
    if (current_scene_res_path.empty()) {
        current_scene_res_path = "res://scenes/main.pzs";
    }

    Scene packed;
    if (!packed.pack(scene_root)) return false;

    String abs_path = resolve_res_path(current_scene_res_path);
    if (!packed.save_to_file(abs_path)) return false;

    scene_dirty = false;
    _update_toolbar_state();
    return true;
}

void SceneTreeDock::_close_dialog() {
    if (active_create_dialog) {
        RenderingGlobal::get().destroy_window(active_create_dialog);
        active_create_dialog.reset();
    }
}

void SceneTreeDock::open_create_node_dialog() {
    _close_dialog();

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
    scene_dirty = true;
    _rebuild_tree();
    _update_toolbar_state();

    if (on_node_selected_cb) on_node_selected_cb(selected_node);
    if (on_scene_modified_cb) on_scene_modified_cb();
}

void SceneTreeDock::delete_selected_node() {
    if (!selected_node) return;

    Node* to_delete = selected_node;
    if (to_delete == scene_root) {
        scene_root = nullptr;
        selected_node = nullptr;
    } else {
        selected_node = to_delete->get_parent();
    }

    // Notifica antes de destruir el nodo para evitar punteros colgantes en Viewport/Inspector
    if (on_node_selected_cb) on_node_selected_cb(selected_node);
    if (on_scene_modified_cb) on_scene_modified_cb();

    delete to_delete;
    scene_dirty = true;
    _rebuild_tree();
    _update_toolbar_state();
}

void SceneTreeDock::select_node(Node* p_node) {
    if (selected_node == p_node) return;
    selected_node = p_node;
    _rebuild_tree();
    _update_toolbar_state();
    if (on_node_selected_cb) on_node_selected_cb(selected_node);
}

void SceneTreeDock::refresh_tree(bool p_mark_dirty) {
    if (p_mark_dirty) {
        scene_dirty = true;
    }
    _rebuild_tree();
    _update_toolbar_state();
}

/*construccion del arbol visual*/

void SceneTreeDock::_populate_tree_recursive(Node* p_node, TreeItem* p_parent_item, const String& p_filter) {
    if (!p_node || !scene_tree) return;

    bool matches = p_filter.empty() || to_lower_ascii(p_node->get_name()).find(p_filter) != String::npos;
    TreeItem* item = p_parent_item;

    if (matches || p_node == scene_root) {
        item = scene_tree->create_item(p_parent_item);
        item->set_text(p_node->get_name() + "  (" + p_node->get_class_name() + ")");
        item->set_metadata(p_node);
        if (p_node == selected_node) {
            scene_tree->select_item(item);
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

void SceneTreeDock::_update_toolbar_state() {
    if (btn_delete) btn_delete->set_disabled(selected_node == nullptr);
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

    // No intercepta atajos mientras el usuario escribe en el campo de filtro
    bool typing_filter = (filter_edit && filter_edit->has_focus());
    if (is_visible_in_tree() && !typing_filter) {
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