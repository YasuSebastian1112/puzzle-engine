// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/container.h"
#include "classes/resources/font_resource.h"
#include <vector>
#include <functional>

/*barra de pestanas*/

class TabBar : public Interface {
    CLASS_TYPE(TabBar, Interface);

public:
    /*ciclo de vida*/
    TabBar(const String& p_name = "TabBar");
    virtual ~TabBar() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*gestion de pestanas*/
    void add_tab(const String& p_title);
    void remove_tab(int p_idx);
    void clear_tabs();

    int get_tab_count() const { return static_cast<int>(tabs.size()); }
    void set_tab_title(int p_idx, const String& p_title);
    String get_tab_title(int p_idx) const;

    void set_current_tab(int p_idx);
    int get_current_tab() const { return current_tab; }

    void set_font(const Ref<FontResource>& p_font);
    const Ref<FontResource>& get_font() const { return font; }

    void set_on_tab_changed(std::function<void(int)> p_callback) { on_tab_changed_callback = std::move(p_callback); }

private:
    /*estado interno*/
    std::vector<String> tabs;
    Ref<FontResource> font;
    std::function<void(int)> on_tab_changed_callback;

    int current_tab = -1;
    int hovered_tab = -1;
    float tab_height = 30.0f;

    std::vector<Rect2> _compute_tab_rects(const Rect2& p_rect) const;
};

/*contenedor con pestanas*/

class TabContainer : public Container {
    CLASS_TYPE(TabContainer, Container);

public:
    /*ciclo de vida*/
    TabContainer(const String& p_name = "TabContainer");
    virtual ~TabContainer() override = default;

    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*propiedades*/
    void set_current_tab(int p_idx);
    int get_current_tab() const { return current_tab; }

    void set_tabs_visible(bool p_visible);
    bool are_tabs_visible() const { return tabs_visible; }

    void set_font(const Ref<FontResource>& p_font);
    const Ref<FontResource>& get_font() const { return font; }

    int get_tab_count() const;
    void set_on_tab_changed(std::function<void(int)> p_callback) { on_tab_changed_callback = std::move(p_callback); }

protected:
    virtual void _sort_children() override;

private:
    /*estado interno*/
    Ref<FontResource> font;
    std::function<void(int)> on_tab_changed_callback;

    int current_tab = 0;
    int hovered_tab = -1;
    float tab_bar_height = 30.0f;
    bool tabs_visible = true;

    std::vector<Interface*> _get_tab_children() const;
    std::vector<Rect2> _compute_header_rects(const Rect2& p_rect, const std::vector<Interface*>& p_children) const;
};