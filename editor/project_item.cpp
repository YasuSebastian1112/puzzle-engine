// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/project_item.h"
#include "editor/editor_theme.h"
#include "globals/input/input.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "core/class_db.h"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <cstdio>

/*ciclo de vida*/

ProjectItem::ProjectItem(const String& p_name) : Interface(p_name) {
    set_size(Vector2(640.0f, ITEM_HEIGHT));
    set_custom_minimum_size(Vector2(320.0f, ITEM_HEIGHT));
    set_focus_mode(FocusMode::Click);
}

void ProjectItem::_ensure_resources() {
    if (!font_title.is_valid()) font_title = FontResource::get_default_font(16);
    if (!font_sub.is_valid())   font_sub   = FontResource::get_default_font(12);
    if (!font_tag.is_valid())   font_tag   = FontResource::get_default_font(11);
    if (!icon_texture.is_valid()) {
        icon_texture = EditorTheme::load_engine_logo();
    }
}

/*datos y estado*/

void ProjectItem::set_record(const ProjectRecord& p_record) {
    record = p_record;
    formatted_date = _format_timestamp(record.last_edited);
    queue_redraw();
}

void ProjectItem::set_selected(bool p_selected) {
    if (selected != p_selected) {
        selected = p_selected;
        queue_redraw();
    }
}

void ProjectItem::set_icon_texture(const Ref<Texture>& p_texture) {
    icon_texture = p_texture;
    queue_redraw();
}

Rect2 ProjectItem::_get_star_rect(const Rect2& p_rect) const {
    constexpr float STAR_SZ = 26.0f;
    return Rect2(
        p_rect.position.x + p_rect.size.x - STAR_SZ - 12.0f,
        p_rect.position.y + 10.0f,
        STAR_SZ,
        STAR_SZ
    );
}

String ProjectItem::_format_timestamp(int64_t p_timestamp) {
    if (p_timestamp <= 0) return "Sin fecha";

    std::time_t raw_time = static_cast<std::time_t>(p_timestamp);
    std::tm local_tm = {};
#if defined(_WIN32)
    localtime_s(&local_tm, &raw_time);
#else
    localtime_r(&raw_time, &local_tm);
#endif

    char buf[32];
    std::snprintf(
        buf, sizeof(buf),
        "%04d-%02d-%02d %02d:%02d",
        local_tm.tm_year + 1900,
        local_tm.tm_mon + 1,
        local_tm.tm_mday,
        local_tm.tm_hour,
        local_tm.tm_min
    );
    return String(buf);
}

/*layout, procesamiento y render*/

Vector2 ProjectItem::get_minimum_size() const {
    Vector2 custom = get_custom_minimum_size();
    return Vector2(std::max(280.0f, custom.x), std::max(ITEM_HEIGHT, custom.y));
}

void ProjectItem::_process(float p_delta) {
    Interface::_process(p_delta);
    if (!is_visible_in_tree()) return;

    if (double_click_timer > 0.0f) {
        double_click_timer = std::max(0.0f, double_click_timer - p_delta);
    }

    Rect2 rect = get_global_rect();
    Vector2 mouse_pos = Input::get_mouse_position();
    Rect2 star_r = _get_star_rect(rect);

    bool new_star_hover = is_mouse_hovered() && star_r.has_point(mouse_pos);
    if (new_star_hover != star_hovered) {
        star_hovered = new_star_hover;
        queue_redraw();
    }

    if (is_mouse_hovered() && Input::is_mouse_button_just_pressed(MouseButton::Left)) {
        grab_focus();

        // Alterna favorito si el clic cae sobre el boton de estrella
        if (star_hovered) {
            record.favorite = !record.favorite;
            queue_redraw();
            emit_signal("favorite_toggled");
            if (on_favorite_toggled_cb) {
                on_favorite_toggled_cb(record.path, record.favorite);
            }
            return;
        }

        // Detecta doble clic para abrir el proyecto directamente
        if (double_click_timer > 0.0f) {
            double_click_timer = 0.0f;
            emit_signal("activated");
            if (on_activated_cb) on_activated_cb(record.path);
        } else {
            double_click_timer = DOUBLE_CLICK_WINDOW;
            if (!selected) {
                selected = true;
                queue_redraw();
            }
            emit_signal("selected");
            if (on_selected_cb) on_selected_cb(record.path);
        }
    }
}

