#ifndef SC2013_RW_GUEST_LAYOUTS_TERRAIN_WATER_H
#define SC2013_RW_GUEST_LAYOUTS_TERRAIN_WATER_H

/*
 * Pure x86 guest memory layout definitions for SimCity 2013 terrain, heightmap
 * strata baking (P004-P010), water surface CDLOD patches (P029/P030), and
 * Tessendorf ocean FFT solver (SC::cTessendorfWater, P039-P123).
 *
 * Target binary: SimCity (2013) Windows x86 EA App retail 10.3.6.0
 * (ImageBase 0x00400000, SizeOfImage 0x00C6E000, TimeDateStamp 0x69EBFE4D),
 * live-verified across 3 retail city saves.
 *
 * Conventions:
 *   - All guest pointers are 32-bit guest virtual addresses (`uint32_t`).
 *   - All symbols use `SC_TW_` / `sc_terrain_` / `sc_tessendorf_` / `sc_bvh_`
 *     prefixes so this header may be included alongside `scene_buckets.h` and
 *     `layers_post.h` without identifier collisions.
 *   - Unknown or unverified padding bytes are named `_pad_XXXX`.
 *   - Pure layout header: zero logic, zero host dependencies beyond <stddef.h>
 *     and <stdint.h>. Must compile under `-std=c11 -Wall -Wextra -Werror`.
 */

#include <stddef.h>
#include <stdint.h>

/* =========================================================================
 * Static constants & dimensions
 * ========================================================================= */
enum {
    SC_TW_FFT_SIZE           = 256u,
    SC_TW_FFT_STAGES         = 8u,
    SC_TW_FFT_CASCADES       = 4u,   /* cascade 4 (Spectrum34.zw) is identically 0 */
    SC_TW_FFT_PASS_COUNT     = 85u,  /* 2 init + 40 FFTX + 40 FFTY + 3 synth */
    SC_TW_FFT_TEXTURES       = 5u,   /* fftA0..fftA4 ping-ponged with fftB0..fftB4 */

    SC_TW_STRATA_COUNT       = 3u,   /* strata[0..2]; strata[1] is active city stratum */
    SC_TW_STRATA_RT_DIM      = 256u, /* 256x256 D3DFMT_L16 height & A8R8G8B8 normal */
    SC_TW_STRATA_DELTA_DIM   = 128u, /* 128x128 D3DFMT_L16 mDeltaHeightTex */
    SC_TW_CONTROLMAP_DIM     = 512u, /* 512x512 D3DFMT_A8R8G8B8 controlMapRT */
    SC_TW_CPU_TILE_DIM       = 256u, /* 256x256 uint16_t bottom-up CPU height tile */
    SC_TW_CPU_TILE_COUNT     = 4u,   /* 2x2 active region tiles at cTerrain+0x27b1c */
    SC_TW_BVH_DIM            = 128u, /* 128x128 SCBvhHeightField vertex grid */

    SC_TW_PATCH_STRIDE       = 0x00bcu, /* 188 bytes per sc_terrain_patch_item_t */
    SC_TW_PATCH_FVEC_SIZE    = 0x8d10u, /* inline eastl::fixed_vector block stride */
    SC_TW_GRID_MESH_SIZE     = 0x0054u, /* 84 bytes per sc_terrain_grid_mesh_t */
    SC_TW_WATER_SIZE         = 0x0120u, /* 288 bytes per sc_tessendorf_water_t */
    SC_TW_TERRAIN_DUMP_SIZE  = 0x28000u /* conservative contiguous span of cTerrain */
};

/* Standard CDLOD grid mesh dimensions (TRIANGLESTRIP=5, stride=16 B) */
enum {
    SC_TW_MESH_TERRAIN_LO_VERTS = 961u,  /* 31 x 31 */
    SC_TW_MESH_TERRAIN_LO_PRIMS = 1888u,
    SC_TW_MESH_TERRAIN_HI_VERTS = 3721u, /* 61 x 61 */
    SC_TW_MESH_TERRAIN_HI_PRIMS = 7378u,
    SC_TW_MESH_WATER_LO_VERTS   = 441u,  /* 21 x 21 */
    SC_TW_MESH_WATER_LO_PRIMS   = 858u,
    SC_TW_MESH_WATER_HI_VERTS   = 1681u, /* 41 x 41 */
    SC_TW_MESH_WATER_HI_PRIMS   = 3318u,
    SC_TW_MESH_SKIRT_LO_VERTS   = 62u,
    SC_TW_MESH_SKIRT_LO_PRIMS   = 62u,
    SC_TW_MESH_SKIRT_HI_VERTS   = 122u,
    SC_TW_MESH_SKIRT_HI_PRIMS   = 122u,
    SC_TW_MESH_WORLDTBL_VERTS   = 4u,    /* TRIANGLELIST=4 */
    SC_TW_MESH_WORLDTBL_PRIMS   = 2u
};

/* =========================================================================
 * Verified guest global singleton & constant addresses (base 0x00400000)
 * ========================================================================= */
enum {
    SC_TW_GVA_APP_CONFIG           = 0x00e4ffc4u, /* global property/config singleton */
    SC_TW_GVA_SHADER_STATE_TABLE   = 0x00e71548u, /* uint32_t[] indexed by slot id */
    SC_TW_GVA_PROXY_D3D9_DEVICE    = 0x00e738a8u, /* IDirect3DDevice9* (RCQ encoder) */
    SC_TW_GVA_RENDER_FRAME_COUNTER = 0x00e73ef4u, /* uint32_t g_RenderFrameCounter */

    SC_TW_GVA_TERRAIN_GAME         = 0x00fe13f4u, /* SC::cTerrainGame* (getter 0x006382b0) */
    SC_TW_GVA_PHYSICS_WORLD        = 0x010164a4u, /* SC::cPhysicsWorld* */
    SC_TW_GVA_HEIGHT_RANGE         = 0x0103e884u, /* float (2048.0f in live city) */
    SC_TW_GVA_HEIGHT_BIAS          = 0x0103e888u, /* float (-1024.0f in live city) */

    SC_TW_GVA_CONST_INV_65535      = 0x00d03074u, /* float 1.0f / 65535.0f (0x37800080) */
    SC_TW_GVA_CONST_NEG_1024       = 0x00d229ecu, /* float -1024.0f (skirt min Z) */
    SC_TW_GVA_CONST_2048           = 0x00d23738u, /* float 2048.0f (tile world span) */
    SC_TW_GVA_CONST_NEG_0_125      = 0x00da48c4u  /* float -0.125f (-256 / 2048) */
};

