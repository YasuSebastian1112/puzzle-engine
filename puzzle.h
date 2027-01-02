// ========================================================================= //
// PUZZLE ENGINE - 2D/3D GAME ENGINE
// ------------------------------------------------------------------------- //
// Copyright (c) 2026 Sebastian Alonso Sanchez (Billilol / Yatagarasu)
// All rights reserved.
// ========================================================================= //

#pragma once

/*nucleo, tipos y reflexion*/
#include "core/color.h"
#include "core/puzzle_string.h"
#include "core/variant.h"
#include "core/property_converter.h"
#include "core/class_db.h"
#include "core/script_registry.h"
#include "core/project_settings.h"
#include "core/scene_tree.h"
#include "core/viewport.h"

/*matematicas, tiempo e hilos*/
#include "core/mathematics/math_definitions.h"
#include "core/mathematics/math_functions.h"
#include "core/mathematics/math_2d.h"
#include "core/mathematics/transform_2d.h"
#include "core/mathematics/curve.h"
#include "core/time/engine_time.h"
#include "core/threading/thread.h"
#include "core/threading/job_system.h"

/*plataforma, entrada y ventana*/
#include "platform/logger.h"
#include "platform/os.h"
#include "platform/system_info.h"
#include "globals/input/key_codes.h"
#include "globals/input/input_map.h"
#include "globals/input/input.h"
#include "globals/rendering_global/window.h"
#include "globals/rendering_global/rendering_global.h"
#include "globals/rendering_global/device/rendering_device.h"
#include "globals/rendering_global/device/rendering_geometry.h"
#include "globals/rendering_global/device/rendering_texture.h"

/*base de objetos, archivos y nodos 2d*/
#include "classes/object.h"
#include "classes/ref_counted.h"
#include "classes/resource.h"
#include "classes/file_access.h"
#include "classes/node.h"
#include "classes/spatial_2d.h"
#include "classes/2d/node_2d.h"
#include "classes/2d/sprite_2d.h"
#include "classes/2d/camera_2d.h"

/*recursos*/
#include "classes/resources/scene.h"
#include "classes/resources/texture.h"
#include "classes/resources/texture_2d.h"
#include "classes/resources/atlas_texture.h"
#include "classes/resources/gradient_texture_2d.h"
#include "classes/resources/noise_texture_2d.h"
#include "classes/resources/font_resource.h"
#include "classes/resources/style_box.h"
#include "classes/resources/theme.h"

/*interfaz y contenedores*/
#include "classes/interface/interface.h"
#include "classes/interface/container.h"
#include "classes/interface/box_container.h"
#include "classes/interface/center_container.h"
#include "classes/interface/grid_container.h"
#include "classes/interface/margin_container.h"
#include "classes/interface/panel_container.h"
#include "classes/interface/scroll_container.h"
#include "classes/interface/split_container.h"
#include "classes/interface/tab_container.h"

/*controles de interfaz*/
#include "classes/interface/panel.h"
#include "classes/interface/color_rect.h"
#include "classes/interface/texture_rect.h"
#include "classes/interface/separator.h"
#include "classes/interface/label.h"
#include "classes/interface/button.h"
#include "classes/interface/check_box.h"
#include "classes/interface/option_button.h"
#include "classes/interface/color_picker_button.h"
#include "classes/interface/slider.h"
#include "classes/interface/spin_box.h"
#include "classes/interface/line_edit.h"
#include "classes/interface/text_edit.h"
#include "classes/interface/popup_menu.h"
#include "classes/interface/tree.h"
#include "classes/interface/resource_picker.h"

/*dialogos extra*/
#include "classes/extra/accept_dialog.h"
#include "classes/extra/file_dialog.h"