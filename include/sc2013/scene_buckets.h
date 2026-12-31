#ifndef SC2013_RW_GUEST_LAYOUTS_SCENE_BUCKETS_H
#define SC2013_RW_GUEST_LAYOUTS_SCENE_BUCKETS_H

/*
 * Pure x86 guest memory layout definitions for SimCity 2013 scene containers
 * (Buildings, Lots/Zones, Props/Instanced Models, cModelWorld) and DrawLayer
 * logic-affecting side-effect targets (LA-01..LA-04).
 *
 * Target binary: SimCity (2013) Windows x86 EA App retail 10.3.6.0
 * (ImageBase 0x00400000, SizeOfImage 0x00C6E000, TimeDateStamp 0x69EBFE4D),
 * live-verified across 3 retail city saves.
 *
 * Conventions:
 *   - All guest pointers are 32-bit guest virtual addresses (`uint32_t`).
 *   - Every offset in this header is statically disassembled and live-verified.
 *   - Unknown / unverified padding bytes are named `_pad_XXXX`.
 *   - Pure layout header: zero logic, zero host dependencies beyond <stddef.h>
 *     and <stdint.h>. Must compile under `-std=c11 -Wall -Wextra -Werror`.
 */

#include <stddef.h>
#include <stdint.h>

/* =========================================================================
 * Verified guest global singleton & constant addresses (base 0x00400000)
 * ========================================================================= */
enum {
    SC_GVA_APP_MODE_MGR            = 0x00e4ff48u, /* cAppModeManager* */
    SC_GVA_RENDERER                = 0x00e4ff5cu, /* cRenderer* (getter 0x00405cd0) */
    SC_GVA_SCRIPT_RENDERER         = 0x00e4ff60u, /* cScriptRenderer* (getter 0x00405ce0) */
    SC_GVA_TEXTURE_MGR             = 0x00e4ff64u, /* cTextureManager* (getter 0x00405cf0, LA-03) */
    SC_GVA_MODEL_MGR               = 0x00e4ff6cu, /* cModelManager* (getter 0x00405d10, LA-04) */
    SC_GVA_SWARM_MGR               = 0x00e4ff84u, /* Swarm IEffectsManager* (getter 0x00405d50, LA-01) */
    SC_GVA_EFFECTS_RENDERER        = 0x00e4ff90u, /* cEffectsRenderer* (getter 0x00405d70, Path C) */
    SC_GVA_APP_CONFIG              = 0x00e4ffc4u, /* global property/config singleton (+0x38 settings) */

    SC_GVA_WORLD_MATRIX_MODE       = 0x00e66ff0u, /* uint32_t (4=identity, 2=per-draw 4x4) */
    SC_GVA_WORLD_MATRIX_PTR        = 0x00e66ff4u, /* uint32_t -> 0x00e68240 */
    SC_GVA_WORLD_MATRIX_BUF        = 0x00e68240u, /* float[16] current world transform */
    SC_GVA_CULL_STATE_OVERRIDE     = 0x00e67de8u, /* uint32_t saved/set to 1 when batch.flags & 6 */
    SC_GVA_RENDER_STATE_DIRTY      = 0x00e680d8u, /* uint32_t dirty bitmask (bit 15 = 0x8000) */

    SC_GVA_SHADER_STATE_TABLE      = 0x00e71548u, /* uint32_t[N] indexed by 0x004232f0(uint16_t id) */
    SC_GVA_PROXY_D3D9_DEVICE       = 0x00e738a8u, /* IDirect3DDevice9* (RCQ encoder vtbl 0x00cfb900) */
    SC_GVA_RENDER_FRAME_COUNTER    = 0x00e73ef4u, /* uint32_t g_RenderFrameCounter (LA-04) */
    SC_GVA_ACTIVE_CULL_FRUSTUM     = 0x00e75a08u, /* sc_frustum_t* (set to cViewer + 0x180) */
    SC_GVA_ACTIVE_CULL_ENABLE      = 0x00e75a0cu, /* uint32_t (1 = enabled in 0x00819e20) */
    SC_GVA_HALF_PIXEL_OFFSET_X     = 0x00e75e74u, /* float (-0.5f) */
    SC_GVA_HALF_PIXEL_OFFSET_Y     = 0x00e75e78u, /* float (+0.5f) */
    SC_GVA_INST_STAGING_BUF        = 0x00e771b4u, /* sc_inst_staging_t* (Path C HW instancing) */
    SC_GVA_TEX_EVICT_FREELIST      = 0x00e78ac8u, /* cTextureManager::EvictEntry freelist head (LA-03) */
    SC_GVA_TEX_SCAN_PER_FRAME      = 0x00dea614u, /* uint32_t (256 entries/frame in 0x004fb4a0) */
    SC_GVA_FRUSTUM_PLANE_ORDER     = 0x00de7be8u, /* uint32_t[6] = {0, 1, 2, 4, 5, 3} */

    SC_GVA_GAME_UI                 = 0x00fe13bcu, /* SC::cGameUI* (getter 0x00638230) */
    SC_GVA_GRAPHICS_GAME           = 0x00fe13f0u, /* SC::cGraphicsGame* (getter 0x006382a0, Path A) */
    SC_GVA_TERRAIN_GAME            = 0x00fe13f4u, /* SC::cTerrainGame* (getter 0x006382b0) */
    SC_GVA_GRAPHICS_ZONE           = 0x00fe1404u, /* SC::cGraphicsZone* (getter 0x006382f0, Path B) */
    SC_GVA_LAYER_MGR               = 0x00fe140cu, /* SC::cLayerManager* (getter 0x00638310) */

    SC_GVA_RADIAL_OVERLAY_BEGIN    = 0x00fefcccu, /* eastl::vector mpBegin (LA-02) */
    SC_GVA_RADIAL_OVERLAY_END      = 0x00fefcd0u, /* eastl::vector mpEnd (LA-02) */
    SC_GVA_RADIAL_OVERLAY_CAP      = 0x00fefcd4u  /* eastl::vector mpCapacity (LA-02) */
};