/* Verified guest vtables & RTTI */
enum {
    SC_TW_VTBL_PROXY_D3D9_DEVICE   = 0x00cfb900u,
    SC_TW_VTBL_BVH_HEIGHTFIELD     = 0x00d28194u, /* SCBvhHeightField */
    SC_TW_VTBL_TERRAIN_GROUND      = 0x00da47acu, /* SC::cTerrainGround */
    SC_TW_VTBL_TERRAIN_ROCK        = 0x00da47d4u, /* SC::cTerrainRock */
    SC_TW_VTBL_TESSENDORF_WATER    = 0x00da5880u, /* SC::cTessendorfWater */
    SC_TW_RTTI_TD_TESSENDORF_WATER = 0x00e4b8d4u
};

/* Verified DrawLayer / cTerrainRenderable layer ID hashes */
enum {
    SC_TW_LAYER_GBUFFER            = 0x89a42b88u, /* main G-Buffer pass (P012 / P011) */
    SC_TW_LAYER_SHADOW_CASC        = 0xbf9e0f67u, /* CSM cascades (3x) */
    SC_TW_LAYER_FORWARD_HDR        = 0xb711ae7bu, /* HDR opaque/sky pass (P023 / P022) */
    SC_TW_LAYER_TRANSPARENT        = 0xd99d4b0cu, /* transparent pass */

    SC_TW_SUBLAYER_TERRAIN_0       = 0x912bfe8fu, /* terrain_patches (kind 0) */
    SC_TW_SUBLAYER_TERRAIN_1       = 0x46735c96u, /* terrain_patches (kind 0) */
    SC_TW_SUBLAYER_TERRAIN_2       = 0xa8709e67u, /* terrain_patches (kind 0) */
    SC_TW_SUBLAYER_WATER           = 0xf0cb12d5u, /* water_patches (kind 1) */
    SC_TW_SUBLAYER_SKIRT           = 0x0eb085c7u, /* skirt_patches (kind 2) */
    SC_TW_SUBLAYER_SHADOW          = 0x3d30ab76u, /* shadow_patches (kind 3, CSM, cfg>=2) */
    SC_TW_SUBLAYER_TILE_CACHE      = 0xda249aa0u, /* cTerrainTileCache update (0x00c0b2f0) */
    SC_TW_SUBLAYER_SKIP_SENTINEL   = 0x21d717f9u, /* skipped in 0x00bfaeb7 */
    SC_TW_SUBLAYER_FOREST_0        = 0x18382c78u, /* cTerrainForest (0x00c00940) */
    SC_TW_SUBLAYER_FOREST_1        = 0x3a73d0c5u,
    SC_TW_SUBLAYER_FOREST_2        = 0x789b1630u,
    SC_TW_SUBLAYER_STRATA_EARLY    = 0x0f1f7671u, /* calls 0x00beed90 */
    SC_TW_SUBLAYER_STRATA_HEIGHT   = 0x0cc9f32cu, /* calls 0x00beea80 -> 0x00bf58a0 */
    SC_TW_SUBLAYER_STRATA_NORMAL   = 0x0cc9f32bu, /* calls 0x00beea70 + 0x00bef1e0 */
    SC_TW_SUBLAYER_WATER_FFT       = 0x26ca3d03u  /* calls 0x00bf1030 */
};

/* Config property IDs & shader parameter slots */
enum {
    SC_TW_CFG_EXTRA_PATCH_QUAL     = 0x0dd9de09u, /* >= 2 enables extra_patches */
    SC_TW_CFG_WATER_FFT_CALC       = 0x4d071a95u, /* SCMain waterFFTCalc enable */
    SC_TW_CFG_WATER_QUALITY        = 0xe1408308u, /* cTessendorfWater::mQualityLevel */

    SC_TW_SLOT_WATER_INIT          = 0x0284u,
    SC_TW_SLOT_WATER_FFT           = 0x0288u,
    SC_TW_SLOT_WATER_CHOPPY        = 0x0289u,
    SC_TW_SLOT_WATER_NORMALS       = 0x028au,
    SC_TW_SLOT_STRATA_NORMAL       = 0x028eu,
    SC_TW_SLOT_STRATA_HEIGHT       = 0x028fu,
    SC_TW_SLOT_WORLD_TABLE         = 0x0293u
};

/* Verified guest function VAs */
enum {
    SC_TW_FN_GET_TERRAIN_GAME      = 0x006382b0u,
    SC_TW_FN_DRAW_LAYER            = 0x0048a580u,
    SC_TW_FN_VIEWER_BEGIN          = 0x0043a370u,
    SC_TW_FN_DRAW_INDEXED_WRAP     = 0x00437050u,
    SC_TW_FN_DRAW_INDEXED_SIMPLE   = 0x004374f0u,
    SC_TW_FN_FRUSTUM_TEST_AABB     = 0x004ac1b0u,

    SC_TW_FN_RENDER_CHUNKS         = 0x00becc10u,
    SC_TW_FN_SAMPLE_CPU_HEIGHT     = 0x00bef410u,
    SC_TW_FN_GRID_MESH_DRAW        = 0x00bf3820u,
    SC_TW_FN_GRID_MESH_DRAW_SIMPLE = 0x00bf3850u,
    SC_TW_FN_CHUNK_DRAW            = 0x00bf4cc0u,
    SC_TW_FN_STRATA_FIND_CURRENT   = 0x00bf5810u,
    SC_TW_FN_STRATA_BAKE_NORMALS   = 0x00bf5850u, /* forward 0->1->2 (P008-P010) */
    SC_TW_FN_STRATA_BAKE_HEIGHTS   = 0x00bf58a0u, /* reverse 2->1->0 (P004-P006) */
    SC_TW_FN_CDLOD_RANGE           = 0x00bf7cb0u,
    SC_TW_FN_GET_HEIGHT_BOUND      = 0x00bf86c0u,
    SC_TW_FN_CDLOD_IN_RANGE        = 0x00bf8830u,
    SC_TW_FN_PATCH_BUILD_AABB      = 0x00bf8af0u, /* water cull: min_h > mWaterLevel */
    SC_TW_FN_RENDER_WORLD_TABLE    = 0x00bf91b0u,
    SC_TW_FN_PATCH_SET_PARAMS      = 0x00bfaa70u,
    SC_TW_FN_PATCH_DRAW            = 0x00bfacf0u,
    SC_TW_FN_RENDER_DISPATCH       = 0x00bfaf70u,
    SC_TW_FN_QUADTREE_EVAL_NODE    = 0x00bfc850u,
    SC_TW_FN_QUADTREE_RECURSE      = 0x00bfd130u,
    SC_TW_FN_QUADTREE_COLLECT      = 0x00bfd400u,
    SC_TW_FN_TERRAIN_FOREST_DRAW   = 0x00c00940u,
    SC_TW_FN_TERRAIN_REND_RENDER   = 0x00c02be0u,
    SC_TW_FN_WATER_GEN_SPECTRUM    = 0x00c04640u,
    SC_TW_FN_WATER_UPDATE          = 0x00c07540u,
    SC_TW_FN_STRATA_HEIGHT_PASS    = 0x00c07730u,
    SC_TW_FN_STRATA_NORMAL_PASS    = 0x00c07d00u,
    SC_TW_FN_STRATA_HEIGHT_DRAW    = 0x00c08060u,
    SC_TW_FN_TILE_CACHE_RESOLVE    = 0x00c08fb0u,
    SC_TW_FN_TILE_CACHE_MAP_BOUND  = 0x00c092f0u,
    SC_TW_FN_TILE_CACHE_GET_TEX    = 0x00c0a160u
};

