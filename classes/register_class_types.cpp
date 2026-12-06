// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "register_class_types.h"
#include "core/class_db.h"

// Clases base
#include "object.h"
#include "classes/node.h"
#include "classes/resource.h"
#include "globals/rendering_global/window.h"

// Recursos
#include "classes/resources/texture.h"
#include "classes/resources/texture_2d.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/atlas_texture.h"
#include "classes/resources/gradient_texture_2d.h"
#include "classes/resources/noise_texture_2d.h"
#include "classes/resources/style_box.h"

// Clases 2D
#include "classes/spatial_2d.h"
#include "classes/2d/node_2d.h"
#include "classes/2d/camera_2d.h"
#include "classes/2d/sprite_2d.h"

// Clases de interfaz
#include "classes/interface/interface.h"
#include "classes/interface/button.h"
#include "classes/interface/label.h"
#include "classes/interface/container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/grid_container.h"
#include "classes/interface/center_container.h"
#include "classes/interface/margin_container.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/panel.h"
#include "classes/interface/panel_container.h"

void register_core_classes() {
    // Raíz y base
    ClassDB::register_class<Object>();
    ClassDB::register_class<Resource>();
    ClassDB::register_class<Window>();

    // Recursos
    ClassDB::register_class<Texture>();
    ClassDB::register_class<Texture2D>();
    ClassDB::register_class<FontResource>();
    ClassDB::register_class<AtlasTexture>();
    ClassDB::register_class<GradientTexture2D>();
    ClassDB::register_class<NoiseTexture2D>();
    ClassDB::register_class<StyleBox>();
    ClassDB::register_class<StyleBoxEmpty>();
    ClassDB::register_class<StyleBoxFlat>();
    ClassDB::register_class<StyleBoxLine>();
    ClassDB::register_class<StyleBoxTexture>();

    // Nodos Principales
    ClassDB::register_class<Node>();
    ClassDB::register_class<Spatial2D>();
    ClassDB::register_class<Node2D>();
    ClassDB::register_class<Interface>();

    // Nodos 2D
    ClassDB::register_class<Camera2D>();
    ClassDB::register_class<Sprite2D>();

    // Nodos Interfaz
    ClassDB::register_class<Button>();
    ClassDB::register_class<Label>();
    ClassDB::register_class<Container>();
    ClassDB::register_class<BoxContainer>();
    ClassDB::register_class<VBoxContainer>();
    ClassDB::register_class<HBoxContainer>();
    ClassDB::register_class<GridContainer>();
    ClassDB::register_class<CenterContainer>();
    ClassDB::register_class<MarginContainer>();
    ClassDB::register_class<LineEdit>();
    ClassDB::register_class<Panel>();
    ClassDB::register_class<PanelContainer>();
}