// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "globals/rendering_global/window.h"
#include <functional>

class Interface;
class MarginContainer;
class VBoxContainer;
class HBoxContainer;
class Label;
class Button;

class AcceptDialog : public Window {
    CLASS_TYPE(AcceptDialog, Window);

public:
    /*ciclo de vida*/
    AcceptDialog();
    virtual ~AcceptDialog() override;

    bool popup(
        const Size2i& p_size = Size2i(420, 170),
        const Point2i& p_pos = Point2i(360, 260)
    );

    /*propiedades*/
    void set_dialog_title(const String& p_title);
    const String& get_dialog_title() const { return dialog_title; }

    void set_dialog_text(const String& p_text);
    const String& get_dialog_text() const { return dialog_text; }

    void set_ok_button_text(const String& p_text);
    const String& get_ok_button_text() const { return ok_text; }

    void set_cancel_button_text(const String& p_text);
    const String& get_cancel_button_text() const { return cancel_text; }

    void set_cancel_button_visible(bool p_visible);
    bool is_cancel_button_visible() const { return show_cancel; }

    /*callbacks de respuesta*/
    void set_on_confirmed(std::function<void()> p_cb) { on_confirmed_cb = std::move(p_cb); }
    void set_on_canceled(std::function<void()> p_cb)  { on_canceled_cb = std::move(p_cb); }

private:
    /*estado interno*/
    String dialog_title = "Confirmar";
    String dialog_text = "";
    String ok_text = "Aceptar";
    String cancel_text = "Cancelar";

    bool show_cancel = true;
    bool ui_built = false;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);

    std::function<void()> on_confirmed_cb;
    std::function<void()> on_canceled_cb;

    /*nodos de interfaz internos*/
    Interface* ui_root = nullptr;
    MarginContainer* root_margin = nullptr;
    VBoxContainer* main_vbox = nullptr;
    Label* message_label = nullptr;
    HBoxContainer* actions_hbox = nullptr;
    Button* btn_ok = nullptr;
    Button* btn_cancel = nullptr;

    /*metodos internos*/
    void _build_ui();
    bool _update_responsive_layout();
    void _confirm();
    void _cancel();
};