/* Patch list kind indices in cTerrainRender */
typedef enum sc_terrain_patch_kind_e {
    SC_TW_PATCH_TERRAIN = 0, /* offset +0x00000 in cTerrainRender */
    SC_TW_PATCH_WATER   = 1, /* offset +0x08d10 in cTerrainRender */
    SC_TW_PATCH_SKIRT   = 2, /* offset +0x11a20 in cTerrainRender */
    SC_TW_PATCH_SHADOW  = 3  /* offset +0x1a730 in cTerrainRender (CSM terrain shadows) */
} sc_terrain_patch_kind_t;

/* =========================================================================
 * Common x86 container & D3D9 wrapper headers
 * ========================================================================= */

/* eastl::vector<T> (12 bytes on x86) */
typedef struct sc_tw_vec_s {
    uint32_t mp_begin;
    uint32_t mp_end;
    uint32_t mp_capacity;
} sc_tw_vec_t;
_Static_assert(sizeof(sc_tw_vec_t) == 12u, "sc_tw_vec_t size");

/* RW vertex buffer wrapper (referenced by sc_terrain_grid_mesh_t::vb_wrap_va) */
typedef struct sc_tw_vb_wrap_s {
    uint32_t _pad_0000;
    uint32_t d3d_vb_va;    /* +0x04 IDirect3DVertexBuffer9* */
    uint32_t start_vertex; /* +0x08 base vertex / offset */
    uint32_t _pad_000c[2];
    uint8_t  stride;       /* +0x14 vertex stride in bytes (16 for terrain/water) */
    uint8_t  _pad_0015[3];
} sc_tw_vb_wrap_t;
_Static_assert(offsetof(sc_tw_vb_wrap_t, d3d_vb_va) == 0x04u, "vb_wrap.d3d_vb_va");
_Static_assert(offsetof(sc_tw_vb_wrap_t, start_vertex) == 0x08u, "vb_wrap.start_vertex");
_Static_assert(offsetof(sc_tw_vb_wrap_t, stride) == 0x14u, "vb_wrap.stride");
_Static_assert(sizeof(sc_tw_vb_wrap_t) == 0x18u, "sc_tw_vb_wrap_t size");

/* RW index buffer wrapper (referenced by sc_terrain_grid_mesh_t::ib_wrap_va) */
typedef struct sc_tw_ib_wrap_s {
    uint32_t d3d_ib_va;    /* +0x00 IDirect3DIndexBuffer9* */
    uint32_t base_index;   /* +0x04 start index */
    uint32_t _pad_0008[3];
    uint32_t prim_type;    /* +0x14 D3DPRIMITIVETYPE (4=TRIANGLELIST, 5=TRIANGLESTRIP) */
} sc_tw_ib_wrap_t;
_Static_assert(offsetof(sc_tw_ib_wrap_t, d3d_ib_va) == 0x00u, "ib_wrap.d3d_ib_va");
_Static_assert(offsetof(sc_tw_ib_wrap_t, base_index) == 0x04u, "ib_wrap.base_index");
_Static_assert(offsetof(sc_tw_ib_wrap_t, prim_type) == 0x14u, "ib_wrap.prim_type");
_Static_assert(sizeof(sc_tw_ib_wrap_t) == 0x18u, "sc_tw_ib_wrap_t size");

/* =========================================================================
 * Terrain grid mesh, patch item, chunk & strata layouts
 * ========================================================================= */

/* Terrain/water static grid mesh (0x54 B, drawn by 0x00bf3820 / 0x00bf3850) */
typedef struct sc_terrain_grid_mesh_s {
    uint8_t  _pad_0000[0x18];
    uint32_t num_vertices; /* +0x18 */
    uint32_t _pad_001c;
    uint32_t vb_wrap_va;   /* +0x20 -> sc_tw_vb_wrap_t */
    uint8_t  _pad_0024[0x10];
    uint32_t index_count;  /* +0x34 (for TRIANGLESTRIP, prim_count = index_count - 2) */
    uint32_t _pad_0038;
    uint32_t ib_wrap_va;   /* +0x3c -> sc_tw_ib_wrap_t */
    uint8_t  _pad_0040[0x10];
    uint32_t vd_wrap_va;   /* +0x50 vertex declaration wrapper */
} sc_terrain_grid_mesh_t;
_Static_assert(offsetof(sc_terrain_grid_mesh_t, num_vertices) == 0x18u, "grid_mesh.num_vertices");
_Static_assert(offsetof(sc_terrain_grid_mesh_t, vb_wrap_va) == 0x20u, "grid_mesh.vb_wrap_va");
_Static_assert(offsetof(sc_terrain_grid_mesh_t, index_count) == 0x34u, "grid_mesh.index_count");
_Static_assert(offsetof(sc_terrain_grid_mesh_t, ib_wrap_va) == 0x3cu, "grid_mesh.ib_wrap_va");
_Static_assert(offsetof(sc_terrain_grid_mesh_t, vd_wrap_va) == 0x50u, "grid_mesh.vd_wrap_va");
_Static_assert(sizeof(sc_terrain_grid_mesh_t) == 0x54u, "sc_terrain_grid_mesh_t size");

