// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/create_project_dialog.h"
#include "editor/editor_paths.h"
#include "editor/editor_theme.h"
#include "editor/project_builder.h"
#include "globals/rendering_global/rendering_global.h"
#include "classes/extra/file_dialog.h"
#include "classes/file_access.h"
#include "classes/interface/interface.h"
#include "classes/interface/margin_container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/label.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/button.h"
#include "classes/resources/font_resource.h"
#include "core/class_db.h"
#include <filesystem>
#include <algorithm>
#include <cmath>

namespace fs = std::filesystem;

/*ciclo de vida*/

CreateProjectDialog::CreateProjectDialog() : Window() {}

CreateProjectDialog::~CreateProjectDialog() {
    set_frame_callback(nullptr);

    // Libera el explorador de carpetas si seguia abierto al cerrar este dialogo
    if (folder_dialog) {
        RenderingGlobal::get().destroy_window(folder_dialog);
        folder_dialog.reset();
    }

    delete ui_root;
    ui_root = nullptr;
}

bool CreateProjectDialog::popup(const Size2i& p_size, const Point2i& p_pos) {
    if (!ui_built) {
        if (!initialize("Crear nuevo proyecto", p_size, p_pos, Window::Type::Editor)) {
            return false;
        }

        set_min_size(Size2i(520, 350));
        set_content_scale_size(p_size);
        set_content_scale_mode(Viewport::StretchMode::CanvasItems);
        set_content_scale_aspect(Viewport::StretchAspect::Expand);

        // Aplica el estilo visual del editor a la barra de titulo
        set_title_bar_gradient(EditorTheme::SURFACE, EditorTheme::BG_DARKEST, true);
        set_title_bar_border_color(EditorTheme::BORDER_SUBTLE);
        set_title_bar_text_color(EditorTheme::TEXT_MAIN);
        set_title_bar_button_hover_color(EditorTheme::SURFACE_HOVER);

        _build_ui();
        ui_built = true;

        set_frame_callback([this](double p_delta) {
            if (!ui_root) return;

            if (folder_dialog && folder_dialog->should_close()) {
                folder_dialog.reset();
            }

            Vector2 vp = get_viewport_size();
            if (ui_root->get_size() != vp) {
                ui_root->set_size(vp);
            }

            RenderingGeometry& geom = get_rendering_geometry();
            geom.set_logical_viewport_size(vp);

            ui_root->propagate_process(static_cast<float>(p_delta));
            // Si el layout cambia en este frame, reasienta hijos antes de dibujar
            if (_update_responsive_layout()) {
                ui_root->propagate_process(0.0f);
            }

            geom.draw_rect(Rect2(0.0f, 0.0f, vp.x, vp.y), EditorTheme::BG_DARK, true);
            ui_root->propagate_draw(&geom);
        });
    }

    _validate_inputs();

    // Precalienta el layout antes del primer frame visible para evitar saltos
    if (ui_root) {
        _update_responsive_layout();
        ui_root->propagate_process(0.0f);
        _update_responsive_layout();
        ui_root->propagate_process(0.0f);
    }

    return true;
}

/*construccion de interfaz*/

void CreateProjectDialog::_apply_btn_style(Button* p_btn, bool p_positive) {
    if (!p_btn) return;
    if (p_positive) {
        p_btn->set_style_normal(EditorTheme::make_flat(EditorTheme::DETAIL_GREEN_DIM, EditorTheme::DETAIL_GREEN, 1.0f, 6.0f));
        p_btn->set_style_hover(EditorTheme::make_flat(EditorTheme::DETAIL_GREEN_DIM.lightened(0.12f), EditorTheme::DETAIL_GREEN, 1.0f, 6.0f));
        p_btn->set_style_pressed(EditorTheme::make_flat(EditorTheme::DETAIL_GREEN, EditorTheme::TEXT_MAIN, 1.0f, 6.0f));
    } else {
        p_btn->set_style_normal(EditorTheme::button_normal());
        p_btn->set_style_hover(EditorTheme::button_hover());
        p_btn->set_style_pressed(EditorTheme::button_pressed());
    }
    p_btn->set_style_disabled(EditorTheme::button_disabled());
    p_btn->set_style_focus(EditorTheme::button_focus());
}

