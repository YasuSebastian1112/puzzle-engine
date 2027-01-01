// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/object.h"
#include "core/color.h"
#include "core/mathematics/math_2d.h"
#include <cstdint>
#include <functional>
#include <utility>
#include <vector>

/*tipos de campo soportados por la ventana automatica*/

enum class SettingType : uint8_t {
    String,
    Int,
    Float,
    Bool,
    Color,
    Vector2,
    Enum,
    FilePath,
    DirPath
};

/*definicion declarativa de una opcion de configuracion*/

struct SettingDef {
    String section;
    String section_label;
    String key;
    String label;
    SettingType type = SettingType::String;
    String default_value;

    // limites numericos opcionales (Int / Float)
    float min_value = -1000000.0f;
    float max_value =  1000000.0f;
    float step      = 1.0f;

    // opciones para Enum (enum_as_string=true guarda el texto, false guarda el indice entero)
    std::vector<String> enum_options;
    bool enum_as_string = false;

    // filtro de extension para FilePath (ej. "*.pzs" o "*.png;*.jpg")
    String file_filter;
};

/*esquema completo de configuracion desacoplado de la interfaz*/

struct ConfigSchema {
    String title = "Configuracion";
    std::vector<SettingDef> items;

    // puente hacia el almacenamiento real (ProjectSettings o EditorSettings)
    std::function<String(const String& p_section, const String& p_key, const String& p_default)> get_value;
    std::function<void(const String& p_section, const String& p_key, const String& p_value)> set_value;
    std::function<bool()> save;

    /*utilidades de registro*/

    void add_string(const String& p_sec, const String& p_sec_lbl, const String& p_key, const String& p_lbl, const String& p_def = "") {
        SettingDef d;
        d.section = p_sec; d.section_label = p_sec_lbl; d.key = p_key; d.label = p_lbl;
        d.type = SettingType::String; d.default_value = p_def;
        items.push_back(std::move(d));
    }

    void add_int(const String& p_sec, const String& p_sec_lbl, const String& p_key, const String& p_lbl, int p_def, int p_min = -1000000, int p_max = 1000000) {
        SettingDef d;
        d.section = p_sec; d.section_label = p_sec_lbl; d.key = p_key; d.label = p_lbl;
        d.type = SettingType::Int; d.default_value = std::to_string(p_def);
        d.min_value = static_cast<float>(p_min); d.max_value = static_cast<float>(p_max); d.step = 1.0f;
        items.push_back(std::move(d));
    }

    void add_float(const String& p_sec, const String& p_sec_lbl, const String& p_key, const String& p_lbl, float p_def, float p_min = -1000000.0f, float p_max = 1000000.0f, float p_step = 0.1f) {
        SettingDef d;
        d.section = p_sec; d.section_label = p_sec_lbl; d.key = p_key; d.label = p_lbl;
        d.type = SettingType::Float; d.default_value = std::to_string(p_def);
        d.min_value = p_min; d.max_value = p_max; d.step = p_step;
        items.push_back(std::move(d));
    }

    void add_bool(const String& p_sec, const String& p_sec_lbl, const String& p_key, const String& p_lbl, bool p_def) {
        SettingDef d;
        d.section = p_sec; d.section_label = p_sec_lbl; d.key = p_key; d.label = p_lbl;
        d.type = SettingType::Bool; d.default_value = p_def ? "true" : "false";
        items.push_back(std::move(d));
    }

    void add_color(const String& p_sec, const String& p_sec_lbl, const String& p_key, const String& p_lbl, const Color& p_def) {
        SettingDef d;
        d.section = p_sec; d.section_label = p_sec_lbl; d.key = p_key; d.label = p_lbl;
        d.type = SettingType::Color;
        d.default_value = std::to_string(p_def.r) + " " + std::to_string(p_def.g) + " " +
                          std::to_string(p_def.b) + " " + std::to_string(p_def.a);
        items.push_back(std::move(d));
    }

    void add_vector2(const String& p_sec, const String& p_sec_lbl, const String& p_key, const String& p_lbl, const Vector2& p_def) {
        SettingDef d;
        d.section = p_sec; d.section_label = p_sec_lbl; d.key = p_key; d.label = p_lbl;
        d.type = SettingType::Vector2;
        d.default_value = std::to_string(p_def.x) + " " + std::to_string(p_def.y);
        items.push_back(std::move(d));
    }

    void add_enum(const String& p_sec, const String& p_sec_lbl, const String& p_key, const String& p_lbl,
                  const std::vector<String>& p_options, const String& p_def, bool p_as_string = false) {
        SettingDef d;
        d.section = p_sec; d.section_label = p_sec_lbl; d.key = p_key; d.label = p_lbl;
        d.type = SettingType::Enum; d.enum_options = p_options;
        d.default_value = p_def; d.enum_as_string = p_as_string;
        items.push_back(std::move(d));
    }

    void add_file_path(const String& p_sec, const String& p_sec_lbl, const String& p_key, const String& p_lbl,
                       const String& p_def = "", const String& p_filter = "*.*") {
        SettingDef d;
        d.section = p_sec; d.section_label = p_sec_lbl; d.key = p_key; d.label = p_lbl;
        d.type = SettingType::FilePath; d.default_value = p_def; d.file_filter = p_filter;
        items.push_back(std::move(d));
    }

    void add_dir_path(const String& p_sec, const String& p_sec_lbl, const String& p_key, const String& p_lbl, const String& p_def = "") {
        SettingDef d;
        d.section = p_sec; d.section_label = p_sec_lbl; d.key = p_key; d.label = p_lbl;
        d.type = SettingType::DirPath; d.default_value = p_def;
        items.push_back(std::move(d));
    }

    // retorna las secciones unicas preservando el orden de registro: {id, etiqueta}
    std::vector<std::pair<String, String>> get_sections() const {
        std::vector<std::pair<String, String>> out;
        for (const auto& item : items) {
            bool exists = false;
            for (const auto& sec : out) {
                if (sec.first == item.section) { exists = true; break; }
            }
            if (!exists) {
                out.emplace_back(item.section, item.section_label.empty() ? item.section : item.section_label);
            }
        }
        return out;
    }
};