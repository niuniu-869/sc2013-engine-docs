#ifndef SC2013_RW_GUEST_LAYOUTS_UNITS_IMPOSTORS_H
#define SC2013_RW_GUEST_LAYOUTS_UNITS_IMPOSTORS_H

/*
 * Pure x86 guest memory layout definitions for SimCity 2013 units, vehicles,
 * pedestrians, agent handle pool identity, and impostor rendering / atlases.
 *
 * Target binary: SimCity (2013) Windows x86 EA App retail 10.3.6.0
 * (ImageBase 0x00400000, SizeOfImage 0x00C6E000, TimeDateStamp 0x69EBFE4D),
 * live-verified across 3 retail city saves.
 *
 * Conventions:
 *   - All guest pointers are 32-bit guest virtual addresses (`uint32_t`).
 *   - Prefix `SC_UI_` / `sc_ui_` avoids symbol collisions when included
 *     alongside `scene_buckets.h` and `layers_post.h` in the same TU.
 *   - Pure layout header: zero logic, zero host dependencies beyond <stddef.h>
 *     and <stdint.h>. Compiles under `-std=c11 -Wall -Wextra -Werror`.
 */

#include <stddef.h>
#include <stdint.h>

/* =========================================================================
 * 1. Verified guest global VAs (base 0x00400000)
 * ========================================================================= */
enum {
    SC_UI_GVA_EFFECTS_RENDERER   = 0x00e4ff90u, /* cEffectsRenderer* */
    SC_UI_GVA_HALF_PIXEL_X       = 0x00e75e74u, /* float (-0.5f) */
    SC_UI_GVA_HALF_PIXEL_Y       = 0x00e75e78u, /* float (+0.5f) */
    SC_UI_GVA_INST_STAGING_BUF   = 0x00e771b4u, /* 52B dynamic HW-instancing ring (+0x30d74 vbw, +0x30d78 cursor) */
    SC_UI_GVA_SHARED_QUAD_IB     = 0x00e7b2d0u, /* sc_ib_wrapper_t* (2046*6*2 = 24,552 B D3DFMT_INDEX16) */
    SC_UI_GVA_GRAPHICS_GAME      = 0x00fe13f0u, /* SC::cGraphicsGame* (getter 0x006382a0) */
    SC_UI_GVA_ATLAS_CLEAR_COLOR  = 0x00ff704cu, /* float[4] clear color used by 0x008bb165 -> 0x008b9ca0 */
    SC_UI_GVA_ANGLE_EPS_CONST    = 0x00d0858cu, /* float 1e-5f (0x3727c5ac) used by 0x007ebfbf */
    SC_UI_GVA_INVALID_HANDLE_VAL = 0x00df7d5cu  /* sentinel returned by 0x005e4900 on dead/OOB slot */
};

/* =========================================================================
 * 2. Verified guest vtables & layer hashes
 * ========================================================================= */
enum {
    SC_UI_VTBL_GRAPHICS_GAME             = 0x00d24e54u, /* SC::cGraphicsGame */
    SC_UI_VTBL_GRAPHICS_GAME_IMP_MGR     = 0x00d253d4u, /* SC::cGraphicsGameImpostorManager */
    SC_UI_VTBL_GRAPHICS_GAME_IMPOSTOR    = 0x00d2b6a4u, /* SC::cGraphicsGameImpostor */
    SC_UI_VTBL_IMPOSTOR_RENDERER         = 0x00d2a45cu, /* SC::cImpostorRenderer */
    SC_UI_VTBL_MODEL_SET                 = 0x00da6028u, /* cModelSet (embedded inside cModelLODSet) */
    SC_UI_VTBL_MODEL_SET_ALT             = 0x00da6030u, /* alternate cModelSet */
    SC_UI_VTBL_TRANSPORT_RAIL            = 0x00d269e4u, /* SC::cTransportRail */
    SC_UI_VTBL_TRANSPORT_VEHICLE         = 0x00d26b84u, /* SC::cTransportVehicle */
    SC_UI_VTBL_TRANSPORT_PEDESTRIAN      = 0x00d26db4u, /* SC::cTransportPedestrian */
    SC_UI_VTBL_TRANSPORT_HELICOPTER      = 0x00d271a4u, /* SC::cTransportHelicopter */
    SC_UI_VTBL_TRANSPORT_AIRPLANE        = 0x00d27434u, /* SC::cTransportAirplane */
    SC_UI_VTBL_TRANSPORT_TRAFFIC         = 0x00d2b37cu  /* SC::cTransportTraffic */
};

enum {
    SC_UI_LAYER_UNIT_IMPOSTOR_BAKE = 0x73a83709u, /* 2048x2048 MRT=2 persistent dirty-tile bake (P002) */
    SC_UI_LAYER_SIM_IMPOSTOR_BAKE  = 0x51ec8d22u, /* 4096x2048 MRT=2 sim/tree atlas bake (P001) */
    SC_UI_LAYER_GBUFFER            = 0x89a42b88u, /* main G-Buffer scene pass (P012) */
    SC_UI_LAYER_IMPOSTORS          = 0xb03f56f4u, /* ImpostorSprites sub-layer (P012 & P030) */
    SC_UI_LAYER_REGION_IMPOSTORS   = 0x0fe3ba9bu, /* UnitImpostorParticles 20S sub-layer (P012 & P023) */
    SC_UI_LAYER_SHADOW_C0_IMP      = 0x9c46a188u, /* cascade 0 impostor shadow (P017) */
    SC_UI_LAYER_SHADOW_CASC        = 0xbf9e0f67u, /* shadow cascades (P016/P019/P021) */
    SC_UI_LAYER_FORWARD_HDR        = 0xb711ae7bu, /* HDR forward pass (P023) */
    SC_UI_LAYER_TRANSPARENT        = 0xd99d4b0cu  /* transparent / particle pass (P030) */
};

/* =========================================================================
 * 3. Verified guest function VAs
 * ========================================================================= */
