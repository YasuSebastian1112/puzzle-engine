// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/docks/history_dock.h"
#include "editor/editor_theme.h"
#include "core/class_db.h"
#include "classes/interface/box_container.h"
#include "classes/interface/button.h"
#include "classes/resources/font_resource.h"
#include "globals/input/input.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cmath>

/*visor interactivo del historial de acciones*/

class HistoryListView : public Interface {
    CLASS_TYPE(HistoryListView, Interface);

public:
    EditorUndoRedo* undo_redo = nullptr;
    std::function<void(int)> on_jump_requested_cb;

    HistoryListView(const String& p_name = "HistoryListView") : Interface(p_name) {
        set_focus_mode(FocusMode::Click);
        set_clip_contents(true);
        set_process_input(true);
    }

    virtual bool clips_children() const override { return true; }

    virtual Vector2 get_minimum_size() const override {
        Vector2 custom = get_custom_minimum_size();
        return Vector2(std::max(100.0f, custom.x), std::max(60.0f, custom.y));
    }

    void scroll_to_active() {
        _recompute_scroll_bounds();
        if (!undo_redo) return;

        // fila 0 corresponde a "[Estado inicial]" (indice -1)
        int active_row = undo_redo->get_current_index() + 1;
        float row_top = 4.0f + static_cast<float>(active_row) * ROW_HEIGHT;
        float row_bot = row_top + ROW_HEIGHT;
        float view_h  = std::max(1.0f, get_size().y - 2.0f);

        if (row_top < scroll_y) {
            scroll_y = std::clamp(row_top - 4.0f, 0.0f, max_scroll_y);
        } else if (row_bot > scroll_y + view_h) {
            scroll_y = std::clamp(row_bot - view_h + 4.0f, 0.0f, max_scroll_y);
        }
        queue_redraw();
    }

    virtual void _input(const Variant& p_event) override {
        (void)p_event;
        if (!is_visible_in_tree() || !undo_redo) return;

        const Input::Event& ev = Input::get_current_event();
        Rect2 rect = get_global_rect();
        Vector2 mouse_pos = Input::get_mouse_position();

        if (ev.type == Input::EventType::MouseMotion) {
            int next_hover = rect.has_point(mouse_pos) ? _row_at_y(mouse_pos.y, rect) : -1;
            if (next_hover != hovered_row) {
                hovered_row = next_hover;
                queue_redraw();
            }
            return;
        }

        // clic izquierdo sobre una fila salta directamente a ese punto del historial
        if (ev.type == Input::EventType::MouseButton && ev.mouse_button == MouseButton::Left && ev.pressed) {
            if (!Input::is_input_handled() && rect.has_point(mouse_pos)) {
                int row = _row_at_y(mouse_pos.y, rect);
                if (row >= 0) {
                    grab_focus();
                    int target_index = row - 1; // fila 0 => -1 (estado inicial)
                    if (on_jump_requested_cb) {
                        on_jump_requested_cb(target_index);
                    }
                    Input::set_input_as_handled();
                }
            }
        }
    }

    virtual void _process(float p_delta) override {
        Interface::_process(p_delta);
        if (!is_visible_in_tree()) return;

        _recompute_scroll_bounds();

        Rect2 rect = get_global_rect();
        Vector2 mouse_pos = Input::get_mouse_position();
        if (rect.has_point(mouse_pos)) {
            float wheel = Input::get_mouse_scroll().y;
            if (wheel != 0.0f) {
                float next_y = std::clamp(scroll_y - wheel * ROW_HEIGHT * 3.0f, 0.0f, max_scroll_y);
                if (next_y != scroll_y) {
                    scroll_y = next_y;
                    queue_redraw();
                }
            }
        }
    }

