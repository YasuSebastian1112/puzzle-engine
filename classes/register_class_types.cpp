// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#include "register_class_types.h"
#include "core/class_db.h"

/*clases base*/
#include "object.h"
#include "classes/ref_counted.h"
#include "classes/file_access.h"
#include "classes/node.h"
#include "classes/resource.h"
#include "globals/rendering_global/window.h"

/*recursos*/
#include "classes/resources/texture.h"
#include "classes/resources/texture_2d.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/atlas_texture.h"
#include "classes/resources/gradient_texture_2d.h"
#include "classes/resources/noise_texture_2d.h"
#include "classes/resources/style_box.h"
#include "classes/resources/scene.h"
#include "classes/resources/theme.h"

/*clases 2d*/
#include "classes/spatial_2d.h"
#include "classes/2d/node_2d.h"
#include "classes/2d/camera_2d.h"
#include "classes/2d/sprite_2d.h"

/*clases de interfaz*/
#include "classes/interface/interface.h"
#include "classes/interface/color_rect.h"
#include "classes/interface/texture_rect.h"
#include "classes/interface/label.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/panel.h"
#include "classes/interface/button.h"
#include "classes/interface/check_box.h"
#include "classes/interface/option_button.h"
#include "classes/interface/spin_box.h"
#include "classes/interface/separator.h"
#include "classes/interface/slider.h"
#include "classes/interface/tree.h"
#include "classes/interface/container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/grid_container.h"
#include "classes/interface/center_container.h"
#include "classes/interface/margin_container.h"
#include "classes/interface/panel_container.h"
#include "classes/interface/scroll_container.h"
#include "classes/interface/split_container.h"
#include "classes/interface/tab_container.h"
#include "classes/interface/text_edit.h"
#include "classes/interface/popup_menu.h"
#include "classes/interface/color_picker_button.h"
#include "classes/interface/resource_picker.h"

/*Extras y Utilidades*/
#include "classes/extra/file_dialog.h"
#include "classes/extra/accept_dialog.h"
#include "core/boot_splash.h"

/*registro de clases del nucleo*/

void register_core_classes() {
    // Raiz, conteo de referencias y utilidades base
    ClassDB::register_class<Object>();
    ClassDB::register_class<RefCounted>();
    ClassDB::register_class<FileAccess>();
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
    ClassDB::register_class<Scene>();
    ClassDB::register_class<Theme>();

    // Nodos principales
    ClassDB::register_class<Node>();
    ClassDB::register_class<Spatial2D>();
    ClassDB::register_class<Node2D>();
    ClassDB::register_class<Interface>();

    // Nodos 2D
    ClassDB::register_class<Camera2D>();
    ClassDB::register_class<Sprite2D>();

    // Controles de interfaz
    ClassDB::register_class<ColorRect>();
    ClassDB::register_class<TextureRect>();
    ClassDB::register_class<Label>();
    ClassDB::register_class<LineEdit>();
    ClassDB::register_class<Panel>();
    ClassDB::register_class<Button>();
    ClassDB::register_class<CheckBox>();
    ClassDB::register_class<OptionButton>();
    ClassDB::register_class<SpinBox>();
    ClassDB::register_class<Separator>();
    ClassDB::register_class<HSeparator>();
    ClassDB::register_class<VSeparator>();
    ClassDB::register_class<Slider>();
    ClassDB::register_class<HSlider>();
    ClassDB::register_class<VSlider>();
    ClassDB::register_class<TabBar>();
    ClassDB::register_class<Tree>();
    ClassDB::register_class<TextEdit>();
    ClassDB::register_class<PopupMenu>();
    ClassDB::register_class<MenuBar>();
    ClassDB::register_class<ColorPickerButton>();
    ClassDB::register_class<ResourcePicker>();

    // Contenedores de interfaz
    ClassDB::register_class<Container>();
    ClassDB::register_class<BoxContainer>();
    ClassDB::register_class<VBoxContainer>();
    ClassDB::register_class<HBoxContainer>();
    ClassDB::register_class<GridContainer>();
    ClassDB::register_class<CenterContainer>();
    ClassDB::register_class<MarginContainer>();
    ClassDB::register_class<PanelContainer>();
    ClassDB::register_class<ScrollContainer>();
    ClassDB::register_class<SplitContainer>();
    ClassDB::register_class<HSplitContainer>();
    ClassDB::register_class<VSplitContainer>();
    ClassDB::register_class<TabContainer>();

    /*Extras y Utilidades*/
    ClassDB::register_class<FileDialog>();
    ClassDB::register_class<AcceptDialog>();
    ClassDB::register_class<BootSplash>();

}