/* Verified guest vtables */
enum {
    SC_VTBL_PROXY_D3D9_DEVICE          = 0x00cfb900u,
    SC_VTBL_EFFECTS_RENDERER           = 0x00d047d8u,
    SC_VTBL_EFFECTS_RENDERER_IREND     = 0x00d047a0u, /* subobject +0x18 (vf+0x0c = 0x004c2fb0) */
    SC_VTBL_MODEL_MANAGER              = 0x00d052a0u,
    SC_VTBL_TEXTURE_MANAGER            = 0x00d058c8u,
    SC_VTBL_ANIM_PARTICLE_EFFECT       = 0x00d21430u, /* SC::cAnimatingParticleEffect (+0x00, LA-01) */
    SC_VTBL_ANIM_PARTICLE_EFFECT_SUB   = 0x00d213e4u, /* embedded +0x08 subobject (LA-01) */
    SC_VTBL_SWARM_SIBLING_EFFECT       = 0x00d678d8u, /* sibling Swarm particle effect (LA-01) */
    SC_VTBL_GRAPHICS_GAME              = 0x00d24e54u, /* SC::cGraphicsGame */
    SC_VTBL_LAYER_MANAGER              = 0x00d25158u, /* SC::cLayerManager */
    SC_VTBL_GRAPHICS_BUCKET            = 0x00d25bbcu, /* SC::cGraphicsBucket */
    SC_VTBL_GRAPHICS_ZONE              = 0x00d25c8cu, /* SC::cGraphicsZone (+0x00) */
    SC_VTBL_GRAPHICS_ZONE_IREND        = 0x00d25c70u, /* SC::cGraphicsZone (+0x14, vf+0x0c = 0x006d4ab0) */
    SC_VTBL_BATCHED_MODEL              = 0x00d2acbcu, /* SC::cBatchedModel */
    SC_VTBL_GRAPHICS_SIMPLE_MESH       = 0x00d2ace4u, /* SC::cGraphicsSimpleMesh */
    SC_VTBL_GRAPHICS_MESH_BATCH        = 0x00d2acecu, /* SC::cGraphicsMeshBatch */
    SC_VTBL_GRAPHICS_UNIT_MESH_BATCHER = 0x00d2ad0cu, /* SC::cGraphicsUnitMeshBatcher */
    SC_VTBL_GRAPHICS_LOT_BUCKET        = 0x00d2e108u  /* SC::cGraphicsLotBucket (region view lots) */
};

/* Verified DrawLayer (0x0048a580) arg1 layer_id hashes */
enum {
    SC_LAYER_ROOT          = 0x4ccfb6f1u,
    SC_LAYER_SCENE         = 0x2492c2a6u,
    SC_LAYER_GBUFFER_P12   = 0x89a42b88u, /* Pass 12 G-Buffer */
    SC_LAYER_REGION_ROADS  = 0x5825640cu, /* sublayer inside Pass 12 */
    SC_LAYER_IMPOSTORS     = 0xb03f56f4u, /* sublayer inside Pass 12 & Pass 30 */
    SC_LAYER_REGION_IMPOST = 0x0fe3ba9bu, /* sublayer inside Pass 12 */
    SC_LAYER_SHADOW_ROOT   = 0x8a746bc6u,
    SC_LAYER_SHADOW_CASC   = 0xbf9e0f67u, /* invoked 3x (cascades 0, 1=Pass19, 2=Pass21) */
    SC_LAYER_DEFERRED_P22  = 0xaf01e83fu, /* Pass 22 */
    SC_LAYER_FORWARD_P23   = 0xb711ae7bu, /* Pass 23 HDR forward */
    SC_LAYER_TRANSP_P30    = 0xd99d4b0cu  /* Pass 30 transparent/particles */
};

/* Verified guest function VAs */
enum {
    SC_FN_DRAW_LAYER               = 0x0048a580u, /* cScriptRenderer::DrawLayer */
    SC_FN_RENDER_LAYER_LIST        = 0x00420b90u, /* cRenderer::DispatchLayerRenderables */
    SC_FN_GET_SHADER_STATE         = 0x004232f0u, /* ((u32*)0x00e71548)[id] */
    SC_FN_BIND_SINGLE_VB           = 0x00436c40u,
    SC_FN_BIND_MULTI_VB            = 0x00436cc0u,
    SC_FN_BIND_INSTANCED_VB        = 0x00436e40u,
    SC_FN_BIND_IB                  = 0x00436f70u,
    SC_FN_DRAW_INDEXED_WRAP        = 0x00437050u,
    SC_FN_DRAW_INSTANCED_WRAP      = 0x004373e0u,
    SC_FN_DRAW_MESH_WRAP           = 0x00437520u,
    SC_FN_APPLY_MATERIAL           = 0x00437890u,
    SC_FN_DRAW_HASH_SET            = 0x00437b60u,
    SC_FN_VIEWER_BEGIN             = 0x0043a370u, /* sets [0x00e75a08] = viewer + 0x180 */
    SC_FN_GRAPHICS_SYS_UPDATE      = 0x0045bf60u, /* cGraphicsSystem::Update */
    SC_FN_MATERIAL_SELECT_PASS     = 0x004ab940u,
    SC_FN_FRUSTUM_EXPAND_PLANES    = 0x004ac140u, /* plane.d -= delta for all 6 planes */
    SC_FN_FRUSTUM_TEST_AABB_FAST   = 0x004ac1b0u, /* flag 0x200 path */
    SC_FN_FRUSTUM_TEST_SPHERE      = 0x004ac290u, /* returns 0x40 outside, 0x180 inside */
    SC_FN_FRUSTUM_TEST_AABB        = 0x004ac530u,
    SC_FN_FRUSTUM_FROM_VIEWPROJ    = 0x004ac710u,
    SC_FN_EFFECTS_MODEL_DRAW       = 0x004b9760u,
    SC_FN_EFFECTS_RENDER_MSET      = 0x004babe0u, /* RenderActiveModelParticleSet */
    SC_FN_EFFECTS_DRAW_HWINST      = 0x004bad60u, /* ReleaseAndDrawModelBuffer (52B/inst) */
    SC_FN_EFFECTS_DRAW_SINGLE_FB   = 0x004bb0e0u, /* single-instance fallback */
    SC_FN_EFFECTS_FLUSH_MSET       = 0x004bc960u,
    SC_FN_EFFECTS_RENDER_SINGLE    = 0x004c0900u, /* RenderSingleModels */
    SC_FN_EFFECTS_RENDER_INST_LIST = 0x004c21d0u,
    SC_FN_EFFECTS_RENDER_DISPATCH  = 0x004c2aa0u,
    SC_FN_EFFECTS_IREND_DRAW       = 0x004c2fb0u,
    SC_FN_MODEL_WORLD_DISPATCH     = 0x004ea610u, /* cModelWorld::DispatchModels (LA-04 write) */
    SC_FN_MODEL_WORLD_UPDATE       = 0x004ec630u, /* cModelWorld::Update (LA-04 read) */
    SC_FN_MODEL_MGR_UPDATE_ALL     = 0x004ed790u,
    SC_FN_TEX_MGR_EVICT            = 0x004fac10u, /* LA-03 evict */
    SC_FN_TEX_MGR_UPDATE           = 0x004fb4a0u, /* LA-03 scan 256/frame */
    SC_FN_TEX_MGR_QUEUE_LOAD       = 0x004fbf80u, /* LA-03 4-slot async ring */
    SC_FN_TEX_MGR_TOUCH_OR_FIND    = 0x004fc360u, /* LA-03 TTL renew */
    SC_FN_GRAPHICS_GAME_RENDER     = 0x0067f3d0u,
    SC_FN_GRAPHICS_ZONE_RENDER     = 0x006d4ab0u,
    SC_FN_SIMPLE_MESH_CULL_CB      = 0x00819e20u,
    SC_FN_SIMPLE_MESH_RENDER_BKT   = 0x00819e80u,
    SC_FN_MESH_BATCH_RENDER        = 0x0081a410u,
    SC_FN_BATCHER_RENDER           = 0x0081a5e0u,
    SC_FN_BATCHER_REMOVE_UNIT      = 0x0081b9f0u,
    SC_FN_BATCHER_ADD_UNIT         = 0x0081ea10u,
    SC_FN_RADIAL_OVERLAY_DRAIN     = 0x00832b10u, /* LA-02 drain */
    SC_FN_RADIAL_OVERLAY_PUSH      = 0x00833ef0u, /* LA-02 produce */
    SC_FN_BUCKET_DRAW              = 0x00856420u, /* cGraphicsBucket::Draw */
    SC_FN_MUTEX_LOCK               = 0x008ee110u,
    SC_FN_MUTEX_UNLOCK             = 0x008ee1d0u,
    SC_FN_PARTICLE_VF0_ANIM        = 0x00a4b1e0u, /* LA-01 inc word [esi+0x14c] */
    SC_FN_PARTICLE_UPDATE_BUDGET   = 0x00a52c90u, /* LA-01 read [edi+0x144]/[edi+0x146] */
    SC_FN_PARTICLE_VF0_SIBLING     = 0x00a6bee0u, /* LA-01 inc word [esi+0xec] */
    SC_FN_INST_VEC_CULL_PACK       = 0x00c13330u  /* Path C 0x38B transform vector cull */
};

