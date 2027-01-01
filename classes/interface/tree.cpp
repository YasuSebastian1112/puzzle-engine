// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/tree.h"
#include "classes/resources/atlas_texture.h"
#include "globals/input/input.h"
#include "core/class_db.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cmath>

static constexpr float TREE_BTN_SIZE = 18.0f;
static constexpr float TREE_BTN_GAP  = 3.0f;

/*treeitem*/

TreeItem::~TreeItem() {
    for (TreeItem* child : children) {
        delete child;
    }
    children.clear();
}

void TreeItem::add_button(int p_id, const Ref<Texture>& p_icon, const String& p_label, const Color& p_modulate) {
    buttons.push_back({ p_id, p_icon, p_label, p_modulate });
}

bool TreeItem::is_ancestor_of(const TreeItem* p_other) const {
    const TreeItem* curr = p_other;
    while (curr) {
        if (curr == this) return true;
        curr = curr->parent;
    }
    return false;
}

/*ciclo de vida*/

Tree::Tree(const String& p_name) : Interface(p_name) {
    set_size(Vector2(260.0f, 360.0f));
    set_focus_mode(FocusMode::All);
}

Tree::~Tree() {
    clear();
}

/*gestion de elementos y seleccion*/

TreeItem* Tree::create_item(TreeItem* p_parent) {
    TreeItem* item = new TreeItem();

    if (!p_parent) {
        if (root_item) {
            clear();
        }
        root_item = item;
    } else {
        item->parent = p_parent;
        p_parent->children.push_back(item);
    }

    queue_redraw();
    return item;
}

void Tree::remove_item(TreeItem* p_item) {
    if (!p_item) return;

    if (p_item == root_item) {
        clear();
        return;
    }

    // limpia referencias activas si apuntan al elemento o a alguno de sus descendientes
    selected_items.erase(
        std::remove_if(selected_items.begin(), selected_items.end(),
            [p_item](const TreeItem* s) { return s && p_item->is_ancestor_of(s); }),
        selected_items.end()
    );
    if (selected_item && p_item->is_ancestor_of(selected_item)) {
        selected_item = selected_items.empty() ? nullptr : selected_items.back();
    }
    if (selection_anchor && p_item->is_ancestor_of(selection_anchor)) selection_anchor = nullptr;
    if (hovered_item     && p_item->is_ancestor_of(hovered_item))     hovered_item     = nullptr;
    if (editing_item     && p_item->is_ancestor_of(editing_item))     cancel_rename();
    if (drag_item        && p_item->is_ancestor_of(drag_item))        { drag_item = nullptr; _set_flag(FLAG_DRAGGING, false); }
    if (drop_target      && p_item->is_ancestor_of(drop_target))      drop_target      = nullptr;
    if (last_click_item  && p_item->is_ancestor_of(last_click_item))  last_click_item  = nullptr;

    if (p_item->parent) {
        auto& siblings = p_item->parent->children;
        siblings.erase(std::remove(siblings.begin(), siblings.end(), p_item), siblings.end());
    }

    delete p_item;
    queue_redraw();
}

bool Tree::move_item(TreeItem* p_item, TreeItem* p_target, DropMode p_mode) {
    if (!p_item || !p_target || p_item == p_target || p_item == root_item) return false;
    if (p_item->is_ancestor_of(p_target)) return false;

    TreeItem* new_parent = (p_mode == DropMode::Into) ? p_target : p_target->parent;
    if (!new_parent) return false;

    // desvincula del padre actual
    if (p_item->parent) {
        auto& old_list = p_item->parent->children;
        old_list.erase(std::remove(old_list.begin(), old_list.end(), p_item), old_list.end());
    }

    p_item->parent = new_parent;
    auto& dst_list = new_parent->children;

    if (p_mode == DropMode::Into) {
        dst_list.push_back(p_item);
        new_parent->set_collapsed(false);
    } else {
        auto it = std::find(dst_list.begin(), dst_list.end(), p_target);
        if (it == dst_list.end()) {
            dst_list.push_back(p_item);
        } else {
            if (p_mode == DropMode::Below) ++it;
            dst_list.insert(it, p_item);
        }
    }

    queue_redraw();
    emit_signal("item_moved");
    if (on_item_moved_cb) on_item_moved_cb(p_item, p_target, p_mode);
    return true;
}