enum {
    /* GB::cHandlePool & agent lifecycle */
    SC_UI_FN_GET_AGENT_HANDLE          = 0x005e4900u, /* (slot_idx, mSlotTags[slot_idx]); even=alive, odd=free */
    SC_UI_FN_HANDLE_POOL_BUMP          = 0x00623390u, /* mSlotTags[idx] += 2 (in-place change, called @ 0x005e5f6c) */
    SC_UI_FN_HANDLE_POOL_SERIALIZE     = 0x006233b0u, /* serialize mSlotTags + mFreeSlots */
    SC_UI_FN_HANDLE_POOL_ALLOC         = 0x006234b0u, /* pop mFreeSlots or append mSlotTags=0 */
    SC_UI_FN_HANDLE_POOL_FREE          = 0x00623510u, /* push mFreeSlots + mSlotTags[idx]++ (called @ 0x005e5cbe) */
    SC_UI_FN_GG_GET_SINGLETON          = 0x006382a0u, /* returns [0x00fe13f0] */
    SC_UI_FN_GG_UPDATE                 = 0x0068c1d0u, /* per-render-frame update calling UpdateAgents(dt) */
    SC_UI_FN_GG_UPDATE_AGENTS          = 0x0068ae40u, /* cGraphicsGame::UpdateAgents(float dt) */
    SC_UI_FN_GG_UPDATE_ATTACHMENTS     = 0x006838c0u, /* [gg+0x174] stride-8 extra attachments */
    SC_UI_FN_GG_UPDATE_LODS            = 0x0067fac0u, /* cGraphicsGame::UpdateLODs -> cModelLODSet::UpdateLODs */
    SC_UI_FN_GG_ON_AGENT_CREATED       = 0x00689b00u, /* vtbl 0x00d24e54 vf[+0x88](cAgent*, int32 idx) */
    SC_UI_FN_GG_ON_AGENT_CHANGED       = 0x00684980u, /* vtbl 0x00d24e54 vf[+0x8c](cAgent*, int32 idx) */
    SC_UI_FN_GG_ON_AGENT_DESTROYED     = 0x006832d0u, /* vtbl 0x00d24e54 vf[+0x98](cAgent*, int32 idx) (pre-free) */
    SC_UI_FN_MODEL_LODSET_UPDATE       = 0x00c14d50u, /* cModelLODSet::UpdateLODs (dist_sq vs lod_dists^2) */
    SC_UI_FN_MODEL_SET_UPDATE_AABB     = 0x00c12f90u,
    SC_UI_FN_EFFECTS_REG_MODEL_SET     = 0x004c1aa0u, /* cEffectsRenderer::vf[+0x2c] */

    /* Direct cModelLODSet transport callbacks */
    SC_UI_FN_CB_AGENT_NORMAL           = 0x0067fd30u,
    SC_UI_FN_CB_AGENT_TRANSPORT        = 0x0067fda0u, /* transport tag 0x54abdf8c -> 0x007290a0 */
    SC_UI_FN_CB_AGENT_DATALAYER        = 0x0067fe60u,

    /* SC::cImpostorRenderer (P001 4096x2048, P016 2048x1024, 36S/36D sprites) */
    SC_UI_FN_SCRIPT_IMP_OFFSCREEN      = 0x0067df30u, /* -> 0x007ed390 */
    SC_UI_FN_SCRIPT_IMP_SPRITES        = 0x0067df50u, /* -> 0x007ef9d0 */
    SC_UI_FN_IMP_BUILD_QUADS           = 0x007ebf60u, /* 36B vertex buffer SoA->AoS builder + angle binsearch */
    SC_UI_FN_IMP_RENDER_OFFSCREEN      = 0x007ed390u, /* cImpostorRenderer::RenderOffscreen */
    SC_UI_FN_IMP_REBUILD_PSET_VBS      = 0x007ef1f0u, /* chunk <= 0x7fe (2046) quads, clears dirty (+0x68) */
    SC_UI_FN_IMP_RENDER_PSET           = 0x007ef830u, /* pushes slots 0x02ce/0x02c4/0x02cd and draws */
    SC_UI_FN_IMP_RENDER_PARTICLES      = 0x007ef9d0u, /* cImpostorRenderer::RenderParticles */
    SC_UI_FN_IMP_BEGIN_WRITE_PSET      = 0x007efae0u, /* BeginWriteParticleSet(u32 key, int32 count) */
    SC_UI_FN_FOREST_IMP_A              = 0x00c00160u, /* cTerrainForest sets [imp_r+0x3a0] = shader_data */
    SC_UI_FN_FOREST_IMP_B              = 0x00c00940u,

    /* SC::cGraphicsGameImpostorManager / cUnitImpostorRenderer (P002 2048x2048 & 20S) */
    SC_UI_FN_SCRIPT_UNIT_IMP_OFFSCREEN = 0x006bb3c0u, /* -> 0x006baf40 */
    SC_UI_FN_SCRIPT_UNIT_IMP_PARTICLES = 0x006bb3e0u, /* -> 0x006bafa0 */
    SC_UI_FN_IMP_MGR_RENDER_OFFSCREEN  = 0x006baf40u, /* iterates [mgr+0x28..+0x2c] -> 0x008bb6a0 */
    SC_UI_FN_IMP_MGR_RENDER_PARTICLES  = 0x006bafa0u, /* iterates [mgr+0x28..+0x2c] -> 0x008b9af0 */
    SC_UI_FN_UIR_RENDER_PARTICLES      = 0x008b9af0u, /* draws 20S unit impostor cards */
    SC_UI_FN_UIR_DRAW_CLEAR_QUAD       = 0x008b9ca0u, /* draws 4x16B TRIANGLEFAN clear quad with half-texel */
    SC_UI_FN_UIR_UPDATE_TILE_PROJ      = 0x008ba580u, /* computes 8x float4 unitImpostorProjs @ +0xe00 */
    SC_UI_FN_UIR_BAKE_DIRTY_TILES      = 0x008bb090u, /* round-robin dirty-tile clear + hash-table bake */
    SC_UI_FN_UIR_OFFSCREEN_ENTRY       = 0x008bb6a0u  /* skip guard + calls 0x008bb090 */
};

/* =========================================================================
 * 4. Shader semantic slots, visual kinds & constants
 * ========================================================================= */