/* Shader state slot IDs passed to SC_FN_GET_SHADER_STATE (0x004232f0) */
enum {
    SC_STATE_SLOT_MAT_OVERRIDE = 0x002du, /* *(u32*)slot -> material* */
    SC_STATE_SLOT_PASS_SELECT  = 0x0201u, /* *(u32*)(slot + 4) -> pass variant idx */
    SC_STATE_SLOT_FALLBACK_MAT = 0x0258u  /* slot -> material* */
};

/* Dynamic instancing staging ring capacity (0x004bad9f) */
enum {
    SC_INST_RING_CAPACITY      = 2500u, /* 0x9c4 instances */
    SC_INST_RECORD_STRIDE      = 52u,   /* 0x34 bytes (float4x3 + D3DCOLOR BGRA8) */
    SC_INST_RING_BYTES         = 130000u,
    SC_INST_STAGE_STRIDE       = 80u    /* 0x50 bytes (float4x4 + float4 RGBA) */
};

/* Frustum test return bits (0x004ac290 / 0x004ac530) */
enum {
    SC_FRUSTUM_OUTSIDE_BIT     = 0x40u,
    SC_FRUSTUM_INSIDE_ALL      = 0x180u,
    SC_FRUSTUM_FLAG_FAST_AABB  = 0x200u
};

/* =========================================================================
 * Common EASTL containers & low-level D3D9 wrapper structs
 * ========================================================================= */

typedef struct sc_eastl_vec_t {
    uint32_t begin;
    uint32_t end;
    uint32_t capacity;
} sc_eastl_vec_t;
_Static_assert(sizeof(sc_eastl_vec_t) == 12u, "sc_eastl_vec_t size");

typedef struct sc_eastl_ilist_node_t {
    uint32_t next;
    uint32_t prev;
} sc_eastl_ilist_node_t;
_Static_assert(sizeof(sc_eastl_ilist_node_t) == 8u, "sc_eastl_ilist_node_t size");

/* 32-byte EASTL hash_set / hash_map header used by DrawSet[8] (0x00437b60) */
typedef struct sc_eastl_hash_hdr_t {
    uint32_t _pad_00;         /* +0x00: allocator / rehash base */
    uint32_t bucket_array;    /* +0x04: Node** mpBucketArray (sentinel at [bucket_count]) */
    uint32_t bucket_count;    /* +0x08: uint32_t mnBucketCount */
    uint32_t element_count;   /* +0x0c: uint32_t mnElementCount */
    uint8_t  _pad_10[16];     /* +0x10..+0x1f */
} sc_eastl_hash_hdr_t;
_Static_assert(sizeof(sc_eastl_hash_hdr_t) == 0x20u, "sc_eastl_hash_hdr_t size");
_Static_assert(offsetof(sc_eastl_hash_hdr_t, bucket_array)  == 0x04u, "bucket_array off");
_Static_assert(offsetof(sc_eastl_hash_hdr_t, bucket_count)  == 0x08u, "bucket_count off");
_Static_assert(offsetof(sc_eastl_hash_hdr_t, element_count) == 0x0cu, "element_count off");

/* Frustum plane (40 bytes, outward normal: dot(n, p) + d >= r => outside) */
typedef struct sc_frustum_plane_t {
    float    a;               /* +0x00 */
    float    b;               /* +0x04 */
    float    c;               /* +0x08 */
    float    d;               /* +0x0c */
    uint32_t min_idx_x;       /* +0x10: 0 (min.x) or 3 (max.x) */
    uint32_t max_idx_x;       /* +0x14 */
    uint32_t min_idx_y;       /* +0x18: 1 (min.y) or 4 (max.y) */
    uint32_t max_idx_y;       /* +0x1c */
    uint32_t min_idx_z;       /* +0x20: 2 (min.z) or 5 (max.z) */
    uint32_t max_idx_z;       /* +0x24 */
} sc_frustum_plane_t;
_Static_assert(sizeof(sc_frustum_plane_t) == 0x28u, "sc_frustum_plane_t size");

typedef struct sc_frustum_t {
    sc_frustum_plane_t planes[6]; /* +0x00..+0xef, tested in order {0,1,2,4,5,3} */
} sc_frustum_t;
_Static_assert(sizeof(sc_frustum_t) == 0xf0u, "sc_frustum_t size");

