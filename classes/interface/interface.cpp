// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/interface/interface.h"
#include "classes/interface/container.h"
#include "core/class_db.h"
#include "core/scene_tree.h"
#include "globals/input/input.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include <algorithm>
#include <cmath>

/*estado estatico*/

Interface* Interface::current_hovered = nullptr;
Interface* Interface::current_focused = nullptr;
bool Interface::s_redraw_pending = true;
bool Interface::s_hover_dirty = true;
Vector2 Interface::s_last_mouse_pos = Vector2(-1.0f, -1.0f);
Vector2 Interface::s_viewport_size = Vector2(1280.0f, 720.0f);

/*utilidades de recorrido sobre el arbol completo*/

// recorre todo el scenetree (incluyendo node/node2d) en orden inverso para hallar overlays activos
static Interface* pick_top_overlay_in_tree(
    Node* p_node,
    const Vector2& p_point,
    Interface* (*p_pick_fn)(Interface*, const Vector2&)
) {
    if (!p_node) return nullptr;

    if (Interface* ui = Object::cast_to<Interface>(p_node)) {
        return p_pick_fn(ui, p_point);
    }

    const size_t count = p_node->get_child_count();
    for (size_t i = count; i > 0; --i) {
        if (Interface* hit = pick_top_overlay_in_tree(p_node->get_child(i - 1), p_point, p_pick_fn)) {
            return hit;
        }
    }
    return nullptr;
}

// recorre todo el scenetree en orden inverso para hallar el control interface bajo el puntero
static Interface* pick_top_hovered_in_tree(
    Node* p_node,
    const Vector2& p_point,
    Interface* (*p_pick_fn)(Interface*, const Vector2&, bool)
) {
    if (!p_node) return nullptr;

    if (Interface* ui = Object::cast_to<Interface>(p_node)) {
        return p_pick_fn(ui, p_point, true);
    }

    const size_t count = p_node->get_child_count();
    for (size_t i = count; i > 0; --i) {
        if (Interface* hit = pick_top_hovered_in_tree(p_node->get_child(i - 1), p_point, p_pick_fn)) {
            return hit;
        }
    }
    return nullptr;
}

// recolecta controles enfocables de todo el arbol aunque esten bajo nodos no-interface
static void collect_focusable_nodes_in_tree(Node* p_node, std::vector<Interface*>& r_list) {
    if (!p_node) return;

    if (Interface* ui = Object::cast_to<Interface>(p_node)) {
        if (!ui->is_visible()) return;
        if (ui->get_focus_mode() == Interface::FocusMode::All) {
            r_list.push_back(ui);
        }
    }

    const size_t count = p_node->get_child_count();
    for (size_t i = 0; i < count; ++i) {
        collect_focusable_nodes_in_tree(p_node->get_child(i), r_list);
    }
}

/*ciclo de vida*/

Interface::Interface(const String& p_name)
    : Node(p_name) {
}

Interface::~Interface() {
    if (current_hovered == this) current_hovered = nullptr;
    if (current_focused == this) current_focused = nullptr;
    s_hover_dirty = true;
    s_redraw_pending = true;
}

void Interface::_enter_tree() {
    _invalidate_global_rect();
    _invalidate_global_rotation();
    _notify_theme_changed(false);
}

/*geometria y layout*/

void Interface::set_default_viewport_size(const Vector2& p_size) {
    Vector2 clamped(std::max(1.0f, p_size.x), std::max(1.0f, p_size.y));
    if (s_viewport_size != clamped) {
        s_viewport_size = clamped;
        s_hover_dirty = true;
        s_redraw_pending = true;
    }
}

void Interface::_invalidate_global_rect() {
    s_hover_dirty = true;

    // notifica al contenedor padre si un hijo cambia su tamano minimo, visibilidad o flags
    if (!Container::is_sorting_children()) {
        if (Container* parent_c = Object::cast_to<Container>(get_parent())) {
            parent_c->queue_sort();
        }
    }
    if (ui_flags & FLAG_GLOBAL_RECT_DIRTY) return;
    ui_flags |= FLAG_GLOBAL_RECT_DIRTY;
    // propaga la invalidacion hacia los hijos interface para refrescar sus anclajes
    for (size_t i = 0; i < get_child_count(); ++i) {
        if (Interface* child_ui = Object::cast_to<Interface>(get_child(i))) {
            child_ui->_invalidate_global_rect();
        }
    }
}

void Interface::_invalidate_global_rotation() {
    if (ui_flags & FLAG_GLOBAL_ROT_DIRTY) return;
    ui_flags |= FLAG_GLOBAL_ROT_DIRTY;

    // propaga el cambio de rotacion a toda la subjerarquia de hijos
    for (size_t i = 0; i < get_child_count(); ++i) {
        if (Interface* child_ui = Object::cast_to<Interface>(get_child(i))) {
            child_ui->_invalidate_global_rotation();
        }
    }
}

bool Interface::is_inside_container() const {
    const Node* parent = get_parent();
    if (!parent) return false;
    return ClassDB::get_singleton().is_parent_class(parent->get_class_name(), "Container");
}

