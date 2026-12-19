// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/extra/accept_dialog.h"
#include "core/class_db.h"
#include "globals/input/input.h"
#include "classes/resources/font_resource.h"
#include "classes/interface/interface.h"
#include "classes/interface/margin_container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/label.h"
#include "classes/interface/button.h"
#include <algorithm>
#include <cmath>

/*ciclo de vida*/

AcceptDialog::AcceptDialog() : Window() {}

AcceptDialog::~AcceptDialog() {
    set_frame_callback(nullptr);
    delete ui_root;
    ui_root = nullptr;
}

bool AcceptDialog::popup(const Size2i& p_size, const Point2i& p_pos) {
    // Calcula el ancho necesario para que el mensaje completo quepa sin recortarse
    Size2i final_size = p_size;
    Ref<FontResource> msg_font = FontResource::get_default_font(14);
    if (msg_font.is_valid() && !dialog_text.empty()) {
        int needed_w = static_cast<int>(std::ceil(msg_font->get_string_size(dialog_text).x)) + 72;
        final_size.width = std::clamp(std::max(final_size.width, needed_w), 360, 820);
    }

    if (!ui_built) {
        if (!initialize(dialog_title, final_size, p_pos, Window::Type::Editor)) {
            return false;
        }

        set_min_size(Size2i(360, 150));
        set_content_scale_mode(Viewport::StretchMode::Disabled);

        _build_ui();
        ui_built = true;

        set_frame_callback([this](double p_delta) {
            if (!ui_root) return;

            // Atajos de teclado rapidos para confirmar o cancelar el dialogo
            if (Input::is_key_just_pressed(Key::Escape)) {
                _cancel();
                return;
            }
            if (Input::is_key_just_pressed(Key::Enter)) {
                _confirm();
                return;
            }

            Vector2 vp = get_viewport_size();
            if (ui_root->get_size() != vp) {
                ui_root->set_size(vp);
            }

            RenderingGeometry& geom = get_rendering_geometry();
            geom.set_logical_viewport_size(vp);

            ui_root->propagate_process(static_cast<float>(p_delta));
            if (_update_responsive_layout()) {
                ui_root->propagate_process(0.0f);
            }

            geom.draw_rect(Rect2(0.0f, 0.0f, vp.x, vp.y), Color::from_hex("#10161E"), true);
            ui_root->propagate_draw(&geom);
        });
    } else {
        set_title(dialog_title);
        set_size(final_size);
    }

    // Asienta el layout antes del primer render para evitar saltos visuales al abrir
    if (ui_root) {
        _update_responsive_layout();
        ui_root->propagate_process(0.0f);
        _update_responsive_layout();
        ui_root->propagate_process(0.0f);
    }

    return true;
}

/*construccion de interfaz*/

void AcceptDialog::_build_ui() {
    Vector2 vp = get_viewport_size();
    ui_root = new Interface("AcceptDialogRoot");
    ui_root->set_size(vp);
    ui_root->set_mouse_filter(Interface::MouseFilter::Ignore);

    root_margin = new MarginContainer("ADRootMargin");
    root_margin->set_anchors_preset(Interface::LayoutPreset::FullRect);
    root_margin->set_margins(24.0f, 18.0f, 24.0f, 18.0f);
    ui_root->add_child(root_margin);

    main_vbox = new VBoxContainer("ADMainVBox");
    main_vbox->set_separation(16.0f);
    root_margin->add_child(main_vbox);

    // Mensaje central del dialogo
    message_label = new Label("ADMessageLabel");
    message_label->set_text(dialog_text);
    message_label->set_font(FontResource::get_default_font(14));
    message_label->set_horizontal_alignment(Label::ALIGN_CENTER);
    message_label->set_vertical_alignment(Label::VALIGN_CENTER);
    main_vbox->add_child(message_label);

    // Fila inferior con los botones de confirmacion y cancelacion
    actions_hbox = new HBoxContainer("ADActionsHBox");
    actions_hbox->set_separation(14.0f);
    actions_hbox->set_alignment(BoxContainer::AlignmentMode::Center);
    main_vbox->add_child(actions_hbox);

    btn_ok = new Button("ADBtnOK");
    btn_ok->set_text(ok_text);
    btn_ok->set_custom_minimum_size(Vector2(120.0f, 34.0f));
    actions_hbox->add_child(btn_ok);

    btn_cancel = new Button("ADBtnCancel");
    btn_cancel->set_text(cancel_text);
    btn_cancel->set_custom_minimum_size(Vector2(120.0f, 34.0f));
    btn_cancel->set_visible(show_cancel);
    actions_hbox->add_child(btn_cancel);

    /*eventos*/

    btn_ok->set_on_pressed([this]() { _confirm(); });
    btn_cancel->set_on_pressed([this]() { _cancel(); });

    _update_responsive_layout();
}

