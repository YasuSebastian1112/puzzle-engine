// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/create_node_dialog.h"
#include "editor/editor_theme.h"
#include "core/class_db.h"
#include "globals/input/input.h"
#include "classes/interface/margin_container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/split_container.h"
#include "classes/interface/scroll_container.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/button.h"
#include "classes/interface/label.h"
#include "classes/interface/tree.h"
#include "classes/resources/font_resource.h"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <unordered_map>

std::vector<String> CreateNodeDialog::s_favorites;
std::vector<String> CreateNodeDialog::s_recents;

/*utilidades*/

static String to_lower_cnd(const String& p_s) {
    String out = p_s;
    for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}

// Recorre y dibuja el arbol de interfaz dentro del contexto OpenGL de esta ventana secundaria
static void draw_ui_tree(Node* p_node, RenderingGeometry* p_geometry) {
    if (!p_node || !p_geometry) return;

    Interface* ui = Object::cast_to<Interface>(p_node);
    if (ui) {
        if (!ui->is_visible()) return;
        ui->_draw(p_geometry);
        if (ui->clips_children()) {
            p_geometry->push_clip_rect(ui->get_global_rect());
        }
    }

    for (size_t i = 0; i < p_node->get_child_count(); ++i) {
        draw_ui_tree(p_node->get_child(i), p_geometry);
    }

    if (ui && ui->clips_children()) {
        p_geometry->pop_clip_rect();
    }
}

/*favoritos y recientes*/

void CreateNodeDialog::toggle_favorite(const String& p_class_name) {
    if (p_class_name.empty()) return;
    auto it = std::find(s_favorites.begin(), s_favorites.end(), p_class_name);
    if (it != s_favorites.end()) {
        s_favorites.erase(it);
    } else {
        s_favorites.push_back(p_class_name);
    }
}

bool CreateNodeDialog::is_favorite(const String& p_class_name) {
    return std::find(s_favorites.begin(), s_favorites.end(), p_class_name) != s_favorites.end();
}

void CreateNodeDialog::push_recent(const String& p_class_name) {
    if (p_class_name.empty()) return;
    s_recents.erase(std::remove(s_recents.begin(), s_recents.end(), p_class_name), s_recents.end());
    s_recents.insert(s_recents.begin(), p_class_name);
    if (s_recents.size() > 12) {
        s_recents.resize(12);
    }
}

/*ciclo de vida*/

CreateNodeDialog::CreateNodeDialog() : Window() {}

CreateNodeDialog::~CreateNodeDialog() {
    set_frame_callback(nullptr);
    delete root_margin;
    root_margin = nullptr;
}

bool CreateNodeDialog::popup(const Size2i& p_size, const Point2i& p_pos) {
    if (!initialize("Crear Nuevo Nodo", p_size, p_pos, Window::Type::Editor)) {
        return false;
    }

    set_min_size(Size2i(520, 360));

    if (!root_margin) {
        _build_ui();
    }

    _rebuild_class_tree();
    _rebuild_side_lists();
    _update_fav_button_state();
    _update_responsive_layout();

    if (search_edit) search_edit->grab_focus();

    // Bucle de actualizacion y dibujo propio de la ventana secundaria
    set_frame_callback([this](double p_delta) {
        if (Input::is_key_just_pressed(Key::Escape)) {
            _cancel_and_close();
            return;
        }

        Vector2 vp_sz = get_viewport_size();
        RenderingGeometry& geom = get_rendering_geometry();
        geom.set_logical_viewport_size(vp_sz);

        _update_responsive_layout();

        if (root_margin) {
            root_margin->propagate_process(static_cast<float>(p_delta));
            geom.draw_rect(Rect2(Vector2::ZERO, vp_sz), EditorTheme::BG_DARKEST, true);
            draw_ui_tree(root_margin, &geom);
        }
    });

    return true;
}