void CreateProjectDialog::_build_ui() {
    Vector2 vp = get_viewport_size();
    ui_root = new Interface("CreateProjectRoot");
    ui_root->set_size(vp);
    ui_root->set_mouse_filter(Interface::MouseFilter::Ignore);

    root_margin = new MarginContainer("CPRootMargin");
    root_margin->set_anchors_preset(Interface::LayoutPreset::FullRect);
    root_margin->set_margins(18.0f, 16.0f, 18.0f, 16.0f);
    ui_root->add_child(root_margin);

    main_vbox = new VBoxContainer("CPMainVBox");
    main_vbox->set_separation(9.0f);
    root_margin->add_child(main_vbox);

    /*nombre del proyecto*/

    lbl_name = new Label("LblProjectName");
    lbl_name->set_text("Nombre del proyecto:");
    lbl_name->set_font(FontResource::get_default_font(14));
    lbl_name->set_font_color(EditorTheme::TEXT_MAIN);
    lbl_name->set_custom_minimum_size(Vector2(200.0f, 20.0f));
    main_vbox->add_child(lbl_name);

    name_edit = new LineEdit("ProjectNameEdit");
    name_edit->set_text("NuevoProyecto");
    name_edit->set_placeholder_text("Nombre de tu juego...");
    name_edit->set_style_normal(EditorTheme::input_normal());
    name_edit->set_style_focus(EditorTheme::input_focus());
    name_edit->set_style_read_only(EditorTheme::input_read_only());
    main_vbox->add_child(name_edit);

    /*autor o autores del proyecto*/

    lbl_author = new Label("LblProjectAuthor");
    lbl_author->set_text("Autor(es):");
    lbl_author->set_font(FontResource::get_default_font(14));
    lbl_author->set_font_color(EditorTheme::TEXT_MAIN);
    lbl_author->set_custom_minimum_size(Vector2(200.0f, 20.0f));
    main_vbox->add_child(lbl_author);

    author_edit = new LineEdit("ProjectAuthorEdit");
    author_edit->set_placeholder_text("Nombre, alias o estudio (se incluira en encabezados)...");
    author_edit->set_style_normal(EditorTheme::input_normal());
    author_edit->set_style_focus(EditorTheme::input_focus());
    author_edit->set_style_read_only(EditorTheme::input_read_only());
    main_vbox->add_child(author_edit);

    /*ruta de destino*/

    lbl_path = new Label("LblProjectPath");
    lbl_path->set_text("Carpeta de destino:");
    lbl_path->set_font(FontResource::get_default_font(14));
    lbl_path->set_font_color(EditorTheme::TEXT_MAIN);
    lbl_path->set_custom_minimum_size(Vector2(200.0f, 20.0f));
    main_vbox->add_child(lbl_path);

    path_hbox = new HBoxContainer("CPPathHBox");
    path_hbox->set_separation(8.0f);
    main_vbox->add_child(path_hbox);

    path_edit = new LineEdit("ProjectPathEdit");
    path_edit->set_text(EditorPaths::get().get_default_projects_dir());
    path_edit->set_placeholder_text("Selecciona una carpeta...");
    path_edit->set_style_normal(EditorTheme::input_normal());
    path_edit->set_style_focus(EditorTheme::input_focus());
    path_edit->set_style_read_only(EditorTheme::input_read_only());
    path_hbox->add_child(path_edit);

    btn_browse = new Button("BtnBrowseFolder");
    btn_browse->set_text("Examinar...");
    btn_browse->set_custom_minimum_size(Vector2(116.0f, 32.0f));
    _apply_btn_style(btn_browse, false);
    path_hbox->add_child(btn_browse);

    /*opciones de carpeta*/

    options_hbox = new HBoxContainer("CPOptionsHBox");
    options_hbox->set_separation(10.0f);
    main_vbox->add_child(options_hbox);

    btn_toggle_subfolder = new Button("BtnToggleSubfolder");
    btn_toggle_subfolder->set_text("[x] Crear subcarpeta con el nombre del proyecto");
    btn_toggle_subfolder->set_custom_minimum_size(Vector2(360.0f, 30.0f));
    _apply_btn_style(btn_toggle_subfolder, false);
    options_hbox->add_child(btn_toggle_subfolder);

    /*vista previa y validacion*/

    lbl_preview = new Label("LblPathPreview");
    lbl_preview->set_font(FontResource::get_default_font(12));
    lbl_preview->set_font_color(EditorTheme::TEXT_SECONDARY);
    lbl_preview->set_custom_minimum_size(Vector2(200.0f, 20.0f));
    main_vbox->add_child(lbl_preview);

    lbl_validation = new Label("LblValidation");
    lbl_validation->set_font(FontResource::get_default_font(13));
    lbl_validation->set_font_color(EditorTheme::DETAIL_GREEN);
    lbl_validation->set_custom_minimum_size(Vector2(200.0f, 22.0f));
    main_vbox->add_child(lbl_validation);

    /*botones de accion*/

    actions_hbox = new HBoxContainer("CPActionsHBox");
    actions_hbox->set_separation(14.0f);
    actions_hbox->set_alignment(BoxContainer::AlignmentMode::Center);
    main_vbox->add_child(actions_hbox);

    btn_create = new Button("BtnCreateProject");
    btn_create->set_text("Crear Proyecto");
    btn_create->set_custom_minimum_size(Vector2(150.0f, 34.0f));
    _apply_btn_style(btn_create, true);
    actions_hbox->add_child(btn_create);

    btn_cancel = new Button("BtnCancelCreate");
    btn_cancel->set_text("Cancelar");
    btn_cancel->set_custom_minimum_size(Vector2(120.0f, 34.0f));
    _apply_btn_style(btn_cancel, false);
    actions_hbox->add_child(btn_cancel);

    /*eventos*/

    name_edit->connect("text_changed", [this](const std::vector<Variant>&) { _validate_inputs(); });
    path_edit->connect("text_changed", [this](const std::vector<Variant>&) { _validate_inputs(); });
    name_edit->connect("text_submitted", [this](const std::vector<Variant>&) { _try_create_project(); });
    author_edit->connect("text_submitted", [this](const std::vector<Variant>&) { _try_create_project(); });

    btn_browse->set_on_pressed([this]() { _open_folder_picker(); });

    btn_toggle_subfolder->set_on_pressed([this]() {
        create_subfolder = !create_subfolder;
        btn_toggle_subfolder->set_text(
            create_subfolder
                ? "[x] Crear subcarpeta con el nombre del proyecto"
                : "[ ] Crear subcarpeta con el nombre del proyecto"
        );
        _validate_inputs();
    });

    btn_create->set_on_pressed([this]() { _try_create_project(); });
    btn_cancel->set_on_pressed([this]() { _cancel(); });

    _update_responsive_layout();
}

