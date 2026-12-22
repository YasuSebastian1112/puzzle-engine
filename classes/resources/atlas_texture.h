// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/resources/texture.h"
#include "classes/ref_counted.h"
#include "core/class_db.h"

class AtlasTexture : public Texture {
    CLASS_TYPE(AtlasTexture, Texture);

private:
    /*estado interno*/
    Ref<Texture> atlas;
    Rect2 region = Rect2(0.0f, 0.0f, 0.0f, 0.0f);
    Rect2 margin = Rect2(0.0f, 0.0f, 0.0f, 0.0f);

public:
    /*ciclo de vida*/
    AtlasTexture() = default;
    virtual ~AtlasTexture() override = default;

    /*propiedades*/
    void set_atlas(const Ref<Texture>& p_atlas) { atlas = p_atlas; }
    const Ref<Texture>& get_atlas() const { return atlas; }

    void set_region(const Rect2& p_region) { region = p_region; }
    const Rect2& get_region() const { return region; }

    void set_margin(const Rect2& p_margin) { margin = p_margin; }
    const Rect2& get_margin() const { return margin; }

    /*coordenadas uv*/
    Rect2 get_uv_rect() const {
        if (!atlas.is_valid() || !atlas->is_valid()) return Rect2(0.0f, 0.0f, 1.0f, 1.0f);

        float w = static_cast<float>(atlas->get_width());
        float h = static_cast<float>(atlas->get_height());
        if (w <= 0.0f || h <= 0.0f) return Rect2(0.0f, 0.0f, 1.0f, 1.0f);

        float inv_w = 1.0f / w;
        float inv_h = 1.0f / h;
        float rw = (region.size.x > 0.0f) ? region.size.x : w;
        float rh = (region.size.y > 0.0f) ? region.size.y : h;
        Rect2 local_uv(region.position.x * inv_w, region.position.y * inv_h, rw * inv_w, rh * inv_h);

        // Compone coordenadas UV de forma recursiva si el atlas padre tambien es un AtlasTexture
        if (const AtlasTexture* parent_atlas = Object::cast_to<AtlasTexture>(atlas.ptr())) {
            Rect2 parent_uv = parent_atlas->get_uv_rect();
            return Rect2(
                parent_uv.position.x + local_uv.position.x * parent_uv.size.x,
                parent_uv.position.y + local_uv.position.y * parent_uv.size.y,
                local_uv.size.x * parent_uv.size.x,
                local_uv.size.y * parent_uv.size.y
            );
        }

        return local_uv;
    }

    /*consultas*/
    virtual int get_width() const override {
        if (region.size.x > 0.0f) return static_cast<int>(region.size.x);
        return atlas.is_valid() ? atlas->get_width() : 0;
    }

    virtual int get_height() const override {
        if (region.size.y > 0.0f) return static_cast<int>(region.size.y);
        return atlas.is_valid() ? atlas->get_height() : 0;
    }

    virtual uint32_t get_rid() const override {
        return atlas.is_valid() ? atlas->get_rid() : 0;
    }

    virtual bool is_valid() const override {
        return atlas.is_valid() && atlas->is_valid();
    }
};

inline void AtlasTexture::_bind_methods() {
    ClassDB::add_property_group<AtlasTexture>("AtlasTexture");
    ClassDB::add_property("atlas",  &AtlasTexture::set_atlas,  &AtlasTexture::get_atlas);
    ClassDB::add_property("region", &AtlasTexture::set_region, &AtlasTexture::get_region);
    ClassDB::add_property("margin", &AtlasTexture::set_margin, &AtlasTexture::get_margin);
}