void CreateNodeDialog::_build_ui() {
    root_margin = new MarginContainer("CNDRootMargin");
    root_margin->set_anchors_preset(Interface::LayoutPreset::FullRect);
    root_margin->set_margins(10.0f, 10.0f, 10.0f, 10.0f);

    root_vbox = new VBoxContainer("CNDRootVBox");
    root_vbox->set_separation(8.0f);
    root_margin->add_child(root_vbox);

    main_hsplit = new HSplitContainer("CNDMainHSplit");
    main_hsplit->set_split_offset(190.0f);
    main_hsplit->set_dragger_thickness(8.0f);
    root_vbox->add_child(main_hsplit);

    /*columna izquierda: favoritos arriba, recientes abajo*/

    left_vsplit = new VSplitContainer("CNDLeftVSplit");
    left_vsplit->set_split_offset(200.0f);
    left_vsplit->set_dragger_thickness(8.0f);
    main_hsplit->add_child(left_vsplit);

    fav_vbox = new VBoxContainer("CNDFavVBox");
    fav_vbox->set_separation(4.0f);
    left_vsplit->add_child(fav_vbox);

    Label* lbl_fav = new Label("CNDLblFav");
    lbl_fav->set_text("Favoritos:");
    lbl_fav->set_font(FontResource::get_default_font(12));
    lbl_fav->set_font_color(EditorTheme::TEXT_SECONDARY);
    lbl_fav->set_custom_minimum_size(Vector2(0.0f, 20.0f));
    fav_vbox->add_child(lbl_fav);

    fav_scroll = new ScrollContainer("CNDFavScroll");
    fav_scroll->set_horizontal_scroll_mode(ScrollContainer::ScrollMode::Disabled);
    fav_vbox->add_child(fav_scroll);

    fav_list_vbox = new VBoxContainer("CNDFavListVBox");
    fav_list_vbox->set_separation(2.0f);
    fav_scroll->add_child(fav_list_vbox);

    recent_vbox = new VBoxContainer("CNDRecentVBox");
    recent_vbox->set_separation(4.0f);
    left_vsplit->add_child(recent_vbox);

    Label* lbl_rec = new Label("CNDLblRec");
    lbl_rec->set_text("Recientes:");
    lbl_rec->set_font(FontResource::get_default_font(12));
    lbl_rec->set_font_color(EditorTheme::TEXT_SECONDARY);
    lbl_rec->set_custom_minimum_size(Vector2(0.0f, 20.0f));
    recent_vbox->add_child(lbl_rec);

    recent_scroll = new ScrollContainer("CNDRecentScroll");
    recent_scroll->set_horizontal_scroll_mode(ScrollContainer::ScrollMode::Disabled);
    recent_vbox->add_child(recent_scroll);

    recent_list_vbox = new VBoxContainer("CNDRecentListVBox");
    recent_list_vbox->set_separation(2.0f);
    recent_scroll->add_child(recent_list_vbox);

    /*columna derecha: buscador, arbol de clases y etiqueta de herencia*/

    right_vbox = new VBoxContainer("CNDRightVBox");
    right_vbox->set_separation(6.0f);
    main_hsplit->add_child(right_vbox);

    search_hbox = new HBoxContainer("CNDSearchHBox");
    search_hbox->set_separation(6.0f);
    right_vbox->add_child(search_hbox);

    search_edit = new LineEdit("CNDSearchEdit");
    search_edit->set_placeholder_text("Buscar nodo (ej. Node2D, Camera2D, Button)...");
    search_edit->set_style_normal(EditorTheme::input_normal());
    search_edit->set_style_focus(EditorTheme::input_focus());
    search_edit->set_custom_minimum_size(Vector2(160.0f, 28.0f));
    search_hbox->add_child(search_edit);

    btn_fav_toggle = new Button("CNDBtnFav");
    btn_fav_toggle->set_text("* Fav");
    btn_fav_toggle->set_custom_minimum_size(Vector2(64.0f, 28.0f));
    btn_fav_toggle->set_disabled(true);
    _apply_flat_btn(btn_fav_toggle, false);
    search_hbox->add_child(btn_fav_toggle);

    class_tree = new Tree("CNDClassTree");
    class_tree->set_font(FontResource::get_default_font(13));
    class_tree->set_row_height(24.0f);
    class_tree->set_allow_rename(false);
    class_tree->set_allow_delete(false);
    class_tree->set_allow_rearrange(false);
    right_vbox->add_child(class_tree);

    // Etiqueta compacta con la procedencia y cadena de herencia del nodo seleccionado
    lbl_inheritance = new Label("CNDLblInheritance");
    lbl_inheritance->set_text("Selecciona un nodo para ver su herencia.");
    lbl_inheritance->set_font(FontResource::get_default_font(12));
    lbl_inheritance->set_font_color(EditorTheme::ACCENT_LIGHT);
    lbl_inheritance->set_vertical_alignment(Label::VALIGN_CENTER);
    lbl_inheritance->set_custom_minimum_size(Vector2(0.0f, 24.0f));
    right_vbox->add_child(lbl_inheritance);

    /*barra inferior de confirmacion*/

    footer_hbox = new HBoxContainer("CNDFooterHBox");
    footer_hbox->set_separation(8.0f);
    footer_hbox->set_alignment(BoxContainer::AlignmentMode::End);
    root_vbox->add_child(footer_hbox);

    btn_create = new Button("CNDBtnCreate");
    btn_create->set_text("Crear");
    btn_create->set_custom_minimum_size(Vector2(100.0f, 30.0f));
    btn_create->set_disabled(true);
    _apply_flat_btn(btn_create, true);
    footer_hbox->add_child(btn_create);

    btn_cancel = new Button("CNDBtnCancel");
    btn_cancel->set_text("Cancelar");
    btn_cancel->set_custom_minimum_size(Vector2(100.0f, 30.0f));
    _apply_flat_btn(btn_cancel, false);
    footer_hbox->add_child(btn_cancel);

    /*eventos*/

    search_edit->connect("text_changed", [this](const std::vector<Variant>&) {
        _rebuild_class_tree();
    });
    search_edit->connect("text_submitted", [this](const std::vector<Variant>&) {
        _confirm_selection();
    });

    btn_fav_toggle->set_on_pressed([this]() {
        if (!selected_class.empty()) {
            toggle_favorite(selected_class);
            _update_fav_button_state();
            _rebuild_side_lists();
        }
    });

    // Recalcula el layout interno al arrastrar los divisores del dialogo
    main_hsplit->connect("dragged", [this](const std::vector<Variant>&) {
        last_layout_size = Vector2(-1.0f, -1.0f);
        _update_responsive_layout();
    });
    left_vsplit->connect("dragged", [this](const std::vector<Variant>&) {
        last_layout_size = Vector2(-1.0f, -1.0f);
        _update_responsive_layout();
    });

    class_tree->set_on_item_selected([this](TreeItem* p_item) {
        if (p_item && p_item->get_metadata()) {
            const String* cls = static_cast<const String*>(p_item->get_metadata());
            _select_class(*cls);
        }
    });

    class_tree->set_on_item_activated([this](TreeItem* p_item) {
        if (p_item && p_item->get_metadata()) {
            const String* cls = static_cast<const String*>(p_item->get_metadata());
            _select_class(*cls);
            _confirm_selection();
        }
    });

    btn_create->set_on_pressed([this]() { _confirm_selection(); });
    btn_cancel->set_on_pressed([this]() { _cancel_and_close(); });

    root_margin->propagate_ready();
}