    virtual void _draw(RenderingGeometry* p_geometry) override {
        if (!p_geometry) return;

        Rect2 rect = get_global_rect();
        Color mod  = get_global_modulate();
        if (rect.size.x <= 2.0f || rect.size.y <= 2.0f) return;

        p_geometry->draw_rect(rect, EditorTheme::BG_DARKEST * mod, true);
        p_geometry->draw_rect(rect, EditorTheme::BORDER_SUBTLE * mod, false, 1.0f);

        Rect2 inner(rect.position.x + 1.0f, rect.position.y + 1.0f,
                    std::max(0.0f, rect.size.x - 2.0f), std::max(0.0f, rect.size.y - 2.0f));
        p_geometry->push_clip_rect(inner);

        Ref<FontResource> font = FontResource::get_default_font(12);
        if (font.is_valid()) {
            if (!undo_redo) {
                font->draw_text(
                    p_geometry,
                    Vector2(std::floor(inner.position.x + 8.0f), std::floor(inner.position.y + 8.0f)),
                    "Sin escena activa.",
                    EditorTheme::TEXT_DISABLED * mod
                );
            } else {
                const auto& actions = undo_redo->get_actions();
                int active_idx = undo_redo->get_current_index();
                size_t total_rows = actions.size() + 1; // incluye "[Estado inicial]"

                float line_h = font->get_line_height();
                float pad_top = 4.0f;
                size_t first_row = static_cast<size_t>(std::max(0.0f, std::floor((scroll_y - pad_top) / ROW_HEIGHT)));
                size_t vis_count = static_cast<size_t>(std::ceil(inner.size.y / ROW_HEIGHT)) + 2;
                size_t last_row  = std::min(total_rows, first_row + vis_count);

                for (size_t row = first_row; row < last_row; ++row) {
                    int action_idx = static_cast<int>(row) - 1;
                    bool is_current = (action_idx == active_idx);
                    bool is_future  = (action_idx > active_idx);
                    bool is_hovered = (static_cast<int>(row) == hovered_row);

                    float y = inner.position.y + pad_top + static_cast<float>(row) * ROW_HEIGHT - scroll_y;
                    float text_y = std::floor(y + (ROW_HEIGHT - line_h) * 0.5f);

                    if (is_current) {
                        p_geometry->draw_rect(Rect2(inner.position.x, y, inner.size.x, ROW_HEIGHT),
                                              EditorTheme::ACCENT_DARK * mod, true);
                    } else if (is_hovered) {
                        p_geometry->draw_rect(Rect2(inner.position.x, y, inner.size.x, ROW_HEIGHT),
                                              EditorTheme::SURFACE_HOVER * mod, true);
                    }

                    String label = (row == 0) ? "[Estado inicial]" : actions[row - 1].name;
                    Color text_col = is_current
                        ? EditorTheme::TEXT_MAIN
                        : (is_future ? EditorTheme::TEXT_DISABLED : EditorTheme::TEXT_SECONDARY);

                    font->draw_text(
                        p_geometry,
                        Vector2(std::floor(inner.position.x + 10.0f), text_y),
                        label,
                        text_col * mod
                    );
                }
            }
        }

        // barra de desplazamiento vertical minimalista
        if (max_scroll_y > 0.5f && inner.size.y > 24.0f) {
            size_t total_rows = undo_redo ? (undo_redo->get_actions().size() + 1) : 0;
            float total_h = static_cast<float>(total_rows) * ROW_HEIGHT + 8.0f;
            float thumb_h = std::max(20.0f, inner.size.y * (inner.size.y / total_h));
            float ratio   = scroll_y / max_scroll_y;
            float thumb_y = inner.position.y + ratio * (inner.size.y - thumb_h);
            Rect2 thumb(inner.position.x + inner.size.x - 6.0f, std::floor(thumb_y), 4.0f, std::floor(thumb_h));
            p_geometry->draw_rect(thumb, EditorTheme::BORDER_MUTED * mod, true);
        }

        p_geometry->pop_clip_rect();
    }

private:
    static constexpr float ROW_HEIGHT = 22.0f;

    float scroll_y = 0.0f;
    float max_scroll_y = 0.0f;
    int hovered_row = -1;

    int _row_at_y(float p_mouse_y, const Rect2& p_rect) const {
        if (!undo_redo) return -1;
        float rel_y = (p_mouse_y - (p_rect.position.y + 1.0f)) + scroll_y - 4.0f;
        if (rel_y < 0.0f) return -1;
        int row = static_cast<int>(std::floor(rel_y / ROW_HEIGHT));
        int total_rows = static_cast<int>(undo_redo->get_actions().size()) + 1;
        return (row >= 0 && row < total_rows) ? row : -1;
    }

    void _recompute_scroll_bounds() {
        size_t total_rows = undo_redo ? (undo_redo->get_actions().size() + 1) : 0;
        float view_h  = std::max(1.0f, get_size().y - 2.0f);
        float total_h = static_cast<float>(total_rows) * ROW_HEIGHT + 8.0f;
        max_scroll_y  = std::max(0.0f, total_h - view_h);
        scroll_y      = std::clamp(scroll_y, 0.0f, max_scroll_y);
    }
};

