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
#include "licenses_generated/folder_icon.h"
#include "licenses_generated/file_icon.h"

namespace EditorTheme {

    /*fondos oscuros*/
    inline const Color BG_DARKEST     = Color::from_hex("#0B0F14"); // Fondo profundo / viewport / barras
    inline const Color BG_DARK        = Color::from_hex("#10161E"); // Fondo principal de docks y arbol
    inline const Color SURFACE        = Color::from_hex("#161F2A"); // Paneles, tarjetas y controles base
    inline const Color SURFACE_HOVER  = Color::from_hex("#1D2A38"); // Superficie en hover y cabeceras
    inline const Color SURFACE_ACTIVE = Color::from_hex("#243446"); // Superficie presionada o activa

    /*bordes y acentos azulados oscuros*/
    inline const Color BORDER_SUBTLE  = Color::from_hex("#1E2C3B"); // Separadores y divisores finos
    inline const Color BORDER_MUTED   = Color::from_hex("#2A3F55"); // Bordes estandar de paneles e inputs
    inline const Color ACCENT_DARK    = Color::from_hex("#1B3854"); // Seleccion de filas y pestanas activas
    inline const Color ACCENT_MID     = Color::from_hex("#2B5882"); // Acento medio / hover de foco
    inline const Color ACCENT_LIGHT   = Color::from_hex("#4682B8"); // Borde de foco e indicador principal

    /*detalles verdes y amarillos*/
    inline const Color DETAIL_GREEN      = Color::from_hex("#3FB978"); // Exito, guardado, ejecucion (Play)
    inline const Color DETAIL_GREEN_DIM  = Color::from_hex("#1C4633"); // Fondo sutil para estados positivos
    inline const Color DETAIL_YELLOW     = Color::from_hex("#E5B84B"); // Advertencias, carpetas, modificados
    inline const Color DETAIL_YELLOW_DIM = Color::from_hex("#4B3D1A"); // Fondo sutil para alertas/resaltado
    inline const Color DETAIL_RED        = Color::from_hex("#D9535F"); // Errores criticos en consola

    /*tipografia*/
    inline const Color TEXT_MAIN      = Color::from_hex("#F2F5F8"); // Fuente principal blanca
    inline const Color TEXT_SECONDARY = Color::from_hex("#9EB0C4"); // Atajos, numeros de linea, subtitulos
    inline const Color TEXT_DISABLED  = Color::from_hex("#5B6B7D"); // Controles deshabilitados y placeholders

    /*fabrica de estilos*/

    inline Ref<StyleBox> make_flat(
        const Color& p_bg,
        const Color& p_border = Color::transparent(),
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

    /*estilos reutilizables del editor*/

    inline const Ref<StyleBox>& panel_style() {
        static Ref<StyleBox> s = make_flat(SURFACE, BORDER_MUTED, 1.0f, 6.0f);
        return s;
    }

    inline const Ref<StyleBox>& dock_style() {
        static Ref<StyleBox> s = make_flat(BG_DARK, BORDER_SUBTLE, 1.0f, 4.0f);
        return s;
    }

    inline const Ref<StyleBox>& button_normal() {
        static Ref<StyleBox> s = make_flat(SURFACE, BORDER_MUTED, 1.0f, 6.0f);
        return s;
    }

    inline const Ref<StyleBox>& button_hover() {
        static Ref<StyleBox> s = make_flat(SURFACE_HOVER, ACCENT_MID, 1.0f, 6.0f);
        return s;
    }

    inline const Ref<StyleBox>& button_pressed() {
        static Ref<StyleBox> s = make_flat(ACCENT_DARK, ACCENT_LIGHT, 1.0f, 6.0f);
        return s;
    }

    inline const Ref<StyleBox>& button_disabled() {
        static Ref<StyleBox> s = make_flat(BG_DARK, BORDER_SUBTLE, 1.0f, 6.0f);
        return s;
    }

    inline const Ref<StyleBox>& button_focus() {
        static Ref<StyleBox> s = make_flat(Color::transparent(), ACCENT_LIGHT, 1.5f, 0.0f, false);
        return s;
    }

    inline const Ref<StyleBox>& input_normal() {
        static Ref<StyleBox> s = make_flat(BG_DARKEST, BORDER_MUTED, 1.0f, 6.0f);
        return s;
    }

    inline const Ref<StyleBox>& input_focus() {
        static Ref<StyleBox> s = make_flat(Color::transparent(), ACCENT_LIGHT, 1.5f, 0.0f, false);
        return s;
    }

    inline const Ref<StyleBox>& input_read_only() {
        static Ref<StyleBox> s = make_flat(BG_DARK, BORDER_SUBTLE, 1.0f, 6.0f);
        return s;
    }

    /*recursos embebidos*/

    inline Ref<Texture2D> load_engine_logo() {
        static Ref<Texture2D> cached;
        if (!cached.is_valid()) {
            Texture2D* tex = new Texture2D();
            tex->load_from_memory(EmbeddedAssets::PUZZLE_LOGO_PNG, EmbeddedAssets::PUZZLE_LOGO_PNG_SIZE, true);
            cached = Ref<Texture2D>(tex);
        }
        return cached;
    }

    inline Ref<Texture2D> load_folder_icon() {
        static Ref<Texture2D> cached;
        if (!cached.is_valid()) {
            Texture2D* tex = new Texture2D();
            tex->load_from_memory(EmbeddedAssets::FOLDER_ICON_PNG, EmbeddedAssets::FOLDER_ICON_PNG_SIZE, true);
            cached = Ref<Texture2D>(tex);
        }
        return cached;
    }

    inline Ref<Texture2D> load_file_icon() {
        static Ref<Texture2D> cached;
        if (!cached.is_valid()) {
            Texture2D* tex = new Texture2D();
            tex->load_from_memory(EmbeddedAssets::FILE_ICON_PNG, EmbeddedAssets::FILE_ICON_PNG_SIZE, true);
            cached = Ref<Texture2D>(tex);
        }
        return cached;
    }

}