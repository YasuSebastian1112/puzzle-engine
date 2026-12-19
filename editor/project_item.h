// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/texture.h"
#include "editor/project_registry.h"
#include <functional>

class ProjectItem : public Interface {
    CLASS_TYPE(ProjectItem, Interface);

public:
    /*ciclo de vida*/
    ProjectItem(const String& p_name = "ProjectItem");
    virtual ~ProjectItem() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*datos y estado*/
    void set_record(const ProjectRecord& p_record);
    const ProjectRecord& get_record() const { return record; }
    const String& get_project_path() const { return record.path; }

    void set_selected(bool p_selected);
    bool is_selected() const { return selected; }

    void set_icon_texture(const Ref<Texture>& p_texture);

    /*callbacks*/
    void set_on_selected(std::function<void(const String&)> p_cb)          { on_selected_cb = std::move(p_cb); }
    void set_on_activated(std::function<void(const String&)> p_cb)         { on_activated_cb = std::move(p_cb); }
    void set_on_favorite_toggled(std::function<void(const String&, bool)> p_cb) { on_favorite_toggled_cb = std::move(p_cb); }

private:
    /*estado interno*/
    ProjectRecord record;
    Ref<Texture> icon_texture;
    Ref<FontResource> font_title;
    Ref<FontResource> font_sub;
    Ref<FontResource> font_tag;

    String formatted_date;
    float double_click_timer = 0.0f;
    bool selected = false;
    bool star_hovered = false;

    std::function<void(const String&)> on_selected_cb;
    std::function<void(const String&)> on_activated_cb;
    std::function<void(const String&, bool)> on_favorite_toggled_cb;

    static constexpr float ITEM_HEIGHT = 76.0f;
    static constexpr float DOUBLE_CLICK_WINDOW = 0.35f;

    void _ensure_resources();
    Rect2 _get_star_rect(const Rect2& p_rect) const;
    static String _format_timestamp(int64_t p_timestamp);
};