void HistoryListView::_bind_methods() {}

/*ciclo de vida del dock*/

HistoryDock::HistoryDock(const String& p_title)
    : EditorDock(p_title, "") {
    set_clip_contents(true);
    clear_placeholder();
    _build_ui();
    _update_buttons_state();
}

void HistoryDock::_build_ui() {
    if (!content_vbox) return;
    content_vbox->set_separation(4.0f);

    toolbar_clip = new Interface("HistoryToolbarClip");
    toolbar_clip->set_clip_contents(true);
    toolbar_clip->set_h_size_flags(Interface::SizeFlags::ExpandFill);
    toolbar_clip->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    content_vbox->add_child(toolbar_clip);

    toolbar_hbox = new HBoxContainer("HistoryToolbar");
    toolbar_hbox->set_separation(4.0f);
    toolbar_clip->add_child(toolbar_hbox);

    auto make_btn = [this](const String& p_id, const String& p_text, float p_w) {
        Button* b = new Button(p_id);
        b->set_font(FontResource::get_default_font(12));
        b->set_text(p_text);
        b->set_custom_minimum_size(Vector2(p_w, 26.0f));
        _apply_toolbar_btn(b);
        toolbar_hbox->add_child(b);
        return b;
    };

    btn_undo  = make_btn("HistBtnUndo",  "Deshacer", 72.0f);
    btn_redo  = make_btn("HistBtnRedo",  "Rehacer",  68.0f);
    btn_clear = make_btn("HistBtnClear", "Limpiar",  64.0f);

    list_view = new HistoryListView("HistoryListView");
    list_view->set_h_size_flags(Interface::SizeFlags::ExpandFill);
    list_view->set_v_size_flags(Interface::SizeFlags::ExpandFill);
    content_vbox->add_child(list_view);

    /*eventos*/

    btn_undo->set_on_pressed([this]() {
        if (undo_redo) undo_redo->undo();
    });

    btn_redo->set_on_pressed([this]() {
        if (undo_redo) undo_redo->redo();
    });

    btn_clear->set_on_pressed([this]() {
        if (undo_redo) undo_redo->clear();
    });

    list_view->on_jump_requested_cb = [this](int p_target_index) {
        if (undo_redo) undo_redo->jump_to(p_target_index);
    };
}

/*vinculacion y refresco*/

void HistoryDock::set_undo_redo(EditorUndoRedo* p_undo_redo) {
    undo_redo = p_undo_redo;
    if (list_view) {
        list_view->undo_redo = undo_redo;
    }
    if (undo_redo) {
        undo_redo->set_on_history_changed([this]() { refresh(); });
    }
    refresh();
}

void HistoryDock::refresh() {
    _update_buttons_state();
    if (list_view) {
        list_view->scroll_to_active();
    }
}

void HistoryDock::_update_buttons_state() {
    if (btn_undo)  btn_undo->set_disabled(!undo_redo || !undo_redo->can_undo());
    if (btn_redo)  btn_redo->set_disabled(!undo_redo || !undo_redo->can_redo());
    if (btn_clear) btn_clear->set_disabled(!undo_redo || undo_redo->get_actions().empty());
}

/*layout y procesamiento*/

void HistoryDock::_update_responsive_layout() {
    if (!toolbar_clip || !toolbar_hbox) return;

    Vector2 sz = get_size();
    if (sz.x <= 1.0f || sz.y <= 1.0f || sz == last_layout_size) return;
    last_layout_size = sz;

    constexpr float PAD_X = 16.0f;
    constexpr float BAR_H = 26.0f;
    float inner_w = std::floor(std::max(120.0f, sz.x - PAD_X));

    toolbar_hbox->set_size(Vector2(inner_w, BAR_H));
    toolbar_hbox->queue_sort();

    content_vbox->queue_sort();
    queue_redraw();
}

void HistoryDock::_process(float p_delta) {
    EditorDock::_process(p_delta);
    _update_responsive_layout();
}

void HistoryDock::_apply_toolbar_btn(Button* p_btn) {
    if (!p_btn) return;
    p_btn->set_style_normal(EditorTheme::button_normal());
    p_btn->set_style_hover(EditorTheme::button_hover());
    p_btn->set_style_pressed(EditorTheme::button_pressed());
    p_btn->set_style_disabled(EditorTheme::button_disabled());
    p_btn->set_style_focus(EditorTheme::button_focus());
}

/*registro de clase*/

void HistoryDock::_bind_methods() {}