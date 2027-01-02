// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "editor/docks/debbuger_dock.h"
#include "editor/editor_theme.h"
#include "core/class_db.h"
#include "classes/interface/box_container.h"
#include "classes/interface/button.h"
#include "classes/interface/line_edit.h"
#include "classes/resources/font_resource.h"
#include "globals/input/input.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "globals/rendering_global/rendering_global.h"
#include <algorithm>
#include <cctype>
#include <cmath>

/*utilidades de texto*/

static std::string to_lower_copy(const std::string& p_str) {
    std::string out = p_str;
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

/*visor virtualizado de eventos de depuracion (solo dibuja filas visibles)*/

class DebuggerLogView : public Interface {
    CLASS_TYPE(DebuggerLogView, Interface);

public:
    bool auto_scroll = true;
    bool show_errors = true;
    bool show_warnings = true;
    bool show_info = true;
    std::string search_lower;

    DebuggerLogView(const String& p_name = "DebuggerLogView") : Interface(p_name) {
        set_focus_mode(FocusMode::Click);
        set_clip_contents(true);
    }

    virtual bool clips_children() const override { return true; }

    virtual Vector2 get_minimum_size() const override {
        Vector2 custom = get_custom_minimum_size();
        return Vector2(std::max(120.0f, custom.x), std::max(48.0f, custom.y));
    }

    void append_entries(const std::vector<LogEntry>& p_new_entries) {
        if (p_new_entries.empty()) return;

        bool trimmed = false;
        for (const LogEntry& e : p_new_entries) {
            all_entries.push_back(e);
            if (_matches_filter(e)) {
                visible_indices.push_back(all_entries.size() - 1);
            }
        }

        if (all_entries.size() > MAX_LINES) {
            size_t excess = all_entries.size() - MAX_LINES;
            all_entries.erase(all_entries.begin(), all_entries.begin() + static_cast<ptrdiff_t>(excess));
            trimmed = true;
        }

        if (trimmed) {
            rebuild_filter();
            return;
        }

        _recompute_scroll_bounds();
        if (auto_scroll) {
            scroll_y = max_scroll_y;
        }
        queue_redraw();
    }

    void rebuild_filter() {
        visible_indices.clear();
        visible_indices.reserve(all_entries.size());
        for (size_t i = 0; i < all_entries.size(); ++i) {
            if (_matches_filter(all_entries[i])) {
                visible_indices.push_back(i);
            }
        }

        _recompute_scroll_bounds();
        if (auto_scroll) {
            scroll_y = max_scroll_y;
        }
        queue_redraw();
    }

    void clear_entries() {
        all_entries.clear();
        visible_indices.clear();
        scroll_y = 0.0f;
        max_scroll_y = 0.0f;
        queue_redraw();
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
            if (visible_indices.empty()) {
                const char* empty_msg = all_entries.empty()
                    ? "Sin eventos de ejecucion. Ejecuta el proyecto (Play) para ver la salida del juego."
                    : "Ningun evento coincide con los filtros activos.";
                font->draw_text(
                    p_geometry,
                    Vector2(std::floor(inner.position.x + 8.0f), std::floor(inner.position.y + 8.0f)),
                    empty_msg,
                    EditorTheme::TEXT_DISABLED * mod
                );
            } else {
                float line_h = font->get_line_height();
                float pad_top = 4.0f;
                size_t first_row = static_cast<size_t>(std::max(0.0f, std::floor((scroll_y - pad_top) / ROW_HEIGHT)));
                size_t vis_count = static_cast<size_t>(std::ceil(inner.size.y / ROW_HEIGHT)) + 2;
                size_t last_row  = std::min(visible_indices.size(), first_row + vis_count);

                for (size_t row = first_row; row < last_row; ++row) {
                    const LogEntry& e = all_entries[visible_indices[row]];
                    float y = inner.position.y + pad_top + static_cast<float>(row) * ROW_HEIGHT - scroll_y;
                    float text_y = std::floor(y + (ROW_HEIGHT - line_h) * 0.5f);

                    if (e.level == LogLevel::Error) {
                        p_geometry->draw_rect(Rect2(inner.position.x, y, inner.size.x, ROW_HEIGHT),
                                              Color(0.35f, 0.10f, 0.12f, 0.35f) * mod, true);
                    } else if (e.level == LogLevel::Warning) {
                        p_geometry->draw_rect(Rect2(inner.position.x, y, inner.size.x, ROW_HEIGHT),
                                              Color(0.35f, 0.28f, 0.08f, 0.28f) * mod, true);
                    }

                    std::string line_text = "[" + e.timestamp + "] [" +
                                            Logger::channel_to_string(e.channel) + "] " + e.message;
                    font->draw_text(
                        p_geometry,
                        Vector2(std::floor(inner.position.x + 8.0f), text_y),
                        line_text,
                        _color_for_level(e.level) * mod
                    );
                }
            }
        }

        // barra de desplazamiento vertical minimalista
        if (max_scroll_y > 0.5f && inner.size.y > 24.0f) {
            float total_h = static_cast<float>(visible_indices.size()) * ROW_HEIGHT + 8.0f;
            float thumb_h = std::max(20.0f, inner.size.y * (inner.size.y / total_h));
            float ratio   = scroll_y / max_scroll_y;
            float thumb_y = inner.position.y + ratio * (inner.size.y - thumb_h);
            Rect2 thumb(inner.position.x + inner.size.x - 6.0f, std::floor(thumb_y), 4.0f, std::floor(thumb_h));
            p_geometry->draw_rect(thumb, EditorTheme::BORDER_MUTED * mod, true);
        }

        p_geometry->pop_clip_rect();
    }

private:
    static constexpr float ROW_HEIGHT = 18.0f;
    static constexpr size_t MAX_LINES = 2000;

    std::vector<LogEntry> all_entries;
    std::vector<size_t> visible_indices;
    float scroll_y = 0.0f;
    float max_scroll_y = 0.0f;

    bool _matches_filter(const LogEntry& p_entry) const {
        if (p_entry.level == LogLevel::Error && !show_errors) return false;
        if (p_entry.level == LogLevel::Warning && !show_warnings) return false;
        if (p_entry.level != LogLevel::Error && p_entry.level != LogLevel::Warning && !show_info) return false;

        if (!search_lower.empty()) {
            std::string hay = to_lower_copy(p_entry.message);
            if (hay.find(search_lower) == std::string::npos) return false;
        }
        return true;
    }

    void _recompute_scroll_bounds() {
        float view_h = std::max(1.0f, get_size().y - 2.0f);
        float total_h = static_cast<float>(visible_indices.size()) * ROW_HEIGHT + 8.0f;
        max_scroll_y = std::max(0.0f, total_h - view_h);
        scroll_y = std::clamp(scroll_y, 0.0f, max_scroll_y);
    }

    static Color _color_for_level(LogLevel p_level) {
        switch (p_level) {
            case LogLevel::Error:   return EditorTheme::DETAIL_RED;
            case LogLevel::Warning: return EditorTheme::DETAIL_YELLOW;
            case LogLevel::Success: return EditorTheme::DETAIL_GREEN;
            case LogLevel::Debug:
            case LogLevel::Trace:   return EditorTheme::TEXT_SECONDARY;
            default:                return EditorTheme::TEXT_MAIN;
        }
    }
};

