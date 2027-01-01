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

    // retorna el tamano minimo requerido por el contenedor (sobrescribible por subclases)
    virtual Vector2 get_minimum_size() const override;
    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*ordenamiento y layout*/

    // marca el layout como sucio y propaga la notificacion hacia contenedores ancestros
    void queue_sort();

    // ejecuta _sort_children() de inmediato y actualiza las metricas cacheadas del contenedor
    void sort_children();

    // ajusta posicion y tamano de un hijo dentro de la celda respetando sus size_flags
    void fit_child_in_rect(Interface* p_child, const Rect2& p_rect);

    // indica si un contenedor esta aplicando layout activamente (permite a fit_child_in_rect mover hijos)
    static bool is_sorting_children() { return s_sorting_depth > 0; }

protected:
    /*metodos internos*/

    // hook virtual implementado por cada contenedor concreto (boxcontainer, splitcontainer, etc.)
    virtual void _sort_children();

    // recolecta los hijos interface visibles que no operan como nodos top_level
    std::vector<Interface*> get_visible_children() const;

private:
    /*estado interno*/
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);
    Vector2 last_min_size = Vector2(-1.0f, -1.0f);
    size_t last_child_count = 0;
    bool pending_sort = true;

    static int s_sorting_depth;

    // avisa al container padre (si existe) para que tambien reordene su layout
    void _notify_parent_container();

    // sincroniza tamano minimo, detecta cambios de hijos y reordena cuando corresponde
    void _check_and_sort();
};