/* Vertex buffer wrapper read by 0x00436c40 / 0x00436cc0 / 0x00436e40 */
typedef struct sc_vb_wrapper_t {
    uint32_t vtx_decl_wrap;   /* +0x00: vertex decl wrapper (+0x08 = IDirect3DVertexDeclaration9*) */
    uint32_t d3d_vb;          /* +0x04: IDirect3DVertexBuffer9* proxy guest VA */
    uint32_t start_vertex;    /* +0x08: offset_bytes = start_vertex * stride (or BaseVertexIndex) */
    uint32_t vertex_count;    /* +0x0c: NumVertices */
    uint32_t _pad_10;         /* +0x10 */
    uint8_t  stride;          /* +0x14: vertex stride in bytes */
    uint8_t  _pad_15[3];
} sc_vb_wrapper_t;
_Static_assert(sizeof(sc_vb_wrapper_t) == 0x18u, "sc_vb_wrapper_t size");
_Static_assert(offsetof(sc_vb_wrapper_t, d3d_vb)       == 0x04u, "d3d_vb off");
_Static_assert(offsetof(sc_vb_wrapper_t, start_vertex) == 0x08u, "start_vertex off");
_Static_assert(offsetof(sc_vb_wrapper_t, vertex_count) == 0x0cu, "vertex_count off");
_Static_assert(offsetof(sc_vb_wrapper_t, stride)       == 0x14u, "stride off");

/* Index buffer wrapper read by 0x00436f70 / 0x00437520 */
typedef struct sc_ib_wrapper_t {
    uint32_t d3d_ib;          /* +0x00: IDirect3DIndexBuffer9* proxy guest VA */
    uint32_t base_index;      /* +0x04: added to draw start_index */
    uint32_t index_count;     /* +0x08: total indices */
    uint8_t  _pad_0c[8];      /* +0x0c..+0x13 */
    uint32_t prim_type;       /* +0x14: D3DPRIMITIVETYPE (4 = TRIANGLELIST) */
} sc_ib_wrapper_t;
_Static_assert(sizeof(sc_ib_wrapper_t) == 0x18u, "sc_ib_wrapper_t size");
_Static_assert(offsetof(sc_ib_wrapper_t, base_index) == 0x04u, "base_index off");
_Static_assert(offsetof(sc_ib_wrapper_t, prim_type)  == 0x14u, "prim_type off");

/* Material pass selector table read by 0x004ab940 / 0x004b9760 / 0x004bad60 */
typedef struct sc_material_pass_slot_t {
    uint8_t first_idx;        /* base index into compiled_states[] */
    uint8_t count;            /* > 0 if material participates in this pass variant */
} sc_material_pass_slot_t;
_Static_assert(sizeof(sc_material_pass_slot_t) == 2u, "sc_material_pass_slot_t size");

typedef struct sc_material_hdr_t {
    sc_material_pass_slot_t slots[16]; /* +0x00..+0x1f: indexed by pass selector (0x201) */
    uint32_t compiled_states[1];       /* +0x20+: compiled shader/state pointers */
} sc_material_hdr_t;
_Static_assert(offsetof(sc_material_hdr_t, compiled_states) == 0x20u, "compiled_states off");

/* =========================================================================
 * Path A: Buildings -- cGraphicsUnitMeshBatcher -> cGraphicsMeshBatch ->
 *         cGraphicsSimpleMesh -> DrawSet[8] -> sc_simple_mesh_draw_node_t
 * ========================================================================= */

typedef struct sc_graphics_game_hdr_t {
    uint32_t vtbl;            /* +0x000: 0x00d24e54 */
    uint8_t  _pad_004[0x18];  /* +0x004..+0x01b (+0x1c is IRenderable subobject passed to 0x0067f3d0) */
    uint32_t irend_vtbl;      /* +0x01c */
    uint8_t  _pad_020[0x12c]; /* +0x020..+0x14b */
    uint32_t unit_batcher;    /* +0x14c: SC::cGraphicsUnitMeshBatcher* (subobj +0x130) */
    uint8_t  _pad_150[0x2f4]; /* +0x150..+0x443 */
    uint32_t aux_effects_ren; /* +0x444: secondary cEffectsRenderer* (subobj +0x428) */
} sc_graphics_game_hdr_t;
_Static_assert(offsetof(sc_graphics_game_hdr_t, unit_batcher)    == 0x14cu, "unit_batcher off");
_Static_assert(offsetof(sc_graphics_game_hdr_t, aux_effects_ren) == 0x444u, "aux_effects_ren off");

/* SC::cGraphicsUnitMeshBatcher (vtbl 0x00d2ad0c, sizeof 0x30) */
typedef struct sc_unit_mesh_batcher_t {
    uint32_t              vtbl;      /* +0x00: 0x00d2ad0c */
    uint8_t               _pad_04[0x0c];
    sc_eastl_vec_t        batches;   /* +0x10..+0x1b: eastl::vector<cGraphicsMeshBatch*> */
    uint32_t              _pad_1c;   /* +0x1c */
    sc_eastl_ilist_node_t models;    /* +0x20..+0x27: intrusive_list<cBatchedModel> (node +0x08) */
    uint8_t               _pad_28[8];
} sc_unit_mesh_batcher_t;
_Static_assert(sizeof(sc_unit_mesh_batcher_t) == 0x30u, "sc_unit_mesh_batcher_t size");
_Static_assert(offsetof(sc_unit_mesh_batcher_t, batches) == 0x10u, "batches off");
_Static_assert(offsetof(sc_unit_mesh_batcher_t, models)  == 0x20u, "models off");

/* SC::cGraphicsMeshBatch (vtbl 0x00d2acec, sizeof 0x2c) */
typedef struct sc_graphics_mesh_batch_t {
    uint32_t       vtbl;          /* +0x00: 0x00d2acec */
    uint32_t       _pad_04;       /* +0x04 */
    uint32_t       mesh_res;      /* +0x08 */
    uint32_t       primary_mesh;  /* +0x0c: cGraphicsSimpleMesh* */
    uint32_t       mat_inst;      /* +0x10 */
    uint32_t       compiled_mesh; /* +0x14 */
    sc_eastl_vec_t simple_meshes; /* +0x18..+0x23: eastl::vector<cGraphicsSimpleMesh*> */
    uint32_t       _pad_24;       /* +0x24 */
    uint8_t        flags;         /* +0x28: bit1|bit2 (0x06) overrides [0x00e67de8]=1 */
    uint8_t        _pad_29[3];
} sc_graphics_mesh_batch_t;
_Static_assert(sizeof(sc_graphics_mesh_batch_t) == 0x2cu, "sc_graphics_mesh_batch_t size");
_Static_assert(offsetof(sc_graphics_mesh_batch_t, simple_meshes) == 0x18u, "simple_meshes off");
_Static_assert(offsetof(sc_graphics_mesh_batch_t, flags)         == 0x28u, "flags off");

