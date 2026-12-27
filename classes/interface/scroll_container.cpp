// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/scroll_container.h"
#include "globals/input/input.h"
#include "core/class_db.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <string_view>

/*ciclo de vida*/

ScrollContainer::ScrollContainer(const String& p_name) : Container(p_name) {
    set_size(Vector2(240.0f, 240.0f));
}

Vector2 ScrollContainer::get_minimum_size() const {
    // evita que el contenedor crezca al tamano minimo de su contenido desplazable
    Vector2 min_sz = get_custom_minimum_size();
    return Vector2(std::max(min_sz.x, 24.0f), std::max(min_sz.y, 24.0f));
}

/*propiedades*/

void ScrollContainer::set_scroll_horizontal(float p_val) {
    float clamped = std::clamp(p_val, 0.0f, max_scroll_x);
    if (scroll_horizontal != clamped) {
        scroll_horizontal = clamped;
        for (size_t i = 0; i < get_child_count(); ++i) {
            Interface* child_ui = Object::cast_to<Interface>(get_child(i));
            if (child_ui && child_ui->is_visible() && !child_ui->is_top_level()) {
                child_ui->set_position(Vector2(-scroll_horizontal, -scroll_vertical));
                break;
            }
        }
        queue_redraw();
    }
}

void ScrollContainer::set_scroll_vertical(float p_val) {
    float clamped = std::clamp(p_val, 0.0f, max_scroll_y);
    if (scroll_vertical != clamped) {
        scroll_vertical = clamped;
        for (size_t i = 0; i < get_child_count(); ++i) {
            Interface* child_ui = Object::cast_to<Interface>(get_child(i));
            if (child_ui && child_ui->is_visible() && !child_ui->is_top_level()) {
                child_ui->set_position(Vector2(-scroll_horizontal, -scroll_vertical));
                break;
            }
        }
        queue_redraw();
    }
}

void ScrollContainer::set_horizontal_scroll_mode(ScrollMode p_mode) {
    if (horizontal_scroll_mode != p_mode) {
        horizontal_scroll_mode = p_mode;
        queue_sort();
    }
}

void ScrollContainer::set_vertical_scroll_mode(ScrollMode p_mode) {
    if (vertical_scroll_mode != p_mode) {
        vertical_scroll_mode = p_mode;
        queue_sort();
    }
}

void ScrollContainer::set_scroll_speed(float p_speed) {
    scroll_speed = std::max(1.0f, p_speed);
}

/*deteccion de hijos que consumen rueda del mouse*/

bool ScrollContainer::_has_scroll_consumer_under_mouse(const Node* p_node, const Vector2& p_mouse_pos) const {
    if (!p_node) return false;

    for (size_t i = 0; i < p_node->get_child_count(); ++i) {
        const Node* child = p_node->get_child(i);
        if (!child) continue;

        if (const Interface* ui = Object::cast_to<Interface>(child)) {
            if (!ui->is_visible()) continue;
            if (ui->has_point(p_mouse_pos)) {
                const char* cls = child->get_class_name();
                if (cls) {
                    std::string_view cname(cls);
                    if (cname == "SpinBox" || cname == "TextEdit" || cname == "Tree" || cname == "ScrollContainer") {
                        return true;
                    }
                }
            }
        }

        if (_has_scroll_consumer_under_mouse(child, p_mouse_pos)) {
            return true;
        }
    }
    return false;
}

/*layout y desplazamiento*/