void DebuggerLogView::_bind_methods() {}

/*ciclo de vida del dock*/

DebuggerDock::DebuggerDock(const String& p_title)
    : EditorDock(p_title, "") {
    set_clip_contents(true);
    clear_placeholder();
    _build_ui();

    // carga historial previo de los canales de ejecucion y se suscribe en vivo
    std::vector<LogEntry> initial;
    for (const LogEntry& e : Logger::get().get_entries()) {
        if (!_accepts_channel(e.channel)) continue;
        initial.push_back(e);
        if (e.level == LogLevel::Error)        error_count++;
        else if (e.level == LogLevel::Warning) warning_count++;
        else                                   info_count++;
    }
    if (log_view && !initial.empty()) {
        log_view->append_entries(initial);
    }
    _update_filter_buttons();

    listener_id = Logger::get().add_listener([this](const LogEntry& p_entry) {
        if (!_accepts_channel(p_entry.channel)) return;
        {
            std::lock_guard<std::mutex> lock(pending_mutex);
            pending_entries.push_back(p_entry);
        }
        // despierta el bucle de eventos en modo de bajo consumo para refrescar al instante
        RenderingGlobal::get().request_wakeup();
    });
}

DebuggerDock::~DebuggerDock() {
    if (listener_id != 0) {
        Logger::get().remove_listener(listener_id);
        listener_id = 0;
    }
}

