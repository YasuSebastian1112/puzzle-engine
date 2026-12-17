// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "grid_container.h"
#include "core/class_db.h"
#include <algorithm>
#include <vector>

/*ciclo de vida*/

GridContainer::GridContainer(const String& p_name)
    : Container(p_name) {
}

/*propiedades*/

void GridContainer::set_columns(int p_columns) {
    int clamped = std::max(1, p_columns);
    if (columns != clamped) {
        columns = clamped;
        queue_sort();
    }
}

void GridContainer::set_h_separation(float p_sep) {
    if (h_separation != p_sep) {
        h_separation = p_sep;
        queue_sort();
    }
}

void GridContainer::set_v_separation(float p_sep) {
    if (v_separation != p_sep) {
        v_separation = p_sep;
        queue_sort();
    }
}

/*layout*/

Vector2 GridContainer::get_minimum_size() const {
    auto children = get_visible_children();
    if (children.empty()) return get_custom_minimum_size();

    int cols = std::max(1, columns);
    int rows = static_cast<int>((children.size() + static_cast<size_t>(cols) - 1) / static_cast<size_t>(cols));

    std::vector<float> col_widths(static_cast<size_t>(cols), 0.0f);
    std::vector<float> row_heights(static_cast<size_t>(rows), 0.0f);

    // Determina el ancho maximo por columna y el alto maximo por fila
    for (size_t i = 0; i < children.size(); ++i) {
        size_t c = i % static_cast<size_t>(cols);
        size_t r = i / static_cast<size_t>(cols);
        Vector2 min_sz = children[i]->get_minimum_size();
        col_widths[c]  = std::max(col_widths[c],  min_sz.x);
        row_heights[r] = std::max(row_heights[r], min_sz.y);
    }

    float total_w = (cols > 1) ? static_cast<float>(cols - 1) * h_separation : 0.0f;
    for (float w : col_widths) total_w += w;

    float total_h = (rows > 1) ? static_cast<float>(rows - 1) * v_separation : 0.0f;
    for (float h : row_heights) total_h += h;

    Vector2 custom = get_custom_minimum_size();
    return Vector2(std::max(total_w, custom.x), std::max(total_h, custom.y));
}

void GridContainer::_sort_children() {
    auto children = get_visible_children();
    if (children.empty()) return;

    int cols = std::max(1, columns);
    int rows = static_cast<int>((children.size() + static_cast<size_t>(cols) - 1) / static_cast<size_t>(cols));

    std::vector<float> col_widths(static_cast<size_t>(cols), 0.0f);
    std::vector<float> row_heights(static_cast<size_t>(rows), 0.0f);

    for (size_t i = 0; i < children.size(); ++i) {
        size_t c = i % static_cast<size_t>(cols);
        size_t r = i / static_cast<size_t>(cols);
        Vector2 min_sz = children[i]->get_minimum_size();
        col_widths[c]  = std::max(col_widths[c],  min_sz.x);
        row_heights[r] = std::max(row_heights[r], min_sz.y);
    }

    // Calcula coordenadas acumuladas de inicio para cada columna y fila
    std::vector<float> col_x(static_cast<size_t>(cols), 0.0f);
    for (int c = 1; c < cols; ++c) {
        col_x[c] = col_x[c - 1] + col_widths[c - 1] + h_separation;
    }

    std::vector<float> row_y(static_cast<size_t>(rows), 0.0f);
    for (int r = 1; r < rows; ++r) {
        row_y[r] = row_y[r - 1] + row_heights[r - 1] + v_separation;
    }

    for (size_t i = 0; i < children.size(); ++i) {
        size_t c = i % static_cast<size_t>(cols);
        size_t r = i / static_cast<size_t>(cols);
        fit_child_in_rect(children[i], Rect2(col_x[c], row_y[r], col_widths[c], row_heights[r]));
    }
}

/*registro de clase*/

void GridContainer::_bind_methods() {
    ClassDB::add_property("columns",      &GridContainer::set_columns,      &GridContainer::get_columns);
    ClassDB::add_property("h_separation", &GridContainer::set_h_separation, &GridContainer::get_h_separation);
    ClassDB::add_property("v_separation", &GridContainer::set_v_separation, &GridContainer::get_v_separation);
}