enum {
    SC_UI_SEM_IMPOSTOR_ATLAS_POS   = 0x02a2u, /* scImpostorAtlasPosition (800 B, 50 regs, writer 0x007ed2cc) */
    SC_UI_SEM_BATCH_COLORS         = 0x02a3u, /* batchColors (float4[48], 768 B) */
    SC_UI_SEM_UNIT_BATCH_DATAS     = 0x02a4u, /* batchDatas (float4[48], 768 B, cGraphicsUnitMeshBatcher) */
    SC_UI_SEM_BATCH_INSTANCE_INFO  = 0x02bfu, /* batchInstanceInfo (struct[48], 2308 B, 144 regs) */
    SC_UI_SEM_IMPOSTOR_PARTICLES   = 0x02c4u, /* impostorParticles (struct[64], 3076 B, 192 regs; +0x1180/+0x1f88) */
    SC_UI_SEM_CUSTOM_CLIP_PLANE    = 0x02c5u, /* customClipPlane (float4, 16 B, P002 single path writer 0x008bb3da) */
    SC_UI_SEM_UNIT_IMP_INSTANCES   = 0x02cau, /* unitImpostorInstances (float4[24] = 8 inst x 3 vec4, 384 B) */
    SC_UI_SEM_UNIT_IMP_PROJS       = 0x02cbu, /* unitImpostorProjs (8x float4 = 128 B, uir + ti*0x80 + 0xe00) */
    SC_UI_SEM_UNIT_IMP_PARTICLES   = 0x02ccu, /* unitImpostorParticles (struct[16], 1536 B, 96 regs, 0x008b9ae5) */
    SC_UI_SEM_IMPOSTOR_ATTACHMENTS = 0x02cdu, /* impostorAttachments (float4[32], 516 B; +0x1d84/+0x2b8c) */
    SC_UI_SEM_IMPOSTOR_ANGLES      = 0x02ceu, /* impostorAngles (float4[4], 68 B; +0x113c) */
    SC_UI_SEM_UNIT_HIGHLIGHT_INFO  = 0x02d6u, /* unitHighlightInfo (64 B, 4 regs, PS camera distances) */
    SC_UI_SEM_SINGLE_MODEL_BATCH   = 0x02d9u  /* singleModelBatchData (32 B, 2 regs) */
};

enum {
    SC_UI_KIND_MODEL_3D            = 0x0d897503u, /* 3D instanced vehicles/units (embedded cModelLODSet) */
    SC_UI_KIND_IMPOSTOR_PRIMARY    = 0x0d897504u, /* multi-angle animated sprites (pedestrians / Sims) */
    SC_UI_KIND_IMPOSTOR_SECONDARY  = 0x0d897505u  /* secondary animated sprites */
};

enum {
    SC_UI_HANDLE_FREE_BIT          = 0x00000001u, /* slot_tag & 1 == 1 => FREE; == 0 => ALIVE */
    SC_UI_POOL_SLOT_FREE_BIT       = 0x80000000u, /* cModelLODSet pool entry header bit 31 */
    SC_UI_XFORM_VISIBLE_BIT        = 0x04u,       /* (xform.flags >> 2) & 1 */
    SC_UI_IMP_MAX_QUADS_PER_VB     = 0x07feu,     /* 2046 quads = 8184 vertices */
    SC_UI_IMP_QUAD_IB_BYTES        = 24552u,      /* 2046 * 6 * sizeof(uint16_t) */
    SC_UI_IMP_VERT_STRIDE          = 36u,
    SC_UI_UNIT_CARD_VERT_STRIDE    = 20u,
    SC_UI_UNIT_CLEAR_VERT_STRIDE   = 16u,
    SC_UI_UIR_MAX_BATCH_INST       = 8u,          /* P002 batched hash-node group size (0x008bb2d1) */
    SC_UI_P016_SCISSOR_CLAMP_L     = 1u,          /* 2048x1024 shadow atlas scissor bounds (D3D9 half-open RECT is (1,1,2048,1024)) */
    SC_UI_P016_SCISSOR_CLAMP_T     = 1u,
    SC_UI_P016_SCISSOR_CLAMP_R     = 2047u,
    SC_UI_P016_SCISSOR_CLAMP_B     = 1023u
};

/* =========================================================================
 * 5. Common guest container prefixes
 * ========================================================================= */
typedef struct sc_ui_vec32_t {
    uint32_t begin;
    uint32_t end;
    uint32_t capacity;
} sc_ui_vec32_t;
_Static_assert(sizeof(sc_ui_vec32_t) == 0x0cu, "sc_ui_vec32_t size");

typedef struct sc_ui_vec32_alloc_t {
    uint32_t begin;
    uint32_t end;
    uint32_t capacity;
    uint32_t allocator;
} sc_ui_vec32_alloc_t;
_Static_assert(sizeof(sc_ui_vec32_alloc_t) == 0x10u, "sc_ui_vec32_alloc_t size");

typedef struct sc_ui_hash_hdr_t {
    uint32_t _pad_00;
    uint32_t bucket_array;   /* +0x04: Node** mpBucketArray (sentinel at [bucket_count]) */
    uint32_t bucket_count;   /* +0x08 */
    uint32_t element_count;  /* +0x0c */
    uint8_t  _pad_10[16];
} sc_ui_hash_hdr_t;
_Static_assert(sizeof(sc_ui_hash_hdr_t) == 0x20u, "sc_ui_hash_hdr_t size");

/* =========================================================================
 * 6. Agent stable identity: GB::cHandlePool & GB::cGame slice
 * ========================================================================= */
typedef struct sc_ui_agent_handle_t {
    uint32_t slot_idx;  /* index into GB::cGame mAgents & mSlotTags */
    uint32_t slot_tag;  /* bit 0: 0=alive, 1=free; bits 1..31: 31-bit generation */
} sc_ui_agent_handle_t;
_Static_assert(sizeof(sc_ui_agent_handle_t) == 0x08u, "sc_ui_agent_handle_t size");

