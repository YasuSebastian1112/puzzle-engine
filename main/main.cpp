// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "globals/rendering_global/rendering_global.h"
#include "globals/input/input.h"
#include "core/scene_tree.h"
#include "core/mathematics/math_functions.h"
#include "classes/node.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/gradient_texture_2d.h"
#include "classes/interface/texture_rect.h"
#include <array>
#include <cmath>
#include <string>

/*constantes del mundo*/

static constexpr int TILE_SIZE = 32;
static constexpr int WORLD_W   = 40;
static constexpr int WORLD_H   = 22;

enum class BlockType : uint8_t {
    Air = 0,
    Grass,
    Dirt,
    Stone,
    Wood,
    Leaves,
    Diamond,
    Bedrock
};

/*utilidades de bloques*/

static Color get_block_color(BlockType p_type) {
    switch (p_type) {
        case BlockType::Grass:   return Color::from_hex("#4ea832");
        case BlockType::Dirt:    return Color::from_hex("#7a5230");
        case BlockType::Stone:   return Color::from_hex("#70757d");
        case BlockType::Wood:    return Color::from_hex("#5c3a21");
        case BlockType::Leaves:  return Color::from_hex("#2d7a2d");
        case BlockType::Diamond: return Color::from_hex("#38d9e8");
        case BlockType::Bedrock: return Color::from_hex("#222326");
        default:                 return Color::transparent();
    }
}

static const char* get_block_name(BlockType p_type) {
    switch (p_type) {
        case BlockType::Dirt:    return "Tierra";
        case BlockType::Stone:   return "Piedra";
        case BlockType::Wood:    return "Madera";
        case BlockType::Leaves:  return "Hojas";
        case BlockType::Diamond: return "Diamante";
        default:                 return "Bloque";
    }
}

/*estado del mundo y jugador*/

struct MaincaftWorld {
    std::array<BlockType, WORLD_W * WORLD_H> tiles{};

    BlockType get_tile(int p_x, int p_y) const {
        if (p_x < 0 || p_x >= WORLD_W || p_y < 0 || p_y >= WORLD_H) {
            return BlockType::Bedrock;
        }
        return tiles[static_cast<size_t>(p_y * WORLD_W + p_x)];
    }

    void set_tile(int p_x, int p_y, BlockType p_type) {
        if (p_x < 0 || p_x >= WORLD_W || p_y < 0 || p_y >= WORLD_H) return;
        tiles[static_cast<size_t>(p_y * WORLD_W + p_x)] = p_type;
    }

    bool is_solid(int p_x, int p_y) const {
        return get_tile(p_x, p_y) != BlockType::Air;
    }

    void generate() {
        tiles.fill(BlockType::Air);
        Math::randomize();

        double phase_a = Math::randf_range(0.0, 6.28);
        double phase_b = Math::randf_range(0.0, 6.28);

        // Genera relieve superficial, subsuelo, roca, menas y lecho de roca
        for (int x = 0; x < WORLD_W; ++x) {
            double h = 11.0
                     + Math::sin(x * 0.22 + phase_a) * 2.5
                     + Math::sin(x * 0.55 + phase_b) * 1.1;
            int surface_y = Math::clamp(static_cast<int>(h), 6, 15);

            for (int y = surface_y; y < WORLD_H; ++y) {
                if (y == WORLD_H - 1) {
                    set_tile(x, y, BlockType::Bedrock);
                } else if (y == surface_y) {
                    set_tile(x, y, BlockType::Grass);
                } else if (y < surface_y + 3) {
                    set_tile(x, y, BlockType::Dirt);
                } else {
                    bool is_diamond = (y > surface_y + 4) && (Math::randi_range(0, 18) == 0);
                    set_tile(x, y, is_diamond ? BlockType::Diamond : BlockType::Stone);
                }
            }

            // Planta arboles aleatorios dejando margen respecto a los bordes
            if (x > 2 && x < WORLD_W - 3 && Math::randi_range(0, 7) == 0) {
                int trunk_h = static_cast<int>(Math::randi_range(3, 4));
                for (int ty = 1; ty <= trunk_h; ++ty) {
                    set_tile(x, surface_y - ty, BlockType::Wood);
                }
                int top_y = surface_y - trunk_h;
                for (int ly = top_y - 2; ly <= top_y; ++ly) {
                    for (int lx = x - 1; lx <= x + 1; ++lx) {
                        if (get_tile(lx, ly) == BlockType::Air) {
                            set_tile(lx, ly, BlockType::Leaves);
                        }
                    }
                }
            }
        }
    }
};

