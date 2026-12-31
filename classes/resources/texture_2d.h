// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "texture.h"
#include "core/project_settings.h"
#include "globals/rendering_global/device/rendering_texture.h"
#include <filesystem>
#include <unordered_map>

class Texture2D : public Texture {
    CLASS_TYPE(Texture2D, Texture);

private:
    /*estado interno*/
    RenderingTexture m_texture;
    bool m_filter_linear = false;

    static std::unordered_map<std::string, Ref<Texture2D>>& _get_cache() {
        static std::unordered_map<std::string, Ref<Texture2D>> cache;
        return cache;
    }

    // convierte rutas absolutas dentro del proyecto a formato portable res://
    static std::string _localize_path(const std::string& p_path) {
        if (p_path.empty() || p_path.rfind("res://", 0) == 0) return p_path;

        const String& proj_dir = ProjectSettings::get().get_project_dir();
        if (proj_dir.empty()) return p_path;

        std::error_code ec;
        std::filesystem::path abs_target = std::filesystem::weakly_canonical(std::filesystem::path(p_path), ec);
        if (ec) return p_path;
        std::filesystem::path abs_root = std::filesystem::weakly_canonical(std::filesystem::path(proj_dir), ec);
        if (ec) return p_path;

        std::filesystem::path rel = std::filesystem::relative(abs_target, abs_root, ec);
        if (!ec) {
            std::string rel_str = rel.generic_string();
            if (!rel_str.empty() && rel_str != "." && rel_str.rfind("..", 0) != 0) {
                return "res://" + rel_str;
            }
        }
        return p_path;
    }

    // resuelve res:// a ruta fisica en escritorio o a la raiz virtual / en Emscripten
    static std::string _resolve_path(const std::string& p_path) {
        if (p_path.rfind("res://", 0) != 0) return p_path;

        std::string rel = p_path.substr(6);
        const String& proj_dir = ProjectSettings::get().get_project_dir();
        if (proj_dir.empty() || proj_dir == "/") {
            return "/" + rel;
        }
        return (std::filesystem::path(proj_dir) / rel).generic_string();
    }

public:
    /*ciclo de vida*/
    Texture2D() = default;
    virtual ~Texture2D() {
        m_texture.release();
    }

    /*carga y creacion*/
    bool load(const std::string& p_path, bool p_filter_linear = false) {
        set_path(_localize_path(p_path));
        m_filter_linear = p_filter_linear;
        return m_texture.load_from_file(_resolve_path(p_path), p_filter_linear);
    }

    bool load_from_memory(const uint8_t* p_buffer, size_t p_size, bool p_filter_linear = false) {
        m_filter_linear = p_filter_linear;
        return m_texture.load_from_memory(p_buffer, p_size, p_filter_linear);
    }

    bool create_from_rgba8(int p_width, int p_height, const uint8_t* p_pixels, bool p_filter_linear = true) {
        m_filter_linear = p_filter_linear;
        return m_texture.create_from_rgba8(p_width, p_height, p_pixels, p_filter_linear);
    }

    virtual void reload_from_file() override {
        if (!get_path().empty()) {
            m_texture.load_from_file(_resolve_path(get_path()), m_filter_linear);
        }
    }

    /*cache compartida*/
    static Ref<Texture2D> load_cached(const std::string& p_path, bool p_filter_linear = false) {
        std::string norm_path = _localize_path(p_path);
        std::string key = norm_path + (p_filter_linear ? "|1" : "|0");
        auto& cache = _get_cache();

        auto it = cache.find(key);
        if (it != cache.end() && it->second.is_valid()) {
            return it->second;
        }

        Ref<Texture2D> tex = new Texture2D();
        if (tex->load(norm_path, p_filter_linear)) {
            cache[key] = tex;
            return tex;
        }
        return Ref<Texture2D>();
    }

    static void clear_cache() {
        _get_cache().clear();
    }

    /*consultas*/
    virtual int get_width() const override { return static_cast<int>(m_texture.get_width()); }
    virtual int get_height() const override { return static_cast<int>(m_texture.get_height()); }
    virtual uint32_t get_rid() const override { return m_texture.get_id(); }
    virtual bool is_valid() const override { return m_texture.is_valid(); }

    const RenderingTexture& get_rendering_texture() const { return m_texture; }
};

inline void Texture2D::_bind_methods() {}