/* Embedded at GB::cGame + 0x164c */
typedef struct sc_ui_gb_handle_pool_t {
    sc_ui_vec32_alloc_t free_slots; /* +0x00 (GB+0x164c): eastl::vector<uint32_t> mFreeSlots */
    sc_ui_vec32_alloc_t slot_tags;  /* +0x10 (GB+0x165c): eastl::vector<uint32_t> mSlotTags */
} sc_ui_gb_handle_pool_t;
_Static_assert(sizeof(sc_ui_gb_handle_pool_t) == 0x20u, "sc_ui_gb_handle_pool_t size");
_Static_assert(offsetof(sc_ui_gb_handle_pool_t, slot_tags) == 0x10u, "slot_tags off");

/* Sparse slice of GB::cGame relevant to agent identity and simulation tick */
typedef struct sc_ui_gb_game_slice_t {
    uint8_t                _pad_0000[0x164cu];
    sc_ui_gb_handle_pool_t handle_pool;   /* +0x164c..+0x166b */
    sc_ui_vec32_alloc_t    agents_vec;    /* +0x166c: eastl::vector<GB::cAgent> */
    uint8_t                _pad_167c[0x124u];
    uint32_t               sim_tick;      /* +0x17a0 */
} sc_ui_gb_game_slice_t;
_Static_assert(offsetof(sc_ui_gb_game_slice_t, handle_pool) == 0x164cu, "GB::handle_pool off");
_Static_assert(offsetof(sc_ui_gb_game_slice_t, agents_vec)  == 0x166cu, "GB::agents_vec off");
_Static_assert(offsetof(sc_ui_gb_game_slice_t, sim_tick)    == 0x17a0u, "GB::sim_tick off");

/* GB::cAgent accessed fields (+0x00 type, +0xc4 transport) */
typedef struct sc_ui_gb_agent_slice_t {
    int32_t agent_type_idx;     /* +0x00 */
    uint8_t _pad_04[0xc0u];
    int32_t transport_idx;      /* +0xc4 */
} sc_ui_gb_agent_slice_t;
_Static_assert(offsetof(sc_ui_gb_agent_slice_t, transport_idx) == 0xc4u, "GB::cAgent::transport_idx off");

/* =========================================================================
 * 7. Transform & cModelLODSet (kind 0x0d897503: 3D vehicles / units)
 * ========================================================================= */
typedef struct sc_ui_xform_t {
    uint32_t flags;             /* +0x00: bit1=has_rot_scale, bit2=visible (0x04) */
    float    pos[3];            /* +0x04..+0x0f */
    float    scale;             /* +0x10 */
    float    rot3x3[9];         /* +0x14..+0x37 (row-major 3x3) */
} sc_ui_xform_t;
_Static_assert(sizeof(sc_ui_xform_t) == 0x38u, "sc_ui_xform_t size");
_Static_assert(offsetof(sc_ui_xform_t, pos)    == 0x04u, "xform::pos off");
_Static_assert(offsetof(sc_ui_xform_t, scale)  == 0x10u, "xform::scale off");
_Static_assert(offsetof(sc_ui_xform_t, rot3x3) == 0x14u, "xform::rot3x3 off");

/* Fixed-slot free-list entry in cModelLODSet::xform_pool (+0x198) */
typedef struct sc_ui_xform_pool_slot_t {
    uint32_t      header;       /* +0x00: bit31=1 free, bits0..29 next_free */
    sc_ui_xform_t xform;        /* +0x04..+0x3b */
} sc_ui_xform_pool_slot_t;
_Static_assert(sizeof(sc_ui_xform_pool_slot_t) == 0x3cu, "sc_ui_xform_pool_slot_t size");

/* Parallel color pool entry in cModelLODSet::color_pool (+0x1b0) */
typedef struct sc_ui_color_pool_slot_t {
    uint32_t header;            /* +0x00 */
    float    rgba[4];           /* +0x04..+0x13 */
} sc_ui_color_pool_slot_t;
_Static_assert(sizeof(sc_ui_color_pool_slot_t) == 0x14u, "sc_ui_color_pool_slot_t size");

/* cModelSet entry (vtbl 0x00da6028, stride 0x60) */
typedef struct sc_ui_model_set_t {
    uint32_t            vtable;        /* +0x00 = 0x00da6028 */
    uint8_t             _pad_04[0x0cu];
    sc_ui_vec32_alloc_t packed_xforms; /* +0x10: vector<sc_ui_xform_t> (0x38 B) */
    sc_ui_vec32_alloc_t packed_colors; /* +0x20: vector<float[4]> (0x10 B) */
    uint8_t             _pad_30[0x28u];
    uint32_t            mset_handle;   /* +0x58: registered index in cEffectsRenderer */
    uint32_t            _pad_5c;       /* +0x5c */
} sc_ui_model_set_t;
_Static_assert(sizeof(sc_ui_model_set_t) == 0x60u, "sc_ui_model_set_t size");
_Static_assert(offsetof(sc_ui_model_set_t, packed_xforms) == 0x10u, "packed_xforms off");
_Static_assert(offsetof(sc_ui_model_set_t, packed_colors) == 0x20u, "packed_colors off");
_Static_assert(offsetof(sc_ui_model_set_t, mset_handle)   == 0x58u, "mset_handle off");

/* cModelLODSet embedded at sc_ui_agent_gfx_desc_t + 0x48 */
typedef struct sc_ui_model_lod_set_t {
    uint8_t             _pad_00[0x08u];
    sc_ui_model_set_t   lods[4];        /* +0x08..+0x187 (4 x 0x60 = 0x180 B) */
    int32_t             num_lods;       /* +0x188 */
    uint32_t            lod_dists_ptr;  /* +0x18c: float[num_lod_dists] (squared at runtime in 0x00c14fa8) */
    int32_t             num_lod_dists;  /* +0x190 */
    float               max_draw_dist;  /* +0x194: cull distance */
    sc_ui_vec32_alloc_t xform_pool;     /* +0x198: stride 0x3c (sc_ui_xform_pool_slot_t) */
    uint8_t             _pad_1a8[0x08u];
    sc_ui_vec32_alloc_t color_pool;     /* +0x1b0: stride 0x14 (sc_ui_color_pool_slot_t) */
    uint8_t             _pad_1c0[0x58u];
} sc_ui_model_lod_set_t;
_Static_assert(sizeof(sc_ui_model_lod_set_t) == 0x218u, "sc_ui_model_lod_set_t size");
_Static_assert(offsetof(sc_ui_model_lod_set_t, num_lods)      == 0x188u, "num_lods off");
_Static_assert(offsetof(sc_ui_model_lod_set_t, lod_dists_ptr) == 0x18cu, "lod_dists_ptr off");
_Static_assert(offsetof(sc_ui_model_lod_set_t, max_draw_dist) == 0x194u, "max_draw_dist off");
_Static_assert(offsetof(sc_ui_model_lod_set_t, xform_pool)    == 0x198u, "xform_pool off");
_Static_assert(offsetof(sc_ui_model_lod_set_t, color_pool)    == 0x1b0u, "color_pool off");