/*consultas a ClassDB y construccion del arbol*/

bool CreateNodeDialog::_inherits_from_node(const String& p_class_name) const {
    const auto& db = ClassDB::get_singleton();
    String curr = p_class_name;
    while (!curr.empty()) {
        if (curr == "Node") return true;
        const ClassInfo* info = db.get_class_info(curr);
        if (!info) break;
        curr = info->parent_class;
    }
    return false;
}

String CreateNodeDialog::_build_inheritance_chain(const String& p_class_name) const {
    const auto& db = ClassDB::get_singleton();
    String chain = "Clase: " + p_class_name;
    const ClassInfo* info = db.get_class_info(p_class_name);
    if (!info || info->parent_class.empty()) return chain;

    chain += "  |  Hereda de: ";
    String curr = info->parent_class;
    bool first = true;
    while (!curr.empty()) {
        if (!first) chain += " -> ";
        chain += curr;
        first = false;
        const ClassInfo* pinfo = db.get_class_info(curr);
        curr = pinfo ? pinfo->parent_class : "";
    }
    return chain;
}

void CreateNodeDialog::_rebuild_class_tree() {
    if (!class_tree) return;
    class_tree->clear();
    owned_class_names.clear();

    const auto& db = ClassDB::get_singleton();
    std::vector<String> all_classes = db.get_registered_classes();
    String query = search_edit ? to_lower_cnd(search_edit->get_text()) : "";

    // Filtra solo clases que hereden de Node y excluye widgets internos del editor
    owned_class_names.reserve(all_classes.size());
    for (const String& cls : all_classes) {
        if (!_inherits_from_node(cls)) continue;
        if (cls.find("Editor") != String::npos || cls.find("Dock") != String::npos ||
            cls.find("ProjectManager") != String::npos || cls.find("SplashScreen") != String::npos) {
            continue;
        }
        owned_class_names.push_back(cls);
    }

    std::unordered_map<String, const String*> stable_ptrs;
    stable_ptrs.reserve(owned_class_names.size());
    for (const String& s : owned_class_names) {
        stable_ptrs[s] = &s;
    }

    // Modo busqueda plana si hay texto en el filtro
    if (!query.empty()) {
        class_tree->set_hide_root(true);
        TreeItem* hidden_root = class_tree->create_item(nullptr);
        TreeItem* first_match = nullptr;

        for (const String& cls : owned_class_names) {
            if (to_lower_cnd(cls).find(query) == String::npos) continue;
            TreeItem* item = class_tree->create_item(hidden_root);
            item->set_text(cls);
            item->set_metadata(const_cast<String*>(stable_ptrs[cls]));
            if (!db.can_instantiate(cls)) {
                item->set_custom_color(EditorTheme::TEXT_SECONDARY);
            }
            if (!first_match && db.can_instantiate(cls)) first_match = item;
        }

        if (first_match) {
            class_tree->select_item(first_match);
        }
        return;
    }

    // Modo jerarquico completo partiendo de Node
    class_tree->set_hide_root(false);
    std::unordered_map<String, std::vector<String>> children_map;
    for (const String& cls : owned_class_names) {
        if (cls == "Node") continue;
        const ClassInfo* info = db.get_class_info(cls);
        if (info && !info->parent_class.empty()) {
            children_map[info->parent_class].push_back(cls);
        }
    }

    std::function<void(const String&, TreeItem*)> add_recursive = [&](const String& p_cls, TreeItem* p_parent_item) {
        TreeItem* item = class_tree->create_item(p_parent_item);
        item->set_text(p_cls);
        if (stable_ptrs.count(p_cls)) {
            item->set_metadata(const_cast<String*>(stable_ptrs[p_cls]));
        }
        if (!db.can_instantiate(p_cls)) {
            item->set_custom_color(EditorTheme::TEXT_SECONDARY);
        }
        auto it = children_map.find(p_cls);
        if (it != children_map.end()) {
            for (const String& child_cls : it->second) {
                add_recursive(child_cls, item);
            }
        }
    };

    if (stable_ptrs.count("Node")) {
        add_recursive("Node", nullptr);
    }
}