/* Per-chunk bounding sphere entry at cGraphicsSimpleMesh::chunks[cell_idx] (stride 0x30) */
typedef struct sc_simple_mesh_chunk_t {
    float    center_x;        /* +0x00 */
    float    center_y;        /* +0x04 */
    float    center_z;        /* +0x08 */
    float    active_radius;   /* +0x0c: culled if == 0.0f (0x00819e36 ucomiss 0.0f) */
    uint8_t  _pad_10[0x20];   /* +0x10..+0x2f */
} sc_simple_mesh_chunk_t;
_Static_assert(sizeof(sc_simple_mesh_chunk_t) == 0x30u, "sc_simple_mesh_chunk_t size");

/* Hash-set node inside cGraphicsSimpleMesh::draw_sets[0..7] (0x00437b60 / 0x00819e20) */
typedef struct sc_simple_mesh_draw_node_t {
    uint32_t cell_idx;        /* +0x00: index into mesh->chunks (stride 0x30) */
    uint32_t num_vertices;    /* +0x04: passed as DIP NumVertices */
    uint32_t start_index;     /* +0x08: added to ib->base_index */
    uint32_t index_count;     /* +0x0c: prim_count = index_count / 3 (TRIANGLELIST) */
    float    cull_radius;     /* +0x10: sphere radius passed to 0x004ac290 */
    uint32_t vb0;             /* +0x14: sc_vb_wrapper_t* (stride 40 or 52, static) */
    uint32_t vb1;             /* +0x18: sc_vb_wrapper_t* (stride 4, static per-vertex ID) */
    uint32_t ib;              /* +0x1c: sc_ib_wrapper_t* (INDEX16) */
    uint32_t next;            /* +0x20: sc_simple_mesh_draw_node_t* mpNext */
} sc_simple_mesh_draw_node_t;
_Static_assert(sizeof(sc_simple_mesh_draw_node_t) == 0x24u, "sc_simple_mesh_draw_node_t size");
_Static_assert(offsetof(sc_simple_mesh_draw_node_t, cull_radius) == 0x10u, "cull_radius off");
_Static_assert(offsetof(sc_simple_mesh_draw_node_t, vb0)         == 0x14u, "vb0 off");
_Static_assert(offsetof(sc_simple_mesh_draw_node_t, next)        == 0x20u, "next off");

/* SC::cGraphicsSimpleMesh (vtbl 0x00d2ace4) */
typedef struct sc_graphics_simple_mesh_t {
    uint32_t            vtbl;          /* +0x00: 0x00d2ace4 */
    uint32_t            _pad_04;       /* +0x04 */
    uint32_t            material;      /* +0x08: sc_material_hdr_t* */
    uint32_t            vtx_decl;      /* +0x0c: vertex decl wrapper */
    uint32_t            mat_inst_0;    /* +0x10 */
    uint32_t            mat_inst_1;    /* +0x14 */
    uint8_t             _pad_18[0x18]; /* +0x18..+0x2f */
    uint32_t            shader_data;   /* +0x30: passed to 0x00437890 */
    uint8_t             _pad_34[0x14]; /* +0x34..+0x47 */
    uint32_t            chunks;        /* +0x48: sc_simple_mesh_chunk_t* (stride 0x30) */
    uint8_t             _pad_4c[0x08]; /* +0x4c..+0x53 */
    sc_eastl_hash_hdr_t draw_sets[8];  /* +0x54..+0x153: Pass 12 renders [1] then [0] */
} sc_graphics_simple_mesh_t;
_Static_assert(offsetof(sc_graphics_simple_mesh_t, chunks)    == 0x48u, "chunks off");
_Static_assert(offsetof(sc_graphics_simple_mesh_t, draw_sets) == 0x54u, "draw_sets off");
_Static_assert(sizeof(sc_graphics_simple_mesh_t)              == 0x154u, "simple_mesh size");

/* =========================================================================
 * Path B: Lots / Zones -- SC::cGraphicsZone -> vector<sc_zone_bucket_t>
 * ========================================================================= */

/* Element of cGraphicsZone::buckets (stride 0x1b4, inherits cGraphicsBucket 0x00d25bbc) */
typedef struct sc_zone_bucket_t {
    uint32_t vtbl;            /* +0x000: 0x00d25bbc (cGraphicsBucket) */
    uint32_t material;        /* +0x004: sc_material_hdr_t* */
    uint8_t  _pad_008[0x14];  /* +0x008..+0x01b */
    uint32_t shader_data;     /* +0x01c */
    uint32_t num_vertices;    /* +0x020: DIP NumVertices */
    uint32_t index_count;     /* +0x024: prim_count = index_count / 3 */
    uint32_t vb;              /* +0x028: sc_vb_wrapper_t* (stride 60, static) */
    uint32_t ib;              /* +0x02c: sc_ib_wrapper_t* (INDEX16) */
    uint32_t _pad_030;        /* +0x030 */
    uint32_t bucket_kind;     /* +0x034: 0..3 filtered by zone.vis_kind* */
    uint8_t  _pad_038[0x104]; /* +0x038..+0x13b */
    uint32_t height_mat;      /* +0x13c: terrain height tex binding target */
    uint32_t height_param;    /* +0x140 */
    uint8_t  alt_mesh_1[0x38];/* +0x144..+0x17b: used when (flags>>16)==1 (0x008564b0) */
    uint8_t  alt_mesh_2[0x38];/* +0x17c..+0x1b3: used when (flags>>16)==2 (0x008564b0) */
} sc_zone_bucket_t;
_Static_assert(sizeof(sc_zone_bucket_t) == 0x1b4u, "sc_zone_bucket_t size");
_Static_assert(offsetof(sc_zone_bucket_t, num_vertices) == 0x20u, "num_vertices off");
_Static_assert(offsetof(sc_zone_bucket_t, index_count)  == 0x24u, "index_count off");
_Static_assert(offsetof(sc_zone_bucket_t, vb)           == 0x28u, "vb off");
_Static_assert(offsetof(sc_zone_bucket_t, ib)           == 0x2cu, "ib off");
_Static_assert(offsetof(sc_zone_bucket_t, bucket_kind)  == 0x34u, "bucket_kind off");