/* Element of [cGraphicsGame + 0x54..+0x5c], stride 0x260 (608 B) */
typedef struct sc_ui_agent_gfx_desc_t {
    uint32_t      _pad_00;                  /* +0x00 */
    sc_ui_xform_t base_xform;               /* +0x04..+0x3b */
    uint8_t       ignore_datalayer_color;   /* +0x3c */
    uint8_t       _pad_3d[3];
    uint32_t      kind_ptr;                 /* +0x40 -> u32 (0x0d897503 / 04 / 05) */
    uint32_t      _pad_44;                  /* +0x44 */
    union {
        sc_ui_model_lod_set_t model_lod_set;    /* kind == 0x0d897503 */
        uint32_t              particle_set_key; /* kind == 0x0d897504 or 0x0d897505 */
    } payload;                              /* +0x48..+0x25f */
} sc_ui_agent_gfx_desc_t;
_Static_assert(sizeof(sc_ui_agent_gfx_desc_t) == 0x260u, "sc_ui_agent_gfx_desc_t size");
_Static_assert(offsetof(sc_ui_agent_gfx_desc_t, kind_ptr) == 0x40u, "kind_ptr off");
_Static_assert(offsetof(sc_ui_agent_gfx_desc_t, payload)  == 0x48u, "payload off");

/* Element of [cGraphicsGame + 0x154..+0x15c], stride 0x0c */
typedef struct sc_ui_agent_type_map_entry_t {
    uint32_t _pad_00;
    int32_t  desc_idx;      /* +0x04 */
    uint8_t  scale_flag;    /* +0x08 */
    uint8_t  _pad_09[3];
} sc_ui_agent_type_map_entry_t;
_Static_assert(sizeof(sc_ui_agent_type_map_entry_t) == 0x0cu, "sc_ui_agent_type_map_entry_t size");

/* Element of [cGraphicsGame + 0x164..+0x16c], indexed by agent_idx, stride 0x28 (40 B) */
typedef struct sc_ui_agent_gfx_state_t {
    uint8_t  state_color_u8;  /* +0x00 */
    uint8_t  _pad_01[3];
    float    prev_pos[3];     /* +0x04..+0x0f (updated in UpdateAgents when dt > 0) */
    float    vel[3];          /* +0x10..+0x1b ((pos - prev_pos) / dt) */
    uint8_t  color_idx;       /* +0x1c */
    uint8_t  _pad_1d[3];
    int32_t  modelset_slot;   /* +0x20: slot index in cModelLODSet::xform_pool (-1 if none) */
    int32_t  desc_idx;        /* +0x24: index in cGraphicsGame::agent_descs (-1 if none) */
} sc_ui_agent_gfx_state_t;
_Static_assert(sizeof(sc_ui_agent_gfx_state_t) == 0x28u, "sc_ui_agent_gfx_state_t size");
_Static_assert(offsetof(sc_ui_agent_gfx_state_t, prev_pos)      == 0x04u, "prev_pos off");
_Static_assert(offsetof(sc_ui_agent_gfx_state_t, vel)           == 0x10u, "vel off");
_Static_assert(offsetof(sc_ui_agent_gfx_state_t, modelset_slot) == 0x20u, "modelset_slot off");
_Static_assert(offsetof(sc_ui_agent_gfx_state_t, desc_idx)      == 0x24u, "desc_idx off");

/* Sparse slice of SC::cGraphicsGame ([0x00fe13f0], vtbl 0x00d24e54) */
typedef struct sc_ui_graphics_game_slice_t {
    uint32_t            vtable;            /* +0x00 */
    uint8_t             _pad_04[0x08u];
    uint32_t            gb_game;           /* +0x0c: GB::cGame* */
    uint8_t             _pad_10[0x38u];
    uint32_t            secondary_src;     /* +0x48: region/secondary agent source */
    uint8_t             _pad_4c[0x08u];
    sc_ui_vec32_alloc_t agent_descs;       /* +0x54: vector<sc_ui_agent_gfx_desc_t> (0x260 B) */
    uint8_t             _pad_64[0xe8u];
    uint32_t            unit_mesh_batcher; /* +0x14c: SC::cGraphicsUnitMeshBatcher* (local RW4 s0 + s1:4B) */
    uint32_t            _pad_150;
    sc_ui_vec32_alloc_t agent_type_map;    /* +0x154: stride 0x0c */
    sc_ui_vec32_alloc_t agent_states;      /* +0x164: stride 0x28 indexed by agent_idx */
    sc_ui_vec32_alloc_t agent_extras;      /* +0x174: stride 0x08 */
    sc_ui_vec32_alloc_t agent_vfx_ptrs;    /* +0x184: stride 0x04 */
    sc_ui_vec32_alloc_t scratch_xforms;    /* +0x194: stride 0x38 */
    sc_ui_vec32_alloc_t scratch_agent_ids; /* +0x1a4: stride 0x04 */
    uint8_t             _pad_1b4[0x40u];
    uint32_t            impostor_renderer; /* +0x1f4: SC::cImpostorRenderer* */
} sc_ui_graphics_game_slice_t;
_Static_assert(offsetof(sc_ui_graphics_game_slice_t, gb_game)           == 0x00cu, "gb_game off");
_Static_assert(offsetof(sc_ui_graphics_game_slice_t, agent_descs)       == 0x054u, "agent_descs off");
_Static_assert(offsetof(sc_ui_graphics_game_slice_t, unit_mesh_batcher) == 0x14cu, "unit_mesh_batcher off");
_Static_assert(offsetof(sc_ui_graphics_game_slice_t, agent_type_map)    == 0x154u, "agent_type_map off");
_Static_assert(offsetof(sc_ui_graphics_game_slice_t, agent_states)      == 0x164u, "agent_states off");
_Static_assert(offsetof(sc_ui_graphics_game_slice_t, scratch_xforms)    == 0x194u, "scratch_xforms off");
_Static_assert(offsetof(sc_ui_graphics_game_slice_t, scratch_agent_ids) == 0x1a4u, "scratch_agent_ids off");
_Static_assert(offsetof(sc_ui_graphics_game_slice_t, impostor_renderer) == 0x1f4u, "impostor_renderer off");