void Tree::clear() {
    delete root_item;
    root_item        = nullptr;
    selected_item    = nullptr;
    selection_anchor = nullptr;
    hovered_item     = nullptr;
    editing_item     = nullptr;
    drag_item        = nullptr;
    drop_target      = nullptr;
    last_click_item  = nullptr;
    selected_items.clear();
    visible_rows.clear();
    edit_buffer.clear();
    scroll_y = 0.0f;
    max_scroll_y = 0.0f;
    _set_flag(FLAG_DRAGGING, false);
    queue_redraw();
}

void Tree::_notify_selection_changed() {
    queue_redraw();
    emit_signal("item_selected");
    if (on_item_selected_cb) on_item_selected_cb(selected_item);
    if (is_multi_select_allowed()) {
        emit_signal("multi_selected");
        if (on_multi_selected_cb) on_multi_selected_cb(selected_items);
    }
}

bool Tree::is_item_selected(const TreeItem* p_item) const {
    if (!p_item) return false;
    return std::find(selected_items.begin(), selected_items.end(), p_item) != selected_items.end();
}

void Tree::select_item(TreeItem* p_item, bool p_additive) {
    if (p_item && !p_item->is_selectable()) return;

    if (!p_item) {
        clear_selection();
        return;
    }

    if (p_additive && is_multi_select_allowed()) {
        if (!is_item_selected(p_item)) {
            selected_items.push_back(p_item);
        }
        selected_item = p_item;
        _notify_selection_changed();
        return;
    }

    bool changed = (selected_item != p_item || selected_items.size() != 1 || selected_items[0] != p_item);
    selected_items.clear();
    selected_items.push_back(p_item);
    selected_item = p_item;
    selection_anchor = p_item;

    if (changed) {
        _notify_selection_changed();
    }
}

void Tree::deselect_item(TreeItem* p_item) {
    if (!p_item) return;
    auto it = std::find(selected_items.begin(), selected_items.end(), p_item);
    if (it == selected_items.end()) return;

    selected_items.erase(it);
    if (selected_item == p_item) {
        selected_item = selected_items.empty() ? nullptr : selected_items.back();
    }
    _notify_selection_changed();
}

void Tree::select_range(TreeItem* p_from, TreeItem* p_to) {
    if (!is_multi_select_allowed() || !p_from || !p_to) {
        select_item(p_to, false);
        return;
    }

    _rebuild_visible_rows();
    int idx_a = -1, idx_b = -1;
    for (int i = 0; i < static_cast<int>(visible_rows.size()); ++i) {
        if (visible_rows[static_cast<size_t>(i)].item == p_from) idx_a = i;
        if (visible_rows[static_cast<size_t>(i)].item == p_to)   idx_b = i;
    }

    if (idx_a < 0 || idx_b < 0) {
        select_item(p_to, false);
        return;
    }

    if (idx_a > idx_b) std::swap(idx_a, idx_b);

    selected_items.clear();
    for (int i = idx_a; i <= idx_b; ++i) {
        TreeItem* item = visible_rows[static_cast<size_t>(i)].item;
        if (item && item->is_selectable()) {
            selected_items.push_back(item);
        }
    }
    selected_item = p_to;
    _notify_selection_changed();
}

void Tree::clear_selection() {
    if (selected_items.empty() && selected_item == nullptr) return;
    selected_items.clear();
    selected_item = nullptr;
    selection_anchor = nullptr;
    _notify_selection_changed();
}

/*renombrado inline*/

void Tree::begin_rename(TreeItem* p_item) {
    if (!p_item || !is_rename_allowed() || !p_item->is_editable()) return;
    editing_item = p_item;
    edit_buffer = p_item->get_text();
    caret_column = edit_buffer.size();
    caret_blink_timer = 0.0f;
    rename_just_started = true;
    _set_flag(FLAG_CARET_VISIBLE, true);
    _set_flag(FLAG_ALL_SELECTED, !edit_buffer.empty());
    Input::clear_text_input();
    queue_redraw();
}

void Tree::commit_rename() {
    if (!editing_item) return;

    TreeItem* item = editing_item;
    editing_item = nullptr;
    _set_flag(FLAG_ALL_SELECTED, false);

    if (!edit_buffer.empty() && edit_buffer != item->get_text()) {
        item->set_text(edit_buffer);
        emit_signal("item_renamed");
        if (on_item_renamed_cb) on_item_renamed_cb(item, item->get_text());
    }

    edit_buffer.clear();
    queue_redraw();
}

void Tree::cancel_rename() {
    if (!editing_item) return;
    editing_item = nullptr;
    edit_buffer.clear();
    _set_flag(FLAG_ALL_SELECTED, false);
    queue_redraw();
}

/*propiedades*/