/* SC::cGraphicsZone ([0x00fe1404], vtbl 0x00d25c8c; subobj +0x14 vtbl 0x00d25c70) */
typedef struct sc_graphics_zone_t {
    uint32_t       vtbl;          /* +0x000: 0x00d25c8c */
    uint8_t        _pad_004[0x10];
    uint32_t       irend_vtbl;    /* +0x014: 0x00d25c70 (esi inside 0x006d4ab0) */
    uint8_t        _pad_018[0x24];
    sc_eastl_vec_t buckets;       /* +0x03c..+0x047: subobj +0x28..+0x33 (stride 0x1b4) */
    uint32_t       _pad_048;      /* +0x048 */
    uint8_t        vis_kind2;     /* +0x04c: subobj +0x38 (enables bucket_kind == 2) */
    uint8_t        vis_kind1_3;   /* +0x04d: subobj +0x39 (enables bucket_kind == 1 or 3) */
    uint8_t        vis_kind0;     /* +0x04e: subobj +0x3a (enables bucket_kind == 0) */
    uint8_t        vis_pad;       /* +0x04f: subobj +0x3b */
    uint8_t        _pad_050[0xd8];
    sc_eastl_vec_t shared_tex;    /* +0x128..+0x133: subobj +0x114..+0x11f */
} sc_graphics_zone_t;
_Static_assert(offsetof(sc_graphics_zone_t, irend_vtbl)  == 0x014u, "irend_vtbl off");
_Static_assert(offsetof(sc_graphics_zone_t, buckets)     == 0x03cu, "buckets off");
_Static_assert(offsetof(sc_graphics_zone_t, vis_kind2)   == 0x04cu, "vis_kind2 off");
_Static_assert(offsetof(sc_graphics_zone_t, vis_kind1_3) == 0x04du, "vis_kind1_3 off");
_Static_assert(offsetof(sc_graphics_zone_t, vis_kind0)   == 0x04eu, "vis_kind0 off");
_Static_assert(offsetof(sc_graphics_zone_t, shared_tex)  == 0x128u, "shared_tex off");

/* =========================================================================
 * Path C: Props / Instanced & Single Models -- cEffectsRenderer ([0x00e4ff90])
 * ========================================================================= */

/* cEffectsModel submesh entry (stride 0x0c at model_res+0x08..+0x0c) */
typedef struct sc_effects_submesh_t {
    uint32_t mesh;            /* +0x00: sc_effects_mesh_geom_t* */
    uint32_t material;        /* +0x04: sc_material_hdr_t* */
    uint32_t shader_data;     /* +0x08 */
} sc_effects_submesh_t;
_Static_assert(sizeof(sc_effects_submesh_t) == 0x0cu, "sc_effects_submesh_t size");

/* Low-level mesh geometry descriptor (0x00437520 / 0x004bafce) */
typedef struct sc_effects_mesh_geom_t {
    uint8_t  _pad_00[0x08];   /* +0x00..+0x07 */
    uint32_t ib;              /* +0x08: sc_ib_wrapper_t* */
    uint8_t  _pad_0c[0x08];   /* +0x0c..+0x13 */
    uint32_t start_index;     /* +0x14 */
    uint32_t index_count;     /* +0x18 (0 => fallback to ib->index_count) */
    uint8_t  _pad_1c[0x08];   /* +0x1c..+0x23 */
    uint32_t vb;              /* +0x24: sc_vb_wrapper_t* */
} sc_effects_mesh_geom_t;
_Static_assert(offsetof(sc_effects_mesh_geom_t, ib)          == 0x08u, "ib off");
_Static_assert(offsetof(sc_effects_mesh_geom_t, start_index) == 0x14u, "start_index off");
_Static_assert(offsetof(sc_effects_mesh_geom_t, index_count) == 0x18u, "index_count off");
_Static_assert(offsetof(sc_effects_mesh_geom_t, vb)          == 0x24u, "vb off");

/* cEffectsModel resource (0x004b9760 / 0x004c09a1 / 0x004c22af) */
typedef struct sc_effects_model_res_t {
    uint8_t        _pad_00[0x08];
    sc_eastl_vec_t submeshes;       /* +0x08..+0x13: stride 0x0c */
    uint8_t        _pad_14[0x38];
    float          aabb_min[3];     /* +0x4c..+0x57 */
    float          aabb_max[3];     /* +0x58..+0x63 */
    float          bound_radius;    /* +0x64 */
    uint32_t       extra_shader_id; /* +0x68: slot 0x244 if non-zero */
} sc_effects_model_res_t;
_Static_assert(offsetof(sc_effects_model_res_t, submeshes)    == 0x08u, "submeshes off");
_Static_assert(offsetof(sc_effects_model_res_t, aabb_min)     == 0x4cu, "aabb_min off");
_Static_assert(offsetof(sc_effects_model_res_t, bound_radius) == 0x64u, "bound_radius off");

/* 56-byte (0x38) per-instance transform in 0x00c13330 ([container+0x10..+0x14]) */
typedef struct sc_prop_xform_t {
    uint16_t flags;           /* +0x00 (bit 1 tested by 0x004bbae0 for single models) */
    uint16_t pad_flags;       /* +0x02 */
    float    pos[3];          /* +0x04..+0x0f: world position */
    float    scale;           /* +0x10: uniform scale */
    float    rot3x3[9];       /* +0x14..+0x37: 3 rows x 3 floats (scaled by `scale`) */
} sc_prop_xform_t;
_Static_assert(sizeof(sc_prop_xform_t) == 0x38u, "sc_prop_xform_t size");

/* Flat instance vector container passed to 0x00c13330 */
typedef struct sc_prop_inst_container_t {
    uint32_t       vtbl;            /* +0x00 (vf[0] = 0x00c13330) */
    uint8_t        _pad_04[0x0c];
    sc_eastl_vec_t xforms;          /* +0x10..+0x1b: eastl::vector<sc_prop_xform_t> (0x38B) */
    uint32_t       _pad_1c;         /* +0x1c */
    sc_eastl_vec_t colors;          /* +0x20..+0x2b: optional eastl::vector<float[4]> RGBA */
    uint8_t        _pad_2c[0x30];
    uint8_t        stage_mat_off;   /* +0x5c: byte offset of 4x4 matrix in staging rec (0) */
    uint8_t        stage_col_off;   /* +0x5d: byte offset of float4 RGBA in staging rec (0x40) */
    uint8_t        _pad_5e[2];
} sc_prop_inst_container_t;
_Static_assert(offsetof(sc_prop_inst_container_t, xforms)        == 0x10u, "xforms off");
_Static_assert(offsetof(sc_prop_inst_container_t, colors)        == 0x20u, "colors off");
_Static_assert(offsetof(sc_prop_inst_container_t, stage_mat_off) == 0x5cu, "stage_mat_off off");

/* Packed 52-byte (0x34) HW-instancing stream 1 vertex produced by 0x004bad60 */
typedef struct sc_prop_hwinst_vtx_t {
    float    row0[4];         /* +0x00: col0 transposed [m00, m10, m20, tx] */
    float    row1[4];         /* +0x10: col1 transposed [m01, m11, m21, ty] */
    float    row2[4];         /* +0x20: col2 transposed [m02, m12, m22, tz] */
    uint32_t color_bgra;      /* +0x30: D3DCOLOR packed (B,G,R,A bytes, pshufd 0xc6) */
} sc_prop_hwinst_vtx_t;
_Static_assert(sizeof(sc_prop_hwinst_vtx_t) == 0x34u, "sc_prop_hwinst_vtx_t size");