/* =========================================================================
 * 8. SC::cImpostorRenderer / cImpostorModelSet / cImpostorParticleSet (36B)
 * ========================================================================= */

/* Exact 36-byte GPU vertex emitted by 0x007ebf60 (4 verts per quad, 6 indices in [0x00e7b2d0]) */
typedef struct sc_ui_impostor_vert36_t {
    float    pos[3];         /* +0x00..+0x0b */
    float    scale;          /* +0x0c: entry_scale * pset->scale_factor */
    float    model_idx;      /* +0x10: float(bit_index) */
    float    angle_idx;      /* +0x14: float(quantized_angle) */
    uint32_t color_d3d;      /* +0x18: packed D3DCOLOR BGRA8 */
    float    corner_idx;     /* +0x1c: 0.0f, 1.0f, 2.0f, 3.0f */
    float    parent_attach;  /* +0x20: float(int32_t prev_attach_idx), -1.0f for root */
} sc_ui_impostor_vert36_t;
_Static_assert(sizeof(sc_ui_impostor_vert36_t) == 36u, "sc_ui_impostor_vert36_t size");

typedef struct sc_ui_impostor_vmap_entry_t {
    uint32_t key;
    uint32_t particle_set_va;
} sc_ui_impostor_vmap_entry_t;
_Static_assert(sizeof(sc_ui_impostor_vmap_entry_t) == 8u, "sc_ui_impostor_vmap_entry_t size");

typedef struct sc_ui_impostor_renderer_t {
    uint32_t            vtable;             /* +0x00 = 0x00d2a45c */
    uint32_t            model_sets[8];      /* +0x04..+0x23 null-terminated cImpostorModelSet*[] */
    sc_ui_vec32_alloc_t particle_sets_map;  /* +0x24: sorted vector_map<u32 key, cImpostorParticleSet*> */
    uint8_t             map_cmp_flag;       /* +0x34 */
    uint8_t             _pad_35[0x1bu];
    uint32_t            vtx_decl;           /* +0x50: 36B vertex declaration */
    uint8_t             _pad_54[0x34cu];
    uint32_t            override_sd_va;     /* +0x3a0: non-null for cTerrainForest shader_data */
} sc_ui_impostor_renderer_t;
_Static_assert(offsetof(sc_ui_impostor_renderer_t, particle_sets_map) == 0x024u, "particle_sets_map off");
_Static_assert(offsetof(sc_ui_impostor_renderer_t, vtx_decl)          == 0x050u, "vtx_decl off");
_Static_assert(offsetof(sc_ui_impostor_renderer_t, override_sd_va)    == 0x3a0u, "override_sd_va off");

typedef struct sc_ui_impostor_pset_t {
    uint8_t             _pad_00[0x08u];
    uint32_t            model_set_va;       /* +0x08: cImpostorModelSet* */
    uint32_t            _pad_0c;
    sc_ui_vec32_alloc_t pos_vec;            /* +0x10: float[3] (12 B/entry) */
    sc_ui_vec32_alloc_t dir_vec;            /* +0x20: float[3] (12 B/entry; 0x007ebf9f reads dx,dy) */
    sc_ui_vec32_alloc_t scale_vec;          /* +0x30: float (4 B/entry) */
    sc_ui_vec32_alloc_t color_vec;          /* +0x40: uint32_t D3DCOLOR (4 B/entry) */
    sc_ui_vec32_alloc_t model_mask_vec;     /* +0x50: uint64_t bitmask (8 B/entry) */
    float               scale_factor;       /* +0x60 */
    uint32_t            material_va;        /* +0x64: sc_material_hdr_t* */
    uint8_t             dirty;              /* +0x68: non-zero triggers 0x007ef1f0 VB rebuild */
    uint8_t             _pad_69[3];
    sc_ui_vec32_alloc_t vbs_vec;            /* +0x6c: vector<sc_vb_wrapper_t*> (chunks <= 2046 quads) */
    sc_ui_vec32_alloc_t quad_counts_vec;    /* +0x7c: vector<uint32_t> quads per VB */
    uint32_t            pass_mask;          /* +0x8c: bit2 if pass==1, bit1 if pass==0xa, else bit0 */
} sc_ui_impostor_pset_t;
_Static_assert(offsetof(sc_ui_impostor_pset_t, model_set_va)    == 0x08u, "model_set_va off");
_Static_assert(offsetof(sc_ui_impostor_pset_t, pos_vec)         == 0x10u, "pos_vec off");
_Static_assert(offsetof(sc_ui_impostor_pset_t, dir_vec)         == 0x20u, "dir_vec off");
_Static_assert(offsetof(sc_ui_impostor_pset_t, scale_vec)       == 0x30u, "scale_vec off");
_Static_assert(offsetof(sc_ui_impostor_pset_t, color_vec)       == 0x40u, "color_vec off");
_Static_assert(offsetof(sc_ui_impostor_pset_t, model_mask_vec)  == 0x50u, "model_mask_vec off");
_Static_assert(offsetof(sc_ui_impostor_pset_t, scale_factor)    == 0x60u, "scale_factor off");
_Static_assert(offsetof(sc_ui_impostor_pset_t, dirty)           == 0x68u, "dirty off");
_Static_assert(offsetof(sc_ui_impostor_pset_t, vbs_vec)         == 0x6cu, "vbs_vec off");
_Static_assert(offsetof(sc_ui_impostor_pset_t, quad_counts_vec) == 0x7cu, "quad_counts_vec off");
_Static_assert(offsetof(sc_ui_impostor_pset_t, pass_mask)       == 0x8cu, "pass_mask off");