void Tree::set_hide_root(bool p_hide) {
    if (is_root_hidden() != p_hide) {
        _set_flag(FLAG_HIDE_ROOT, p_hide);
        queue_redraw();
    }
}

void Tree::set_allow_rearrange(bool p_allow) {
    if (is_rearrange_allowed() != p_allow) {
        _set_flag(FLAG_ALLOW_REARRANGE, p_allow);
        if (!p_allow) {
            drag_item = nullptr;
            drop_target = nullptr;
            _set_flag(FLAG_DRAGGING, false);
        }
    }
}

void Tree::set_allow_rename(bool p_allow) {
    if (is_rename_allowed() != p_allow) {
        _set_flag(FLAG_ALLOW_RENAME, p_allow);
        if (!p_allow) cancel_rename();
    }
}

void Tree::set_allow_delete(bool p_allow) {
    _set_flag(FLAG_ALLOW_DELETE, p_allow);
}

void Tree::set_allow_multi_select(bool p_allow) {
    if (is_multi_select_allowed() == p_allow) return;
    _set_flag(FLAG_MULTI_SELECT, p_allow);

    // al deshabilitar multiseleccion conserva unicamente el elemento activo
    if (!p_allow && selected_items.size() > 1) {
        TreeItem* keep = selected_item;
        selected_items.clear();
        if (keep) selected_items.push_back(keep);
        _notify_selection_changed();
    }
}

void Tree::set_icon_alignment(IconAlignment p_align) {
    if (icon_alignment != p_align) {
        icon_alignment = p_align;
        queue_redraw();
    }
}

void Tree::set_icon_size(float p_size) {
    float clamped = std::max(10.0f, p_size);
    if (icon_size != clamped) {
        icon_size = clamped;
        queue_redraw();
    }
}

void Tree::set_row_height(float p_height) {
    float clamped = std::max(16.0f, p_height);
    if (row_height != clamped) {
        row_height = clamped;
        queue_redraw();
    }
}

void Tree::set_indent_size(float p_indent) {
    float clamped = std::max(8.0f, p_indent);
    if (indent_size != clamped) {
        indent_size = clamped;
        queue_redraw();
    }
}

/*atajos sobre theme overrides*/

void Tree::set_font(const Ref<FontResource>& p_font) {
    if (p_font.is_valid()) add_theme_font_override("font", p_font);
    else                   remove_theme_font_override("font");
}

Ref<FontResource> Tree::get_font() const {
    return get_theme_font("font");
}

/*utilidades internas*/

void Tree::_rebuild_visible_rows() const {
    visible_rows.clear();
    if (root_item) {
        _collect_visible_rows(root_item, 0);
    }
}

void Tree::_collect_visible_rows(TreeItem* p_item, int p_depth) const {
    if (!p_item) return;

    bool skip_self = (p_item == root_item && is_root_hidden());
    if (!skip_self) {
        visible_rows.push_back({ p_item, p_depth });
    }

    if (!p_item->is_collapsed() || skip_self) {
        int next_depth = skip_self ? p_depth : (p_depth + 1);
        for (TreeItem* child : p_item->children) {
            _collect_visible_rows(child, next_depth);
        }
    }
}

float Tree::_get_buttons_total_width(const TreeItem* p_item) const {
    if (!p_item || p_item->buttons.empty()) return 0.0f;
    return static_cast<float>(p_item->buttons.size()) * (TREE_BTN_SIZE + TREE_BTN_GAP) + 4.0f;
}

int Tree::_hit_test_row_button(const TreeItem* p_item, const Rect2& p_row_rect, const Vector2& p_mouse_pos) const {
    if (!p_item || p_item->buttons.empty()) return -1;

    float bx = p_row_rect.position.x + p_row_rect.size.x - 4.0f;
    float by = p_row_rect.position.y + (p_row_rect.size.y - TREE_BTN_SIZE) * 0.5f;

    // recorre botones de derecha a izquierda para coincidir con el orden de dibujado
    for (int i = static_cast<int>(p_item->buttons.size()) - 1; i >= 0; --i) {
        bx -= TREE_BTN_SIZE;
        if (Rect2(bx, by, TREE_BTN_SIZE, TREE_BTN_SIZE).has_point(p_mouse_pos)) {
            return p_item->buttons[static_cast<size_t>(i)].id;
        }
        bx -= TREE_BTN_GAP;
    }
    return -1;
}