/* Instanced model-set descriptor (stride 0x70 at cEffectsRenderer+0x154) */
typedef struct sc_prop_mset_desc_t {
    float    aabb_min[3];     /* +0x00..+0x0b */
    float    aabb_max[3];     /* +0x0c..+0x17 */
    uint8_t  active;          /* +0x18 */
    uint8_t  in_active_list;  /* +0x19 */
    uint8_t  _pad_1a[0x12];
    uint32_t mat_override;    /* +0x2c: sc_material_hdr_t* */
    uint32_t shader_data;     /* +0x30 */
    uint32_t state_219_ptr;   /* +0x34 */
    uint32_t state_list;      /* +0x38 */
    uint32_t inst_container;  /* +0x3c: sc_prop_inst_container_t* */
    uint8_t  _pad_40[0x08];
    uint8_t  mode_byte;       /* +0x48 */
    uint8_t  _pad_49;
    uint8_t  flags;           /* +0x4a: 0x08(ren&0x20000), 0x10(no-aabb-cull), 0x40(ren&0x40000), 0x80(alpha>-1) */
    uint8_t  _pad_4b[0x15];
    uint32_t model_res;       /* +0x60: sc_effects_model_res_t* */
    float    max_scale;       /* +0x64: AABB expanded by max_scale * model_res->bound_radius */
    uint32_t hwinst_vdecl;    /* +0x68: non-null enables HW instancing (0x004bac5d) */
    uint32_t _pad_6c;
} sc_prop_mset_desc_t;
_Static_assert(sizeof(sc_prop_mset_desc_t) == 0x70u, "sc_prop_mset_desc_t size");
_Static_assert(offsetof(sc_prop_mset_desc_t, inst_container) == 0x3cu, "inst_container off");
_Static_assert(offsetof(sc_prop_mset_desc_t, flags)          == 0x4au, "flags off");
_Static_assert(offsetof(sc_prop_mset_desc_t, model_res)      == 0x60u, "model_res off");
_Static_assert(offsetof(sc_prop_mset_desc_t, hwinst_vdecl)   == 0x68u, "hwinst_vdecl off");

/* Single prop model entry (stride 0x84 at cEffectsRenderer+0x18c..+0x190, 0x004c0900) */
typedef struct sc_prop_single_entry_t {
    uint8_t         _pad_00[0x18];
    uint8_t         active;        /* +0x18 */
    uint8_t         _pad_19[3];
    float           color_rgba[4]; /* +0x1c..+0x2b (alpha at +0x28 tested vs cfg+0xe0) */
    uint32_t        mat_override;  /* +0x2c */
    uint32_t        shader_data;   /* +0x30 */
    uint32_t        state_219_ptr; /* +0x34 */
    uint32_t        state_list;    /* +0x38 */
    uint32_t        model_res;     /* +0x3c: sc_effects_model_res_t* */
    uint32_t        _pad_40;
    sc_prop_xform_t xform;         /* +0x44..+0x7b */
    uint8_t         _pad_7c[0x08];
} sc_prop_single_entry_t;
_Static_assert(sizeof(sc_prop_single_entry_t) == 0x84u, "sc_prop_single_entry_t size");
_Static_assert(offsetof(sc_prop_single_entry_t, model_res) == 0x3cu, "model_res off");
_Static_assert(offsetof(sc_prop_single_entry_t, xform)     == 0x44u, "xform off");

/* cEffectsRenderer ([0x00e4ff90], sizeof 0x344, vtbl 0x00d047d8) */
typedef struct sc_effects_renderer_t {
    uint32_t       vtbl;              /* +0x000: 0x00d047d8 */
    uint8_t        _pad_004[0x04];
    uint32_t       flush_vtbl;        /* +0x008: 0x00d047c4 (passed to 0x00c13330) */
    uint8_t        _pad_00c[0x0c];
    uint32_t       irend_vtbl;        /* +0x018: 0x00d047a0 (vf+0x0c = 0x004c2fb0) */
    uint8_t        _pad_01c[0x34];
    sc_eastl_vec_t particle_sets;     /* +0x050..+0x05b: Pass 30 particles (0x004be440) */
    uint8_t        _pad_05c[0xd4];
    uint32_t       cur_hwinst_vdecl;  /* +0x130 */
    uint8_t        hwinst_enabled;    /* +0x134 */
    uint8_t        ring_no_reset;     /* +0x135: 0 => reset ring cursor to 0 each draw */
    uint8_t        _pad_136[6];
    int32_t        hwinst_threshold;  /* +0x13c: subobj(+0x08)+0x134 min count for 0x004bad60 */
    int32_t        staged_count;      /* +0x140: subobj(+0x08)+0x138 */
    uint8_t        _pad_144[0x10];
    sc_eastl_vec_t mset_descs;        /* +0x154..+0x15f: stride 0x70 */
    uint32_t       _pad_160;
    sc_eastl_vec_t mset_active_idx;   /* +0x164..+0x16f: uint16_t[] active descriptor indices */
    uint8_t        _pad_170[0x1c];
    sc_eastl_vec_t single_models;     /* +0x18c..+0x197: stride 0x84 */
    uint8_t        _pad_198[0x90];
    sc_frustum_t   frustum;           /* +0x228..+0x317: built from cViewer+0xc0 */
    uint8_t        _pad_318[0x10];
    uint32_t       cur_render_ctx;    /* +0x328: subobj(+0x18)+0x310 */
    uint8_t        _pad_32c[0x18];
} sc_effects_renderer_t;
_Static_assert(sizeof(sc_effects_renderer_t) == 0x344u, "sc_effects_renderer_t size");
_Static_assert(offsetof(sc_effects_renderer_t, hwinst_threshold) == 0x13cu, "hwinst_threshold off");
_Static_assert(offsetof(sc_effects_renderer_t, mset_descs)       == 0x154u, "mset_descs off");
_Static_assert(offsetof(sc_effects_renderer_t, mset_active_idx)  == 0x164u, "mset_active_idx off");
_Static_assert(offsetof(sc_effects_renderer_t, single_models)    == 0x18cu, "single_models off");
_Static_assert(offsetof(sc_effects_renderer_t, frustum)          == 0x228u, "frustum off");

/* =========================================================================
 * Path D & LA-04: cModelManager -> cModelWorld -> cModel
 * ========================================================================= */

