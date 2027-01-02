// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "core/class_db.h"
#include <functional>
#include <vector>

/*registro automatico de scripts del proyecto*/

class ScriptRegistry {
public:
    using RegisterFn = std::function<void()>;

    // agrega una funcion de registro ejecutada al iniciar el runtime del juego
    static void add(RegisterFn p_fn) {
        if (p_fn) {
            _get_queue().push_back(std::move(p_fn));
        }
    }

    // registra en classdb todas las clases de scripts compiladas en el binario
    static void register_all() {
        for (const RegisterFn& fn : _get_queue()) {
            if (fn) fn();
        }
    }

    static size_t get_registered_count() {
        return _get_queue().size();
    }

private:
    static std::vector<RegisterFn>& _get_queue() {
        static std::vector<RegisterFn> queue;
        return queue;
    }
};

// atajo global para invocar desde el main del proyecto
inline void register_project_scripts() {
    ScriptRegistry::register_all();
}

#define PUZZLE_SCRIPT_CONCAT_IMPL(a, b) a##b
#define PUZZLE_SCRIPT_CONCAT(a, b) PUZZLE_SCRIPT_CONCAT_IMPL(a, b)

// coloca este macro en el cpp de cada script de usuario para registrarlo sin tocar main
#define PUZZLE_REGISTER_SCRIPT(m_class) \
    namespace { \
        struct PUZZLE_SCRIPT_CONCAT(PuzzleScriptAutoReg_, __LINE__) { \
            PUZZLE_SCRIPT_CONCAT(PuzzleScriptAutoReg_, __LINE__)() { \
                ScriptRegistry::add([]() { ClassDB::register_class<m_class>(); }); \
            } \
        }; \
        static PUZZLE_SCRIPT_CONCAT(PuzzleScriptAutoReg_, __LINE__) \
            PUZZLE_SCRIPT_CONCAT(s_puzzle_script_auto_reg_, __LINE__); \
}