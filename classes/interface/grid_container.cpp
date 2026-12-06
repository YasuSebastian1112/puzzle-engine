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

GridContainer::GridContainer(const String& p_name)
    : Container(p_name) {
}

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

Vector2 GridContainer::get_minimum_size() const {
    auto children = get_visible_children();
    if (children.empty()) return Vector2(0.0f, 0.0f);

    int cols = std::max(1, columns);
    int rows = static_cast<int>((children.size() + cols - 1) / cols);

    std::vector<float> col_widths(cols, 0.0f);
    std::vector<float> row_heights(rows, 0.0f);

    for (size_t i = 0; i < children.size(); ++i) {
        int c = static_cast<int>(i) % cols;
        int r = static_cast<int>(i) / cols;
        Vector2 min_sz = children[i]->get_minimum_size();
        col_widths[c]  = std::max(col_widths[c],  min_sz.x);
        row_heights[r] = std::max(row_heights[r], min_sz.y);
    }

    float total_w = 0.0f;
    for (int c = 0; c < cols; ++c) {
        total_w += col_widths[c];
        if (c > 0) total_w += h_separation;
    }

    float total_h = 0.0f;
    for (int r = 0; r < rows; ++r) {
        total_h += row_heights[r];
        if (r > 0) total_h += v_separation;
    }

    return Vector2(total_w, total_h);
}

void GridContainer::_sort_children() {
    auto children = get_visible_children();
    if (children.empty()) return;

    int cols = std::max(1, columns);
    int rows = static_cast<int>((children.size() + cols - 1) / cols);

    std::vector<float> col_widths(cols, 0.0f);
    std::vector<float> row_heights(rows, 0.0f);

    for (size_t i = 0; i < children.size(); ++i) {
        int c = static_cast<int>(i) % cols;
        int r = static_cast<int>(i) / cols;
        Vector2 min_sz = children[i]->get_minimum_size();
        col_widths[c]  = std::max(col_widths[c],  min_sz.x);
        row_heights[r] = std::max(row_heights[r], min_sz.y);
    }

    // Calcular posiciones acumuladas de cada columna y fila
    std::vector<float> col_x(cols, 0.0f);
    for (int c = 1; c < cols; ++c) {
        col_x[c] = col_x[c - 1] + col_widths[c - 1] + h_separation;
    }

    std::vector<float> row_y(rows, 0.0f);
    for (int r = 1; r < rows; ++r) {
        row_y[r] = row_y[r - 1] + row_heights[r - 1] + v_separation;
    }

    for (size_t i = 0; i < children.size(); ++i) {
        int c = static_cast<int>(i) % cols;
        int r = static_cast<int>(i) / cols;
        fit_child_in_rect(children[i], Rect2(col_x[c], row_y[r], col_widths[c], row_heights[r]));
    }
}

void GridContainer::_bind_methods() {
    ClassDB::add_property("columns", &GridContainer::set_columns, &GridContainer::get_columns);
    ClassDB::add_property("h_separation", &GridContainer::set_h_separation, &GridContainer::get_h_separation);
    ClassDB::add_property("v_separation", &GridContainer::set_v_separation, &GridContainer::get_v_separation);
}