/*construccion de interfaz*/

void DebuggerDock::_build_ui() {
    if (!content_vbox) return;
    content_vbox->set_separation(4.0f);

    toolbar_clip = new Interface("DebuggerToolbarClip");
    toolbar_clip->set_clip_contents(true);
    toolbar_clip->set_h_size_flags(Interface::SizeFlags::ExpandFill);
    toolbar_clip->set_custom_minimum_size(Vector2(0.0f, 26.0f));
    content_vbox->add_child(toolbar_clip);

    toolbar_hbox = new HBoxContainer("DebuggerToolbar");
    toolbar_hbox->set_separation(4.0f);
    toolbar_clip->add_child(toolbar_hbox);

    // barra de busqueda en vivo
    search_edit = new LineEdit("DebuggerSearchEdit");
    search_edit->set_font(FontResource::get_default_font(12));
    search_edit->set_placeholder_text("Filtrar salida del juego...");
    search_edit->set_style_normal(EditorTheme::input_normal());
    search_edit->set_style_focus(EditorTheme::input_focus());
    search_edit->set_h_size_flags(Interface::SizeFlags::ExpandFill);
    search_edit->set_custom_minimum_size(Vector2(110.0f, 26.0f));
    toolbar_hbox->add_child(search_edit);

    auto make_btn = [this](const String& p_id, const String& p_text, float p_w) {
        Button* b = new Button(p_id);
        b->set_font(FontResource::get_default_font(12));
        b->set_text(p_text);
        b->set_custom_minimum_size(Vector2(p_w, 26.0f));
        toolbar_hbox->add_child(b);
        return b;
    };

    btn_errors     = make_btn("DbgBtnErrors",     "Err (0)",     74.0f);
    btn_warnings   = make_btn("DbgBtnWarnings",   "Warn (0)",    80.0f);
    btn_info       = make_btn("DbgBtnInfo",       "Info (0)",    76.0f);
    btn_autoscroll = make_btn("DbgBtnAutoScroll", "Auto-scroll", 86.0f);
    btn_clear      = make_btn("DbgBtnClear",      "Vaciar",      60.0f);

    log_view = new DebuggerLogView("DebuggerLogView");
    log_view->auto_scroll = auto_scroll;
    log_view->set_h_size_flags(Interface::SizeFlags::ExpandFill);
    log_view->set_v_size_flags(Interface::SizeFlags::ExpandFill);
    content_vbox->add_child(log_view);

    /*eventos*/

    search_edit->connect("text_changed", [this](const std::vector<Variant>&) {
        if (search_edit) set_filter_text(search_edit->get_text());
    });

    btn_errors->set_on_pressed([this]() {
        show_errors = !show_errors;
        _apply_filters_to_view();
        _update_filter_buttons();
    });

    btn_warnings->set_on_pressed([this]() {
        show_warnings = !show_warnings;
        _apply_filters_to_view();
        _update_filter_buttons();
    });

    btn_info->set_on_pressed([this]() {
        show_info = !show_info;
        _apply_filters_to_view();
        _update_filter_buttons();
    });

    btn_autoscroll->set_on_pressed([this]() {
        auto_scroll = !auto_scroll;
        if (log_view) log_view->auto_scroll = auto_scroll;
        _update_filter_buttons();
    });

    btn_clear->set_on_pressed([this]() { clear_output(); });

    _update_filter_buttons();
}

/*control de salida y filtros*/

void DebuggerDock::clear_output() {
    Logger::get().clear_channel(LogChannel::Debugger);
    Logger::get().clear_channel(LogChannel::Engine);
    Logger::get().clear_channel(LogChannel::Script);
    {
        std::lock_guard<std::mutex> lock(pending_mutex);
        pending_entries.clear();
    }
    error_count = 0;
    warning_count = 0;
    info_count = 0;
    if (log_view) {
        log_view->clear_entries();
    }
    _update_filter_buttons();
}

void DebuggerDock::set_filter_text(const String& p_text) {
    if (!log_view) return;
    log_view->search_lower = to_lower_copy(p_text);
    log_view->rebuild_filter();
}