/* Single CDLOD patch record emitted by quadtree collection (0xbc = 188 B) */
typedef struct sc_terrain_patch_item_s {
    uint8_t  _pad_0000[0x24];
    uint8_t  transform_raw[0x38]; /* +0x24 transform block passed to 0x004a7850 */
    int32_t  level;               /* +0x5c quadtree LOD level */
    int32_t  tile_x;              /* +0x60 tile X coordinate at `level` */
    int32_t  tile_y;              /* +0x64 tile Y coordinate at `level` */
    uint8_t  _pad_0068[0x0c];
    uint8_t  is_low_res;          /* +0x74 0=hi-res mesh, nonzero=lo-res mesh (live-verified) */
    uint8_t  _pad_0075[0x13];
    float    tessellation[4];     /* +0x88..+0x94 mTessellation */
    float    crack_fixing[4];     /* +0x98..+0xa4 mCrackFixing */
    float    misc_zw[2];          /* +0xa8..+0xac mMisc.zw */
    uint8_t  _pad_00b0[0x0c];
} sc_terrain_patch_item_t;
_Static_assert(offsetof(sc_terrain_patch_item_t, transform_raw) == 0x24u, "patch.transform_raw");
_Static_assert(offsetof(sc_terrain_patch_item_t, level) == 0x5cu, "patch.level");
_Static_assert(offsetof(sc_terrain_patch_item_t, tile_x) == 0x60u, "patch.tile_x");
_Static_assert(offsetof(sc_terrain_patch_item_t, tile_y) == 0x64u, "patch.tile_y");
_Static_assert(offsetof(sc_terrain_patch_item_t, is_low_res) == 0x74u, "patch.is_low_res");
_Static_assert(offsetof(sc_terrain_patch_item_t, tessellation) == 0x88u, "patch.tessellation");
_Static_assert(offsetof(sc_terrain_patch_item_t, crack_fixing) == 0x98u, "patch.crack_fixing");
_Static_assert(offsetof(sc_terrain_patch_item_t, misc_zw) == 0xa8u, "patch.misc_zw");
_Static_assert(sizeof(sc_terrain_patch_item_t) == 0xbcu, "sc_terrain_patch_item_t size");

/* eastl::fixed_vector<sc_terrain_patch_item_t, ...> block (0x8d10 B stride) */
typedef struct sc_terrain_patch_fvec_s {
    uint32_t mp_begin;            /* +0x00 -> sc_terrain_patch_item_t[] (inline or heap) */
    uint32_t mp_end;              /* +0x04 (count = (mp_end - mp_begin) / 0xbc) */
    uint32_t mp_capacity;         /* +0x08 */
    uint8_t  _pad_000c[0x8d10u - 0x0cu]; /* allocator + inline buffer */
} sc_terrain_patch_fvec_t;
_Static_assert(sizeof(sc_terrain_patch_fvec_t) == 0x8d10u, "sc_terrain_patch_fvec_t size");

/* cTerrainChunk (drawn by 0x00becc10 -> 0x00bf4cc0) */
typedef struct sc_terrain_chunk_s {
    uint8_t  _pad_0000[0x20];
    uint32_t grid_mesh_va; /* +0x20 -> sc_terrain_grid_mesh_t */
    uint32_t mat_array_va; /* +0x24 -> uint32_t[] material pointers indexed by pass slot */
} sc_terrain_chunk_t;
_Static_assert(offsetof(sc_terrain_chunk_t, grid_mesh_va) == 0x20u, "chunk.grid_mesh_va");
_Static_assert(offsetof(sc_terrain_chunk_t, mat_array_va) == 0x24u, "chunk.mat_array_va");
_Static_assert(sizeof(sc_terrain_chunk_t) == 0x28u, "sc_terrain_chunk_t size");

/* RW texture handle chain (e.g. strata->delta_height_tex_va -> inner -> +0x08 IDirect3DTexture9*) */
typedef struct sc_tw_tex_inner_s {
    uint32_t _pad_0000[2];
    uint32_t d3d_tex_va;         /* +0x08 IDirect3DTexture9* proxy VA */
} sc_tw_tex_inner_t;
_Static_assert(offsetof(sc_tw_tex_inner_t, d3d_tex_va) == 0x08u, "tex_inner.d3d_tex_va");

typedef struct sc_tw_tex_handle_s {
    uint32_t inner_va;           /* +0x00 -> sc_tw_tex_inner_t */
} sc_tw_tex_handle_t;
_Static_assert(offsetof(sc_tw_tex_handle_t, inner_va) == 0x00u, "tex_handle.inner_va");

/* cTerrainStrata (baked in P004-P006 heights & P008-P010 normals) */
typedef struct sc_terrain_strata_s {
    uint8_t  _pad_0000[0x08];
    uint32_t source_ptr_va;      /* +0x08 nonzero ptr for strata[0..1], 0 for base strata[2] (0x00c07730) */
    uint32_t delta_height_tex_va;/* +0x0c -> sc_tw_tex_handle_t (128x128 L16 mDeltaHeightTex, strata[1]) */
    uint8_t  _pad_0010[0x28];
    uint32_t height_map_rt_va;   /* +0x38 -> sc_tw_tex_handle_t (256x256 L16 mHeightMapRT) */
    uint8_t  _pad_003c[0x08];
    uint32_t normal_map_rt_va;   /* +0x44 -> sc_tw_tex_handle_t (256x256 A8R8G8B8 mNormalMapRT) */
    uint8_t  _pad_0048[0x24];
    uint32_t normal_shader_va;   /* +0x6c (slot 0x28e) */
    uint32_t normal_tex_set_va;  /* +0x70 */
    uint8_t  _pad_0074[0x10];
    uint32_t height_shader_va;   /* +0x84 (slot 0x28f) */
    uint32_t height_tex_set_va;  /* +0x88 */
    uint8_t  _pad_008c[0x14];
    uint32_t parent_strata_va;   /* +0xa0 -> sc_terrain_strata_t* */
    uint8_t  is_current;         /* +0xa4 1 for active stratum (strata[1], 0x00bf5810) */
    uint8_t  _pad_00a5[0x03];
} sc_terrain_strata_t;
_Static_assert(offsetof(sc_terrain_strata_t, source_ptr_va) == 0x08u, "strata.source_ptr_va");
_Static_assert(offsetof(sc_terrain_strata_t, delta_height_tex_va) == 0x0cu, "strata.delta_height_tex_va");
_Static_assert(offsetof(sc_terrain_strata_t, height_map_rt_va) == 0x38u, "strata.height_map_rt_va");
_Static_assert(offsetof(sc_terrain_strata_t, normal_map_rt_va) == 0x44u, "strata.normal_map_rt_va");
_Static_assert(offsetof(sc_terrain_strata_t, normal_shader_va) == 0x6cu, "strata.normal_shader_va");
_Static_assert(offsetof(sc_terrain_strata_t, height_shader_va) == 0x84u, "strata.height_shader_va");
_Static_assert(offsetof(sc_terrain_strata_t, parent_strata_va) == 0xa0u, "strata.parent_strata_va");
_Static_assert(offsetof(sc_terrain_strata_t, is_current) == 0xa4u, "strata.is_current");
_Static_assert(sizeof(sc_terrain_strata_t) == 0xa8u, "sc_terrain_strata_t size");