struct Player {
    Vector2 position = Vector2(WORLD_W * TILE_SIZE * 0.5f, 120.0f);
    Vector2 velocity = Vector2::ZERO;
    Vector2 size     = Vector2(22.0f, 46.0f);
    bool on_ground   = false;

    Rect2 get_rect() const {
        return Rect2(position, size);
    }

    bool collides_world(const MaincaftWorld& p_world, const Vector2& p_pos) const {
        int left   = static_cast<int>(Math::floor(p_pos.x / TILE_SIZE));
        int right  = static_cast<int>(Math::floor((p_pos.x + size.x - 0.01f) / TILE_SIZE));
        int top    = static_cast<int>(Math::floor(p_pos.y / TILE_SIZE));
        int bottom = static_cast<int>(Math::floor((p_pos.y + size.y - 0.01f) / TILE_SIZE));

        for (int y = top; y <= bottom; ++y) {
            for (int x = left; x <= right; ++x) {
                if (p_world.is_solid(x, y)) return true;
            }
        }
        return false;
    }

    void update(float p_dt, const MaincaftWorld& p_world) {
        const float move_speed = 210.0f;
        const float gravity    = 980.0f;
        const float jump_speed = -430.0f;

        float dir_x = 0.0f;
        if (Input::is_key_pressed(Key::A) || Input::is_key_pressed(Key::Left))  dir_x -= 1.0f;
        if (Input::is_key_pressed(Key::D) || Input::is_key_pressed(Key::Right)) dir_x += 1.0f;

        velocity.x = dir_x * move_speed;
        velocity.y += gravity * p_dt;

        if (on_ground && (Input::is_key_just_pressed(Key::Space) || Input::is_key_just_pressed(Key::W) || Input::is_key_just_pressed(Key::Up))) {
            velocity.y = jump_speed;
            on_ground = false;
        }

        // Resolucion separada por eje X
        Vector2 next_x(position.x + velocity.x * p_dt, position.y);
        if (!collides_world(p_world, next_x)) {
            position.x = next_x.x;
        } else {
            velocity.x = 0.0f;
        }

        // Resolucion separada por eje Y
        Vector2 next_y(position.x, position.y + velocity.y * p_dt);
        if (!collides_world(p_world, next_y)) {
            position.y = next_y.y;
            on_ground = false;
        } else {
            if (velocity.y > 0.0f) on_ground = true;
            velocity.y = 0.0f;
        }
    }
};

/*punto de entrada*/

