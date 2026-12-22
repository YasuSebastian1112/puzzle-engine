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
    const size_t total_children = get_child_count();
    size_t visible_count = 0;
    for (size_t i = 0; i < total_children; ++i) {
        const Interface* child = Object::cast_to<Interface>(get_child(i));
        if (child && child->is_visible() && !child->is_top_level()) {
            visible_count++;
        }
    }

    if (visible_count == 0) return get_custom_minimum_size();

    size_t cols = static_cast<size_t>(std::max(1, columns));
    size_t rows = (visible_count + cols - 1) / cols;

    std::vector<float> col_widths(cols, 0.0f);
    std::vector<float> row_heights(rows, 0.0f);

    // Determina el ancho maximo por columna y el alto maximo por fila sin reservar vector de hijos
    size_t idx = 0;
    for (size_t i = 0; i < total_children; ++i) {
        const Interface* child = Object::cast_to<Interface>(get_child(i));
        if (!child || !child->is_visible() || child->is_top_level()) continue;

        size_t c = idx % cols;
        size_t r = idx / cols;
        Vector2 min_sz = child->get_minimum_size();
        col_widths[c]  = std::max(col_widths[c],  min_sz.x);
        row_heights[r] = std::max(row_heights[r], min_sz.y);
        idx++;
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

    size_t cols = static_cast<size_t>(std::max(1, columns));
    size_t rows = (children.size() + cols - 1) / cols;

    std::vector<float> col_widths(cols, 0.0f);
    std::vector<float> row_heights(rows, 0.0f);

    for (size_t i = 0; i < children.size(); ++i) {
        size_t c = i % cols;
        size_t r = i / cols;
        Vector2 min_sz = children[i]->get_minimum_size();
        col_widths[c]  = std::max(col_widths[c],  min_sz.x);
        row_heights[r] = std::max(row_heights[r], min_sz.y);
    }

    // Posiciona cada celda acumulando coordenadas de inicio al vuelo sin vectores extra
    float cur_y = 0.0f;
    for (size_t r = 0; r < rows; ++r) {
        float cur_x = 0.0f;
        for (size_t c = 0; c < cols; ++c) {
            size_t idx = r * cols + c;
            if (idx >= children.size()) break;

            fit_child_in_rect(children[idx], Rect2(cur_x, cur_y, col_widths[c], row_heights[r]));
            cur_x += col_widths[c] + h_separation;
        }
        cur_y += row_heights[r] + v_separation;
    }
}

/*registro de clase*/

void GridContainer::_bind_methods() {
    ClassDB::add_property_group<GridContainer>("GridContainer");
    ClassDB::add_property("columns",      &GridContainer::set_columns,      &GridContainer::get_columns);
    ClassDB::add_property("h_separation", &GridContainer::set_h_separation, &GridContainer::get_h_separation);
    ClassDB::add_property("v_separation", &GridContainer::set_v_separation, &GridContainer::get_v_separation);
}