/*layout adaptable*/

bool AcceptDialog::_update_responsive_layout() {
    if (!ui_root || !root_margin || !main_vbox) return false;

    Vector2 vp = get_viewport_size();
    if (vp.x <= 1.0f || vp.y <= 1.0f || vp == last_layout_size) return false;
    last_layout_size = vp;

    constexpr float MARGIN_X  = 48.0f;
    constexpr float MARGIN_Y  = 36.0f;
    constexpr float ACTIONS_H = 36.0f;
    constexpr float V_SEP     = 16.0f;

    float content_w = std::floor(std::max(280.0f, vp.x - MARGIN_X));
    float content_h = std::floor(std::max(100.0f, vp.y - MARGIN_Y));
    float msg_h     = std::floor(std::max(44.0f, content_h - ACTIONS_H - V_SEP));

    root_margin->set_size(vp);
    main_vbox->set_size(Vector2(content_w, content_h));

    message_label->set_custom_minimum_size(Vector2(content_w, msg_h));
    message_label->set_size(Vector2(content_w, msg_h));

    actions_hbox->set_custom_minimum_size(Vector2(content_w, ACTIONS_H));
    actions_hbox->set_size(Vector2(content_w, ACTIONS_H));

    ui_root->queue_redraw();
    return true;
}

/*propiedades*/

void AcceptDialog::set_dialog_title(const String& p_title) {
    dialog_title = p_title;
    if (ui_built) {
        set_title(dialog_title);
    }
}

void AcceptDialog::set_dialog_text(const String& p_text) {
    dialog_text = p_text;
    if (message_label) {
        message_label->set_text(dialog_text);
    }
}

void AcceptDialog::set_ok_button_text(const String& p_text) {
    ok_text = p_text;
    if (btn_ok) {
        btn_ok->set_text(ok_text);
    }
}

void AcceptDialog::set_cancel_button_text(const String& p_text) {
    cancel_text = p_text;
    if (btn_cancel) {
        btn_cancel->set_text(cancel_text);
    }
}

void AcceptDialog::set_cancel_button_visible(bool p_visible) {
    show_cancel = p_visible;
    if (btn_cancel) {
        btn_cancel->set_visible(show_cancel);
    }
}

/*confirmacion y cancelacion*/

void AcceptDialog::_confirm() {
    emit_signal("confirmed");
    if (on_confirmed_cb) on_confirmed_cb();
    close();
}

void AcceptDialog::_cancel() {
    emit_signal("canceled");
    if (on_canceled_cb) on_canceled_cb();
    close();
}

/*registro de clase*/

void AcceptDialog::_bind_methods() {
    ClassDB::add_property("dialog_title",          &AcceptDialog::set_dialog_title,          &AcceptDialog::get_dialog_title);
    ClassDB::add_property("dialog_text",           &AcceptDialog::set_dialog_text,           &AcceptDialog::get_dialog_text);
    ClassDB::add_property("ok_button_text",        &AcceptDialog::set_ok_button_text,        &AcceptDialog::get_ok_button_text);
    ClassDB::add_property("cancel_button_text",    &AcceptDialog::set_cancel_button_text,    &AcceptDialog::get_cancel_button_text);
    ClassDB::add_property("cancel_button_visible", &AcceptDialog::set_cancel_button_visible, &AcceptDialog::is_cancel_button_visible);

    ClassDB::add_signal<AcceptDialog>("confirmed");
    ClassDB::add_signal<AcceptDialog>("canceled");
}