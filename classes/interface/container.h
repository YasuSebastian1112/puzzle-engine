// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/interface/interface.h"
#include <vector>

class Container : public Interface {
    CLASS_TYPE(Container, Interface);

public:
    /*ciclo de vida*/
    Container(const String& p_name = "Container");
    virtual ~Container() override = default;

    virtual Vector2 get_minimum_size() const override;
    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*ordenamiento y layout*/
    void queue_sort();
    void sort_children();
    void fit_child_in_rect(Interface* p_child, const Rect2& p_rect);

protected:
    /*metodos internos*/
    virtual void _sort_children();
    std::vector<Interface*> get_visible_children() const;

private:
    /*estado interno*/
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);
    Vector2 last_min_size = Vector2(-1.0f, -1.0f);
    size_t last_child_count = 0;
    bool pending_sort = true;

    void _notify_parent_container();
    void _check_and_sort();
};