void Tree::_draw_icon_quad(RenderingGeometry* p_geom, const Ref<Texture>& p_tex, const Rect2& p_rect, const Color& p_tint) {
    if (!p_geom || !p_tex.is_valid() || !p_tex->is_valid()) return;

    float u0 = 0.0f, v0 = 0.0f, u1 = 1.0f, v1 = 1.0f;
    if (const AtlasTexture* atlas = Object::cast_to<AtlasTexture>(p_tex.ptr())) {
        Rect2 uv = atlas->get_uv_rect();
        u0 = uv.position.x;
        v0 = uv.position.y;
        u1 = uv.position.x + uv.size.x;
        v1 = uv.position.y + uv.size.y;
    }

    p_geom->push_quad(
        Vector2(p_rect.position.x, p_rect.position.y),
        Vector2(p_rect.position.x + p_rect.size.x, p_rect.position.y),
        Vector2(p_rect.position.x + p_rect.size.x, p_rect.position.y + p_rect.size.y),
        Vector2(p_rect.position.x, p_rect.position.y + p_rect.size.y),
        Vector2(u0, v0), Vector2(u1, v0), Vector2(u1, v1), Vector2(u0, v1),
        p_tint,
        p_tex->get_rid()
    );
}

bool Tree::_consumes_focus_navigation(Side p_side) const {
    if (editing_item) return true;
    return p_side == Side::Top || p_side == Side::Bottom;
}

void Tree::_process_rename_input(float p_delta) {
    if (!editing_item) return;

    caret_blink_timer += p_delta;
    if (caret_blink_timer >= 0.5f) {
        caret_blink_timer = 0.0f;
        _set_flag(FLAG_CARET_VISIBLE, !(tree_flags & FLAG_CARET_VISIBLE));
        queue_redraw();
    }

    const std::string& typed = Input::get_text_input();
    if (!typed.empty()) {
        if (tree_flags & FLAG_ALL_SELECTED) {
            edit_buffer.clear();
            caret_column = 0;
            _set_flag(FLAG_ALL_SELECTED, false);
        }
        for (char c : typed) {
            if (c == '\r' || c == '\n') continue;
            edit_buffer.insert(caret_column, 1, c);
            caret_column++;
        }
        Input::clear_text_input();
        caret_blink_timer = 0.0f;
        _set_flag(FLAG_CARET_VISIBLE, true);
        queue_redraw();
    }

    if (Input::is_key_just_pressed(Key::Backspace)) {
        if (tree_flags & FLAG_ALL_SELECTED) {
            edit_buffer.clear();
            caret_column = 0;
            _set_flag(FLAG_ALL_SELECTED, false);
        } else if (caret_column > 0) {
            edit_buffer.erase(caret_column - 1, 1);
            caret_column--;
        }
        queue_redraw();
    } else if (Input::is_key_just_pressed(Key::Delete)) {
        if (tree_flags & FLAG_ALL_SELECTED) {
            edit_buffer.clear();
            caret_column = 0;
            _set_flag(FLAG_ALL_SELECTED, false);
        } else if (caret_column < edit_buffer.size()) {
            edit_buffer.erase(caret_column, 1);
        }
        queue_redraw();
    } else if (Input::is_key_just_pressed(Key::Left)) {
        _set_flag(FLAG_ALL_SELECTED, false);
        if (caret_column > 0) caret_column--;
        queue_redraw();
    } else if (Input::is_key_just_pressed(Key::Right)) {
        _set_flag(FLAG_ALL_SELECTED, false);
        if (caret_column < edit_buffer.size()) caret_column++;
        queue_redraw();
    } else if (Input::is_key_just_pressed(Key::Enter)) {
        commit_rename();
    } else if (Input::is_key_just_pressed(Key::Escape)) {
        cancel_rename();
    }
}

/*procesamiento y render*/