/* Sparse slice of cImpostorModelSet (constants pushed by 0x007ef830) */
typedef struct sc_ui_impostor_model_set_slice_t {
    uint8_t             _pad_0000[0x20u];
    uint32_t            n_angles;           /* +0x20 */
    uint32_t            _pad_0024;
    uint8_t             shadow_enabled;     /* +0x28 */
    uint8_t             _pad_0029[3];
    sc_ui_vec32_alloc_t model_descs;        /* +0x2c: stride 0x40 */
    uint8_t             _pad_003c[0x1000u];
    int32_t             attach_idx[64];     /* +0x103c: parent attach index per model bit */
    float               impostor_angles[17];/* +0x113c: semantic 0x02ce */
    float               impostor_particles[769]; /* +0x1180: semantic 0x02c4 (color) */
    float               impostor_attach[129];    /* +0x1d84: semantic 0x02cd (color) */
    float               shadow_particles[769];   /* +0x1f88: semantic 0x02c4 (shadow) */
    float               shadow_attach[129];      /* +0x2b8c: semantic 0x02cd (shadow) */
    float               angle_lut[16];           /* +0x2d90: binary-searched in 0x007ebfe8 */
} sc_ui_impostor_model_set_slice_t;
_Static_assert(offsetof(sc_ui_impostor_model_set_slice_t, n_angles)           == 0x0020u, "n_angles off");
_Static_assert(offsetof(sc_ui_impostor_model_set_slice_t, model_descs)        == 0x002cu, "model_descs off");
_Static_assert(offsetof(sc_ui_impostor_model_set_slice_t, attach_idx)         == 0x103cu, "attach_idx off");
_Static_assert(offsetof(sc_ui_impostor_model_set_slice_t, impostor_angles)    == 0x113cu, "impostor_angles off");
_Static_assert(offsetof(sc_ui_impostor_model_set_slice_t, impostor_particles) == 0x1180u, "impostor_particles off");
_Static_assert(offsetof(sc_ui_impostor_model_set_slice_t, impostor_attach)    == 0x1d84u, "impostor_attach off");
_Static_assert(offsetof(sc_ui_impostor_model_set_slice_t, shadow_particles)   == 0x1f88u, "shadow_particles off");
_Static_assert(offsetof(sc_ui_impostor_model_set_slice_t, shadow_attach)      == 0x2b8cu, "shadow_attach off");
_Static_assert(offsetof(sc_ui_impostor_model_set_slice_t, angle_lut)          == 0x2d90u, "angle_lut off");

/* =========================================================================
 * 9. SC::cUnitImpostorRenderer (P002 2048x2048 dirty-tile atlas & 20S)
 * ========================================================================= */

/* Clear-quad 16-byte GPU vertex emitted by 0x008b9ca0 (TRIANGLEFAN, 4 verts) */
typedef struct sc_ui_atlas_clear_vert16_t {
    float    ndc_x;     /* +0x00: u*2 - 1 + ([0x00e75e74]/atlas_w)*2 */
    float    ndc_y;     /* +0x04: v*2 - 1 + ([0x00e75e78]/atlas_h)*2 */
    float    ndc_z;     /* +0x08: 1.0f */
    uint32_t color_d3d; /* +0x0c: packed BGRA8 from [0x00ff704c] */
} sc_ui_atlas_clear_vert16_t;
_Static_assert(sizeof(sc_ui_atlas_clear_vert16_t) == 16u, "sc_ui_atlas_clear_vert16_t size");

/* Hash-table node walked by 0x008bb283..0x008bb571 inside each atlas tile */
typedef struct sc_ui_atlas_tile_node_t {
    uint8_t  _pad_00[0x0cu];
    uint32_t single_data_va; /* +0x0c: float4* used when count <= 1 (slot 0x02c5 @ +0x10) */
    uint8_t  _pad_10[0x0cu];
    uint32_t batches_begin;  /* +0x1c: batch vector begin (count > 1, groups of 8) */
    uint32_t batches_end;    /* +0x20: nbatches = (end - begin) / 4 */
    uint8_t  _pad_24[0x08u];
    uint32_t batch_aux_va;   /* +0x2c */
    uint32_t batch_off;      /* +0x30 */
    uint32_t instance_count; /* +0x34: <=1 single path, >1 batch-of-8 path */
    uint32_t model_res_va;   /* +0x38: +0x08..+0x0c submesh ptr vector, +0x28 mat array */
    uint32_t next_node_va;   /* +0x3c: EASTL singly-linked bucket chain */
} sc_ui_atlas_tile_node_t;
_Static_assert(sizeof(sc_ui_atlas_tile_node_t) == 0x40u, "sc_ui_atlas_tile_node_t size");
_Static_assert(offsetof(sc_ui_atlas_tile_node_t, batches_begin)  == 0x1cu, "batches_begin off");
_Static_assert(offsetof(sc_ui_atlas_tile_node_t, instance_count) == 0x34u, "instance_count off");
_Static_assert(offsetof(sc_ui_atlas_tile_node_t, model_res_va)   == 0x38u, "model_res_va off");
_Static_assert(offsetof(sc_ui_atlas_tile_node_t, next_node_va)   == 0x3cu, "next_node_va off");

/* Single tile descriptor (stride 0x80 = 128 B) at uir + ti*0x80 */
typedef struct sc_ui_atlas_tile_t {
    sc_ui_hash_hdr_t hash_tbl;       /* +0x00..+0x1f */
    uint8_t          _pad_20[0x50u]; /* +0x20..+0x6f */
    float            uv[4];          /* +0x70..+0x7f: (u0, v0, u1, v1) */
} sc_ui_atlas_tile_t;
_Static_assert(sizeof(sc_ui_atlas_tile_t) == 0x80u, "sc_ui_atlas_tile_t size");
_Static_assert(offsetof(sc_ui_atlas_tile_t, uv) == 0x70u, "tile::uv off");

