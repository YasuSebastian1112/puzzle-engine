// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "editor/docks/editor_dock.h"
#include "editor/editor_undo_redo.h"

class HBoxContainer;
class Button;
class HistoryListView;

class HistoryDock : public EditorDock {
    CLASS_TYPE(HistoryDock, EditorDock);

public:
    /*ciclo de vida*/
    HistoryDock(const String& p_title = "Historial");
    virtual ~HistoryDock() override = default;

    virtual void _process(float p_delta) override;

    /*vinculacion con el historial activo*/
    void set_undo_redo(EditorUndoRedo* p_undo_redo);
    EditorUndoRedo* get_undo_redo() const { return undo_redo; }
    void refresh();

private:
    /*nodos de interfaz*/
    Interface* toolbar_clip = nullptr;
    HBoxContainer* toolbar_hbox = nullptr;
    Button* btn_undo = nullptr;
    Button* btn_redo = nullptr;
    Button* btn_clear = nullptr;

    HistoryListView* list_view = nullptr;

    /*estado interno*/
    EditorUndoRedo* undo_redo = nullptr;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);

    /*metodos internos*/
    void _build_ui();
    void _update_responsive_layout();
    void _update_buttons_state();

    static void _apply_toolbar_btn(Button* p_btn);
};