/* cTerrainStrataManager (embedded at cTerrain + 0x28) */
typedef struct sc_terrain_strata_mgr_s {
    uint8_t     _pad_0000[0x10];
    sc_tw_vec_t strata_vec; /* +0x10 eastl::vector<sc_terrain_strata_t*> */
} sc_terrain_strata_mgr_t;
_Static_assert(offsetof(sc_terrain_strata_mgr_t, strata_vec) == 0x10u, "strata_mgr.strata_vec");
_Static_assert(sizeof(sc_terrain_strata_mgr_t) == 0x1cu, "sc_terrain_strata_mgr_t size");

/* =========================================================================
 * Tile cache & height bounds tables
 * ========================================================================= */

typedef struct sc_terrain_tile_level_s {
    uint32_t _pad_0000;
    uint32_t width;        /* +0x04 tiles per row */
    uint32_t entries_va;   /* +0x08 -> tile_entry[w*h] or height_bound[w*h] */
    uint32_t _pad_000c[3];
} sc_terrain_tile_level_t;
_Static_assert(offsetof(sc_terrain_tile_level_t, width) == 0x04u, "tile_level.width");
_Static_assert(offsetof(sc_terrain_tile_level_t, entries_va) == 0x08u, "tile_level.entries_va");
_Static_assert(sizeof(sc_terrain_tile_level_t) == 0x18u, "sc_terrain_tile_level_t size");

typedef struct sc_terrain_tile_entry_s {
    uint32_t _pad_0000[2];
    uint32_t tex_va;       /* +0x08 cached tile texture pointer */
    uint32_t _pad_000c;
} sc_terrain_tile_entry_t;
_Static_assert(offsetof(sc_terrain_tile_entry_t, tex_va) == 0x08u, "tile_entry.tex_va");
_Static_assert(sizeof(sc_terrain_tile_entry_t) == 0x10u, "sc_terrain_tile_entry_t size");

typedef struct sc_terrain_height_bound_s {
    float min_h;           /* +0x00 minimum terrain height in meters */
    float max_h;           /* +0x04 maximum terrain height in meters */
    float _pad_0008;
    float _pad_000c;
} sc_terrain_height_bound_t;
_Static_assert(sizeof(sc_terrain_height_bound_t) == 0x10u, "sc_terrain_height_bound_t size");

/* cTerrainTileCache (embedded at cTerrainRender + 0x23440; see 0x00c08fb0) */
typedef struct sc_terrain_tile_cache_s {
    uint8_t  _pad_0000[0x2f0];
    uint32_t level_table_va; /* +0x2f0 -> sc_terrain_tile_level_t[] */
    uint8_t  _pad_02f4[0x0c];
    int32_t  num_levels;     /* +0x300 cached level span */
    int32_t  max_level;      /* +0x304 max logical level */
    uint32_t _pad_0308;
    int32_t  base_level_a;   /* +0x30c */
    int32_t  base_level_b;   /* +0x310 passed as arg to 0x00c08fb0 */
} sc_terrain_tile_cache_t;
_Static_assert(offsetof(sc_terrain_tile_cache_t, level_table_va) == 0x2f0u, "tile_cache.level_table_va");
_Static_assert(offsetof(sc_terrain_tile_cache_t, num_levels) == 0x300u, "tile_cache.num_levels");
_Static_assert(offsetof(sc_terrain_tile_cache_t, max_level) == 0x304u, "tile_cache.max_level");
_Static_assert(offsetof(sc_terrain_tile_cache_t, base_level_b) == 0x310u, "tile_cache.base_level_b");
_Static_assert(sizeof(sc_terrain_tile_cache_t) == 0x314u, "sc_terrain_tile_cache_t size");

/* =========================================================================
 * cTerrainMeshRenderer (embedded at cTerrainRender + 0x23754)
 * ========================================================================= */
typedef struct sc_terrain_mesh_renderer_s {
    uint8_t                _pad_0000[0x10];
    uint32_t               terrain_mat_arr_va;   /* +0x10 uint32_t[] terrain material ptrs */
    uint8_t                _pad_0014[0x0c];
    uint32_t               water_mat_ptr_va;     /* +0x20 uint32_t* -> water material */
    uint8_t                _pad_0024[0x0c];
    uint32_t               skirt_mat_ptr_va;     /* +0x30 uint32_t* -> skirt material */
    uint8_t                _pad_0034[0x0c];
    sc_terrain_grid_mesh_t terrain_hi;           /* +0x40  61x61 (3721v, 7378 tris, is_low_res==0) */
    sc_terrain_grid_mesh_t terrain_lo;           /* +0x94  31x31 (961v,  1888 tris, is_low_res!=0) */
    sc_terrain_grid_mesh_t water_hi;             /* +0xe8  41x41 (1681v, 3318 tris, is_low_res==0) */
    sc_terrain_grid_mesh_t water_lo;             /* +0x13c 21x21 (441v,  858 tris,  is_low_res!=0) */
    sc_terrain_grid_mesh_t skirt_hi;             /* +0x190 (122v, 122 tris, is_low_res==0) */
    sc_terrain_grid_mesh_t skirt_lo;             /* +0x1e4 (62v,  62 tris,  is_low_res!=0) */
    uint32_t               world_table_param_va; /* +0x238 slot 0x293 shader data */
    uint32_t               _pad_023c;
    uint32_t               world_table_mat_va;   /* +0x240 */
    uint8_t                _pad_0244[0x10];
    uint32_t               world_table_mesh_va;  /* +0x254 -> sc_terrain_grid_mesh_t (4v, 2t) */
    uint32_t               terrain_render_va;    /* +0x258 back-ptr to cTerrainRender */
    uint32_t               terrain_va;           /* +0x25c back-ptr to cTerrain */
} sc_terrain_mesh_renderer_t;
_Static_assert(offsetof(sc_terrain_mesh_renderer_t, terrain_hi) == 0x40u, "mr.terrain_hi");
_Static_assert(offsetof(sc_terrain_mesh_renderer_t, terrain_lo) == 0x94u, "mr.terrain_lo");
_Static_assert(offsetof(sc_terrain_mesh_renderer_t, water_hi) == 0xe8u, "mr.water_hi");
_Static_assert(offsetof(sc_terrain_mesh_renderer_t, water_lo) == 0x13cu, "mr.water_lo");
_Static_assert(offsetof(sc_terrain_mesh_renderer_t, skirt_hi) == 0x190u, "mr.skirt_hi");
_Static_assert(offsetof(sc_terrain_mesh_renderer_t, skirt_lo) == 0x1e4u, "mr.skirt_lo");
_Static_assert(offsetof(sc_terrain_mesh_renderer_t, world_table_param_va) == 0x238u, "mr.world_table_param_va");
_Static_assert(offsetof(sc_terrain_mesh_renderer_t, world_table_mat_va) == 0x240u, "mr.world_table_mat_va");
_Static_assert(offsetof(sc_terrain_mesh_renderer_t, world_table_mesh_va) == 0x254u, "mr.world_table_mesh_va");
_Static_assert(offsetof(sc_terrain_mesh_renderer_t, terrain_render_va) == 0x258u, "mr.terrain_render_va");
_Static_assert(offsetof(sc_terrain_mesh_renderer_t, terrain_va) == 0x25cu, "mr.terrain_va");
_Static_assert(sizeof(sc_terrain_mesh_renderer_t) == 0x260u, "sc_terrain_mesh_renderer_t size");

