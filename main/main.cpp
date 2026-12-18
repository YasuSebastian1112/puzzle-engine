// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "globals/rendering_global/rendering_global.h"
#include "core/scene_tree.h"
#include "core/class_db.h"
#include "classes/register_class_types.h"
#include "classes/node.h"
#include "classes/2d/node_2d.h"
#include "classes/2d/sprite_2d.h"
#include "classes/2d/camera_2d.h"
#include "classes/resources/scene.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/texture_2d.h"

#include "classes/interface/interface.h"
#include "classes/interface/color_rect.h"
#include "classes/interface/panel_container.h"
#include "classes/interface/margin_container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/scroll_container.h"
#include "classes/interface/split_container.h"
#include "classes/interface/tab_container.h"
#include "classes/interface/tree.h"
#include "classes/interface/separator.h"
#include "classes/interface/slider.h"
#include "classes/interface/label.h"
#include "classes/interface/button.h"
#include "classes/interface/check_box.h"
#include "classes/interface/spin_box.h"

#include <string>
#include <vector>
#include <iostream>

/*utilidades del editor*/

// Agrega una linea de registro al panel de salida inferior
static void push_log(VBoxContainer* p_log_list, const String& p_msg, const Color& p_color = Color(0.75f, 0.80f, 0.88f, 1.0f)) {
    if (!p_log_list) return;
    Label* line = new Label("LogLine");
    line->set_text(p_msg);
    line->set_font(FontResource::get_default_font(13));
    line->set_font_color(p_color);
    line->set_custom_minimum_size(Vector2(500.0f, 20.0f));
    p_log_list->add_child(line);
}

// Elimina todos los hijos de un contenedor para reconstruir el inspector
static void clear_container_children(Node* p_container) {
    if (!p_container) return;
    while (p_container->get_child_count() > 0) {
        Node* child = p_container->get_child(p_container->get_child_count() - 1);
        p_container->remove_child(child);
        delete child;
    }
}

// Pobla el widget Tree de forma recursiva reflejando la jerarquia de la escena
static void populate_scene_tree(Tree* p_tree, Node* p_node, TreeItem* p_parent_item = nullptr) {
    if (!p_tree || !p_node) return;

    TreeItem* item = p_tree->create_item(p_parent_item);
    item->set_text(p_node->get_name() + " [" + p_node->get_class_name() + "]");
    item->set_metadata(p_node);

    for (size_t i = 0; i < p_node->get_child_count(); ++i) {
        populate_scene_tree(p_tree, p_node->get_child(i), item);
    }
}