void Tree::_process(float p_delta) {
    Interface::_process(p_delta);

    if (!is_visible_in_tree() || !root_item) {
        if (hovered_item != nullptr || hovered_button_id != -1) {
            hovered_item = nullptr;
            hovered_button_id = -1;
            queue_redraw();
        }
        cancel_rename();
        return;
    }

    if (double_click_timer > 0.0f) {
        double_click_timer = std::max(0.0f, double_click_timer - p_delta);
        if (double_click_timer == 0.0f) last_click_item = nullptr;
    }

    // procesa primero la edicion inline si hay un elemento renombrandose
    if (editing_item) {
        if (rename_just_started) {
            rename_just_started = false;
            return;
        }
        if (Input::is_mouse_button_just_pressed(MouseButton::Left) || Input::is_mouse_button_just_pressed(MouseButton::Right)) {
            commit_rename();
        } else {
            _process_rename_input(p_delta);
            return;
        }
    }

    _rebuild_visible_rows();

    Rect2 rect = get_global_rect();
    float total_h = static_cast<float>(visible_rows.size()) * row_height;
    max_scroll_y = std::max(0.0f, total_h - rect.size.y);
    scroll_y = std::clamp(scroll_y, 0.0f, max_scroll_y);

    TreeItem* prev_hovered = hovered_item;
    int prev_hovered_btn   = hovered_button_id;
    hovered_item      = nullptr;
    hovered_button_id = -1;

    Vector2 mouse_pos = Input::get_mouse_position();
    int hovered_row_idx = -1;
    bool mouse_in_rect = rect.has_point(mouse_pos);

    if (mouse_in_rect) {
        float wheel = Input::get_mouse_scroll().y;
        if (wheel != 0.0f) {
            scroll_y = std::clamp(scroll_y - wheel * row_height * 2.0f, 0.0f, max_scroll_y);
            queue_redraw();
        }

        int row_idx = static_cast<int>((mouse_pos.y - rect.position.y + scroll_y) / row_height);
        if (row_idx >= 0 && row_idx < static_cast<int>(visible_rows.size())) {
            hovered_row_idx = row_idx;
            const VisibleRow& row = visible_rows[static_cast<size_t>(row_idx)];
            float row_y = rect.position.y + static_cast<float>(row_idx) * row_height - scroll_y;
            Rect2 row_r(rect.position.x + 1.0f, row_y, rect.size.x - 2.0f, row_height);

            hovered_item = row.item;
            hovered_button_id = _hit_test_row_button(row.item, row_r, mouse_pos);
        }
    }

    // solicita redibujado unicamente cuando cambia la fila o boton bajo el cursor
    if (hovered_item != prev_hovered || hovered_button_id != prev_hovered_btn) {
        queue_redraw();
    }

    // clic derecho para menus contextuales (selecciona la fila si no estaba en la seleccion)
    if (mouse_in_rect && Input::is_mouse_button_just_pressed(MouseButton::Right)) {
        grab_focus();
        TreeItem* rmb_item = (hovered_row_idx >= 0) ? visible_rows[static_cast<size_t>(hovered_row_idx)].item : nullptr;
        if (rmb_item && !is_item_selected(rmb_item)) {
            select_item(rmb_item, false);
        }
        emit_signal("item_rmb_selected");
        if (on_item_rmb_selected_cb) on_item_rmb_selected_cb(rmb_item, mouse_pos);
        return;
    }

    if (hovered_row_idx >= 0 && Input::is_mouse_button_just_pressed(MouseButton::Left)) {
        const VisibleRow& row = visible_rows[static_cast<size_t>(hovered_row_idx)];
        grab_focus();

        // prioridad 1: botones de accion de la fila
        if (hovered_button_id >= 0) {
            emit_signal("button_clicked");
            if (on_button_clicked_cb) on_button_clicked_cb(row.item, hovered_button_id);
            return;
        }

        // prioridad 2: flecha de colapsado
        float arrow_x = rect.position.x + 6.0f + static_cast<float>(row.depth) * indent_size;
        if (row.item->has_children() && mouse_pos.x >= arrow_x && mouse_pos.x <= arrow_x + 16.0f) {
            row.item->set_collapsed(!row.item->is_collapsed());
            emit_signal("item_collapsed");
            queue_redraw();
            return;
        }

        // prioridad 3: doble clic para renombrar o activar
        if (!Input::is_ctrl_pressed() && !Input::is_shift_pressed() &&
            last_click_item == row.item && double_click_timer > 0.0f) {
            double_click_timer = 0.0f;
            last_click_item = nullptr;
            if (is_rename_allowed() && row.item->is_editable()) {
                begin_rename(row.item);
            } else {
                emit_signal("item_activated");
                if (on_item_activated_cb) on_item_activated_cb(row.item);
            }
            return;
        }

        last_click_item = row.item;
        double_click_timer = 0.35f;

        // seleccion simple o multiple con Ctrl / Shift cuando esta habilitada
        if (is_multi_select_allowed() && Input::is_shift_pressed() && selection_anchor) {
            select_range(selection_anchor, row.item);
        } else if (is_multi_select_allowed() && Input::is_ctrl_pressed()) {
            if (is_item_selected(row.item)) deselect_item(row.item);
            else                            select_item(row.item, true);
        } else {
            select_item(row.item, false);
        }

        if (is_rearrange_allowed() && row.item != root_item) {
            drag_item = row.item;
            drag_start_pos = mouse_pos;
            _set_flag(FLAG_DRAGGING, false);
        }
    }

    // seguimiento de arrastre y soltado para reordenar o reparentar hijos
    if (drag_item) {
        if (Input::is_mouse_button_pressed(MouseButton::Left)) {
            if (!(tree_flags & FLAG_DRAGGING) && (mouse_pos - drag_start_pos).length_squared() >= 25.0f) {
                _set_flag(FLAG_DRAGGING, true);
            }
            if ((tree_flags & FLAG_DRAGGING) && hovered_item && hovered_item != drag_item && !drag_item->is_ancestor_of(hovered_item)) {
                int row_idx = static_cast<int>((mouse_pos.y - rect.position.y + scroll_y) / row_height);
                float row_y = rect.position.y + static_cast<float>(row_idx) * row_height - scroll_y;
                float rel_y = (mouse_pos.y - row_y) / row_height;

                drop_target = hovered_item;
                if (rel_y < 0.28f && hovered_item != root_item)      drop_mode = DropMode::Above;
                else if (rel_y > 0.72f && hovered_item != root_item) drop_mode = DropMode::Below;
                else                                                 drop_mode = DropMode::Into;
                queue_redraw();
            } else {
                drop_target = nullptr;
            }
        } else {
            if ((tree_flags & FLAG_DRAGGING) && drop_target) {
                move_item(drag_item, drop_target, drop_mode);
            }
            drag_item = nullptr;
            drop_target = nullptr;
            _set_flag(FLAG_DRAGGING, false);
            queue_redraw();
        }
    }

    // atajos de teclado cuando el arbol tiene foco
    if (has_focus() && selected_item) {
        if (Input::is_action_just_pressed("ui_accept")) {
            emit_signal("item_activated");
            if (on_item_activated_cb) on_item_activated_cb(selected_item);
        } else if (is_rename_allowed() && Input::is_key_just_pressed(Key::F2)) {
            begin_rename(selected_item);
        } else if (is_delete_allowed() && Input::is_key_just_pressed(Key::Delete)) {
            emit_signal("item_delete_requested");
            if (on_item_delete_requested_cb) on_item_delete_requested_cb(selected_item);
        }
    }
}