void ScrollContainer::_sort_children() {
    Rect2 rect = get_global_rect();
    content_size = Vector2::ZERO;

    // selecciona el primer hijo visible no flotante como lienzo desplazable
    Interface* content = nullptr;
    for (size_t i = 0; i < get_child_count(); ++i) {
        Interface* child_ui = Object::cast_to<Interface>(get_child(i));
        if (child_ui && child_ui->is_visible() && !child_ui->is_top_level()) {
            content = child_ui;
            break;
        }
    }

    if (!content) {
        max_scroll_x = 0.0f;
        max_scroll_y = 0.0f;
        scroll_horizontal = 0.0f;
        scroll_vertical = 0.0f;
        return;
    }

    Vector2 min_sz = content->get_minimum_size();
    float target_h = (vertical_scroll_mode == ScrollMode::Disabled) ? rect.size.y : std::max(rect.size.y, min_sz.y);

    bool show_v = (vertical_scroll_mode == ScrollMode::ShowAlways) ||
                  (vertical_scroll_mode == ScrollMode::Auto && target_h > rect.size.y);
    float avail_w = show_v ? std::max(0.0f, rect.size.x - scrollbar_width - 2.0f) : rect.size.x;
    float target_w = (horizontal_scroll_mode == ScrollMode::Disabled) ? avail_w : std::max(avail_w, min_sz.x);

    content_size = Vector2(target_w, target_h);
    max_scroll_x = std::max(0.0f, content_size.x - avail_w);
    max_scroll_y = std::max(0.0f, content_size.y - rect.size.y);

    scroll_horizontal = std::clamp(scroll_horizontal, 0.0f, max_scroll_x);
    scroll_vertical   = std::clamp(scroll_vertical,   0.0f, max_scroll_y);

    content->set_rotation_locked(true);
    content->set_size(content_size);
    content->set_position(Vector2(-scroll_horizontal, -scroll_vertical));
}

void ScrollContainer::_process(float p_delta) {
    Container::_process(p_delta);

    if (!is_visible_in_tree()) return;

    // salida rapida si no hubo evento de rueda en este frame
    Vector2 scroll = Input::get_mouse_scroll();
    if (scroll.x == 0.0f && scroll.y == 0.0f) return;

    Vector2 mouse_pos = Input::get_mouse_position();
    if (get_global_rect().has_point(mouse_pos) && !_has_scroll_consumer_under_mouse(this, mouse_pos)) {
        if (scroll.y != 0.0f) {
            bool shift_held = Input::is_key_pressed(Key::ShiftLeft) || Input::is_key_pressed(Key::ShiftRight);
            if (shift_held && horizontal_scroll_mode != ScrollMode::Disabled) {
                set_scroll_horizontal(scroll_horizontal - scroll.y * scroll_speed);
            } else if (vertical_scroll_mode != ScrollMode::Disabled) {
                set_scroll_vertical(scroll_vertical - scroll.y * scroll_speed);
            }
        }
        if (scroll.x != 0.0f && horizontal_scroll_mode != ScrollMode::Disabled) {
            set_scroll_horizontal(scroll_horizontal - scroll.x * scroll_speed);
        }
    }
}

/*render y barras*/

void ScrollContainer::_draw_scrollbars(RenderingGeometry* p_geometry, const Rect2& p_rect, const Color& p_mod) const {
    Color track_col(0.08f, 0.09f, 0.12f, 0.65f);
    Color thumb_col(0.42f, 0.46f, 0.56f, 0.85f);

    bool show_v = (vertical_scroll_mode == ScrollMode::ShowAlways) ||
                  (vertical_scroll_mode == ScrollMode::Auto && max_scroll_y > 0.0f);
    bool show_h = (horizontal_scroll_mode == ScrollMode::ShowAlways) ||
                  (horizontal_scroll_mode == ScrollMode::Auto && max_scroll_x > 0.0f);

    if (show_v && content_size.y > 0.0f) {
        float track_h = show_h ? (p_rect.size.y - scrollbar_width) : p_rect.size.y;
        Rect2 track_r(p_rect.position.x + p_rect.size.x - scrollbar_width, p_rect.position.y, scrollbar_width, track_h);
        p_geometry->draw_rect(track_r, track_col * p_mod, true);

        float ratio = std::clamp(p_rect.size.y / content_size.y, 0.1f, 1.0f);
        float thumb_h = std::max(20.0f, track_h * ratio);
        float t = (max_scroll_y > 0.0f) ? (scroll_vertical / max_scroll_y) : 0.0f;
        float thumb_y = track_r.position.y + (track_h - thumb_h) * t;
        p_geometry->draw_rect(Rect2(track_r.position.x + 1.0f, thumb_y, scrollbar_width - 2.0f, thumb_h), thumb_col * p_mod, true);
    }

    if (show_h && content_size.x > 0.0f) {
        float track_w = show_v ? (p_rect.size.x - scrollbar_width) : p_rect.size.x;
        Rect2 track_r(p_rect.position.x, p_rect.position.y + p_rect.size.y - scrollbar_width, track_w, scrollbar_width);
        p_geometry->draw_rect(track_r, track_col * p_mod, true);

        float ratio = std::clamp(p_rect.size.x / content_size.x, 0.1f, 1.0f);
        float thumb_w = std::max(20.0f, track_w * ratio);
        float t = (max_scroll_x > 0.0f) ? (scroll_horizontal / max_scroll_x) : 0.0f;
        float thumb_x = track_r.position.x + (track_w - thumb_w) * t;
        p_geometry->draw_rect(Rect2(thumb_x, track_r.position.y + 1.0f, thumb_w, scrollbar_width - 2.0f), thumb_col * p_mod, true);
    }
}