int main() {
    auto window = RenderingGlobal::get().create_window(
        Size2i(1280, 720),
        "MAINCAFT - Puzzle Engine v0.0.5",
        Point2i(100, 80),
        Window::Type::Editor
    );
    if (!window) return -1;

    window->set_content_scale_size(Size2i(1280, 720));
    window->set_content_scale_mode(Viewport::StretchMode::CanvasItems);
    window->set_content_scale_aspect(Viewport::StretchAspect::Keep);

    /*recursos y cielo*/

    Ref<FontResource> font_ui = FontResource::get_default_font(15);

    Ref<GradientTexture2D> sky_grad = new GradientTexture2D();
    sky_grad->set_width(16);
    sky_grad->set_height(128);
    sky_grad->set_fill(GradientTexture2D::Fill::Linear);
    sky_grad->set_fill_from(Vector2(0.0f, 0.0f));
    sky_grad->set_fill_to(Vector2(0.0f, 1.0f));
    sky_grad->clear_points();
    sky_grad->add_point(0.0f, Color::from_hex("#4fa3e8"));
    sky_grad->add_point(1.0f, Color::from_hex("#b7e2ff"));

    TextureRect* sky_rect = new TextureRect("Sky");
    sky_rect->set_texture(sky_grad);
    sky_rect->set_expand_mode(TextureRect::ExpandMode::IgnoreSize);
    sky_rect->set_stretch_mode(TextureRect::StretchMode::Scale);
    sky_rect->set_size(Vector2(1280.0f, 720.0f));

    Node* root = new Node("MaincaftRoot");
    root->add_child(sky_rect);
    SceneTree::get().set_root(root);

    /*inicializacion del juego*/

    MaincaftWorld world;
    world.generate();

    Player player;

    const std::array<BlockType, 5> hotbar = {
        BlockType::Dirt,
        BlockType::Stone,
        BlockType::Wood,
        BlockType::Leaves,
        BlockType::Diamond
    };
    int selected_slot = 0;

    /*bucle principal*/

    window->set_frame_callback([&](double p_delta) {
        float dt = static_cast<float>(p_delta);

        // Regeneracion de mundo con R
        if (Input::is_key_just_pressed(Key::R)) {
            world.generate();
            player.position = Vector2(WORLD_W * TILE_SIZE * 0.5f, 80.0f);
            player.velocity = Vector2::ZERO;
        }

        // Seleccion de bloque en hotbar por teclado o rueda del mouse
        if (Input::is_key_just_pressed(Key::Num1)) selected_slot = 0;
        if (Input::is_key_just_pressed(Key::Num2)) selected_slot = 1;
        if (Input::is_key_just_pressed(Key::Num3)) selected_slot = 2;
        if (Input::is_key_just_pressed(Key::Num4)) selected_slot = 3;
        if (Input::is_key_just_pressed(Key::Num5)) selected_slot = 4;

        float scroll_y = Input::get_mouse_scroll().y;
        if (scroll_y != 0.0f) {
            selected_slot = static_cast<int>(Math::posmod(selected_slot + (scroll_y > 0.0f ? -1 : 1), 5));
        }

        // Interaccion de picado (clic izquierdo) y construccion (clic derecho)
        Vector2 mouse_pos = Input::get_mouse_position();
        int hover_tx = static_cast<int>(Math::floor(mouse_pos.x / TILE_SIZE));
        int hover_ty = static_cast<int>(Math::floor(mouse_pos.y / TILE_SIZE));

        if (hover_tx >= 0 && hover_tx < WORLD_W && hover_ty >= 0 && hover_ty < WORLD_H) {
            if (Input::is_mouse_button_pressed(MouseButton::Left)) {
                if (world.get_tile(hover_tx, hover_ty) != BlockType::Bedrock) {
                    world.set_tile(hover_tx, hover_ty, BlockType::Air);
                }
            } else if (Input::is_mouse_button_pressed(MouseButton::Right)) {
                Rect2 tile_rect(
                    static_cast<float>(hover_tx * TILE_SIZE),
                    static_cast<float>(hover_ty * TILE_SIZE),
                    static_cast<float>(TILE_SIZE),
                    static_cast<float>(TILE_SIZE)
                );
                // Evita colocar bloques encima de la hitbox del jugador
                if (!world.is_solid(hover_tx, hover_ty) && !tile_rect.intersects(player.get_rect())) {
                    world.set_tile(hover_tx, hover_ty, hotbar[static_cast<size_t>(selected_slot)]);
                }
            }
        }

        player.update(dt, world);
        SceneTree::get().iteration(dt);

        /*renderizado*/
        RenderingGeometry& geom = window->get_rendering_geometry();

        sky_rect->_draw(&geom);

        // Sol cuadrado clasico
        geom.draw_rect(Rect2(1110.0f, 55.0f, 68.0f, 68.0f), Color::from_hex("#ffe866"), true);

        // Bloques del mundo
        for (int y = 0; y < WORLD_H; ++y) {
            for (int x = 0; x < WORLD_W; ++x) {
                BlockType bt = world.get_tile(x, y);
                if (bt == BlockType::Air) continue;

                Rect2 r(
                    static_cast<float>(x * TILE_SIZE),
                    static_cast<float>(y * TILE_SIZE),
                    static_cast<float>(TILE_SIZE),
                    static_cast<float>(TILE_SIZE)
                );

                Color c = get_block_color(bt);
                geom.draw_rect(r, c, true);

                // Franja superior de cesped sobre el bloque Grass
                if (bt == BlockType::Grass) {
                    geom.draw_rect(Rect2(r.position.x, r.position.y + 8.0f, r.size.x, r.size.y - 8.0f),
                                   Color::from_hex("#7a5230"), true);
                }

                geom.draw_rect(r, c.darkened(0.25f), false, 1.0f);
            }
        }

        // Resaltado del bloque bajo el cursor
        if (hover_tx >= 0 && hover_tx < WORLD_W && hover_ty >= 0 && hover_ty < WORLD_H) {
            Rect2 cursor_rect(
                static_cast<float>(hover_tx * TILE_SIZE),
                static_cast<float>(hover_ty * TILE_SIZE),
                static_cast<float>(TILE_SIZE),
                static_cast<float>(TILE_SIZE)
            );
            geom.draw_rect(cursor_rect, Color::white(), false, 2.0f);
        }

        // Jugador (cabeza y cuerpo estilo bloque)
        Rect2 pr = player.get_rect();
        geom.draw_rect(Rect2(pr.position.x, pr.position.y, pr.size.x, 16.0f), Color::from_hex("#e0ac69"), true);
        geom.draw_rect(Rect2(pr.position.x, pr.position.y + 16.0f, pr.size.x, 16.0f), Color::from_hex("#1e88e5"), true);
        geom.draw_rect(Rect2(pr.position.x, pr.position.y + 32.0f, pr.size.x, 14.0f), Color::from_hex("#3949ab"), true);
        geom.draw_rect(pr, Color::black(), false, 1.5f);

        // Hotbar inferior
        const float slot_sz = 44.0f;
        const float gap = 6.0f;
        const float bar_w = 5 * slot_sz + 4 * gap;
        const float bar_x = (1280.0f - bar_w) * 0.5f;
        const float bar_y = 662.0f;

        for (int i = 0; i < 5; ++i) {
            Rect2 slot_r(bar_x + i * (slot_sz + gap), bar_y, slot_sz, slot_sz);
            geom.draw_rect(slot_r, Color(0.08f, 0.08f, 0.10f, 0.85f), true);
            geom.draw_rect(Rect2(slot_r.position.x + 8.0f, slot_r.position.y + 8.0f, slot_sz - 16.0f, slot_sz - 16.0f),
                           get_block_color(hotbar[static_cast<size_t>(i)]), true);

            Color border = (i == selected_slot) ? Color::from_hex("#ffe866") : Color(0.4f, 0.4f, 0.45f, 1.0f);
            geom.draw_rect(slot_r, border, false, (i == selected_slot) ? 3.0f : 1.0f);
        }

        // HUD superior
        if (font_ui.is_valid()) {
            std::string hud = std::string("MAINCAFT  |  [A/D] Mover  [Space] Saltar  [LMB] Picar  [RMB] Poner  [1-5] Bloque: ")
                            + get_block_name(hotbar[static_cast<size_t>(selected_slot)])
                            + "  |  [R] Nuevo mundo";
            geom.draw_rect(Rect2(12.0f, 10.0f, 820.0f, 28.0f), Color(0.0f, 0.0f, 0.0f, 0.45f), true);
            font_ui->draw_text(&geom, Vector2(20.0f, 16.0f), hud, Color::white());
        }
    });

    RenderingGlobal::get().run(nullptr, RenderingGlobal::ClosePolicy::WhenPrimaryClosed);

    SceneTree::get().shutdown();
    return 0;
}