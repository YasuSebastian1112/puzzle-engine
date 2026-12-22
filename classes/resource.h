// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "ref_counted.h"

// Clase base para recursos compartibles (texturas, fuentes, escenas, estilos)
class Resource : public RefCounted {
    CLASS_TYPE(Resource, RefCounted);

private:
    /*estado interno*/
    String path;
    String name;

public:
    /*ciclo de vida*/
    Resource() = default;
    virtual ~Resource() override = default;

    /*propiedades y estado*/
    void set_path(const String& p_path) { path = p_path; }
    const String& get_path() const { return path; }
    bool has_path() const { return !path.empty(); }
    bool is_built_in() const { return path.empty(); }

    void set_name(const String& p_name) { name = p_name; }
    const String& get_name() const { return name; }

    virtual void reload_from_file() {}
};