void CreateNodeDialog::_clear_box(VBoxContainer* p_box) {
    if (!p_box) return;
    while (p_box->get_child_count() > 0) {
        Node* c = p_box->get_child(p_box->get_child_count() - 1);
        p_box->remove_child(c);
        delete c;
    }
}

void CreateNodeDialog::_rebuild_side_lists() {
    _clear_box(fav_list_vbox);
    _clear_box(recent_list_vbox);

    auto populate = [this](VBoxContainer* p_box, const std::vector<String>& p_items, const String& p_prefix) {
        if (!p_box) return;
        for (size_t i = 0; i < p_items.size(); ++i) {
            const String& cls = p_items[i];
            Button* b = new Button(p_prefix + std::to_string(i));
            b->set_font(FontResource::get_default_font(12));
            b->set_text(cls);
            b->set_custom_minimum_size(Vector2(0.0f, 24.0f));
            _apply_flat_btn(b, cls == selected_class);
            b->set_on_pressed([this, cls]() { _select_class(cls); });
            p_box->add_child(b);
        }
        p_box->queue_sort();
    };

    populate(fav_list_vbox, s_favorites, "CNDFav_");
    populate(recent_list_vbox, s_recents, "CNDRec_");
}

void CreateNodeDialog::_select_class(const String& p_class_name) {
    selected_class = p_class_name;
    bool instantiable = ClassDB::get_singleton().can_instantiate(selected_class);

    if (btn_create) btn_create->set_disabled(!instantiable);
    if (lbl_inheritance) {
        String text = _build_inheritance_chain(selected_class);
        if (!instantiable) text += "  [Clase abstracta]";
        lbl_inheritance->set_text(text);
    }

    _update_fav_button_state();
    _rebuild_side_lists();
}

