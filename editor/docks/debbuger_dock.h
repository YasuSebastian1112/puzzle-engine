// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "editor/docks/editor_dock.h"
#include "platform/logger.h"
#include <mutex>
#include <vector>

class HBoxContainer;
class Button;
class LineEdit;
class DebuggerLogView;

class DebuggerDock : public EditorDock {
    CLASS_TYPE(DebuggerDock, EditorDock);

public:
    /*ciclo de vida*/
    DebuggerDock(const String& p_title = "Depurador");
    virtual ~DebuggerDock() override;

    virtual void _process(float p_delta) override;

    /*control de salida y filtros*/
    void clear_output();
    void set_filter_text(const String& p_text);

private:
    /*nodos de interfaz*/
    Interface* toolbar_clip = nullptr;
    HBoxContainer* toolbar_hbox = nullptr;
    LineEdit* search_edit = nullptr;
    Button* btn_errors = nullptr;
    Button* btn_warnings = nullptr;
    Button* btn_info = nullptr;
    Button* btn_autoscroll = nullptr;
    Button* btn_clear = nullptr;

    DebuggerLogView* log_view = nullptr;

    /*estado de sincronizacion y filtros*/
    Logger::ListenerId listener_id = 0;
    std::mutex pending_mutex;
    std::vector<LogEntry> pending_entries;

    bool show_errors = true;
    bool show_warnings = true;
    bool show_info = true;
    bool auto_scroll = true;

    size_t error_count = 0;
    size_t warning_count = 0;
    size_t info_count = 0;

    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);

    /*metodos internos*/
    void _build_ui();
    void _update_responsive_layout();
    void _update_filter_buttons();
    void _apply_filters_to_view();

    static bool _accepts_channel(LogChannel p_channel);
    static void _apply_toolbar_btn(Button* p_btn, bool p_active, const Color& p_accent_bg, const Color& p_accent_border);
};