typedef struct sc_model_t {
    sc_eastl_ilist_node_t link;          /* +0x000..+0x007: embedded in world+0x190 */
    uint32_t              _pad_008;
    uint32_t              flags;         /* +0x00c: bit11=0x800 LOD0 alt, bit13=0x2000 reset vis */
    uint16_t              xform_flags0;  /* +0x010 */
    uint16_t              xform_flags1;  /* +0x012 */
    float                 pos[3];        /* +0x014..+0x01f */
    float                 scale;         /* +0x020 */
    float                 rot3x3[9];     /* +0x024..+0x047 */
    uint8_t               _pad_048[0x48];
    float                 scaled_dist;   /* +0x090: written at 0x004eafe0 when flags&0x200 */
    float                 fade_factor;   /* +0x094: clamp((age-4)/30, 0, 1) (0x004ec630) */
    uint32_t              _pad_098;
    uint32_t              lod_meshes[4]; /* +0x09c..+0x0ab */
    uint32_t              _pad_0ac;
    uint32_t              lod0_alt_mesh; /* +0x0b0 */
    uint8_t               _pad_0b4[0x20];
    uint32_t              lod_distances; /* +0x0d4: float* */
    uint8_t               _pad_0d8[0x54];
    uint8_t               current_lod;   /* +0x12c: 0..3 */
    uint8_t               max_lod;       /* +0x12d */
    uint8_t               _pad_12e[6];
    uint32_t              last_vis_frame;/* +0x134: LA-04 = *(u32*)0x00e73ef4 */
    uint8_t               _pad_138[8];
} sc_model_t;
_Static_assert(sizeof(sc_model_t) == 0x140u, "sc_model_t size");
_Static_assert(offsetof(sc_model_t, fade_factor)    == 0x094u, "fade_factor off");
_Static_assert(offsetof(sc_model_t, lod_meshes)     == 0x09cu, "lod_meshes off");
_Static_assert(offsetof(sc_model_t, current_lod)    == 0x12cu, "current_lod off");
_Static_assert(offsetof(sc_model_t, last_vis_frame) == 0x134u, "last_vis_frame off");

/* =========================================================================
 * LA-02 & LA-03 layouts
 * ========================================================================= */

typedef struct sc_radial_overlay_item_t {
    float color_rgba[4]; /* +0x00..+0x0f */
    float x;             /* +0x10 */
    float y;             /* +0x14 */
    float z;             /* +0x18 */
    float radius;        /* +0x1c */
} sc_radial_overlay_item_t;
_Static_assert(sizeof(sc_radial_overlay_item_t) == 0x20u, "sc_radial_overlay_item_t size");

typedef struct sc_tex_cache_entry_t {
    sc_eastl_ilist_node_t link;      /* +0x00..+0x07: list head at mgr+0x60 */
    uint32_t              _pad_08;
    uint32_t              flags;     /* +0x0c: bit0 = loaded */
    int32_t               ref_count; /* +0x10: evicted when == 1 and ttl <= 0 */
    int32_t               ttl;       /* +0x14: LA-03 renewed to mgr->default_ttl (+0xd0) */
    uint32_t              key_tgi[3];/* +0x18..+0x23 */
} sc_tex_cache_entry_t;
_Static_assert(sizeof(sc_tex_cache_entry_t) == 0x24u, "sc_tex_cache_entry_t size");
_Static_assert(offsetof(sc_tex_cache_entry_t, ref_count) == 0x10u, "ref_count off");
_Static_assert(offsetof(sc_tex_cache_entry_t, ttl)       == 0x14u, "ttl off");

/* LA-01 particle effect counter offsets */
enum {
    SC_OFF_ANIM_PARTICLE_RENDERED_CNT      = 0x14cu, /* uint16_t from main obj (+0x00) */
    SC_OFF_ANIM_PARTICLE_PREV_RENDERED_CNT = 0x14eu, /* uint16_t from main obj (+0x00) */
    SC_OFF_ANIM_PARTICLE_SUB_RENDERED_CNT  = 0x144u, /* same byte from subobj (+0x08) */
    SC_OFF_SWARM_SIBLING_RENDERED_CNT      = 0x0ecu  /* uint16_t (vtbl 0x00d678d8) */
};

/* LA-03 cTextureManager ([0x00e4ff64]) field offsets */
enum {
    SC_OFF_TEX_MGR_MUTEX        = 0x038u,
    SC_OFF_TEX_MGR_LIST_HEAD    = 0x060u,
    SC_OFF_TEX_MGR_HASH_MAP     = 0x068u, /* +0x6c buckets, +0x70 nbuck, +0x74 nel */
    SC_OFF_TEX_MGR_DEFAULT_TTL  = 0x0d0u, /* int32_t, default 10 */
    SC_OFF_TEX_MGR_QUALITY      = 0x0d4u, /* int32_t */
    SC_OFF_TEX_MGR_SCAN_CURSOR  = 0x0d8u, /* sc_tex_cache_entry_t* */
    SC_OFF_TEX_MGR_LOAD_QUEUE   = 0x0dcu, /* 4 x 0x10B slots at +0xe0, cursor +0x14c */
    SC_TEX_MGR_LOAD_QUEUE_SLOTS = 4u
};

/* LA-04 cModelManager / cModelWorld field offsets */
enum {
    SC_OFF_MODEL_MGR_BUCKETS    = 0x010u, /* Node** */
    SC_OFF_MODEL_MGR_NBUCKETS   = 0x014u,
    SC_OFF_MODEL_MGR_NELEMENTS  = 0x018u,
    SC_OFF_MODEL_WORLD_ENABLED  = 0x01du, /* uint8_t */
    SC_OFF_MODEL_WORLD_FRUSTUM  = 0x028u, /* sc_frustum_t */
    SC_OFF_MODEL_WORLD_MODELS   = 0x190u, /* sc_eastl_ilist_node_t sentinel */
    SC_OFF_MODEL_WORLD_VIS_2C8  = 0x2c8u, /* sc_eastl_vec_t */
    SC_OFF_MODEL_WORLD_VIS_2D8  = 0x2d8u, /* sc_eastl_vec_t */
    SC_OFF_MODEL_WORLD_VIS_2E8  = 0x2e8u  /* sc_eastl_vec_t */
};

/* Active cViewer offsets shared with camera.h */
enum {
    SC_OFF_VIEWER_VIEW_PROJ     = 0x0c0u, /* float[16] row-major view*proj (jittered) */
    SC_OFF_VIEWER_FRUSTUM       = 0x180u  /* sc_frustum_t (6 x 40B planes) */
};

#endif /* SC2013_RW_GUEST_LAYOUTS_SCENE_BUCKETS_H */