// Construye los controles del inspector consultando los metadatos en ClassDB
static void build_inspector(VBoxContainer* p_inspector_box, Node* p_target, VBoxContainer* p_log_list) {
    clear_container_children(p_inspector_box);
    if (!p_inspector_box || !p_target) return;

    const auto& db = ClassDB::get_singleton();
    String class_name = p_target->get_class_name();

    Label* header = new Label("InspHeader");
    header->set_text(p_target->get_name() + " (" + class_name + ")");
    header->set_font(FontResource::get_default_font(16));
    header->set_font_color(Color::from_hex("#ff3b4f"));
    header->set_custom_minimum_size(Vector2(260.0f, 28.0f));
    p_inspector_box->add_child(header);

    auto groups = db.get_property_info_list(class_name);
    for (const auto& [owner_class, props] : groups) {
        HSeparator* sep = new HSeparator("Sep_" + owner_class);
        sep->set_custom_minimum_size(Vector2(260.0f, 8.0f));
        p_inspector_box->add_child(sep);

        Label* sec_lbl = new Label("Sec_" + owner_class);
        sec_lbl->set_text(owner_class);
        sec_lbl->set_font(FontResource::get_default_font(14));
        sec_lbl->set_font_color(Color::from_hex("#5ea8ff"));
        sec_lbl->set_custom_minimum_size(Vector2(260.0f, 22.0f));
        p_inspector_box->add_child(sec_lbl);

        for (const auto& prop : props) {
            if (prop.name == "global_position" || prop.name == "global_rotation") continue;

            std::vector<std::string> args = db.get_property_args(p_target, class_name, prop.name);
            if (args.empty()) continue;

            if (prop.type == PropertyType::Bool) {
                CheckBox* chk = new CheckBox("Prop_" + prop.name);
                chk->set_text(prop.name);
                chk->set_button_pressed(args[0] == "true" || args[0] == "1");
                chk->set_custom_minimum_size(Vector2(260.0f, 26.0f));
                String prop_name = prop.name;
                chk->set_on_toggled([p_target, prop_name](bool p_val) {
                    p_target->set(prop_name, { p_val ? "true" : "false" });
                });
                p_inspector_box->add_child(chk);
            } else if (prop.type == PropertyType::Float || prop.type == PropertyType::Int) {
                Label* lbl = new Label("Lbl_" + prop.name);
                lbl->set_text(prop.name);
                lbl->set_font(FontResource::get_default_font(13));
                lbl->set_custom_minimum_size(Vector2(260.0f, 18.0f));
                p_inspector_box->add_child(lbl);

                SpinBox* spin = new SpinBox("Prop_" + prop.name);
                spin->set_min(-10000.0);
                spin->set_max(10000.0);
                spin->set_step(prop.type == PropertyType::Int ? 1.0 : 0.5);
                spin->set_rounded(prop.type == PropertyType::Int);
                try { spin->set_value(std::stod(args[0])); } catch (...) {}
                spin->set_custom_minimum_size(Vector2(260.0f, 28.0f));
                String prop_name = prop.name;
                spin->set_on_value_changed([p_target, prop_name](double p_val) {
                    p_target->set(prop_name, { std::to_string(p_val) });
                });
                p_inspector_box->add_child(spin);
            } else if ((prop.type == PropertyType::Vector2 || prop.type == PropertyType::Vector2i) && args.size() >= 2) {
                Label* lbl = new Label("Lbl_" + prop.name);
                lbl->set_text(prop.name + " (X / Y)");
                lbl->set_font(FontResource::get_default_font(13));
                lbl->set_custom_minimum_size(Vector2(260.0f, 18.0f));
                p_inspector_box->add_child(lbl);

                HBoxContainer* row = new HBoxContainer("Row_" + prop.name);
                row->set_separation(6.0f);
                row->set_custom_minimum_size(Vector2(260.0f, 28.0f));
                p_inspector_box->add_child(row);

                SpinBox* sx = new SpinBox("X_" + prop.name);
                SpinBox* sy = new SpinBox("Y_" + prop.name);
                bool is_int = (prop.type == PropertyType::Vector2i);

                sx->set_prefix("X:");
                sy->set_prefix("Y:");
                sx->set_min(-10000.0); sx->set_max(10000.0); sx->set_step(is_int ? 1.0 : 2.0); sx->set_rounded(is_int);
                sy->set_min(-10000.0); sy->set_max(10000.0); sy->set_step(is_int ? 1.0 : 2.0); sy->set_rounded(is_int);
                try { sx->set_value(std::stod(args[0])); } catch (...) {}
                try { sy->set_value(std::stod(args[1])); } catch (...) {}
                sx->set_custom_minimum_size(Vector2(126.0f, 28.0f));
                sy->set_custom_minimum_size(Vector2(126.0f, 28.0f));

                String prop_name = prop.name;
                auto apply_vec = [p_target, prop_name, sx, sy]() {
                    p_target->set(prop_name, { std::to_string(sx->get_value()), std::to_string(sy->get_value()) });
                };
                sx->set_on_value_changed([apply_vec](double) { apply_vec(); });
                sy->set_on_value_changed([apply_vec](double) { apply_vec(); });

                row->add_child(sx);
                row->add_child(sy);
            } else if (prop.type == PropertyType::Color && args.size() >= 4) {
                Label* lbl = new Label("Lbl_" + prop.name);
                lbl->set_text(prop.name + " (Alpha)");
                lbl->set_font(FontResource::get_default_font(13));
                lbl->set_custom_minimum_size(Vector2(260.0f, 18.0f));
                p_inspector_box->add_child(lbl);

                HSlider* alpha_slider = new HSlider("Prop_" + prop.name);
                alpha_slider->set_min(0.0);
                alpha_slider->set_max(1.0);
                alpha_slider->set_step(0.05);
                try { alpha_slider->set_value(std::stod(args[3])); } catch (...) {}
                alpha_slider->set_custom_minimum_size(Vector2(260.0f, 22.0f));

                String prop_name = prop.name;
                String r_s = args[0], g_s = args[1], b_s = args[2];
                alpha_slider->set_on_value_changed([p_target, prop_name, r_s, g_s, b_s](double p_a) {
                    p_target->set(prop_name, { r_s, g_s, b_s, std::to_string(p_a) });
                });
                p_inspector_box->add_child(alpha_slider);
            }
        }
    }

    push_log(p_log_list, "[Inspector] Seleccionado: " + p_target->get_name() + " (" + class_name + ")");
}