void ScrollContainer::_propagate_draw_internal(
    RenderingGeometry* p_geometry,
    std::vector<Interface*>& r_overlays,
    bool p_bypass_top_level
) {
    if (!is_visible() || !p_geometry) return;

    // difiere el dibujo si el contenedor opera como nodo top_level
    if (is_top_level() && !p_bypass_top_level) {
        r_overlays.push_back(this);
        return;
    }

    Rect2 rect = get_global_rect();
    Color mod = get_global_modulate();

    _draw(p_geometry);
    emit_signal("draw");

    if (has_overlay()) {
        r_overlays.push_back(this);
    }

    // activa el recorte por hardware antes de dibujar la subjerarquia desplazada
    p_geometry->push_clip_rect(rect);

    const float view_top = rect.position.y;
    const float view_bot = rect.position.y + rect.size.y;

    for (size_t i = 0; i < get_child_count(); ++i) {
        Interface* content = Object::cast_to<Interface>(get_child(i));
        if (!content || !content->is_visible()) continue;

        // culling en cpu para filas fuera del viewport cuando el contenido es un contenedor simple
        if (Object::cast_to<Container>(content) && !content->clips_children()) {
            for (size_t j = 0; j < content->get_child_count(); ++j) {
                Interface* row = Object::cast_to<Interface>(content->get_child(j));
                if (!row || !row->is_visible()) continue;

                Rect2 row_r = row->get_global_rect();
                if (row_r.position.y + row_r.size.y >= view_top && row_r.position.y <= view_bot) {
                    _propagate_child_draw(row, p_geometry, r_overlays, false);
                }
            }
        } else {
            _propagate_child_draw(content, p_geometry, r_overlays, false);
        }
    }

    p_geometry->pop_clip_rect();
    _draw_scrollbars(p_geometry, rect, mod);
}

/*registro de clase*/

void ScrollContainer::_bind_methods() {
    ClassDB::add_property_group<ScrollContainer>("ScrollContainer");
    ClassDB::add_property("scroll_horizontal",      &ScrollContainer::set_scroll_horizontal,      &ScrollContainer::get_scroll_horizontal);
    ClassDB::add_property("scroll_vertical",        &ScrollContainer::set_scroll_vertical,        &ScrollContainer::get_scroll_vertical);
    ClassDB::add_property("horizontal_scroll_mode", &ScrollContainer::set_horizontal_scroll_mode, &ScrollContainer::get_horizontal_scroll_mode, PropertyHint::Enum, "ScrollMode");
    ClassDB::add_property("vertical_scroll_mode",   &ScrollContainer::set_vertical_scroll_mode,   &ScrollContainer::get_vertical_scroll_mode,   PropertyHint::Enum, "ScrollMode");
    ClassDB::add_property("scroll_speed",           &ScrollContainer::set_scroll_speed,           &ScrollContainer::get_scroll_speed);

    ClassDB::bind_enum_constant<ScrollContainer>("ScrollMode", "Disabled",   ScrollMode::Disabled);
    ClassDB::bind_enum_constant<ScrollContainer>("ScrollMode", "Auto",       ScrollMode::Auto);
    ClassDB::bind_enum_constant<ScrollContainer>("ScrollMode", "ShowAlways", ScrollMode::ShowAlways);
    ClassDB::bind_enum_constant<ScrollContainer>("ScrollMode", "ShowNever",  ScrollMode::ShowNever);
}