/* =========================================================================
 * SC::cTessendorfWater (vtbl 0x00da5880, size 0x120 B)
 * Embedded at cTerrainRender + 0x23a44 == cTerrain + 0x23bc4.
 * ========================================================================= */
typedef struct sc_tessendorf_water_s {
    uint32_t vtbl_va;            /* +0x00 0x00da5880 */
    uint8_t  _pad_0004[0x0c];
    int32_t  fft_size;           /* +0x10 mFFTSize (256) */
    uint32_t prop_or_init;       /* +0x14 */
    uint32_t _pad_0018;
    uint32_t cpu_spec12_img_va;  /* +0x1c CPU initial spectrum 1-2 image */
    uint32_t cpu_spec34_img_va;  /* +0x20 CPU initial spectrum 3-4 image */
    uint32_t _pad_0024;
    uint32_t tex_spectrum12_va;  /* +0x28 256x256 A32B32G32R32F static spectrum 1-2 */
    uint32_t tex_spectrum34_va;  /* +0x2c 256x256 A32B32G32R32F static spectrum 3-4 (.zw==0) */
    uint32_t tex_butterfly_va;   /* +0x30 256x256 A32B32G32R32F LUT (only rows 0..7 nonzero) */
    uint8_t  _pad_0034[0x24];
    uint32_t param_set_0_va;     /* +0x58 shader params (slot 0x284) */
    uint8_t  _pad_005c[0x08];
    uint32_t param_set_1_va;     /* +0x64 shader params (slots 0x288/0x289) */
    uint32_t param_set_2_va;     /* +0x68 shader params (slot 0x28a) */
    uint32_t _pad_006c;
    uint32_t tex_set_va;         /* +0x70 runtime FFT target/source texture set */
    uint8_t  _pad_0074[0x54];
    uint8_t  enabled;            /* +0xc8 mEnabled */
    uint8_t  _pad_00c9[0x03];
    float    time;               /* +0xcc mTime (integrated via pausable dt_sim) */
    float    time_scale;         /* +0xd0 mTimeScale */
    float    grid_scale;         /* +0xd4 mGridScale (7000.0f) */
    float    height_scale;       /* +0xd8 mHeightScale (0.015f) */
    float    choppy_scale;       /* +0xdc mChoppyScale (1.0f) */
    float    choppy_height;      /* +0xe0 mChoppyHeight (20.0f) */
    float    normal_scale;       /* +0xe4 mNormalScale (1.25f) */
    float    normal_height;      /* +0xe8 mNormalHeight (10.0f) */
    uint8_t  _pad_00ec[0x10];
    float    grid_sizes[4];      /* +0xfc..+0x108 mGridSizes = {6704, 1000, 500, 545} */
    uint8_t  _pad_010c[0x0c];
    uint8_t  dirty;              /* +0x118 mDirty */
    uint8_t  _pad_0119[0x03];
    uint32_t quality_level;      /* +0x11c mQualityLevel (cfg 0xe1408308) */
} sc_tessendorf_water_t;
_Static_assert(offsetof(sc_tessendorf_water_t, fft_size) == 0x10u, "water.fft_size");
_Static_assert(offsetof(sc_tessendorf_water_t, tex_spectrum12_va) == 0x28u, "water.tex_spectrum12_va");
_Static_assert(offsetof(sc_tessendorf_water_t, tex_spectrum34_va) == 0x2cu, "water.tex_spectrum34_va");
_Static_assert(offsetof(sc_tessendorf_water_t, tex_butterfly_va) == 0x30u, "water.tex_butterfly_va");
_Static_assert(offsetof(sc_tessendorf_water_t, param_set_0_va) == 0x58u, "water.param_set_0_va");
_Static_assert(offsetof(sc_tessendorf_water_t, param_set_1_va) == 0x64u, "water.param_set_1_va");
_Static_assert(offsetof(sc_tessendorf_water_t, param_set_2_va) == 0x68u, "water.param_set_2_va");
_Static_assert(offsetof(sc_tessendorf_water_t, tex_set_va) == 0x70u, "water.tex_set_va");
_Static_assert(offsetof(sc_tessendorf_water_t, enabled) == 0xc8u, "water.enabled");
_Static_assert(offsetof(sc_tessendorf_water_t, time) == 0xccu, "water.time");
_Static_assert(offsetof(sc_tessendorf_water_t, time_scale) == 0xd0u, "water.time_scale");
_Static_assert(offsetof(sc_tessendorf_water_t, grid_scale) == 0xd4u, "water.grid_scale");
_Static_assert(offsetof(sc_tessendorf_water_t, height_scale) == 0xd8u, "water.height_scale");
_Static_assert(offsetof(sc_tessendorf_water_t, choppy_scale) == 0xdcu, "water.choppy_scale");
_Static_assert(offsetof(sc_tessendorf_water_t, choppy_height) == 0xe0u, "water.choppy_height");
_Static_assert(offsetof(sc_tessendorf_water_t, normal_scale) == 0xe4u, "water.normal_scale");
_Static_assert(offsetof(sc_tessendorf_water_t, normal_height) == 0xe8u, "water.normal_height");
_Static_assert(offsetof(sc_tessendorf_water_t, grid_sizes) == 0xfcu, "water.grid_sizes");
_Static_assert(offsetof(sc_tessendorf_water_t, dirty) == 0x118u, "water.dirty");
_Static_assert(offsetof(sc_tessendorf_water_t, quality_level) == 0x11cu, "water.quality_level");
_Static_assert(sizeof(sc_tessendorf_water_t) == 0x120u, "sc_tessendorf_water_t size");