void ProjectItem::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;
    _ensure_resources();

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();

    // Fondo y borde segun estado de seleccion, hover o proyecto faltante
    Color bg_col = EditorTheme::BG_DARK;
    Color border_col = EditorTheme::BORDER_SUBTLE;

    if (selected) {
        bg_col = EditorTheme::ACCENT_DARK;
        border_col = EditorTheme::ACCENT_LIGHT;
    } else if (is_mouse_hovered()) {
        bg_col = EditorTheme::SURFACE_HOVER;
        border_col = EditorTheme::ACCENT_MID;
    }

    if (record.missing) {
        border_col = EditorTheme::DETAIL_RED;
    }

    p_geometry->draw_rect(rect, bg_col * mod, true);
    p_geometry->draw_rect(rect, border_col * mod, false, selected ? 1.5f : 1.0f);

    // Icono del proyecto a la izquierda
    constexpr float ICON_SZ = 48.0f;
    float icon_x = std::floor(rect.position.x + 14.0f);
    float icon_y = std::floor(rect.position.y + (rect.size.y - ICON_SZ) * 0.5f);

    p_geometry->draw_rect(Rect2(icon_x - 2.0f, icon_y - 2.0f, ICON_SZ + 4.0f, ICON_SZ + 4.0f), EditorTheme::BG_DARKEST * mod, true);
    if (icon_texture.is_valid() && icon_texture->is_valid()) {
        Color icon_tint = record.missing ? Color(0.55f, 0.55f, 0.55f, 0.65f) : Color::white();
        p_geometry->push_quad(
            Vector2(icon_x, icon_y),
            Vector2(icon_x + ICON_SZ, icon_y),
            Vector2(icon_x + ICON_SZ, icon_y + ICON_SZ),
            Vector2(icon_x, icon_y + ICON_SZ),
            Vector2(0.0f, 0.0f), Vector2(1.0f, 0.0f), Vector2(1.0f, 1.0f), Vector2(0.0f, 1.0f),
            icon_tint * mod,
            icon_texture->get_rid()
        );
    }

    float text_x = icon_x + ICON_SZ + 14.0f;
    Rect2 star_r = _get_star_rect(rect);
    float right_limit = star_r.position.x - 10.0f;

    // Boton de favorito en la esquina superior derecha
    if (star_hovered) {
        p_geometry->draw_rect(star_r, EditorTheme::SURFACE * mod, true);
    }
    if (font_title.is_valid()) {
        String star_glyph = "*";
        Vector2 star_sz = font_title->get_string_size(star_glyph);
        Color star_col = record.favorite ? EditorTheme::DETAIL_YELLOW : EditorTheme::TEXT_SECONDARY;
        font_title->draw_text(
            p_geometry,
            Vector2(
                std::floor(star_r.position.x + (star_r.size.x - star_sz.x) * 0.5f),
                std::floor(star_r.position.y + (star_r.size.y - star_sz.y) * 0.5f)
            ),
            star_glyph,
            star_col * mod
        );
    }

    // Nombre del proyecto y etiqueta de faltante si el .pzl no existe en disco
    float title_y = std::floor(rect.position.y + 10.0f);
    if (font_title.is_valid()) {
        String title_text = record.missing ? (record.name + "  [Faltante]") : record.name;
        Color title_col = record.missing ? EditorTheme::DETAIL_RED : EditorTheme::TEXT_MAIN;
        font_title->draw_text(p_geometry, Vector2(text_x, title_y), title_text, title_col * mod);
    }

    // Ruta en disco debajo del titulo
    float path_y = std::floor(rect.position.y + 33.0f);
    if (font_sub.is_valid()) {
        font_sub->draw_text(p_geometry, Vector2(text_x, path_y), record.dir, EditorTheme::TEXT_SECONDARY * mod);
    }

    // Etiquetas en la fila inferior izquierda
    float tag_x = text_x;
    float tag_y = std::floor(rect.position.y + 52.0f);
    if (font_tag.is_valid()) {
        for (const auto& tag : record.tags) {
            Vector2 t_sz = font_tag->get_string_size(tag);
            float pill_w = std::ceil(t_sz.x + 12.0f);
            float pill_h = 17.0f;
            if (tag_x + pill_w > right_limit - 120.0f) break;

            Rect2 pill_r(tag_x, tag_y, pill_w, pill_h);
            p_geometry->draw_rect(pill_r, EditorTheme::SURFACE * mod, true);
            p_geometry->draw_rect(pill_r, EditorTheme::BORDER_MUTED * mod, false, 1.0f);
            font_tag->draw_text(
                p_geometry,
                Vector2(std::floor(tag_x + 6.0f), std::floor(tag_y + (pill_h - t_sz.y) * 0.5f)),
                tag,
                EditorTheme::ACCENT_LIGHT * mod
            );
            tag_x += pill_w + 6.0f;
        }
    }

    // Fecha de ultima modificacion alineada a la derecha en la fila inferior
    if (font_sub.is_valid() && !formatted_date.empty()) {
        Vector2 date_sz = font_sub->get_string_size(formatted_date);
        float date_x = std::floor(rect.position.x + rect.size.x - date_sz.x - 14.0f);
        font_sub->draw_text(p_geometry, Vector2(date_x, tag_y + 1.0f), formatted_date, EditorTheme::TEXT_SECONDARY * mod);
    }
}

/*registro de clase*/

void ProjectItem::_bind_methods() {
    ClassDB::add_signal<ProjectItem>("selected");
    ClassDB::add_signal<ProjectItem>("activated");
    ClassDB::add_signal<ProjectItem>("favorite_toggled");
}