/*escena editable de ejemplo*/

static Node* create_editable_scene() {
    Node* scene_root = new Node("EscenaPrincipal");

    Node2D* world = new Node2D("World2D");
    world->set_position(Vector2(540.0f, 260.0f));
    scene_root->add_child(world);

    Sprite2D* sprite = new Sprite2D("Personaje");
    sprite->set_texture(Texture2D::load_cached("mario.png", false));
    sprite->set_position(Vector2(0.0f, 0.0f));
    sprite->set_scale(Vector2(1.0f, 1.0f));
    world->add_child(sprite);

    Camera2D* cam = new Camera2D();
    cam->set_name("CamaraPrincipal");
    cam->set_zoom(Vector2(1.0f, 1.0f));
    world->add_child(cam);

    ColorRect* box = new ColorRect("CuadroUI");
    box->set_position(Vector2(360.0f, 100.0f));
    box->set_size(Vector2(140.0f, 140.0f));
    box->set_color(Color::from_hex("#c92a3e"));
    scene_root->add_child(box);

    return scene_root;
}

/*punto de entrada*/

int main() {
    register_core_classes();

    auto window = RenderingGlobal::get().create_window(
        Size2i(1280, 720),
        "Puzzle Engine Editor - Prototipo v0.0.6",
        Point2i(100, 80),
        Window::Type::Editor
    );
    if (!window) return -1;

    window->set_content_scale_size(Size2i(1280, 720));
    window->set_content_scale_mode(Viewport::StretchMode::CanvasItems);
    window->set_content_scale_aspect(Viewport::StretchAspect::Keep);
    window->get_rendering_geometry().set_logical_viewport_size(Vector2(1280.0f, 720.0f));

    /*raiz del editor y escena editable*/

    Node* editor_root = new Node("EditorRoot");
    Node* editable_scene = create_editable_scene();
    editor_root->add_child(editable_scene);

    Interface* ui_root = new Interface("EditorUI");
    ui_root->set_size(Vector2(1280.0f, 720.0f));
    ui_root->set_mouse_filter(Interface::MouseFilter::Ignore);
    editor_root->add_child(ui_root);

    // Distribucion de 3 columnas: Izquierda (Arbol) | Centro (Viewport+Consola) | Derecha (Inspector)
    HSplitContainer* outer_split = new HSplitContainer("OuterSplit");
    outer_split->set_anchors_preset(Interface::LayoutPreset::FullRect);
    outer_split->set_split_offset(260.0f);
    ui_root->add_child(outer_split);

    /*dock izquierdo: arbol de escena*/

    TabContainer* left_tabs = new TabContainer("LeftTabs");
    left_tabs->set_custom_minimum_size(Vector2(200.0f, 0.0f));
    outer_split->add_child(left_tabs);

    VBoxContainer* scene_dock = new VBoxContainer("Escena");
    scene_dock->set_separation(6.0f);
    left_tabs->add_child(scene_dock);

    Button* btn_save = new Button("BtnSavePzs");
    btn_save->set_text("Guardar bin/editor_scene.pzs");
    btn_save->set_custom_minimum_size(Vector2(240.0f, 32.0f));
    scene_dock->add_child(btn_save);

    Tree* scene_tree = new Tree("SceneTree");
    scene_tree->set_custom_minimum_size(Vector2(240.0f, 620.0f));
    scene_dock->add_child(scene_tree);

    Label* files_placeholder = new Label("Archivos");
    files_placeholder->set_text("  Explorador de proyecto (.pzl / .pzs)");
    files_placeholder->set_font(FontResource::get_default_font(13));
    left_tabs->add_child(files_placeholder);

    /*area central y derecha*/

    HSplitContainer* inner_split = new HSplitContainer("InnerSplit");
    inner_split->set_split_offset(680.0f);
    outer_split->add_child(inner_split);

    VSplitContainer* center_vsplit = new VSplitContainer("CenterVSplit");
    center_vsplit->set_split_offset(540.0f);
    inner_split->add_child(center_vsplit);

    // Zona transparente del viewport para visualizar la escena detras de la interfaz
    Interface* viewport_hole = new Interface("ViewportArea");
    viewport_hole->set_mouse_filter(Interface::MouseFilter::Ignore);
    viewport_hole->set_custom_minimum_size(Vector2(200.0f, 200.0f));
    center_vsplit->add_child(viewport_hole);

    // Consola inferior
    TabContainer* bottom_tabs = new TabContainer("BottomTabs");
    bottom_tabs->set_custom_minimum_size(Vector2(0.0f, 120.0f));
    center_vsplit->add_child(bottom_tabs);

    ScrollContainer* log_scroll = new ScrollContainer("Salida");
    log_scroll->set_horizontal_scroll_mode(ScrollContainer::ScrollMode::Disabled);
    bottom_tabs->add_child(log_scroll);

    VBoxContainer* log_list = new VBoxContainer("LogList");
    log_list->set_separation(3.0f);
    log_scroll->add_child(log_list);

    /*dock derecho: inspector dinamico*/

    TabContainer* right_tabs = new TabContainer("RightTabs");
    right_tabs->set_custom_minimum_size(Vector2(280.0f, 0.0f));
    inner_split->add_child(right_tabs);

    ScrollContainer* inspector_scroll = new ScrollContainer("Inspector");
    inspector_scroll->set_horizontal_scroll_mode(ScrollContainer::ScrollMode::Disabled);
    right_tabs->add_child(inspector_scroll);

    MarginContainer* inspector_margin = new MarginContainer("InspectorMargin");
    inspector_margin->set_margins(10.0f, 10.0f, 10.0f, 10.0f);
    inspector_scroll->add_child(inspector_margin);

    VBoxContainer* inspector_box = new VBoxContainer("InspectorBox");
    inspector_box->set_separation(6.0f);
    inspector_margin->add_child(inspector_box);

    /*conexion de eventos del editor*/

    populate_scene_tree(scene_tree, editable_scene);

    scene_tree->set_on_item_selected([inspector_box, log_list](TreeItem* p_item) {
        if (!p_item) return;
        Node* target = static_cast<Node*>(p_item->get_metadata());
        build_inspector(inspector_box, target, log_list);
    });

    btn_save->set_on_pressed([editable_scene, log_list]() {
        Ref<Scene> saver = new Scene();
        const String path = "bin/editor_scene.pzs";
        if (saver->pack(editable_scene) && saver->save_to_file(path)) {
            push_log(log_list, "[Scene] Guardado exitoso (" + std::to_string(saver->get_node_count()) + " nodos) en " + path,
                     Color::from_hex("#88e0a0"));
        } else {
            push_log(log_list, "[Scene] Error al guardar: " + saver->get_last_error(), Color::from_hex("#ff5c5c"));
        }
    });

    push_log(log_list, "[Editor] Puzzle Engine Editor iniciado. Selecciona un nodo en el arbol izquierdo.");
    SceneTree::get().set_root(editor_root);

    /*bucle principal*/

    window->set_frame_callback([&](double p_delta) {
        SceneTree::get().iteration(static_cast<float>(p_delta));

        RenderingGeometry& geom = window->get_rendering_geometry();

        // Fondo oscuro del viewport y renderizado de la escena editable
        geom.draw_rect(Rect2(0.0f, 0.0f, 1280.0f, 720.0f), Color::from_hex("#161820"), true);
        for (size_t i = 0; i < editable_scene->get_child_count(); ++i) {
            Node* child = editable_scene->get_child(i);
            if (Spatial2D* s = Object::cast_to<Spatial2D>(child)) {
                s->propagate_draw(&geom);
            } else if (Interface* ui = Object::cast_to<Interface>(child)) {
                ui->propagate_draw(&geom);
            }
        }

        // Interfaz del editor encima del viewport
        ui_root->propagate_draw(&geom);
    });

    RenderingGlobal::get().run(nullptr, RenderingGlobal::ClosePolicy::WhenPrimaryClosed);

    Texture2D::clear_cache();
    SceneTree::get().shutdown();
    return 0;
}