/* =========================================================================
 * cTerrainQuadtreeData, cTerrainRender, cTerrain, cTerrainGame
 * ========================================================================= */

/* Embedded at cTerrainRender + 0x25188 */
typedef struct sc_terrain_quadtree_data_s {
    uint8_t _pad_0000[0x2b4];
    float   frustum_planes[6][4]; /* +0x2b4 sc_frustum_t tested via 0x004ac1b0 */
    uint8_t _pad_0314[0x90];
    float   eye[3];               /* +0x3a4 camera eye position for CDLOD distance */
} sc_terrain_quadtree_data_t;
_Static_assert(offsetof(sc_terrain_quadtree_data_t, frustum_planes) == 0x2b4u, "qt.frustum_planes");
_Static_assert(offsetof(sc_terrain_quadtree_data_t, eye) == 0x3a4u, "qt.eye");
_Static_assert(sizeof(sc_terrain_quadtree_data_t) == 0x3b0u, "sc_terrain_quadtree_data_t size");

/* Embedded at cTerrain + 0x180.
 * Note: `tile_cache` spans `0x23440..0x23753` (0x314 B); its internal level
 * table pointer at `tile_cache + 0x2f0` (`cTerrainRender + 0x23730`) is also
 * read directly by `0x00bf86c0` (height bounds) and `0x23740`/`0x23744` hold
 * `num_levels` / `max_level`. */
typedef struct sc_terrain_render_s {
    sc_terrain_patch_fvec_t    terrain_patches;   /* +0x00000 kind 0 */
    sc_terrain_patch_fvec_t    water_patches;     /* +0x08d10 kind 1 */
    sc_terrain_patch_fvec_t    skirt_patches;     /* +0x11a20 kind 2 */
    sc_terrain_patch_fvec_t    shadow_patches;    /* +0x1a730 kind 3 (CSM shadow, cfg>=2) */
    sc_terrain_tile_cache_t    tile_cache;        /* +0x23440 (+0x2f0==+0x23730 level table) */
    sc_terrain_mesh_renderer_t mesh_renderer;     /* +0x23754 */
    uint8_t                    _pad_239b4[0x90];
    sc_tessendorf_water_t      water;             /* +0x23a44 (cTerrain + 0x23bc4) */
    uint8_t                    _pad_23b64[0x13ec];
    uint8_t                    forest_sub[0x1a4]; /* +0x24f50 cTerrainForest (0x00c00940) */
    uint8_t                    render_enabled;    /* +0x250f4 mRenderEnabled */
    uint8_t                    _pad_250f5[0x0b];
    float                      lod_base_dist;     /* +0x25100 mLodBaseDist (live: 2.0f) */
    float                      lod_bias;          /* +0x25104 mLodBias (live: 1.0f) */
    float                      misc_y;            /* +0x25108 mMiscY */
    uint8_t                    _pad_2510c[0x38];
    float                      water_level;       /* +0x25144 mWaterLevel (live: -870.0f) */
    uint8_t                    _pad_25148[0x20];
    float                      half_world_size;   /* +0x25168 (live: 16384.0f, == cTerrain+0x252e8) */
    float                      world_size;        /* +0x2516c (live: 16384.0f region half-extent) */
    float                      lod_world_scale;   /* +0x25170 multiplier in 0x00bf7cb0 (live: 512.0f) */
    uint8_t                    _pad_25174[0x08];
    uint32_t                   min_level;         /* +0x2517c mMinLevel (live: 6) */
    uint32_t                   _pad_25180;
    uint32_t                   terrain_back_va;   /* +0x25184 cTerrain* back-ptr */
    sc_terrain_quadtree_data_t quadtree;          /* +0x25188 */
} sc_terrain_render_t;
_Static_assert(offsetof(sc_terrain_render_t, terrain_patches) == 0x00000u, "tr.terrain_patches");
_Static_assert(offsetof(sc_terrain_render_t, water_patches) == 0x08d10u, "tr.water_patches");
_Static_assert(offsetof(sc_terrain_render_t, skirt_patches) == 0x11a20u, "tr.skirt_patches");
_Static_assert(offsetof(sc_terrain_render_t, shadow_patches) == 0x1a730u, "tr.shadow_patches");
_Static_assert(offsetof(sc_terrain_render_t, tile_cache) == 0x23440u, "tr.tile_cache");
_Static_assert(offsetof(sc_terrain_render_t, tile_cache) +
               offsetof(sc_terrain_tile_cache_t, level_table_va) == 0x23730u, "tr.height_bounds_va");
_Static_assert(offsetof(sc_terrain_render_t, tile_cache) +
               offsetof(sc_terrain_tile_cache_t, num_levels) == 0x23740u, "tr.num_tile_levels");
_Static_assert(offsetof(sc_terrain_render_t, tile_cache) +
               offsetof(sc_terrain_tile_cache_t, max_level) == 0x23744u, "tr.max_quadtree_depth");
_Static_assert(offsetof(sc_terrain_render_t, mesh_renderer) == 0x23754u, "tr.mesh_renderer");
_Static_assert(offsetof(sc_terrain_render_t, water) == 0x23a44u, "tr.water");
_Static_assert(offsetof(sc_terrain_render_t, forest_sub) == 0x24f50u, "tr.forest_sub");
_Static_assert(offsetof(sc_terrain_render_t, render_enabled) == 0x250f4u, "tr.render_enabled");
_Static_assert(offsetof(sc_terrain_render_t, lod_base_dist) == 0x25100u, "tr.lod_base_dist");
_Static_assert(offsetof(sc_terrain_render_t, lod_bias) == 0x25104u, "tr.lod_bias");
_Static_assert(offsetof(sc_terrain_render_t, misc_y) == 0x25108u, "tr.misc_y");
_Static_assert(offsetof(sc_terrain_render_t, water_level) == 0x25144u, "tr.water_level");
_Static_assert(offsetof(sc_terrain_render_t, half_world_size) == 0x25168u, "tr.half_world_size");
_Static_assert(offsetof(sc_terrain_render_t, world_size) == 0x2516cu, "tr.world_size");
_Static_assert(offsetof(sc_terrain_render_t, min_level) == 0x2517cu, "tr.min_level");
_Static_assert(offsetof(sc_terrain_render_t, terrain_back_va) == 0x25184u, "tr.terrain_back_va");
_Static_assert(offsetof(sc_terrain_render_t, quadtree) == 0x25188u, "tr.quadtree");