void CreateNodeDialog::_update_fav_button_state() {
    if (!btn_fav_toggle) return;
    bool has_sel = !selected_class.empty();
    bool fav = has_sel && is_favorite(selected_class);
    btn_fav_toggle->set_disabled(!has_sel);
    btn_fav_toggle->set_text(fav ? "* Quitar" : "* Fav");
    _apply_flat_btn(btn_fav_toggle, fav);
}

void CreateNodeDialog::_confirm_selection() {
    if (selected_class.empty() || !ClassDB::get_singleton().can_instantiate(selected_class)) return;
    push_recent(selected_class);
    if (on_node_selected_cb) on_node_selected_cb(selected_class);
    close();
}

void CreateNodeDialog::_cancel_and_close() {
    if (on_canceled_cb) on_canceled_cb();
    close();
}

/*layout*/

void CreateNodeDialog::_update_responsive_layout() {
    if (!root_margin || !root_vbox || !main_hsplit) return;

    Vector2 sz = get_viewport_size();
    if (sz.x <= 1.0f || sz.y <= 1.0f || sz == last_layout_size) return;
    last_layout_size = sz;

    float inner_w = std::floor(std::max(360.0f, sz.x - 20.0f));
    float inner_h = std::floor(std::max(260.0f, sz.y - 20.0f));
    float body_h  = std::floor(std::max(180.0f, inner_h - 38.0f));

    root_margin->set_size(sz);
    root_vbox->set_size(Vector2(inner_w, inner_h));

    main_hsplit->set_custom_minimum_size(Vector2(inner_w, body_h));
    main_hsplit->set_size(Vector2(inner_w, body_h));

    float left_w = std::floor(std::max(120.0f, left_vsplit->get_size().x));
    float fav_h  = std::floor(std::max(60.0f, fav_vbox->get_size().y - 24.0f));
    float rec_h  = std::floor(std::max(60.0f, recent_vbox->get_size().y - 24.0f));
    fav_scroll->set_custom_minimum_size(Vector2(0.0f, fav_h));
    fav_scroll->set_size(Vector2(left_w, fav_h));
    recent_scroll->set_custom_minimum_size(Vector2(0.0f, rec_h));
    recent_scroll->set_size(Vector2(left_w, rec_h));

    float right_w = std::floor(std::max(200.0f, right_vbox->get_size().x));
    float tree_h  = std::floor(std::max(100.0f, body_h - 28.0f - 24.0f - 12.0f));
    search_hbox->set_custom_minimum_size(Vector2(0.0f, 28.0f));
    search_hbox->set_size(Vector2(right_w, 28.0f));
    search_edit->set_size(Vector2(std::max(100.0f, right_w - 70.0f), 28.0f));

    class_tree->set_custom_minimum_size(Vector2(0.0f, tree_h));
    class_tree->set_size(Vector2(right_w, tree_h));

    footer_hbox->set_custom_minimum_size(Vector2(inner_w, 30.0f));
    footer_hbox->set_size(Vector2(inner_w, 30.0f));
}

void CreateNodeDialog::_apply_flat_btn(Button* p_btn, bool p_accent) {
    if (!p_btn) return;
    if (p_accent) {
        p_btn->set_style_normal(EditorTheme::make_flat(EditorTheme::ACCENT_DARK, EditorTheme::ACCENT_MID, 1.0f, 4.0f));
        p_btn->set_style_hover(EditorTheme::make_flat(EditorTheme::ACCENT_MID, EditorTheme::ACCENT_LIGHT, 1.0f, 4.0f));
        p_btn->set_style_pressed(EditorTheme::make_flat(EditorTheme::ACCENT_LIGHT, EditorTheme::TEXT_MAIN, 1.0f, 4.0f));
    } else {
        p_btn->set_style_normal(EditorTheme::button_normal());
        p_btn->set_style_hover(EditorTheme::button_hover());
        p_btn->set_style_pressed(EditorTheme::button_pressed());
    }
    p_btn->set_style_disabled(EditorTheme::button_disabled());
    p_btn->set_style_focus(EditorTheme::button_focus());
}

void CreateNodeDialog::_bind_methods() {}