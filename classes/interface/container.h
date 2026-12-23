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

    // Retorna el tamano minimo requerido por el contenedor (sobrescribible por subclases)
    virtual Vector2 get_minimum_size() const override;
    virtual void _process(float p_delta) override;
    virtual void _draw(RenderingGeometry* p_geometry) override;

    /*ordenamiento y layout*/

    // Marca el layout como sucio y propaga la notificacion hacia contenedores ancestros
    void queue_sort();

    // Ejecuta _sort_children() de inmediato y actualiza las metricas cacheadas del contenedor
    void sort_children();

    // Ajusta posicion y tamano de un hijo bloqueando su rotacion local y anclandolo a TopLeft
    void fit_child_in_rect(Interface* p_child, const Rect2& p_rect);

protected:
    /*metodos internos*/

    // Hook virtual implementado por cada contenedor concreto (BoxContainer, SplitContainer, etc.)
    virtual void _sort_children();

    // Recolecta los hijos Interface visibles que no operan como nodos top_level
    std::vector<Interface*> get_visible_children() const;

private:
    /*estado interno*/
    Vector2 last_layout_size = Vector2(-1.0f, -1.0f);
    size_t last_child_count = 0;
    bool pending_sort = true;

    // Avisa al Container padre (si existe) para que tambien reordene su layout
    void _notify_parent_container();

    // Verifica cambios estructurales o de tamano sin disparar get_minimum_size() recursivamente
    void _check_and_sort();
};
