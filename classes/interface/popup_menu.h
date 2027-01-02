// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include "classes/resources/font_resource.h"
#include <cstdint>
#include <functional>
#include <vector>

/*elemento de menu desplegable*/

struct PopupMenuItem {
    static constexpr uint8_t FLAG_SEPARATOR = 1u << 0;
    static constexpr uint8_t FLAG_DISABLED  = 1u << 1;
    static constexpr uint8_t FLAG_CHECKABLE = 1u << 2;
    static constexpr uint8_t FLAG_CHECKED   = 1u << 3;

    String text;
    String shortcut_text;
    int64_t id = 0;
    uint8_t flags = 0;

    bool is_separator() const { return (flags & FLAG_SEPARATOR) != 0; }
    bool is_disabled() const  { return (flags & FLAG_DISABLED) != 0; }
    bool is_checkable() const { return (flags & FLAG_CHECKABLE) != 0; }
    bool is_checked() const   { return (flags & FLAG_CHECKED) != 0; }
};

/*menu emergente*/

class PopupMenu : public Interface {
    CLASS_TYPE(PopupMenu, Interface);

public:
    /*ciclo de vida*/
    PopupMenu(const String& p_name = "PopupMenu");
    virtual ~PopupMenu() override = default;

    virtual void _input(const Variant& p_event) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*gestion de elementos*/
    void add_item(const String& p_label, int64_t p_id = -1, const String& p_shortcut = "");
    void add_check_item(const String& p_label, int64_t p_id = -1, bool p_checked = false);
    void add_separator();
    void clear();

    int get_item_count() const { return static_cast<int>(items.size()); }
    void set_item_disabled(int p_idx, bool p_disabled);
    void set_item_checked(int p_idx, bool p_checked);
    bool is_item_checked(int p_idx) const;

    /*visibilidad emergente*/
    void popup(const Vector2& p_position);
    void hide_popup();
    bool is_open() const { return is_visible(); }

    /*atajos sobre theme overrides*/
    void set_font(const Ref<FontResource>& p_font);
    Ref<FontResource> get_font() const;

    void set_on_id_pressed(std::function<void(int64_t)> p_cb) { on_id_pressed_cb = std::move(p_cb); }

protected:
    virtual void _on_theme_changed() override;

private:
    /*estado interno*/
    std::vector<PopupMenuItem> items;
    std::function<void(int64_t)> on_id_pressed_cb;

    int hovered_index = -1;
    float item_height = 26.0f;
    float separator_height = 9.0f;

    Vector2 _get_viewport_size() const;
    Vector2 _fit_position_in_viewport(const Vector2& p_position, const Vector2& p_menu_size) const;
    void _recalculate_size();
    int _get_item_at_y(float p_local_y) const;
    void _activate_item(int p_idx);
};

/*barra de menus superior*/

class MenuBar : public Interface {
    CLASS_TYPE(MenuBar, Interface);

public:
    /*ciclo de vida*/
    MenuBar(const String& p_name = "MenuBar");
    virtual ~MenuBar() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _input(const Variant& p_event) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*gestion de menus*/
    PopupMenu* add_menu(const String& p_title);
    void close_all_menus();

    /*atajos sobre theme overrides*/
    void set_font(const Ref<FontResource>& p_font);
    Ref<FontResource> get_font() const;

private:
    /*estado interno*/
    int hovered_menu = -1;
    int active_menu = -1;
    float bar_height = 28.0f;
};