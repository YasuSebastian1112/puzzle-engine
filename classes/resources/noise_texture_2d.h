// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

#include "classes/resources/texture_2d.h"

class NoiseTexture2D : public Texture2D {
    CLASS_TYPE(NoiseTexture2D, Texture2D);

public:
    /*ciclo de vida*/
    NoiseTexture2D();
    virtual ~NoiseTexture2D() override = default;

    /*configuracion*/
    void set_width(int p_width);
    void set_height(int p_height);

    void set_seed(int p_seed);
    int get_seed() const { return seed; }

    void set_frequency(float p_freq);
    float get_frequency() const { return frequency; }

    void set_octaves(int p_octaves);
    int get_octaves() const { return octaves; }

    /*generacion y consultas*/
    void update();
    virtual int get_width() const override { return tex_width; }
    virtual int get_height() const override { return tex_height; }
    virtual uint32_t get_rid() const override;
    virtual bool is_valid() const override;

private:
    /*estado interno*/
    int tex_width   = 128;
    int tex_height  = 128;
    int seed        = 1337;
    float frequency = 0.04f;
    int octaves     = 4;
    mutable bool dirty = true;

    void _ensure_updated() const;
    float _hash(int p_x, int p_y) const;
    float _value_noise(float p_x, float p_y) const;
    float _fbm(float p_x, float p_y, float p_inv_max_amp) const;
};