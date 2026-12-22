// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "classes/resources/font_resource.h"
#include "core/class_db.h"
#include "licenses_generated/default_font.h"
#include <unordered_map>

/*cache interna*/

namespace {
    std::unordered_map<uint32_t, Ref<FontResource>> s_default_font_cache;
    std::unordered_map<std::string, Ref<FontResource>> s_file_font_cache;
}

/*carga y cache*/

bool FontResource::load_from_file(const String& p_filepath, uint32_t p_pixel_size) {
    set_path(p_filepath);
    m_font_size = p_pixel_size;
    m_flags &= static_cast<uint8_t>(~FLAG_FROM_MEMORY);

    bool ok = m_rendering_text.load_font(p_filepath, p_pixel_size);
    if (ok) m_flags |= FLAG_LOADED;
    else    m_flags &= static_cast<uint8_t>(~FLAG_LOADED);
    return ok;
}

bool FontResource::load_from_memory(const uint8_t* p_data, size_t p_size, uint32_t p_pixel_size) {
    m_font_size = p_pixel_size;
    m_flags |= FLAG_FROM_MEMORY;

    bool ok = m_rendering_text.load_font_from_memory(p_data, p_size, p_pixel_size);
    if (ok) m_flags |= FLAG_LOADED;
    else    m_flags &= static_cast<uint8_t>(~FLAG_LOADED);
    return ok;
}

void FontResource::reload_from_file() {
    if (!(m_flags & FLAG_FROM_MEMORY) && !get_path().empty()) {
        bool ok = m_rendering_text.load_font(get_path(), m_font_size);
        if (ok) m_flags |= FLAG_LOADED;
        else    m_flags &= static_cast<uint8_t>(~FLAG_LOADED);
    }
}

Ref<FontResource> FontResource::get_default_font(uint32_t p_pixel_size) {
    auto it = s_default_font_cache.find(p_pixel_size);
    if (it != s_default_font_cache.end() && it->second.is_valid()) {
        return it->second;
    }

    Ref<FontResource> font = new FontResource();
    if (font->load_from_memory(EmbeddedAssets::DEFAULT_FONT_TTF, EmbeddedAssets::DEFAULT_FONT_TTF_SIZE, p_pixel_size)) {
        s_default_font_cache[p_pixel_size] = font;
        return font;
    }

    return Ref<FontResource>();
}

Ref<FontResource> FontResource::load_cached(const String& p_filepath, uint32_t p_pixel_size) {
    std::string key = p_filepath + "|" + std::to_string(p_pixel_size);
    auto it = s_file_font_cache.find(key);
    if (it != s_file_font_cache.end() && it->second.is_valid()) {
        return it->second;
    }

    Ref<FontResource> font = new FontResource();
    if (font->load_from_file(p_filepath, p_pixel_size)) {
        s_file_font_cache[key] = font;
        return font;
    }

    return Ref<FontResource>();
}

void FontResource::clear_cache() {
    s_default_font_cache.clear();
    s_file_font_cache.clear();
}

/*metricas y renderizado*/

Vector2 FontResource::get_string_size(const String& p_text) const {
    if (!is_loaded()) return Vector2::ZERO;
    return m_rendering_text.get_string_size(p_text);
}

void FontResource::draw_text(
    RenderingGeometry* p_geometry,
    const Vector2& p_position,
    const String& p_text,
    const Color& p_color
) const {
    if (!is_loaded()) return;
    m_rendering_text.draw_text(p_geometry, p_position, p_text, p_color);
}

/*registro de clase*/

void FontResource::_bind_methods() {
    ClassDB::bind_method("reload_from_file", &FontResource::reload_from_file, "Font");
}