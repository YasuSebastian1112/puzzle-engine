// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "core/color.h"
#include "classes/ref_counted.h"
#include "classes/resources/style_box.h"
#include "classes/resources/texture_2d.h"

#include "licenses_generated/logo.h"

namespace EditorTheme {

    // Paleta de colores (#243238 -> #8BBFD6)
    inline const Color BG_DARKEST   = Color(0.141f, 0.196f, 0.220f, 1.0f); // #243238 (Fondo principal)
    inline const Color SURFACE      = Color(0.247f, 0.341f, 0.380f, 1.0f); // #3F5761 (Paneles / tarjetas)
    inline const Color BORDER_MUTED = Color(0.353f, 0.482f, 0.541f, 1.0f); // #5A7B8A (Bordes / textos secundarios)
    inline const Color ACCENT_MID   = Color(0.455f, 0.627f, 0.702f, 1.0f); // #74A0B3 (Hover / acentos medios)
    inline const Color ACCENT_LIGHT = Color(0.545f, 0.749f, 0.839f, 1.0f); // #8BBFD6 (Acento principal / focus)
    inline const Color TEXT_MAIN    = Color(0.920f, 0.955f, 0.975f, 1.0f); // Texto claro legible

    inline Ref<StyleBox> make_flat(
        const Color& p_bg,
        const Color& p_border = Color(0.0f, 0.0f, 0.0f, 0.0f),
        float p_border_w = 0.0f,
        float p_margin = 0.0f,
        bool p_draw_center = true
    ) {
        StyleBoxFlat* sb = new StyleBoxFlat();
        sb->set_bg_color(p_bg);
        sb->set_border_color(p_border);
        sb->set_border_width(p_border_w);
        sb->set_draw_center(p_draw_center);
        sb->set_content_margins_all(p_margin);
        return Ref<StyleBox>(sb);
    }

    inline Ref<Texture2D> load_engine_logo() {
        Texture2D* tex = new Texture2D();
        tex->load_from_memory(EmbeddedAssets::PUZZLE_LOGO_PNG, EmbeddedAssets::PUZZLE_LOGO_PNG_SIZE, true);
        return Ref<Texture2D>(tex);
    }

} 