void Tree::_draw(RenderingGeometry* p_geometry) {
    if (!p_geometry) return;

    Rect2 rect = get_global_rect();
    Color mod  = get_global_modulate();

    // dibuja fondo usando stylebox panel del tema o respaldo oscuro
    Ref<StyleBox> panel_sb = get_theme_stylebox("panel");
    if (panel_sb.is_valid()) {
        panel_sb->draw(p_geometry, rect, mod);
    } else {
        p_geometry->draw_rect(rect, Color(0.11f, 0.12f, 0.16f, 1.0f) * mod, true);
        p_geometry->draw_rect(rect, Color(0.22f, 0.25f, 0.32f, 1.0f) * mod, false, 1.0f);
    }

    if (!root_item) return;

    _rebuild_visible_rows();
    Ref<FontResource> active_font = get_theme_font("font");
    Ref<StyleBox> sel_sb = get_theme_stylebox("selected");
    Ref<StyleBox> hov_sb = get_theme_stylebox("hovered");

    Color col_text = has_theme_color_override("font_color")
        ? get_theme_color("font_color") : Color(0.92f, 0.94f, 0.98f, 1.0f);
    Color col_text_sel = has_theme_color_override("font_selected_color")
        ? get_theme_color("font_selected_color") : Color::white();
    Color col_drop = has_theme_color_override("drop_position_color")
        ? get_theme_color("drop_position_color") : Color(0.32f, 0.72f, 1.0f, 1.0f);

    p_geometry->push_clip_rect(rect);

    for (size_t i = 0; i < visible_rows.size(); ++i) {
        float y = rect.position.y + static_cast<float>(i) * row_height - scroll_y;
        if (y + row_height < rect.position.y || y > rect.position.y + rect.size.y) continue;

        const VisibleRow& row = visible_rows[i];
        Rect2 row_rect(rect.position.x + 1.0f, y, rect.size.x - 2.0f, row_height);
        bool row_selected = is_item_selected(row.item);

        if (row_selected) {
            if (sel_sb.is_valid()) sel_sb->draw(p_geometry, row_rect, mod);
            else                   p_geometry->draw_rect(row_rect, Color(0.18f, 0.42f, 0.72f, 1.0f) * mod, true);
        } else if (row.item == hovered_item) {
            if (hov_sb.is_valid()) hov_sb->draw(p_geometry, row_rect, mod);
            else                   p_geometry->draw_rect(row_rect, Color(0.16f, 0.19f, 0.26f, 1.0f) * mod, true);
        }

        // indicador visual de destino durante arrastre y soltado
        if ((tree_flags & FLAG_DRAGGING) && row.item == drop_target) {
            if (drop_mode == DropMode::Above) {
                p_geometry->draw_rect(Rect2(row_rect.position.x, row_rect.position.y, row_rect.size.x, 2.0f), col_drop * mod, true);
            } else if (drop_mode == DropMode::Below) {
                p_geometry->draw_rect(Rect2(row_rect.position.x, row_rect.position.y + row_rect.size.y - 2.0f, row_rect.size.x, 2.0f), col_drop * mod, true);
            } else {
                p_geometry->draw_rect(row_rect, col_drop * mod, false, 1.5f);
            }
        }

        float x = rect.position.x + 6.0f + static_cast<float>(row.depth) * indent_size;
        float buttons_w = _get_buttons_total_width(row.item);
        bool has_icon = row.item->icon.is_valid() && row.item->icon->is_valid();

        // flecha de colapso
        if (active_font.is_valid() && row.item->has_children()) {
            String marker = row.item->is_collapsed() ? ">" : "v";
            float line_h = active_font->get_line_height();
            active_font->draw_text(p_geometry, Vector2(std::floor(x), std::floor(y + (row_height - line_h) * 0.5f)),
                                   marker, Color(0.65f, 0.70f, 0.80f, 1.0f) * mod);
        }

        float content_x = x + 16.0f;
        float icon_y = std::floor(y + (row_height - icon_size) * 0.5f);

        // icono a la izquierda del texto
        if (has_icon && icon_alignment == IconAlignment::Left) {
            _draw_icon_quad(p_geometry, row.item->icon, Rect2(std::floor(content_x), icon_y, icon_size, icon_size),
                            row.item->icon_modulate * mod);
            content_x += icon_size + 5.0f;
        }

        // texto normal o campo de renombrado inline
        if (active_font.is_valid()) {
            float line_h = active_font->get_line_height();
            float text_y = std::floor(y + (row_height - line_h) * 0.5f);

            if (row.item == editing_item) {
                float edit_w = std::max(40.0f, (row_rect.position.x + row_rect.size.x - buttons_w) - content_x - 4.0f);
                Rect2 edit_r(content_x - 2.0f, y + 2.0f, edit_w, row_height - 4.0f);
                p_geometry->draw_rect(edit_r, Color(0.08f, 0.10f, 0.14f, 1.0f) * mod, true);
                p_geometry->draw_rect(edit_r, Color(0.28f, 0.64f, 0.98f, 1.0f) * mod, false, 1.0f);

                if ((tree_flags & FLAG_ALL_SELECTED) && !edit_buffer.empty()) {
                    float sw = std::min(active_font->get_string_size(edit_buffer).x, edit_w - 4.0f);
                    p_geometry->draw_rect(Rect2(content_x, text_y, sw, line_h), Color(0.20f, 0.52f, 0.86f, 0.45f) * mod, true);
                }
                if (!edit_buffer.empty()) {
                    active_font->draw_text(p_geometry, Vector2(std::floor(content_x), text_y), edit_buffer, Color::white() * mod);
                }
                if (tree_flags & FLAG_CARET_VISIBLE) {
                    size_t col = std::min(caret_column, edit_buffer.size());
                    float cx = content_x + active_font->get_string_size(edit_buffer.substr(0, col)).x;
                    p_geometry->draw_rect(Rect2(std::floor(cx), text_y, 1.5f, line_h), Color::white() * mod, true);
                }
            } else {
                Color text_col = row.item->has_color_override()
                    ? row.item->custom_color
                    : (row_selected ? col_text_sel : col_text);
                active_font->draw_text(p_geometry, Vector2(std::floor(content_x), text_y), row.item->text, text_col * mod);
            }
        }

        // icono a la derecha (antes de los botones de accion)
        if (has_icon && icon_alignment == IconAlignment::Right) {
            float rx = row_rect.position.x + row_rect.size.x - buttons_w - icon_size - 6.0f;
            _draw_icon_quad(p_geometry, row.item->icon, Rect2(std::floor(rx), icon_y, icon_size, icon_size),
                            row.item->icon_modulate * mod);
        }

        // botones de accion alineados a la derecha de la fila
        if (!row.item->buttons.empty()) {
            float bx = row_rect.position.x + row_rect.size.x - 4.0f;
            float by = std::floor(y + (row_height - TREE_BTN_SIZE) * 0.5f);

            for (int b = static_cast<int>(row.item->buttons.size()) - 1; b >= 0; --b) {
                const TreeItemButton& btn = row.item->buttons[static_cast<size_t>(b)];
                bx -= TREE_BTN_SIZE;
                Rect2 br(std::floor(bx), by, TREE_BTN_SIZE, TREE_BTN_SIZE);

                bool btn_hov = (row.item == hovered_item && hovered_button_id == btn.id);
                if (btn_hov) {
                    p_geometry->draw_rect(br, Color(0.24f, 0.30f, 0.42f, 1.0f) * mod, true);
                }

                if (btn.icon.is_valid() && btn.icon->is_valid()) {
                    Rect2 ir(br.position.x + 2.0f, br.position.y + 2.0f, TREE_BTN_SIZE - 4.0f, TREE_BTN_SIZE - 4.0f);
                    _draw_icon_quad(p_geometry, btn.icon, ir, btn.modulate * mod);
                } else if (active_font.is_valid() && !btn.label.empty()) {
                    Vector2 ts = active_font->get_string_size(btn.label);
                    active_font->draw_text(
                        p_geometry,
                        Vector2(std::floor(br.position.x + (br.size.x - ts.x) * 0.5f),
                                std::floor(br.position.y + (br.size.y - ts.y) * 0.5f)),
                        btn.label,
                        btn.modulate * mod
                    );
                }
                bx -= TREE_BTN_GAP;
            }
        }
    }

    p_geometry->pop_clip_rect();
}