void Interface::set_layout_mode(LayoutMode p_mode) {
    // cuando es hijo de un contenedor, el modo efectivo siempre es container
    if (is_inside_container()) return;

    LayoutMode resolved = (p_mode == LayoutMode::Container) ? LayoutMode::Position : p_mode;
    if (layout_mode != resolved) {
        layout_mode = resolved;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Interface::set_position(const Vector2& p_pos) {
    // los hijos de un container son posicionados y dimensionados exclusivamente por su padre
    // (excepto nodos top_level como PopupMenu)
    if (!is_top_level() && is_inside_container() && !Container::is_sorting_children()) return;
    if (position != p_pos) {
        position = p_pos;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Interface::set_size(const Vector2& p_size) {
    if (!is_top_level() && is_inside_container() && !Container::is_sorting_children()) return;
    // impide tamanos negativos en la geometria base del control
    Vector2 clamped(std::max(0.0f, p_size.x), std::max(0.0f, p_size.y));
    if (size != clamped) {
        size = clamped;
        _invalidate_global_rect();
        queue_redraw();
        emit_signal("resized");
    }
}

void Interface::set_rotation(float p_radians) {
    // ignora rotaciones locales cuando el control esta bloqueado por un contenedor
    if (is_rotation_locked()) return;

    if (rotation != p_radians) {
        rotation = p_radians;
        _invalidate_global_rotation();
        queue_redraw();
    }
}

void Interface::set_rotation_locked(bool p_locked) {
    if (is_rotation_locked() == p_locked) return;

    if (p_locked) {
        ui_flags |= FLAG_ROTATION_LOCKED;
        rotation = 0.0f;
    } else {
        ui_flags &= static_cast<uint16_t>(~FLAG_ROTATION_LOCKED);
    }

    _invalidate_global_rotation();
    queue_redraw();
}

float Interface::get_global_rotation() const {
    if (!(ui_flags & FLAG_GLOBAL_ROT_DIRTY)) {
        return cached_global_rotation;
    }

    float local_rot = is_rotation_locked() ? 0.0f : rotation;
    const Interface* parent_ui = Object::cast_to<Interface>(get_parent());
    cached_global_rotation = (parent_ui && !is_top_level())
        ? (parent_ui->get_global_rotation() + local_rot)
        : local_rot;

    ui_flags &= static_cast<uint16_t>(~FLAG_GLOBAL_ROT_DIRTY);
    return cached_global_rotation;
}

void Interface::set_scale(const Vector2& p_scale) {
    if (scale != p_scale) {
        scale = p_scale;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Interface::set_pivot_offset(const Vector2& p_pivot) {
    if (pivot_offset != p_pivot) {
        pivot_offset = p_pivot;
        queue_redraw();
    }
}

void Interface::set_custom_minimum_size(const Vector2& p_size) {
    // impide tamanos minimos personalizados negativos
    Vector2 clamped(std::max(0.0f, p_size.x), std::max(0.0f, p_size.y));
    if (custom_minimum_size != clamped) {
        custom_minimum_size = clamped;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Interface::set_h_size_flags(SizeFlags p_flags) {
    if (size_flags_horizontal != p_flags) {
        size_flags_horizontal = p_flags;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Interface::set_v_size_flags(SizeFlags p_flags) {
    if (size_flags_vertical != p_flags) {
        size_flags_vertical = p_flags;
        _invalidate_global_rect();
        queue_redraw();
    }
}

void Interface::set_stretch_ratio(float p_ratio) {
    float clamped = std::max(0.0f, p_ratio);
    if (size_flags_stretch_ratio != clamped) {
        size_flags_stretch_ratio = clamped;
        _invalidate_global_rect();
        queue_redraw();
    }
}

Rect2 Interface::get_global_rect() const {
    if (!(ui_flags & FLAG_GLOBAL_RECT_DIRTY)) {
        return cached_global_rect;
    }

    Vector2 raw_min = get_minimum_size();
    Vector2 min_sz(std::max(0.0f, raw_min.x), std::max(0.0f, raw_min.y));
    Vector2 final_size(
        std::max(size.x, min_sz.x) * scale.x,
        std::max(size.y, min_sz.y) * scale.y
    );

    const Interface* parent_ui = Object::cast_to<Interface>(get_parent());
    const bool in_container    = is_inside_container();
    const bool use_anchors     = !in_container && (layout_mode == LayoutMode::Anchors);

    // modo posicion directa o controlado por contenedor
    if (!use_anchors) {
        Vector2 origin = (parent_ui && !is_top_level()) ? parent_ui->get_global_rect().position : Vector2::ZERO;
        cached_global_rect = Rect2(origin + position, final_size);
        ui_flags &= static_cast<uint16_t>(~FLAG_GLOBAL_RECT_DIRTY);
        return cached_global_rect;
    }

    // referencia de anclaje: rectangulo del padre interface o tamano de la ventana si es raiz
    Rect2 ref_rect = (parent_ui && !is_top_level())
        ? parent_ui->get_global_rect()
        : Rect2(Vector2::ZERO, s_viewport_size);

    Vector2 global_pos = ref_rect.position;

    // eje horizontal: estiramiento entre anclas o posicionamiento relativo conservando position.x como desplazamiento
    if (anchor_right > anchor_left) {
        global_pos.x += ref_rect.size.x * anchor_left + position.x;
        final_size.x = ref_rect.size.x * (anchor_right - anchor_left) - (position.x * 2.0f);
        if (final_size.x < min_sz.x) final_size.x = min_sz.x;
    } else {
        global_pos.x += (ref_rect.size.x - final_size.x) * anchor_left + position.x;
    }

    // eje vertical: estiramiento entre anclas o posicionamiento relativo conservando position.y como desplazamiento
    if (anchor_bottom > anchor_top) {
        global_pos.y += ref_rect.size.y * anchor_top + position.y;
        final_size.y = ref_rect.size.y * (anchor_bottom - anchor_top) - (position.y * 2.0f);
        if (final_size.y < min_sz.y) final_size.y = min_sz.y;
    } else {
        global_pos.y += (ref_rect.size.y - final_size.y) * anchor_top + position.y;
    }

    cached_global_rect = Rect2(global_pos, final_size);
    ui_flags &= static_cast<uint16_t>(~FLAG_GLOBAL_RECT_DIRTY);
    return cached_global_rect;
}

Vector2 Interface::get_global_pivot() const {
    Rect2 r = get_global_rect();
    // si pivot_offset es (0,0) rota sobre el centro del control (coherente con el gizmo del editor)
    if (pivot_offset.x == 0.0f && pivot_offset.y == 0.0f) {
        return r.position + r.size * 0.5f;
    }
    return r.position + pivot_offset;
}

Vector2 Interface::rotate_point_around_pivot(const Vector2& p_point, float p_radians) const {
    if (std::abs(p_radians) <= 0.0001f) return p_point;
    Vector2 pivot = get_global_pivot();
    Vector2 d = p_point - pivot;
    float c = std::cos(p_radians);
    float s = std::sin(p_radians);
    return Vector2(pivot.x + d.x * c - d.y * s, pivot.y + d.x * s + d.y * c);
}

void Interface::set_anchor(Side p_side, float p_ratio) {
    float r = std::clamp(p_ratio, 0.0f, 1.0f);
    float* target = nullptr;
    switch (p_side) {
        case Side::Left:   target = &anchor_left;   break;
        case Side::Top:    target = &anchor_top;    break;
        case Side::Right:  target = &anchor_right;  break;
        case Side::Bottom: target = &anchor_bottom; break;
    }
    if (!target || *target == r) return;

    *target = r;
    if (!is_inside_container()) {
        layout_mode = LayoutMode::Anchors;
    }
    _invalidate_global_rect();
    queue_redraw();
}

float Interface::get_anchor(Side p_side) const {
    switch (p_side) {
        case Side::Left:   return anchor_left;
        case Side::Top:    return anchor_top;
        case Side::Right:  return anchor_right;
        case Side::Bottom: return anchor_bottom;
    }
    return 0.0f;
}

void Interface::set_anchors_preset(LayoutPreset p_preset) {
    anchors_preset = p_preset;

    float nl = 0.0f, nt = 0.0f, nr = 0.0f, nb = 0.0f;
    switch (p_preset) {
        case LayoutPreset::TopLeft:      nl = 0.0f; nt = 0.0f; nr = 0.0f; nb = 0.0f; break;
        case LayoutPreset::TopRight:     nl = 1.0f; nt = 0.0f; nr = 1.0f; nb = 0.0f; break;
        case LayoutPreset::BottomLeft:   nl = 0.0f; nt = 1.0f; nr = 0.0f; nb = 1.0f; break;
        case LayoutPreset::BottomRight:  nl = 1.0f; nt = 1.0f; nr = 1.0f; nb = 1.0f; break;
        case LayoutPreset::CenterLeft:   nl = 0.0f; nt = 0.5f; nr = 0.0f; nb = 0.5f; break;
        case LayoutPreset::CenterTop:    nl = 0.5f; nt = 0.0f; nr = 0.5f; nb = 0.0f; break;
        case LayoutPreset::CenterRight:  nl = 1.0f; nt = 0.5f; nr = 1.0f; nb = 0.5f; break;
        case LayoutPreset::CenterBottom: nl = 0.5f; nt = 1.0f; nr = 0.5f; nb = 1.0f; break;
        case LayoutPreset::Center:       nl = 0.5f; nt = 0.5f; nr = 0.5f; nb = 0.5f; break;
        case LayoutPreset::FullRect:     nl = 0.0f; nt = 0.0f; nr = 1.0f; nb = 1.0f; break;
    }

    if (!is_inside_container()) {
        layout_mode = LayoutMode::Anchors;
    }

    anchor_left   = nl;
    anchor_top    = nt;
    anchor_right  = nr;
    anchor_bottom = nb;
    _invalidate_global_rect();
    queue_redraw();
}

/*tema y sobreescrituras*/

Interface::ThemeOverrides& Interface::_ensure_theme_overrides() {
    if (!theme_overrides) {
        theme_overrides = std::make_unique<ThemeOverrides>();
    }
    return *theme_overrides;
}

void Interface::_prune_theme_overrides() {
    if (theme_overrides && theme_overrides->empty()) {
        theme_overrides.reset();
    }
}

void Interface::_notify_theme_changed(bool p_propagate_children) {
    _on_theme_changed();
    _invalidate_global_rect();
    queue_redraw();
    emit_signal("theme_changed");

    if (!p_propagate_children) return;

    // propaga el cambio de tema a los hijos que no definan su propio recurso theme
    for (size_t i = 0; i < get_child_count(); ++i) {
        if (Interface* child_ui = Object::cast_to<Interface>(get_child(i))) {
            if (!child_ui->theme.is_valid()) {
                child_ui->_notify_theme_changed(true);
            }
        }
    }
}

const std::vector<String>& Interface::_get_cached_theme_types(const String& p_start_type) {
    // cachea la cadena de herencia por clase para evitar reservas en heap en cada get_theme_*()
    static std::unordered_map<String, std::vector<String>> s_type_cache;
    auto it = s_type_cache.find(p_start_type);
    if (it != s_type_cache.end()) {
        return it->second;
    }

    std::vector<String> chain;
    String curr = p_start_type;
    const auto& db = ClassDB::get_singleton();

    while (!curr.empty()) {
        chain.push_back(curr);
        if (curr == "Interface") break;
        curr = db.get_parent_class(curr);
    }

    return s_type_cache.emplace(p_start_type, std::move(chain)).first->second;
}

void Interface::set_theme(const Ref<Theme>& p_theme) {
    if (theme != p_theme) {
        theme = p_theme;
        _notify_theme_changed(true);
    }
}

void Interface::add_theme_color_override(const String& p_name, const Color& p_color) {
    _ensure_theme_overrides().colors[p_name] = p_color;
    _notify_theme_changed(false);
}

void Interface::add_theme_constant_override(const String& p_name, int p_constant) {
    _ensure_theme_overrides().constants[p_name] = p_constant;
    _notify_theme_changed(false);
}

void Interface::add_theme_font_override(const String& p_name, const Ref<FontResource>& p_font) {
    _ensure_theme_overrides().fonts[p_name] = p_font;
    _notify_theme_changed(false);
}

void Interface::add_theme_font_size_override(const String& p_name, int p_font_size) {
    _ensure_theme_overrides().font_sizes[p_name] = std::max(1, p_font_size);
    _notify_theme_changed(false);
}

void Interface::add_theme_icon_override(const String& p_name, const Ref<Texture>& p_icon) {
    _ensure_theme_overrides().icons[p_name] = p_icon;
    _notify_theme_changed(false);
}

void Interface::add_theme_stylebox_override(const String& p_name, const Ref<StyleBox>& p_stylebox) {
    _ensure_theme_overrides().styles[p_name] = p_stylebox;
    _notify_theme_changed(false);
}

void Interface::remove_theme_color_override(const String& p_name) {
    if (!theme_overrides || theme_overrides->colors.erase(p_name) == 0) return;
    _prune_theme_overrides();
    _notify_theme_changed(false);
}

void Interface::remove_theme_constant_override(const String& p_name) {
    if (!theme_overrides || theme_overrides->constants.erase(p_name) == 0) return;
    _prune_theme_overrides();
    _notify_theme_changed(false);
}

void Interface::remove_theme_font_override(const String& p_name) {
    if (!theme_overrides || theme_overrides->fonts.erase(p_name) == 0) return;
    _prune_theme_overrides();
    _notify_theme_changed(false);
}

void Interface::remove_theme_font_size_override(const String& p_name) {
    if (!theme_overrides || theme_overrides->font_sizes.erase(p_name) == 0) return;
    _prune_theme_overrides();
    _notify_theme_changed(false);
}

void Interface::remove_theme_icon_override(const String& p_name) {
    if (!theme_overrides || theme_overrides->icons.erase(p_name) == 0) return;
    _prune_theme_overrides();
    _notify_theme_changed(false);
}

void Interface::remove_theme_stylebox_override(const String& p_name) {
    if (!theme_overrides || theme_overrides->styles.erase(p_name) == 0) return;
    _prune_theme_overrides();
    _notify_theme_changed(false);
}

bool Interface::has_theme_color_override(const String& p_name) const {
    return theme_overrides && theme_overrides->colors.find(p_name) != theme_overrides->colors.end();
}

bool Interface::has_theme_constant_override(const String& p_name) const {
    return theme_overrides && theme_overrides->constants.find(p_name) != theme_overrides->constants.end();
}

bool Interface::has_theme_font_override(const String& p_name) const {
    return theme_overrides && theme_overrides->fonts.find(p_name) != theme_overrides->fonts.end();
}

bool Interface::has_theme_font_size_override(const String& p_name) const {
    return theme_overrides && theme_overrides->font_sizes.find(p_name) != theme_overrides->font_sizes.end();
}

bool Interface::has_theme_icon_override(const String& p_name) const {
    return theme_overrides && theme_overrides->icons.find(p_name) != theme_overrides->icons.end();
}

bool Interface::has_theme_stylebox_override(const String& p_name) const {
    return theme_overrides && theme_overrides->styles.find(p_name) != theme_overrides->styles.end();
}

Color Interface::get_theme_color(const String& p_name, const String& p_theme_type) const {
    if (theme_overrides) {
        auto it = theme_overrides->colors.find(p_name);
        if (it != theme_overrides->colors.end()) return it->second;
    }

    const std::vector<String>& types = _get_cached_theme_types(p_theme_type.empty() ? String(get_class_name()) : p_theme_type);

    // busca en cascada subiendo por los temas asignados en la jerarquia de padres
    const Node* curr = this;
    while (curr) {
        if (const Interface* ui = Object::cast_to<Interface>(curr)) {
            if (ui->theme.is_valid()) {
                for (const String& t : types) {
                    if (ui->theme->has_color(p_name, t)) {
                        return ui->theme->get_color(p_name, t);
                    }
                }
            }
        }
        curr = curr->get_parent();
    }

    Ref<Theme> def = Theme::get_default();
    if (def.is_valid()) {
        for (const String& t : types) {
            if (def->has_color(p_name, t)) {
                return def->get_color(p_name, t);
            }
        }
    }
    return Color::white();
}

int Interface::get_theme_constant(const String& p_name, const String& p_theme_type) const {
    if (theme_overrides) {
        auto it = theme_overrides->constants.find(p_name);
        if (it != theme_overrides->constants.end()) return it->second;
    }

    const std::vector<String>& types = _get_cached_theme_types(p_theme_type.empty() ? String(get_class_name()) : p_theme_type);

    const Node* curr = this;
    while (curr) {
        if (const Interface* ui = Object::cast_to<Interface>(curr)) {
            if (ui->theme.is_valid()) {
                for (const String& t : types) {
                    if (ui->theme->has_constant(p_name, t)) {
                        return ui->theme->get_constant(p_name, t);
                    }
                }
            }
        }
        curr = curr->get_parent();
    }

    Ref<Theme> def = Theme::get_default();
    if (def.is_valid()) {
        for (const String& t : types) {
            if (def->has_constant(p_name, t)) {
                return def->get_constant(p_name, t);
            }
        }
    }
    return 0;
}

Ref<FontResource> Interface::get_theme_font(const String& p_name, const String& p_theme_type) const {
    Ref<FontResource> resolved_font;

    if (theme_overrides) {
        auto it = theme_overrides->fonts.find(p_name);
        if (it != theme_overrides->fonts.end() && it->second.is_valid() && it->second->is_loaded()) {
            resolved_font = it->second;
        }
    }

    if (!resolved_font.is_valid()) {
        const std::vector<String>& types = _get_cached_theme_types(p_theme_type.empty() ? String(get_class_name()) : p_theme_type);

        const Node* curr = this;
        while (curr && !resolved_font.is_valid()) {
            if (const Interface* ui = Object::cast_to<Interface>(curr)) {
                if (ui->theme.is_valid()) {
                    for (const String& t : types) {
                        if (ui->theme->has_font(p_name, t)) {
                            Ref<FontResource> f = ui->theme->get_font(p_name, t);
                            if (f.is_valid() && f->is_loaded()) { resolved_font = f; break; }
                        }
                    }
                    if (!resolved_font.is_valid() && ui->theme->get_default_font().is_valid() && ui->theme->get_default_font()->is_loaded()) {
                        resolved_font = ui->theme->get_default_font();
                    }
                }
            }
            curr = curr->get_parent();
        }

        if (!resolved_font.is_valid()) {
            Ref<Theme> def = Theme::get_default();
            if (def.is_valid()) {
                for (const String& t : types) {
                    if (def->has_font(p_name, t)) {
                        Ref<FontResource> f = def->get_font(p_name, t);
                        if (f.is_valid() && f->is_loaded()) { resolved_font = f; break; }
                    }
                }
                if (!resolved_font.is_valid() && def->get_default_font().is_valid() && def->get_default_font()->is_loaded()) {
                    resolved_font = def->get_default_font();
                }
            }
        }
    }

    // aplica el font_size activo (de override o tema) sobre la fuente resuelta
    uint32_t target_size = static_cast<uint32_t>(std::max(1, get_theme_font_size("font_size", p_theme_type)));

    if (resolved_font.is_valid()) {
        const String& fpath = resolved_font->get_path();
        if (!fpath.empty()) {
            Ref<FontResource> sized = FontResource::load_cached(fpath, target_size);
            if (sized.is_valid() && sized->is_loaded()) return sized;
        } else {
            return FontResource::get_default_font(target_size);
        }
        return resolved_font;
    }

    return FontResource::get_default_font(target_size);
}

int Interface::get_theme_font_size(const String& p_name, const String& p_theme_type) const {
    if (theme_overrides) {
        auto it = theme_overrides->font_sizes.find(p_name);
        if (it != theme_overrides->font_sizes.end()) return it->second;
    }

    const std::vector<String>& types = _get_cached_theme_types(p_theme_type.empty() ? String(get_class_name()) : p_theme_type);

    const Node* curr = this;
    while (curr) {
        if (const Interface* ui = Object::cast_to<Interface>(curr)) {
            if (ui->theme.is_valid()) {
                for (const String& t : types) {
                    if (ui->theme->has_font_size(p_name, t)) {
                        return ui->theme->get_font_size(p_name, t);
                    }
                }
                return ui->theme->get_default_font_size();
            }
        }
        curr = curr->get_parent();
    }

    Ref<Theme> def = Theme::get_default();
    if (def.is_valid()) {
        for (const String& t : types) {
            if (def->has_font_size(p_name, t)) {
                return def->get_font_size(p_name, t);
            }
        }
        return def->get_default_font_size();
    }
    return 16;
}

Ref<Texture> Interface::get_theme_icon(const String& p_name, const String& p_theme_type) const {
    if (theme_overrides) {
        auto it = theme_overrides->icons.find(p_name);
        if (it != theme_overrides->icons.end()) return it->second;
    }

    const std::vector<String>& types = _get_cached_theme_types(p_theme_type.empty() ? String(get_class_name()) : p_theme_type);

    const Node* curr = this;
    while (curr) {
        if (const Interface* ui = Object::cast_to<Interface>(curr)) {
            if (ui->theme.is_valid()) {
                for (const String& t : types) {
                    if (ui->theme->has_icon(p_name, t)) {
                        return ui->theme->get_icon(p_name, t);
                    }
                }
            }
        }
        curr = curr->get_parent();
    }

    Ref<Theme> def = Theme::get_default();
    if (def.is_valid()) {
        for (const String& t : types) {
            if (def->has_icon(p_name, t)) {
                return def->get_icon(p_name, t);
            }
        }
    }
    return Ref<Texture>();
}

Ref<StyleBox> Interface::get_theme_stylebox(const String& p_name, const String& p_theme_type) const {
    if (theme_overrides) {
        auto it = theme_overrides->styles.find(p_name);
        if (it != theme_overrides->styles.end()) return it->second;
    }

    const std::vector<String>& types = _get_cached_theme_types(p_theme_type.empty() ? String(get_class_name()) : p_theme_type);

    const Node* curr = this;
    while (curr) {
        if (const Interface* ui = Object::cast_to<Interface>(curr)) {
            if (ui->theme.is_valid()) {
                for (const String& t : types) {
                    if (ui->theme->has_stylebox(p_name, t)) {
                        return ui->theme->get_stylebox(p_name, t);
                    }
                }
            }
        }
        curr = curr->get_parent();
    }

    Ref<Theme> def = Theme::get_default();
    if (def.is_valid()) {
        for (const String& t : types) {
            if (def->has_stylebox(p_name, t)) {
                return def->get_stylebox(p_name, t);
            }
        }
    }
    return Ref<StyleBox>();
}

/*visibilidad y render*/

void Interface::set_visible(bool p_visible) {
    if (is_visible() != p_visible) {
        if (p_visible) ui_flags |= FLAG_VISIBLE;
        else           ui_flags &= static_cast<uint16_t>(~FLAG_VISIBLE);

        if (!p_visible && has_focus()) {
            release_focus();
        }
        s_hover_dirty = true;

        if (!Container::is_sorting_children()) {
            if (Container* parent_c = Object::cast_to<Container>(get_parent())) {
                parent_c->queue_sort();
            }
        }

        queue_redraw();
        emit_signal("visibility_changed");
    }
}

bool Interface::is_visible_in_tree() const {
    if (!is_visible()) return false;
    const Interface* parent_ui = Object::cast_to<Interface>(get_parent());
    return parent_ui ? parent_ui->is_visible_in_tree() : true;
}

void Interface::set_top_level(bool p_top_level) {
    if (is_top_level() != p_top_level) {
        if (p_top_level) ui_flags |= FLAG_TOP_LEVEL;
        else             ui_flags &= static_cast<uint16_t>(~FLAG_TOP_LEVEL);
        _invalidate_global_rect();
        _invalidate_global_rotation();
        s_hover_dirty = true;
        queue_redraw();
    }
}

void Interface::set_clip_contents(bool p_clip) {
    if (is_clip_contents_enabled() != p_clip) {
        if (p_clip) ui_flags |= FLAG_CLIP_CONTENTS;
        else        ui_flags &= static_cast<uint16_t>(~FLAG_CLIP_CONTENTS);
        s_hover_dirty = true;
        queue_redraw();
    }
}

void Interface::set_modulate(const Color& p_color) {
    if (modulate != p_color) {
        modulate = p_color;
        queue_redraw();
    }
}

Color Interface::get_global_modulate() const {
    const Interface* parent_ui = Object::cast_to<Interface>(get_parent());
    return parent_ui ? (parent_ui->get_global_modulate() * modulate) : modulate;
}

void Interface::queue_redraw() {
    ui_flags |= FLAG_REDRAW_REQUESTED;
    s_redraw_pending = true;
}

bool Interface::consume_redraw_pending() {
    bool pending = s_redraw_pending;
    s_redraw_pending = false;
    return pending;
}

void Interface::_propagate_child_draw(
    Interface* p_child,
    RenderingGeometry* p_geometry,
    std::vector<Interface*>& r_overlays,
    bool p_bypass_top_level
) {
    if (p_child) {
        p_child->_propagate_draw_internal(p_geometry, r_overlays, p_bypass_top_level);
    }
}

void Interface::_propagate_draw_internal(RenderingGeometry* p_geometry, std::vector<Interface*>& r_overlays, bool p_bypass_top_level) {
    // corta la rama completa si este nodo esta oculto sin recorrer hacia la raiz
    if (!is_visible() || !p_geometry) return;

    // difiere los nodos top_level para dibujarlos encima de todo el arbol principal
    if (is_top_level() && !p_bypass_top_level) {
        r_overlays.push_back(this);
        return;
    }

    // aplica la rotacion local del nodo a toda su geometria y a la de sus hijos
    float local_rot = get_rotation();
    bool pushed_rot = (std::abs(local_rot) > 0.0001f);
    if (pushed_rot) {
        p_geometry->push_rotation_around(get_global_pivot(), local_rot);
    }

    _draw(p_geometry);
    ui_flags &= static_cast<uint16_t>(~FLAG_REDRAW_REQUESTED);
    emit_signal("draw");

    if (has_overlay()) {
        r_overlays.push_back(this);
    }

    // aplica recorte por scissor a los hijos si clip_contents esta activado
    bool pushed_clip = is_clip_contents_enabled();
    if (pushed_clip) {
        p_geometry->push_clip_rect(get_global_rect());
    }

    for (size_t i = 0; i < get_child_count(); ++i) {
        if (Interface* child_ui = Object::cast_to<Interface>(get_child(i))) {
            child_ui->_propagate_draw_internal(p_geometry, r_overlays, false);
        }
    }

    if (pushed_clip) {
        p_geometry->pop_clip_rect();
    }

    if (pushed_rot) {
        p_geometry->pop_transform();
    }
}

void Interface::propagate_draw(RenderingGeometry* p_geometry) {
    if (!is_visible() || !p_geometry) return;

    std::vector<Interface*> overlays;
    _propagate_draw_internal(p_geometry, overlays, true);

    // dibuja los menus flotantes y overlays al final del pase para garantizar z-order superior
    for (Interface* ov : overlays) {
        if (!ov || !ov->is_visible_in_tree()) continue;

        if (ov->is_top_level()) {
            std::vector<Interface*> nested_overlays;
            ov->_propagate_draw_internal(p_geometry, nested_overlays, true);
            for (Interface* nested : nested_overlays) {
                if (nested && nested->has_overlay()) {
                    nested->_draw_overlay(p_geometry);
                }
            }
        } else if (ov->has_overlay()) {
            ov->_draw_overlay(p_geometry);
        }
    }
}

/*foco e interaccion*/

void Interface::grab_focus() {
    if (focus_mode == FocusMode::None || has_focus() || !is_visible_in_tree()) return;

    // libera el foco del control activo anterior antes de transferirlo
    if (current_focused && current_focused != this) {
        current_focused->release_focus();
    }

    ui_flags |= FLAG_FOCUSED;
    current_focused = this;
    queue_redraw();
    emit_signal("focus_entered");
}

void Interface::release_focus() {
    if (!has_focus()) return;
    ui_flags &= static_cast<uint16_t>(~FLAG_FOCUSED);
    if (current_focused == this) {
        current_focused = nullptr;
    }
    queue_redraw();
    emit_signal("focus_exited");
}

void Interface::set_focus_neighbor(Side p_side, Interface* p_neighbor) {
    focus_neighbors[static_cast<size_t>(p_side)] = p_neighbor;
}

Interface* Interface::get_focus_neighbor(Side p_side) const {
    return focus_neighbors[static_cast<size_t>(p_side)];
}

bool Interface::_is_descendant_of(const Node* p_node, const Node* p_ancestor) {
    const Node* curr = p_node;
    while (curr) {
        if (curr == p_ancestor) return true;
        curr = curr->get_parent();
    }
    return false;
}

bool Interface::is_shortcut_in_context() const {
    if (!shortcut_context) return true;
    if (!current_focused) return false;
    return _is_descendant_of(current_focused, shortcut_context);
}

bool Interface::has_point(const Vector2& p_point) const {
    float rot = get_global_rotation();
    if (std::abs(rot) <= 0.0001f) {
        return get_global_rect().has_point(p_point);
    }
    // transforma el punto al espacio local sin rotacion para hit-testing preciso
    Vector2 local_pt = rotate_point_around_pivot(p_point, -rot);
    return get_global_rect().has_point(local_pt);
}

Interface* Interface::_pick_top_overlay(Interface* p_node, const Vector2& p_point) {
    if (!p_node || !p_node->is_visible()) return nullptr;

    const size_t count = p_node->get_child_count();
    for (size_t i = count; i > 0; --i) {
        Interface* child_ui = Object::cast_to<Interface>(p_node->get_child(i - 1));
        if (!child_ui) continue;

        if (Interface* hit = _pick_top_overlay(child_ui, p_point)) {
            return hit;
        }
    }

    if (p_node->is_top_level()) {
        if (Interface* hit = _pick_top_hovered(p_node, p_point, false)) {
            return hit;
        }
    }

    if (p_node->has_overlay() && p_node->has_overlay_point(p_point)) {
        return p_node;
    }

    return nullptr;
}

Interface* Interface::_pick_top_hovered(Interface* p_node, const Vector2& p_point, bool p_skip_top_level) {
    if (!p_node || !p_node->is_visible()) return nullptr;
    if (p_skip_top_level && p_node->is_top_level()) return nullptr;

    // ignora los hijos si el contenedor recorta su contenido y el puntero esta fuera de su area
    if (p_node->clips_children() && !p_node->has_point(p_point)) {
        return nullptr;
    }

    // recorrido inverso de hijos para priorizar elementos dibujados encima en z-order
    const size_t count = p_node->get_child_count();
    for (size_t i = count; i > 0; --i) {
        Interface* child_ui = Object::cast_to<Interface>(p_node->get_child(i - 1));
        if (!child_ui) continue;

        if (Interface* hit = _pick_top_hovered(child_ui, p_point, p_skip_top_level)) {
            return hit;
        }
    }

    if (p_node->mouse_filter != MouseFilter::Ignore && p_node->has_point(p_point)) {
        return p_node;
    }

    return nullptr;
}

void Interface::_handle_focus_navigation(Interface* p_root) {
    if (!current_focused || !current_focused->is_visible_in_tree()) return;

    Interface* next_target = nullptr;
    int auto_step = 0;

    // evalua acciones direccionales respetando controles que consumen la tecla
    if (Input::is_action_just_pressed("ui_left")) {
        if (current_focused->_consumes_focus_navigation(Side::Left)) return;
        next_target = current_focused->get_focus_neighbor(Side::Left);
        auto_step = -1;
    } else if (Input::is_action_just_pressed("ui_right")) {
        if (current_focused->_consumes_focus_navigation(Side::Right)) return;
        next_target = current_focused->get_focus_neighbor(Side::Right);
        auto_step = 1;
    } else if (Input::is_action_just_pressed("ui_up")) {
        if (current_focused->_consumes_focus_navigation(Side::Top)) return;
        next_target = current_focused->get_focus_neighbor(Side::Top);
        auto_step = -1;
    } else if (Input::is_action_just_pressed("ui_down")) {
        if (current_focused->_consumes_focus_navigation(Side::Bottom)) return;
        next_target = current_focused->get_focus_neighbor(Side::Bottom);
        auto_step = 1;
    } else if (Input::is_action_just_pressed("ui_focus_prev")) {
        if (current_focused->_consumes_tab_navigation()) return;
        next_target = current_focused->get_focus_previous();
        auto_step = -1;
    } else if (Input::is_action_just_pressed("ui_focus_next")) {
        if (current_focused->_consumes_tab_navigation()) return;
        next_target = current_focused->get_focus_next();
        auto_step = 1;
    }

    // resuelve el vecino automaticamente por orden de arbol si no hay vecino explicito
    if (!next_target && auto_step != 0) {
        next_target = _find_auto_neighbor(p_root, current_focused, auto_step);
    }

    if (next_target && next_target->is_visible_in_tree() && next_target->get_focus_mode() == FocusMode::All) {
        next_target->grab_focus();
    }
}

Interface* Interface::_find_auto_neighbor(Interface* p_root, Interface* p_current, int p_step) {
    if (!p_current || p_step == 0) return nullptr;

    std::vector<Interface*> focusables;
    focusables.reserve(32);

    // recorre desde la raiz global de scenetree para permitir navegar entre hermanos bajo node2d/node
    Node* search_root = p_current->is_inside_tree() ? SceneTree::get().get_root() : nullptr;
    if (search_root) {
        collect_focusable_nodes_in_tree(search_root, focusables);
    } else if (p_root) {
        _collect_focusable_nodes(p_root, focusables);
    }

    const size_t count = focusables.size();
    if (count <= 1) return nullptr;

    for (size_t i = 0; i < count; ++i) {
        if (focusables[i] == p_current) {
            size_t next_idx = (i + count + static_cast<size_t>(p_step > 0 ? 1 : -1)) % count;
            return focusables[next_idx];
        }
    }

    return nullptr;
}

void Interface::_collect_focusable_nodes(Interface* p_node, std::vector<Interface*>& r_list) {
    if (!p_node || !p_node->is_visible()) return;

    if (p_node->get_focus_mode() == FocusMode::All) {
        r_list.push_back(p_node);
    }

    const size_t count = p_node->get_child_count();
    for (size_t i = 0; i < count; ++i) {
        if (Interface* child_ui = Object::cast_to<Interface>(p_node->get_child(i))) {
            _collect_focusable_nodes(child_ui, r_list);
        }
    }
}

void Interface::_process(float p_delta) {
    (void)p_delta;

    // resuelve hover y navegacion de foco una sola vez por frame sobre todo el scenetree
    if (!Object::cast_to<Interface>(get_parent())) {
        Vector2 mouse_pos = Input::get_mouse_position();
        if (s_hover_dirty || mouse_pos != s_last_mouse_pos) {
            s_last_mouse_pos = mouse_pos;
            s_hover_dirty = false;

            Node* search_root = is_inside_tree() ? SceneTree::get().get_root() : nullptr;
            if (!search_root) search_root = this;

            current_hovered = pick_top_overlay_in_tree(search_root, mouse_pos, &Interface::_pick_top_overlay);
            if (!current_hovered) {
                current_hovered = pick_top_hovered_in_tree(search_root, mouse_pos, &Interface::_pick_top_hovered);
            }
        }

        static uint64_t s_last_focus_nav_frame = UINT64_MAX;
        uint64_t cur_frame = SceneTree::get().get_frame_count();
        if (s_last_focus_nav_frame != cur_frame) {
            s_last_focus_nav_frame = cur_frame;
            _handle_focus_navigation(this);
        }
    }

    bool was_hovered = is_mouse_hovered();
    if (!is_visible_in_tree()) {
        if (was_hovered) {
            ui_flags &= static_cast<uint16_t>(~FLAG_MOUSE_HOVERED);
            if (focus_mode != FocusMode::None) queue_redraw();
            emit_signal("mouse_exited");
        }
        return;
    }

    // solo solicita redibujado por hover en controles interactivos (evita redibujar al pasar por labels o contenedores)
    bool now_hovered = (current_hovered == this);
    if (now_hovered && !was_hovered) {
        ui_flags |= FLAG_MOUSE_HOVERED;
        if (focus_mode != FocusMode::None) queue_redraw();
        emit_signal("mouse_entered");
    } else if (!now_hovered && was_hovered) {
        ui_flags &= static_cast<uint16_t>(~FLAG_MOUSE_HOVERED);
        if (focus_mode != FocusMode::None) queue_redraw();
        emit_signal("mouse_exited");
    }
}

/*registro de clase*/

void Interface::_bind_methods() {
    ClassDB::add_property_group<Interface>("Layout");
    ClassDB::add_property("custom_minimum_size", &Interface::set_custom_minimum_size, &Interface::get_custom_minimum_size);
    ClassDB::add_property("clip_contents",       &Interface::set_clip_contents,       &Interface::is_clip_contents_enabled);
    ClassDB::add_property("layout_mode",         &Interface::set_layout_mode,         &Interface::get_layout_mode,     PropertyHint::Enum, "LayoutMode");
    ClassDB::add_property("anchors_preset",      &Interface::set_anchors_preset,      &Interface::get_anchors_preset,  PropertyHint::Enum, "LayoutPreset");

    ClassDB::add_property_subgroup<Interface>("Transform");
    ClassDB::add_property("position",            &Interface::set_position,            &Interface::get_position);
    ClassDB::add_property("size",                &Interface::set_size,                &Interface::get_size);
    ClassDB::add_property("scale",               &Interface::set_scale,               &Interface::get_scale);
    ClassDB::add_property("rotation",            &Interface::set_rotation,            &Interface::get_rotation);
    ClassDB::add_property("rotation_locked",     &Interface::set_rotation_locked,     &Interface::is_rotation_locked);
    ClassDB::add_property("pivot_offset",        &Interface::set_pivot_offset,        &Interface::get_pivot_offset);

    ClassDB::add_property_subgroup<Interface>("Container Sizing");
    ClassDB::add_property("size_flags_horizontal",    &Interface::set_h_size_flags,  &Interface::get_h_size_flags,  PropertyHint::Enum, "SizeFlags");
    ClassDB::add_property("size_flags_vertical",      &Interface::set_v_size_flags,  &Interface::get_v_size_flags,  PropertyHint::Enum, "SizeFlags");
    ClassDB::add_property("size_flags_stretch_ratio", &Interface::set_stretch_ratio, &Interface::get_stretch_ratio);

    ClassDB::add_property_group<Interface>("Theme");
    ClassDB::add_property("theme",               &Interface::set_theme,               &Interface::get_theme);

    ClassDB::add_property_group<Interface>("Visibility");
    ClassDB::add_property("visible",             &Interface::set_visible,             &Interface::is_visible);
    ClassDB::add_property("modulate",            &Interface::set_modulate,            &Interface::get_modulate);
    ClassDB::add_property("top_level",           &Interface::set_top_level,           &Interface::is_top_level);

    ClassDB::add_property_group<Interface>("Focus");
    ClassDB::add_property("focus_mode",          &Interface::set_focus_mode,          &Interface::get_focus_mode,   PropertyHint::Enum, "FocusMode");

    ClassDB::add_property_group<Interface>("Mouse");
    ClassDB::add_property("mouse_filter",        &Interface::set_mouse_filter,        &Interface::get_mouse_filter, PropertyHint::Enum, "MouseFilter");

    ClassDB::bind_method("grab_focus",    &Interface::grab_focus,    "Focus");
    ClassDB::bind_method("release_focus", &Interface::release_focus, "Focus");
    ClassDB::bind_method("queue_redraw",  &Interface::queue_redraw,  "Rendering");

    ClassDB::bind_enum_constant<Interface>("LayoutMode", "Position",  LayoutMode::Position);
    ClassDB::bind_enum_constant<Interface>("LayoutMode", "Anchors",   LayoutMode::Anchors);
    ClassDB::bind_enum_constant<Interface>("LayoutMode", "Container", LayoutMode::Container);

    ClassDB::bind_enum_constant<Interface>("LayoutPreset", "TopLeft",      LayoutPreset::TopLeft);
    ClassDB::bind_enum_constant<Interface>("LayoutPreset", "TopRight",     LayoutPreset::TopRight);
    ClassDB::bind_enum_constant<Interface>("LayoutPreset", "BottomLeft",   LayoutPreset::BottomLeft);
    ClassDB::bind_enum_constant<Interface>("LayoutPreset", "BottomRight",  LayoutPreset::BottomRight);
    ClassDB::bind_enum_constant<Interface>("LayoutPreset", "CenterLeft",   LayoutPreset::CenterLeft);
    ClassDB::bind_enum_constant<Interface>("LayoutPreset", "CenterTop",    LayoutPreset::CenterTop);
    ClassDB::bind_enum_constant<Interface>("LayoutPreset", "CenterRight",  LayoutPreset::CenterRight);
    ClassDB::bind_enum_constant<Interface>("LayoutPreset", "CenterBottom", LayoutPreset::CenterBottom);
    ClassDB::bind_enum_constant<Interface>("LayoutPreset", "Center",       LayoutPreset::Center);
    ClassDB::bind_enum_constant<Interface>("LayoutPreset", "FullRect",     LayoutPreset::FullRect);

    ClassDB::bind_enum_constant<Interface>("SizeFlags", "ShrinkBegin",  SizeFlags::ShrinkBegin);
    ClassDB::bind_enum_constant<Interface>("SizeFlags", "Fill",         SizeFlags::Fill);
    ClassDB::bind_enum_constant<Interface>("SizeFlags", "Expand",       SizeFlags::Expand);
    ClassDB::bind_enum_constant<Interface>("SizeFlags", "ExpandFill",   SizeFlags::ExpandFill);
    ClassDB::bind_enum_constant<Interface>("SizeFlags", "ShrinkCenter", SizeFlags::ShrinkCenter);
    ClassDB::bind_enum_constant<Interface>("SizeFlags", "ShrinkEnd",    SizeFlags::ShrinkEnd);

    ClassDB::bind_enum_constant<Interface>("FocusMode", "None",  FocusMode::None);
    ClassDB::bind_enum_constant<Interface>("FocusMode", "Click", FocusMode::Click);
    ClassDB::bind_enum_constant<Interface>("FocusMode", "All",   FocusMode::All);

    ClassDB::bind_enum_constant<Interface>("MouseFilter", "Stop",   MouseFilter::Stop);
    ClassDB::bind_enum_constant<Interface>("MouseFilter", "Pass",   MouseFilter::Pass);
    ClassDB::bind_enum_constant<Interface>("MouseFilter", "Ignore", MouseFilter::Ignore);

    ClassDB::add_signal<Interface>("resized",            {}, "Layout");
    ClassDB::add_signal<Interface>("theme_changed",      {}, "Theme");
    ClassDB::add_signal<Interface>("visibility_changed", {}, "Visibility");
    ClassDB::add_signal<Interface>("mouse_entered",      {}, "Mouse");
    ClassDB::add_signal<Interface>("mouse_exited",       {}, "Mouse");
    ClassDB::add_signal<Interface>("focus_entered",      {}, "Focus");
    ClassDB::add_signal<Interface>("focus_exited",       {}, "Focus");
    ClassDB::add_signal<Interface>("draw",               {}, "Rendering");
}