/*layout adaptable*/

bool CreateProjectDialog::_update_responsive_layout() {
    if (!ui_root || !root_margin || !main_vbox) return false;

    Vector2 vp = get_viewport_size();
    if (vp.x <= 1.0f || vp.y <= 1.0f || vp == last_layout_size) return false;
    last_layout_size = vp;

    constexpr float MARGIN_X = 36.0f;
    constexpr float MARGIN_Y = 32.0f;

    float content_w = std::floor(std::max(440.0f, vp.x - MARGIN_X));
    float content_h = std::floor(std::max(300.0f, vp.y - MARGIN_Y));

    root_margin->set_size(vp);
    main_vbox->set_size(Vector2(content_w, content_h));

    lbl_name->set_custom_minimum_size(Vector2(content_w, 20.0f));
    name_edit->set_custom_minimum_size(Vector2(content_w, 32.0f));
    name_edit->set_size(Vector2(content_w, 32.0f));

    lbl_author->set_custom_minimum_size(Vector2(content_w, 20.0f));
    author_edit->set_custom_minimum_size(Vector2(content_w, 32.0f));
    author_edit->set_size(Vector2(content_w, 32.0f));

    lbl_path->set_custom_minimum_size(Vector2(content_w, 20.0f));
    path_hbox->set_custom_minimum_size(Vector2(content_w, 32.0f));
    path_hbox->set_size(Vector2(content_w, 32.0f));

    // El campo de ruta absorbe el espacio restante junto al boton Examinar
    float browse_w = btn_browse->get_minimum_size().x;
    float path_w = std::floor(std::max(180.0f, content_w - browse_w - 8.0f));
    path_edit->set_custom_minimum_size(Vector2(path_w, 32.0f));
    path_edit->set_size(Vector2(path_w, 32.0f));

    options_hbox->set_custom_minimum_size(Vector2(content_w, 30.0f));
    options_hbox->set_size(Vector2(content_w, 30.0f));

    lbl_preview->set_custom_minimum_size(Vector2(content_w, 20.0f));
    lbl_validation->set_custom_minimum_size(Vector2(content_w, 22.0f));

    actions_hbox->set_custom_minimum_size(Vector2(content_w, 36.0f));
    actions_hbox->set_size(Vector2(content_w, 36.0f));

    ui_root->queue_redraw();
    return true;
}

/*validacion y creacion*/

String CreateProjectDialog::_compute_target_dir() const {
    String base = path_edit ? path_edit->get_text() : "";
    String name = name_edit ? name_edit->get_text() : "";
    if (base.empty()) return "";

    if (create_subfolder) {
        String safe_folder = ProjectBuilder::sanitize_target_name(name);
        return (fs::path(base) / safe_folder).generic_string();
    }
    return fs::path(base).generic_string();
}

