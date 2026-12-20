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

inline const Color EDITOR_BG         = rgb(24,  28,  36);         // Fondo principal del lienzo de codigo
inline const Color GUTTER_BG         = rgb(20,  23,  30);         // Fondo de la columna de numeros de linea
inline const Color LINE_NUMBER       = rgb(92,  104, 124);        // Numeros de linea inactivos
inline const Color LINE_NUMBER_ACT   = rgb(210, 218, 232);        // Numero de la linea actual
inline const Color CURRENT_LINE_BG   = rgb(34,  40,  52, 0.70f);  // Resaltado sutil de la linea activa
inline const Color SELECTION_BG      = rgb(58,  104, 168, 0.45f); // Fondo de seleccion de texto
inline const Color CARET             = rgb(235, 240, 248);        // Cursor de escritura

/*paleta de sintaxis c / cpp / headers*/

inline const Color TEXT_DEFAULT      = rgb(216, 222, 233);        // Identificadores generales
inline const Color KEYWORD           = rgb(198, 120, 221);        // Morado suave: class, const, virtual, public
inline const Color CONTROL_FLOW      = rgb(224, 108, 117);        // Coral/rojo: if, else, for, while, return
inline const Color TYPE              = rgb(86,  182, 194);        // Cian: int, float, Vector2, Node, String
inline const Color FUNCTION          = rgb(97,  175, 239);        // Azul brillante: funciones y metodos
inline const Color VARIABLE          = rgb(229, 233, 240);        // Blanco hielo: variables locales
inline const Color MEMBER            = rgb(163, 190, 224);        // Azul claro: miembros de clase
inline const Color NUMBER            = rgb(209, 154, 102);        // Naranja calido: enteros, floats, hex
inline const Color STRING            = rgb(152, 195, 121);        // Verde menta: strings y char
inline const Color COMMENT           = rgb(106, 118, 138);        // Gris azulado: comentarios
inline const Color PREPROCESSOR      = rgb(229, 192, 123);        // Amarillo dorado: #include, #pragma, #define
inline const Color MACRO             = rgb(209, 154, 102);        // Ambar: macros en mayusculas
inline const Color NAMESPACE         = rgb(136, 192, 208);        // Turquesa: namespaces (std, fs, ClassDB)
inline const Color OPERATOR          = rgb(171, 178, 191);        // Gris claro: operadores (+, ->, ::)
inline const Color PUNCTUATION       = rgb(148, 158, 174);        // Gris medio: llaves, parentesis, ;
inline const Color ERROR_UNDERLINE   = rgb(235, 87,  87);         // Rojo vivo: errores de sintaxis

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