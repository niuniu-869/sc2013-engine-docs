/*
 * Compile-time verification test for all 10 SimCity (2013) C11 guest layout headers.
 * Verifies zero syntax errors, zero warnings under -Wall -Wextra -Werror, and
 * zero identifier collisions when all headers are included in one translation unit.
 *
 * Usage:
 *   gcc -std=c11 -Wall -Wextra -Werror -Iinclude tests/compile_check.c -fsyntax-only
 */

#include "sc2013/assets.h"
#include "sc2013/camera.h"
#include "sc2013/layers_post.h"
#include "sc2013/lighting_shadow.h"
#include "sc2013/particles_decals.h"
#include "sc2013/rcq.h"
#include "sc2013/roads.h"
#include "sc2013/scene_buckets.h"
#include "sc2013/terrain_water.h"
#include "sc2013/units_impostors.h"

size_t sc2013_layout_headers_compile_check(void) {
    return sizeof(sc_asset_tex_mgr_t) +
           sizeof(CamGlideGuest) +
           sizeof(LpScriptRendererGuest) +
           sizeof(LsSunSkyInfo) +
           sizeof(pd_effects_renderer_t) +
           sizeof(RcqPlayerGuest) +
           sizeof(sc_road_path_network_t) +
           sizeof(sc_graphics_simple_mesh_t) +
           sizeof(sc_tessendorf_water_t) +
           sizeof(sc_ui_agent_gfx_desc_t);
}
