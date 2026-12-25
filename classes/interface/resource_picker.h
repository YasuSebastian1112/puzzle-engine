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

class ResourcePicker : public Interface {
    CLASS_TYPE(ResourcePicker, Interface);

public:
    /*ciclo de vida*/
    ResourcePicker(const String& p_name = "ResourcePicker");
    virtual ~ResourcePicker() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _input(const Variant& p_event) override;
    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;
    virtual void _draw_overlay(RenderingGeometry* p_geometry) override;
    virtual bool has_overlay() const override { return is_popup_open() && !menu_entries.empty(); }
    virtual bool has_overlay_point(const Vector2& p_point) const override;

    /*propiedades*/
    void set_base_type(const String& p_base_type);
    const String& get_base_type() const { return base_type; }

    void set_resource_path(const String& p_path);
    const String& get_resource_path() const { return resource_path; }
    bool has_resource() const { return !resource_path.empty() && resource_path != "null"; }
    void clear_resource();

    void set_editable(bool p_editable);
    bool is_editable() const { return (picker_flags & FLAG_EDITABLE) != 0; }

    void set_allow_create(bool p_allow);
    bool is_create_allowed() const { return (picker_flags & FLAG_ALLOW_CREATE) != 0; }

    void set_allow_load(bool p_allow);
    bool is_load_allowed() const { return (picker_flags & FLAG_ALLOW_LOAD) != 0; }

    void set_font(const Ref<FontResource>& p_font);
    const Ref<FontResource>& get_font() const { return font; }

    bool is_popup_open() const { return (picker_flags & FLAG_POPUP_OPEN) != 0; }

    /*soporte de drag & drop y filtros de archivos*/
    static void begin_file_drag(const String& p_res_path);
    static void end_file_drag();
    static bool is_file_dragging() { return s_drag_active; }
    static const String& get_dragged_file_path() { return s_dragged_res_path; }

    // Devuelve las extensiones soportadas para un tipo de recurso (ej. ".png", ".ttf")
    static std::vector<String> get_extensions_for_type(const String& p_base_type);
    std::vector<String> get_accepted_extensions() const { return get_extensions_for_type(base_type); }

    bool can_accept_file(const String& p_res_path) const;
    bool try_drop_file(const String& p_res_path);

    /*callbacks*/
    void set_on_resource_changed(std::function<void(const String&)> p_cb) { on_resource_changed_cb = std::move(p_cb); }
    void set_on_resource_created(std::function<void(const String&)> p_cb) { on_resource_created_cb = std::move(p_cb); }
    void set_on_file_dropped(std::function<void(const String&)> p_cb)     { on_file_dropped_cb = std::move(p_cb); }
    void set_on_load_requested(std::function<void()> p_cb)                { on_load_requested_cb = std::move(p_cb); }
    void set_on_inspect_requested(std::function<void()> p_cb)             { on_inspect_requested_cb = std::move(p_cb); }

private:
    /*entradas del menu desplegable*/
    enum class EntryKind : uint8_t {
        CreateClass,
        LoadFile,
        Clear
    };

    struct MenuEntry {
        EntryKind kind = EntryKind::CreateClass;
        String label;
        String class_name;
    };

    /*banderas empaquetadas (1 byte)*/
    static constexpr uint8_t FLAG_EDITABLE     = 1u << 0;
    static constexpr uint8_t FLAG_ALLOW_CREATE = 1u << 1;
    static constexpr uint8_t FLAG_ALLOW_LOAD   = 1u << 2;
    static constexpr uint8_t FLAG_POPUP_OPEN   = 1u << 3;
    static constexpr uint8_t FLAG_DROP_HOVER   = 1u << 4;
    static constexpr uint8_t FLAG_DROP_INVALID = 1u << 5;

    /*estado interno*/
    String base_type = "Resource";
    String resource_path;
    Ref<FontResource> font;

    std::vector<MenuEntry> menu_entries;
    std::function<void(const String&)> on_resource_changed_cb;
    std::function<void(const String&)> on_resource_created_cb;
    std::function<void(const String&)> on_file_dropped_cb;
    std::function<void()> on_load_requested_cb;
    std::function<void()> on_inspect_requested_cb;

    int hovered_entry = -1;
    float item_height = 24.0f;
    uint8_t picker_flags = FLAG_EDITABLE | FLAG_ALLOW_CREATE | FLAG_ALLOW_LOAD;

    /*estado global de arrastre de archivos*/
    static bool s_drag_active;
    static String s_dragged_res_path;

    /*utilidades internas*/
    void _rebuild_menu_entries();
    void _activate_entry(int p_index);
    String _get_display_label() const;
    Rect2 _get_popup_rect(const Rect2& p_btn_rect) const;
    static String _extract_extension_lower(const String& p_path);
};