void CreateProjectDialog::_validate_inputs() {
    if (!lbl_preview || !lbl_validation || !btn_create) return;

    String name = name_edit->get_text();
    String base_dir = path_edit->get_text();
    String target_dir = _compute_target_dir();

    lbl_preview->set_text("Ruta final: " + (target_dir.empty() ? "(sin definir)" : target_dir));

    if (name.empty()) {
        input_valid = false;
        lbl_validation->set_text("Ingresa un nombre valido para el proyecto.");
        lbl_validation->set_font_color(EditorTheme::DETAIL_RED);
        btn_create->set_disabled(true);
        return;
    }

    if (base_dir.empty()) {
        input_valid = false;
        lbl_validation->set_text("Selecciona una carpeta de destino.");
        lbl_validation->set_font_color(EditorTheme::DETAIL_RED);
        btn_create->set_disabled(true);
        return;
    }

    String pzl_candidate = (fs::path(target_dir) / "project.pzl").generic_string();
    if (FileAccess::file_exists(pzl_candidate)) {
        input_valid = false;
        lbl_validation->set_text("Ya existe un archivo project.pzl en la carpeta destino.");
        lbl_validation->set_font_color(EditorTheme::DETAIL_RED);
        btn_create->set_disabled(true);
        return;
    }

    if (FileAccess::dir_exists(target_dir) && !ProjectBuilder::is_directory_empty(target_dir)) {
        input_valid = true;
        lbl_validation->set_text("Aviso: la carpeta destino no esta vacia; se conservaran los archivos existentes.");
        lbl_validation->set_font_color(EditorTheme::DETAIL_YELLOW);
        btn_create->set_disabled(false);
        return;
    }

    input_valid = true;
    lbl_validation->set_text("Listo para crear proyecto C++/CMake con escena y script iniciales.");
    lbl_validation->set_font_color(EditorTheme::DETAIL_GREEN);
    btn_create->set_disabled(false);
}

void CreateProjectDialog::_open_folder_picker() {
    if (folder_dialog) {
        RenderingGlobal::get().destroy_window(folder_dialog);
        folder_dialog.reset();
    }

    folder_dialog = std::make_shared<FileDialog>();
    folder_dialog->set_access(FileDialog::Access::Filesystem);
    folder_dialog->set_file_mode(FileDialog::FileMode::OpenDir);

    // Si la carpeta escrita aun no existe (ej. PuzzleProjects), abre en su carpeta padre existente
    String initial_dir = path_edit->get_text();
    if (!FileAccess::dir_exists(initial_dir)) {
        fs::path parent = fs::path(initial_dir).parent_path();
        if (!parent.empty() && FileAccess::dir_exists(parent.generic_string())) {
            initial_dir = parent.generic_string();
        } else {
            initial_dir.clear();
        }
    }

    folder_dialog->set_on_dir_selected([this](const String& p_dir) {
        if (path_edit) {
            path_edit->set_text(p_dir);
            _validate_inputs();
        }
    });

    Point2i my_pos = get_position();
    if (folder_dialog->popup(Size2i(860, 520), Point2i(my_pos.x + 30, my_pos.y + 30), initial_dir)) {
        folder_dialog->set_title("Seleccionar carpeta de destino");
        RenderingGlobal::get().register_window(folder_dialog);
    }
}

void CreateProjectDialog::_try_create_project() {
    _validate_inputs();
    if (!input_valid) return;

    ProjectCreateOptions opts;
    opts.name = name_edit->get_text();
    opts.author = author_edit->get_text();
    opts.parent_dir = path_edit->get_text();
    opts.create_subfolder = create_subfolder;
    opts.window_size = Size2i(1280, 720);
    opts.generate_cmake = true;
    opts.generate_gitignore = true;

    String out_pzl;
    String out_err;
    if (!ProjectBuilder::create_project(opts, out_pzl, out_err)) {
        lbl_validation->set_text("Error: " + out_err);
        lbl_validation->set_font_color(EditorTheme::DETAIL_RED);
        return;
    }

    emit_signal("project_created");
    if (on_created_cb) on_created_cb(out_pzl);
    close();
}

void CreateProjectDialog::_cancel() {
    emit_signal("canceled");
    if (on_canceled_cb) on_canceled_cb();
    close();
}

/*registro de clase*/

void CreateProjectDialog::_bind_methods() {
    ClassDB::add_signal<CreateProjectDialog>("project_created");
    ClassDB::add_signal<CreateProjectDialog>("canceled");
}