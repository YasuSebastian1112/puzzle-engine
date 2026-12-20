// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "core/color.h"
#include <cstdint>

namespace CMakeTheme {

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
    Command,        // project, add_executable, add_library, target_link_libraries, set
    ControlFlow,    // if, elseif, else, endif, foreach, endforeach, function, endfunction, macro
    Keyword,        // PUBLIC, PRIVATE, INTERFACE, STATIC, SHARED, REQUIRED, GLOB_RECURSE, VERSION
    Variable,       // ${PROJECT_NAME}, ${CMAKE_CURRENT_SOURCE_DIR}, $ENV{...}
    Property,       // CXX_STANDARD, CXX_STANDARD_REQUIRED, RUNTIME_OUTPUT_DIRECTORY
    GeneratorExpr,  // $<CONFIG:Debug>, $<TARGET_FILE:...>
    Target,         // nombres de targets enlazados o declarados
    Number,         // versiones y literales numericos (3.20, 17, 0)
    String,         // cadenas entre comillas y rutas ("PuzzleEngine", "src/main.cpp")
    Comment,        // comentarios de linea (# ...) y bloque (#[[ ... ]])
    Operator,       // AND, OR, NOT, EQUAL, STREQUAL, MATCHES, EXISTS
    Punctuation,    // (, ), ;
    Error           // sintaxis invalida o parentesis sin cerrar
};

/*superficie del editor de codigo*/

inline const Color EDITOR_BG         = rgb(12,  14,  19);         // Fondo casi negro para contraste maximo
inline const Color GUTTER_BG         = rgb(9,   11,  15);         // Fondo de la columna de numeros de linea
inline const Color LINE_NUMBER       = rgb(92,  106, 130);        // Numeros de linea inactivos
inline const Color LINE_NUMBER_ACT   = rgb(255, 255, 255);        // Numero de la linea actual
inline const Color CURRENT_LINE_BG   = rgb(28,  34,  48, 0.85f);  // Resaltado de la linea activa
inline const Color SELECTION_BG      = rgb(0,   110, 255, 0.45f); // Fondo de seleccion de texto
inline const Color CARET             = rgb(255, 255, 255);        // Cursor de escritura

/*paleta de sintaxis cmake (saturacion maxima / neon)*/

inline const Color TEXT_DEFAULT      = rgb(240, 245, 255);        // Argumentos generales
inline const Color COMMAND           = rgb(0,   140, 255);        // Azul electrico: comandos de CMake
inline const Color CONTROL_FLOW      = rgb(255, 0,   40);         // Rojo puro: if, foreach, function, macro
inline const Color KEYWORD           = rgb(210, 0,   255);        // Morado neon: PUBLIC, PRIVATE, STATIC, REQUIRED
inline const Color VARIABLE          = rgb(255, 240, 0);          // Amarillo neon: ${VAR}, $ENV{VAR}
inline const Color PROPERTY          = rgb(0,   255, 240);        // Cian electrico: propiedades de CMake y targets
inline const Color GENERATOR_EXPR    = rgb(255, 60,  0);          // Naranja-rojo neon: expresiones generadoras $<...>
inline const Color TARGET            = rgb(0,   210, 255);        // Azul cian neon: nombres de targets
inline const Color NUMBER            = rgb(255, 115, 0);          // Naranja fosforescente: numeros y versiones
inline const Color STRING            = rgb(0,   255, 65);         // Verde radioactivo: cadenas y rutas
inline const Color COMMENT           = rgb(100, 118, 142);        // Gris azulado: comentarios #
inline const Color OPERATOR          = rgb(255, 0,   150);        // Magenta neon: AND, OR, NOT, STREQUAL
inline const Color PUNCTUATION       = rgb(175, 188, 210);        // Gris medio: parentesis y separadores
inline const Color ERROR_UNDERLINE   = rgb(255, 0,   0);          // Rojo puro: errores de sintaxis

/*consulta por tipo de token*/

inline Color get_token_color(TokenType p_type) {
    switch (p_type) {
        case TokenType::Command:       return COMMAND;
        case TokenType::ControlFlow:   return CONTROL_FLOW;
        case TokenType::Keyword:       return KEYWORD;
        case TokenType::Variable:      return VARIABLE;
        case TokenType::Property:      return PROPERTY;
        case TokenType::GeneratorExpr: return GENERATOR_EXPR;
        case TokenType::Target:        return TARGET;
        case TokenType::Number:        return NUMBER;
        case TokenType::String:        return STRING;
        case TokenType::Comment:       return COMMENT;
        case TokenType::Operator:      return OPERATOR;
        case TokenType::Punctuation:   return PUNCTUATION;
        case TokenType::Error:         return ERROR_UNDERLINE;
        case TokenType::Default:
        default:                       return TEXT_DEFAULT;
    }
}

} // namespace CMakeTheme