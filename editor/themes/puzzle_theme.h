// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "core/color.h"
#include <cstdint>

namespace PuzzleTheme {

/*utilidad de color*/

// Convierte componentes RGB (0..255) a Color normalizado
inline Color rgb(uint8_t p_r, uint8_t p_g, uint8_t p_b, float p_a = 1.0f) {
    return Color(
        static_cast<float>(p_r) / 255.0f,
        static_cast<float>(p_g) / 255.0f,
        static_cast<float>(p_b) / 255.0f,
        p_a
    );
}

/*tipos de token para resaltado de sintaxis (.pzl / .pzs)*/

enum class TokenType {
    Default,
    Section,          // Encabezados de bloque: [project], [node], [scene], [resource], [connection]
    NodeType,         // Clases del motor: Node2D, Camera2D, Button, PanelContainer
    Property,         // Claves de propiedades: position, size, main_scene, window_size
    ResourcePath,     // Rutas virtuales del proyecto: res://scenes/main.pzs
    TypeConstructor,  // Constructores de variantes: Vector2, Rect2, Color, Size2i
    Boolean,          // Literales booleanos: true, false
    Number,           // Literales numericos: 1280, 720, 0.5, -16
    String,           // Cadenas entre comillas: "PuzzleGame", "Player"
    Comment,          // Comentarios de linea: # ... o ; ...
    Operator,         // Asignacion y separadores clave-valor: =, :
    Punctuation,      // Corchetes, parentesis y comas: [, ], (, ), ,
    Error             // Entradas invalidas o bloques mal formados
};

/*superficie del editor de codigo*/

inline const Color EDITOR_BG         = rgb(12,  14,  19);         // Fondo casi negro para contraste maximo
inline const Color GUTTER_BG         = rgb(9,   11,  15);         // Fondo de la columna de numeros de linea
inline const Color LINE_NUMBER       = rgb(92,  106, 130);        // Numeros de linea inactivos
inline const Color LINE_NUMBER_ACT   = rgb(255, 255, 255);        // Numero de la linea actual
inline const Color CURRENT_LINE_BG   = rgb(28,  34,  48, 0.85f);  // Resaltado de la linea activa
inline const Color SELECTION_BG      = rgb(0,   110, 255, 0.45f); // Fondo de seleccion de texto
inline const Color CARET             = rgb(255, 255, 255);        // Cursor de escritura

/*paleta de sintaxis puzzle (.pzl / .pzs - saturacion maxima / neon)*/

inline const Color TEXT_DEFAULT      = rgb(240, 245, 255);        // Texto general
inline const Color SECTION           = rgb(255, 240, 0);          // Amarillo neon: [project], [node], [connection]
inline const Color NODE_TYPE         = rgb(0,   255, 240);        // Cian electrico: nombres de clases/nodos del motor
inline const Color PROPERTY          = rgb(0,   140, 255);        // Azul electrico: claves de propiedades
inline const Color RESOURCE_PATH     = rgb(0,   255, 145);        // Verde menta neon: rutas res://
inline const Color TYPE_CONSTRUCTOR  = rgb(210, 0,   255);        // Morado neon: Vector2, Color, Rect2
inline const Color BOOLEAN           = rgb(255, 0,   40);         // Rojo puro: true, false
inline const Color NUMBER            = rgb(255, 115, 0);          // Naranja fosforescente: enteros y flotantes
inline const Color STRING            = rgb(0,   255, 65);         // Verde radioactivo: cadenas de texto
inline const Color COMMENT           = rgb(100, 118, 142);        // Gris azulado: comentarios
inline const Color OPERATOR          = rgb(210, 220, 240);        // Gris brillante: = y :
inline const Color PUNCTUATION       = rgb(175, 188, 210);        // Gris medio: [, ], (, ), ,
inline const Color ERROR_UNDERLINE   = rgb(255, 0,   0);          // Rojo puro: errores de sintaxis

/*consulta por tipo de token*/

inline Color get_token_color(TokenType p_type) {
    switch (p_type) {
        case TokenType::Section:         return SECTION;
        case TokenType::NodeType:        return NODE_TYPE;
        case TokenType::Property:        return PROPERTY;
        case TokenType::ResourcePath:    return RESOURCE_PATH;
        case TokenType::TypeConstructor: return TYPE_CONSTRUCTOR;
        case TokenType::Boolean:         return BOOLEAN;
        case TokenType::Number:          return NUMBER;
        case TokenType::String:          return STRING;
        case TokenType::Comment:         return COMMENT;
        case TokenType::Operator:        return OPERATOR;
        case TokenType::Punctuation:     return PUNCTUATION;
        case TokenType::Error:           return ERROR_UNDERLINE;
        case TokenType::Default:
        default:                         return TEXT_DEFAULT;
    }
}

} // namespace PuzzleTheme