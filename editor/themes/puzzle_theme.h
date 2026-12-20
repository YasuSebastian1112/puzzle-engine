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

inline const Color EDITOR_BG         = rgb(24,  28,  36);         // Fondo principal del lienzo de codigo
inline const Color GUTTER_BG         = rgb(20,  23,  30);         // Fondo de la columna de numeros de linea
inline const Color LINE_NUMBER       = rgb(92,  104, 124);        // Numeros de linea inactivos
inline const Color LINE_NUMBER_ACT   = rgb(210, 218, 232);        // Numero de la linea actual
inline const Color CURRENT_LINE_BG   = rgb(34,  40,  52, 0.70f);  // Resaltado sutil de la linea activa
inline const Color SELECTION_BG      = rgb(58,  104, 168, 0.45f); // Fondo de seleccion de texto
inline const Color CARET             = rgb(235, 240, 248);        // Cursor de escritura

/*paleta de sintaxis puzzle (.pzl / .pzs)*/

inline const Color TEXT_DEFAULT      = rgb(216, 222, 233);        // Texto general
inline const Color SECTION           = rgb(229, 192, 123);        // Amarillo dorado: [project], [node], [connection]
inline const Color NODE_TYPE         = rgb(86,  182, 194);        // Cian: nombres de clases/nodos del motor
inline const Color PROPERTY          = rgb(138, 180, 248);        // Azul claro: claves de propiedades
inline const Color RESOURCE_PATH     = rgb(118, 215, 196);        // Agua/menta brillante: rutas res://
inline const Color TYPE_CONSTRUCTOR  = rgb(198, 120, 221);        // Morado suave: Vector2, Color, Rect2
inline const Color BOOLEAN           = rgb(224, 108, 117);        // Coral/rojo: true, false
inline const Color NUMBER            = rgb(209, 154, 102);        // Naranja calido: enteros y flotantes
inline const Color STRING            = rgb(152, 195, 121);        // Verde menta: cadenas de texto
inline const Color COMMENT           = rgb(106, 118, 138);        // Gris azulado: comentarios
inline const Color OPERATOR          = rgb(171, 178, 191);        // Gris claro: = y :
inline const Color PUNCTUATION       = rgb(148, 158, 174);        // Gris medio: [, ], (, ), ,
inline const Color ERROR_UNDERLINE   = rgb(235, 87,  87);         // Rojo vivo: errores de sintaxis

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