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
    NoiseTexture2D();
    virtual ~NoiseTexture2D() override = default;

    void set_width(int p_width);
    void set_height(int p_height);

    void set_seed(int p_seed);
    int get_seed() const { return seed; }

    void set_frequency(float p_freq);
    float get_frequency() const { return frequency; }

    void set_octaves(int p_octaves);
    int get_octaves() const { return octaves; }

    void update();

private:
    int tex_width   = 128;
    int tex_height  = 128;
    int seed        = 1337;
    float frequency = 0.04f;
    int octaves     = 4;

    float _hash(int x, int y) const;
    float _value_noise(float x, float y) const;
    float _fbm(float x, float y) const;
};