/* SC::cUnitImpostorRenderer embedded at SC::cGraphicsGameImpostor + 0x24 */
typedef struct sc_ui_unit_impostor_renderer_t {
    sc_ui_atlas_tile_t tiles[16];          /* +0x0000..+0x07ff (max active slots; observed large city uses 15) */
    uint8_t            _pad_0800[0x600u];  /* +0x0800..+0x0dff */
    float              tile_projs[16][32]; /* +0x0e00..+0x15ff: 8x float4 unitImpostorProjs (0x02cb) */
    uint8_t            _pad_1600[0x90u];
    uint32_t           batch_vdecl_va;     /* +0x1690 */
    uint32_t           _pad_1694;
    uint32_t           card_vb_wrap_va;    /* +0x1698: s0:20S VB wrapper */
    uint32_t           card_ib_wrap_va;    /* +0x169c: 192B INDEX16 IB wrapper */
    uint32_t           card_mat_va;        /* +0x16a0 */
    uint32_t           clear_mat_va;       /* +0x16a4 */
    uint32_t           cursor;             /* +0x16a8: round-robin dirty tile start cursor */
    uint32_t           total_tiles;        /* +0x16ac: total allocated tiles (15 on observed large city) */
    float              atlas_w;            /* +0x16b0: logical width for half-texel bias (1024/512; P002 RT is 2048x2048) */
    float              atlas_h;            /* +0x16b4: logical height for half-texel bias (1024/512; P002 RT is 2048x2048) */
    uint8_t            _pad_16b8[0x08u];
    uint32_t           max_per_frame;      /* +0x16c0: dirty budget per frame (8 on observed large city) */
    uint32_t           num_particles;      /* +0x16c4: 20S card count (index_count = *6) */
    uint32_t           _pad_16c8;
    uint16_t           flags;              /* +0x16cc: (flags & 3) && initialized => skip bake */
    uint8_t            initialized;        /* +0x16ce: 0 => full initial bake [0, total_tiles) */
    uint8_t            has_data;           /* +0x16cf: 0 => skip bake & particles */
} sc_ui_unit_impostor_renderer_t;
_Static_assert(offsetof(sc_ui_unit_impostor_renderer_t, tile_projs)      == 0x0e00u, "tile_projs off");
_Static_assert(offsetof(sc_ui_unit_impostor_renderer_t, card_vb_wrap_va) == 0x1698u, "card_vb_wrap_va off");
_Static_assert(offsetof(sc_ui_unit_impostor_renderer_t, card_ib_wrap_va) == 0x169cu, "card_ib_wrap_va off");
_Static_assert(offsetof(sc_ui_unit_impostor_renderer_t, clear_mat_va)    == 0x16a4u, "clear_mat_va off");
_Static_assert(offsetof(sc_ui_unit_impostor_renderer_t, cursor)          == 0x16a8u, "cursor off");
_Static_assert(offsetof(sc_ui_unit_impostor_renderer_t, total_tiles)     == 0x16acu, "total_tiles off");
_Static_assert(offsetof(sc_ui_unit_impostor_renderer_t, atlas_w)         == 0x16b0u, "atlas_w off");
_Static_assert(offsetof(sc_ui_unit_impostor_renderer_t, atlas_h)         == 0x16b4u, "atlas_h off");
_Static_assert(offsetof(sc_ui_unit_impostor_renderer_t, max_per_frame)   == 0x16c0u, "max_per_frame off");
_Static_assert(offsetof(sc_ui_unit_impostor_renderer_t, num_particles)   == 0x16c4u, "num_particles off");
_Static_assert(offsetof(sc_ui_unit_impostor_renderer_t, flags)           == 0x16ccu, "flags off");
_Static_assert(offsetof(sc_ui_unit_impostor_renderer_t, initialized)     == 0x16ceu, "initialized off");
_Static_assert(offsetof(sc_ui_unit_impostor_renderer_t, has_data)        == 0x16cfu, "has_data off");

/* Sparse slice of SC::cGraphicsGameImpostor (vtbl 0x00d2b6a4) */
typedef struct sc_ui_graphics_game_impostor_slice_t {
    uint32_t                       vtable;         /* +0x00 = 0x00d2b6a4 */
    uint8_t                        _pad_04[0x08u];
    uint32_t                       valid_ptr;      /* +0x0c */
    uint8_t                        _pad_10[0x14u];
    sc_ui_unit_impostor_renderer_t uir;            /* +0x24..+0x16f3 */
    uint8_t                        _pad_16f4[0xc17u];
    uint8_t                        render_flag;    /* +0x230b */
} sc_ui_graphics_game_impostor_slice_t;
_Static_assert(offsetof(sc_ui_graphics_game_impostor_slice_t, valid_ptr)   == 0x000cu, "valid_ptr off");
_Static_assert(offsetof(sc_ui_graphics_game_impostor_slice_t, uir)         == 0x0024u, "uir off");
_Static_assert(offsetof(sc_ui_graphics_game_impostor_slice_t, render_flag) == 0x230bu, "render_flag off");

/* Sparse slice of SC::cGraphicsGameImpostorManager (vtbl 0x00d253d4, [cGameMode+0x234]) */
typedef struct sc_ui_impostor_mgr_slice_t {
    uint32_t            vtable;        /* +0x00 = 0x00d253d4 */
    uint8_t             _pad_04[0x24u];
    sc_ui_vec32_alloc_t impostors;     /* +0x28: vector<cGraphicsGameImpostor*> */
    uint8_t             _pad_38[0x7edu];
    uint8_t             disabled;      /* +0x825 */
} sc_ui_impostor_mgr_slice_t;
_Static_assert(offsetof(sc_ui_impostor_mgr_slice_t, impostors) == 0x028u, "impostors off");
_Static_assert(offsetof(sc_ui_impostor_mgr_slice_t, disabled)  == 0x825u, "disabled off");

#endif /* SC2013_RW_GUEST_LAYOUTS_UNITS_IMPOSTORS_H */