/* CPU heightfield tile record at cTerrain + 0x27b1c (stride 0x14, see 0x00bef410) */
typedef struct sc_terrain_cpu_tile_s {
    uint32_t _pad_0000;
    int32_t  tile_x;       /* +0x04 */
    int32_t  tile_y;       /* +0x08 */
    uint32_t _pad_000c;
    uint32_t image_va;     /* +0x10 -> struct whose +0x14 is end-ptr of uint16_t[256*256] */
} sc_terrain_cpu_tile_t;
_Static_assert(offsetof(sc_terrain_cpu_tile_t, tile_x) == 0x04u, "cpu_tile.tile_x");
_Static_assert(offsetof(sc_terrain_cpu_tile_t, tile_y) == 0x08u, "cpu_tile.tile_y");
_Static_assert(offsetof(sc_terrain_cpu_tile_t, image_va) == 0x10u, "cpu_tile.image_va");
_Static_assert(sizeof(sc_terrain_cpu_tile_t) == 0x14u, "sc_terrain_cpu_tile_t size");

/* cTerrainChunkManager (embedded at cTerrain + 0x48, passed to 0x00becc10) */
typedef struct sc_terrain_chunk_mgr_s {
    uint8_t     _pad_0000[0x20];
    sc_tw_vec_t chunks;           /* +0x20 eastl::vector<sc_terrain_chunk_t*> */
} sc_terrain_chunk_mgr_t;
_Static_assert(offsetof(sc_terrain_chunk_mgr_t, chunks) == 0x20u, "chunk_mgr.chunks");
_Static_assert(sizeof(sc_terrain_chunk_mgr_t) == 0x2cu, "sc_terrain_chunk_mgr_t size");

/* SC::cTerrain (pointed to by [0x00fe13f4] + 0x18) */
typedef struct sc_terrain_s {
    uint8_t                 _pad_0000[0x28];
    sc_terrain_strata_mgr_t strata_mgr;       /* +0x28 (0x00beea70/0x00beea80) */
    uint32_t                _pad_0044;
    sc_terrain_chunk_mgr_t  chunk_mgr;        /* +0x48 (0x00c02e21 -> 0x00becc10) */
    uint8_t                 _pad_0074[0x10c];
    sc_terrain_render_t     render;           /* +0x180 */
    uint8_t                 _pad_256b8[0x2797cu - (0x180u + sizeof(sc_terrain_render_t))];
    float                   origin_offset_x;  /* +0x2797c mOriginOffsetX */
    float                   origin_offset_y;  /* +0x27980 mOriginOffsetY */
    uint8_t                 _pad_27984[0x0c];
    uint8_t                 is_ready;         /* +0x27990 mIsReady */
    uint8_t                 _pad_27991[0x03];
    uint8_t                 cpu_height_ready; /* +0x27994 mCpuHeightReady */
    uint8_t                 _pad_27995[0x187];
    sc_terrain_cpu_tile_t   cpu_tiles[1];     /* +0x27b1c variable-count array, stride 0x14 */
} sc_terrain_t;
_Static_assert(offsetof(sc_terrain_t, strata_mgr) == 0x28u, "terrain.strata_mgr");
_Static_assert(offsetof(sc_terrain_t, chunk_mgr) == 0x48u, "terrain.chunk_mgr");
_Static_assert(offsetof(sc_terrain_t, chunk_mgr) +
               offsetof(sc_terrain_chunk_mgr_t, chunks) == 0x68u, "terrain.chunks_vec");
_Static_assert(offsetof(sc_terrain_t, render) == 0x180u, "terrain.render");
_Static_assert(offsetof(sc_terrain_t, render) +
               offsetof(sc_terrain_render_t, water) == 0x23bc4u, "terrain.water");
_Static_assert(offsetof(sc_terrain_t, render) +
               offsetof(sc_terrain_render_t, half_world_size) == 0x252e8u, "terrain.half_world_size");
_Static_assert(offsetof(sc_terrain_t, origin_offset_x) == 0x2797cu, "terrain.origin_offset_x");
_Static_assert(offsetof(sc_terrain_t, origin_offset_y) == 0x27980u, "terrain.origin_offset_y");
_Static_assert(offsetof(sc_terrain_t, is_ready) == 0x27990u, "terrain.is_ready");
_Static_assert(offsetof(sc_terrain_t, cpu_height_ready) == 0x27994u, "terrain.cpu_height_ready");
_Static_assert(offsetof(sc_terrain_t, cpu_tiles) == 0x27b1cu, "terrain.cpu_tiles");

/* SC::cTerrainGame (global singleton at [0x00fe13f4]) */
typedef struct sc_terrain_game_s {
    uint8_t  _pad_0000[0x18];
    uint32_t terrain_va;   /* +0x18 -> sc_terrain_t */
} sc_terrain_game_t;
_Static_assert(offsetof(sc_terrain_game_t, terrain_va) == 0x18u, "terrain_game.terrain_va");
_Static_assert(sizeof(sc_terrain_game_t) == 0x1cu, "sc_terrain_game_t size");

/* =========================================================================
 * Physics heightfield (from [0x010164a4] -> +0xb0 -> +0x94)
 * ========================================================================= */

typedef struct sc_bvh_heightfield_s {
    uint32_t vtbl_va;      /* +0x00 0x00d28194 (SCBvhHeightField) */
    uint8_t  _pad_0004[0x84];
    uint32_t vertices_va;  /* +0x88 128x128 vertex array (256 KiB = 16384 x 16 B) */
} sc_bvh_heightfield_t;
_Static_assert(offsetof(sc_bvh_heightfield_t, vertices_va) == 0x88u, "bvh.vertices_va");
_Static_assert(sizeof(sc_bvh_heightfield_t) == 0x8cu, "sc_bvh_heightfield_t size");

typedef struct sc_tw_terrain_coll_s {
    uint8_t  _pad_0000[0x94];
    uint32_t bvh_heightfield_va; /* +0x94 -> sc_bvh_heightfield_t */
} sc_tw_terrain_coll_t;
_Static_assert(offsetof(sc_tw_terrain_coll_t, bvh_heightfield_va) == 0x94u, "coll.bvh_hf");

typedef struct sc_tw_physics_world_s {
    uint8_t  _pad_0000[0xb0];
    uint32_t terrain_coll_va;    /* +0xb0 -> sc_tw_terrain_coll_t */
} sc_tw_physics_world_t;
_Static_assert(offsetof(sc_tw_physics_world_t, terrain_coll_va) == 0xb0u, "phys.terrain_coll");

#endif /* SC2013_RW_GUEST_LAYOUTS_TERRAIN_WATER_H */