/*registro de clase*/

void Tree::_bind_methods() {
    ClassDB::add_property_group<Tree>("Tree");
    ClassDB::add_property("hide_root",      &Tree::set_hide_root,      &Tree::is_root_hidden);
    ClassDB::add_property("row_height",     &Tree::set_row_height,     &Tree::get_row_height);
    ClassDB::add_property("indent_size",    &Tree::set_indent_size,    &Tree::get_indent_size);
    ClassDB::add_property("icon_alignment", &Tree::set_icon_alignment, &Tree::get_icon_alignment, PropertyHint::Enum, "IconAlignment");
    ClassDB::add_property("icon_size",      &Tree::set_icon_size,      &Tree::get_icon_size);

    ClassDB::add_property_group<Tree>("Behavior");
    ClassDB::add_property("allow_rearrange",    &Tree::set_allow_rearrange,    &Tree::is_rearrange_allowed);
    ClassDB::add_property("allow_rename",       &Tree::set_allow_rename,       &Tree::is_rename_allowed);
    ClassDB::add_property("allow_delete",       &Tree::set_allow_delete,       &Tree::is_delete_allowed);
    ClassDB::add_property("allow_multi_select", &Tree::set_allow_multi_select, &Tree::is_multi_select_allowed);

    // elementos de tema equivalentes a tree
    ClassDB::bind_theme_color<Tree>("font_color");
    ClassDB::bind_theme_color<Tree>("font_selected_color");
    ClassDB::bind_theme_color<Tree>("drop_position_color");

    ClassDB::bind_theme_constant<Tree>("h_separation");
    ClassDB::bind_theme_constant<Tree>("v_separation");
    ClassDB::bind_theme_constant<Tree>("item_margin");

    ClassDB::bind_theme_font<Tree>("font");
    ClassDB::bind_theme_font_size<Tree>("font_size");

    ClassDB::bind_theme_stylebox<Tree>("panel");
    ClassDB::bind_theme_stylebox<Tree>("selected");
    ClassDB::bind_theme_stylebox<Tree>("hovered");

    ClassDB::bind_enum_constant<Tree>("IconAlignment", "Left",  IconAlignment::Left);
    ClassDB::bind_enum_constant<Tree>("IconAlignment", "Right", IconAlignment::Right);

    ClassDB::bind_method("clear",           &Tree::clear,           "Items");
    ClassDB::bind_method("clear_selection", &Tree::clear_selection, "Selection");

    ClassDB::add_signal<Tree>("item_selected",         {}, "Input");
    ClassDB::add_signal<Tree>("multi_selected",        {}, "Input");
    ClassDB::add_signal<Tree>("item_rmb_selected",     {}, "Input");
    ClassDB::add_signal<Tree>("item_activated",        {}, "Input");
    ClassDB::add_signal<Tree>("item_collapsed",        {}, "Tree");
    ClassDB::add_signal<Tree>("item_renamed",          {}, "Editing");
    ClassDB::add_signal<Tree>("item_moved",            {}, "Editing");
    ClassDB::add_signal<Tree>("item_delete_requested", {}, "Editing");
    ClassDB::add_signal<Tree>("button_clicked",        {}, "Input");
}