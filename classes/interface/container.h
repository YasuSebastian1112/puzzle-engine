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
    Container(const String& p_name = "Container");
    virtual ~Container() override = default;

    // Solicita recalcular el layout de los hijos en el siguiente frame/dibujado
    void queue_sort();

    // Fuerza el recálculo inmediato del layout
    void sort_children();

    // Posiciona y redimensiona un hijo respetando su tamaño mínimo y limpiando sus anclas
    void fit_child_in_rect(Interface* p_child, const Rect2& p_rect);

    virtual Vector2 get_minimum_size() const override;
    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

protected:
    // Método virtual que sobrescriben VBoxContainer, HBoxContainer, GridContainer, etc.
    virtual void _sort_children();

    // Helper para obtener todos los hijos de tipo Interface que estén visibles
    std::vector<Interface*> get_visible_children() const;

private:
    bool pending_sort = true;
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);
    size_t last_child_count = 0;

    void _check_and_sort();
};