void DebuggerDock::_apply_filters_to_view() {
    if (!log_view) return;
    log_view->show_errors   = show_errors;
    log_view->show_warnings = show_warnings;
    log_view->show_info     = show_info;
    log_view->rebuild_filter();
}

/*procesamiento y layout*/

void DebuggerDock::_process(float p_delta) {
    EditorDock::_process(p_delta);
    _update_responsive_layout();

    // drena eventos de ejecucion desde otros hilos hacia la vista principal
    std::vector<LogEntry> batch;
    {
        std::lock_guard<std::mutex> lock(pending_mutex);
        if (!pending_entries.empty()) {
            batch.swap(pending_entries);
        }
    }

    if (!batch.empty()) {
        for (const LogEntry& e : batch) {
            if (e.level == LogLevel::Error)        error_count++;
            else if (e.level == LogLevel::Warning) warning_count++;
            else                                   info_count++;
        }
        if (log_view) {
            log_view->append_entries(batch);
        }
        _update_filter_buttons();
        queue_redraw();
        RenderingGlobal::get().request_wakeup();
    }
}

void DebuggerDock::_update_responsive_layout() {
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

void DebuggerDock::_update_filter_buttons() {
    if (btn_errors) {
        btn_errors->set_text("Err (" + std::to_string(error_count) + ")");
        _apply_toolbar_btn(btn_errors, show_errors, Color(0.32f, 0.11f, 0.14f, 1.0f), EditorTheme::DETAIL_RED);
    }
    if (btn_warnings) {
        btn_warnings->set_text("Warn (" + std::to_string(warning_count) + ")");
        _apply_toolbar_btn(btn_warnings, show_warnings, EditorTheme::DETAIL_YELLOW_DIM, EditorTheme::DETAIL_YELLOW);
    }
    if (btn_info) {
        btn_info->set_text("Info (" + std::to_string(info_count) + ")");
        _apply_toolbar_btn(btn_info, show_info, EditorTheme::ACCENT_DARK, EditorTheme::ACCENT_MID);
    }
    if (btn_autoscroll) {
        _apply_toolbar_btn(btn_autoscroll, auto_scroll, EditorTheme::ACCENT_DARK, EditorTheme::ACCENT_MID);
    }
    if (btn_clear) {
        _apply_toolbar_btn(btn_clear, false, EditorTheme::ACCENT_DARK, EditorTheme::ACCENT_MID);
    }
}

bool DebuggerDock::_accepts_channel(LogChannel p_channel) {
    return p_channel == LogChannel::Debugger ||
           p_channel == LogChannel::Engine ||
           p_channel == LogChannel::Script;
}

void DebuggerDock::_apply_toolbar_btn(Button* p_btn, bool p_active, const Color& p_accent_bg, const Color& p_accent_border) {
    if (!p_btn) return;

    static Ref<StyleBox> idle_normal  = EditorTheme::make_flat(Color(0.11f, 0.13f, 0.17f, 1.0f), EditorTheme::BORDER_SUBTLE, 1.0f, 4.0f);
    static Ref<StyleBox> idle_hover   = EditorTheme::make_flat(EditorTheme::SURFACE_HOVER, EditorTheme::ACCENT_MID, 1.0f, 4.0f);
    static Ref<StyleBox> idle_pressed = EditorTheme::make_flat(EditorTheme::SURFACE_ACTIVE, EditorTheme::ACCENT_LIGHT, 1.0f, 4.0f);

    if (p_active) {
        p_btn->set_style_normal(EditorTheme::make_flat(p_accent_bg, p_accent_border, 1.0f, 4.0f));
        p_btn->set_style_hover(EditorTheme::make_flat(p_accent_bg.lightened(0.12f), p_accent_border, 1.0f, 4.0f));
        p_btn->set_style_pressed(EditorTheme::make_flat(p_accent_border, EditorTheme::TEXT_MAIN, 1.0f, 4.0f));
    } else {
        p_btn->set_style_normal(idle_normal);
        p_btn->set_style_hover(idle_hover);
        p_btn->set_style_pressed(idle_pressed);
    }
    p_btn->set_style_disabled(EditorTheme::button_disabled());
    p_btn->set_style_focus(EditorTheme::button_focus());
}

/*registro de clase*/

void DebuggerDock::_bind_methods() {}