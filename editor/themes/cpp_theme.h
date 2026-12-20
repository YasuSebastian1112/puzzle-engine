// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "core/color.h"
#include <cstdint>

namespace CppTheme {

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

/*tipos de token para resaltado de sintaxis*/

enum class TokenType {
    Default,
    Keyword,        // class, struct, void, const, static, virtual, override, auto
    ControlFlow,    // if, else, for, while, switch, case, return, break, continue
    Type,           // int, float, bool, size_t, String, Vector2, Node, std::vector
    Function,       // llamadas y declaraciones de funciones/metodos
    Variable,       // variables locales y parametros
    Member,         // atributos de clase o struct (ej. m_size, position)
    Number,         // literales numericos (123, 3.14f, 0xFF)
    String,         // cadenas y caracteres ("hola", 'a')
    Comment,        // comentarios // y /* ... */
    Preprocessor,   // #include, #pragma, #define, #ifdef, #endif
    Macro,          // CLASS_TYPE, MAX_BATCH_VERTICES, etc.
    Namespace,      // std, fs, EditorTheme, ClassDB
    Operator,       // +, -, *, /, ==, !=, ->, ::
    Punctuation,    // (, ), {, }, [, ], ;, ,
    Error           // tokens invalidos o errores de sintaxis
};

/*superficie del editor de codigo*/

inline const Color EDITOR_BG         = rgb(12,  14,  19);         // Fondo casi negro para contraste maximo
inline const Color GUTTER_BG         = rgb(9,   11,  15);         // Fondo de la columna de numeros de linea
inline const Color LINE_NUMBER       = rgb(92,  106, 130);        // Numeros de linea inactivos
inline const Color LINE_NUMBER_ACT   = rgb(255, 255, 255);        // Numero de la linea actual
inline const Color CURRENT_LINE_BG   = rgb(28,  34,  48, 0.85f);  // Resaltado de la linea activa
inline const Color SELECTION_BG      = rgb(0,   110, 255, 0.45f); // Fondo de seleccion de texto
inline const Color CARET             = rgb(255, 255, 255);        // Cursor de escritura

/*paleta de sintaxis c / cpp / headers (saturacion maxima / neon)*/

inline const Color TEXT_DEFAULT      = rgb(240, 245, 255);        // Identificadores generales
inline const Color KEYWORD           = rgb(210, 0,   255);        // Morado neon: class, const, virtual, public
inline const Color CONTROL_FLOW      = rgb(255, 0,   40);         // Rojo puro: if, else, for, while, return
inline const Color TYPE              = rgb(0,   255, 240);        // Cian electrico: int, float, Vector2, Node, String
inline const Color FUNCTION          = rgb(0,   140, 255);        // Azul electrico: funciones y metodos
inline const Color VARIABLE          = rgb(255, 255, 255);        // Blanco puro: variables locales
inline const Color MEMBER            = rgb(60,  200, 255);        // Celeste neon: miembros de clase
inline const Color NUMBER            = rgb(255, 115, 0);          // Naranja fosforescente: enteros, floats, hex
inline const Color STRING            = rgb(0,   255, 65);         // Verde radioactivo: strings y char
inline const Color COMMENT           = rgb(100, 118, 142);        // Gris azulado: comentarios
inline const Color PREPROCESSOR      = rgb(255, 240, 0);          // Amarillo neon: #include, #pragma, #define
inline const Color MACRO             = rgb(255, 60,  0);          // Naranja-rojo neon: macros en mayusculas
inline const Color NAMESPACE         = rgb(0,   210, 255);        // Azul cian neon: namespaces (std, fs, ClassDB)
inline const Color OPERATOR          = rgb(210, 220, 240);        // Gris brillante: operadores (+, ->, ::)
inline const Color PUNCTUATION       = rgb(175, 188, 210);        // Gris medio: llaves, parentesis, ;
inline const Color ERROR_UNDERLINE   = rgb(255, 0,   0);          // Rojo puro: errores de sintaxis

/*consulta por tipo de token*/

inline Color get_token_color(TokenType p_type) {
    switch (p_type) {
        case TokenType::Keyword:      return KEYWORD;
        case TokenType::ControlFlow:  return CONTROL_FLOW;
        case TokenType::Type:         return TYPE;
        case TokenType::Function:     return FUNCTION;
        case TokenType::Variable:     return VARIABLE;
        case TokenType::Member:       return MEMBER;
        case TokenType::Number:       return NUMBER;
        case TokenType::String:       return STRING;
        case TokenType::Comment:      return COMMENT;
        case TokenType::Preprocessor: return PREPROCESSOR;
        case TokenType::Macro:        return MACRO;
        case TokenType::Namespace:    return NAMESPACE;
        case TokenType::Operator:     return OPERATOR;
        case TokenType::Punctuation:  return PUNCTUATION;
        case TokenType::Error:        return ERROR_UNDERLINE;
        case TokenType::Default:
        default:                      return TEXT_DEFAULT;
    }
}

} // namespace CppTheme