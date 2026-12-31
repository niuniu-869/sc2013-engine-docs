#ifndef SC2013_RW_GUEST_LAYOUTS_PARTICLES_DECALS_H
#define SC2013_RW_GUEST_LAYOUTS_PARTICLES_DECALS_H

/*
 * Pure x86 guest memory layout definitions for SimCity 2013 particles,
 * Swarm visual effects rendering side, decals (SC::cDecalManager / scDecals,
 * regionDecals), and 3D AO volume decals (SC::cVolumeDecalManager).
 *
 * Target binary: SimCity (2013) Windows x86 EA App retail 10.3.6.0
 * (ImageBase 0x00400000, SizeOfImage 0x00C6E000, TimeDateStamp 0x69EBFE4D),
 * live-verified across 3 retail city saves.
 *
 * Conventions:
 *   - All guest pointers are 32-bit guest virtual addresses (`uint32_t`).
 *   - All identifiers use the `PD_` / `pd_` prefix to coexist cleanly with
 *     `scene_buckets.h` (`SC_` / `sc_`) and `layers_post.h` (`LP_` / `lp_`).
 *   - Unverified padding bytes are named `_pad_XXXX`.
 *   - Pure layout header: zero logic, zero host dependencies beyond <stddef.h>
 *     and <stdint.h>. Compiles under `-std=c11 -Wall -Wextra -Werror`.
 */

#include <stddef.h>
#include <stdint.h>

/* =========================================================================
 * 1. Guest Global Singletons & Static Tables (base 0x00400000)
 * ========================================================================= */
enum {
    PD_GVA_RENDERER                = 0x00e4ff5cu, /* cRenderer* (layer vec +0x10c) */
    PD_GVA_SCRIPT_RENDERER         = 0x00e4ff60u, /* cScriptRenderer* */
    PD_GVA_SWARM_MGR               = 0x00e4ff84u, /* EA::Swarm::cEffectsManager* */
    PD_GVA_EFFECTS_RENDERER        = 0x00e4ff90u, /* cEffectsRenderer* (primary) */
    PD_GVA_APP_CONFIG              = 0x00e4ffc4u, /* cAppConfig* (frustum expand props) */

    PD_GVA_SCOPE_STACK_BUF         = 0x00e53020u, /* pd_scope_entry_t[N] (8B each) */
    PD_GVA_SCOPE_STACK_TOP         = 0x00e54b20u, /* int32_t active scope depth */
    PD_GVA_SHADER_DIRTY_BITS       = 0x00e71448u, /* uint32_t[] dirty bitset */
    PD_GVA_SHADER_SLOT_VALUES      = 0x00e71548u, /* uint32_t[] global slot values */
    PD_GVA_SHADER_SLOT_219         = 0x00e71dacu, /* slot 0x219 value pointer */
    PD_GVA_SHADER_SLOT_226         = 0x00e71de0u, /* slot 0x226 emitter center ptr */
    PD_GVA_SHADER_FLAGS_3DDC       = 0x00e73ddcu, /* uint32_t dirty flag bits (|= 8) */
    PD_GVA_PROXY_D3D9_DEVICE       = 0x00e738a8u, /* IDirect3DDevice9* (RCQ encoder) */
    PD_GVA_RENDER_FRAME_COUNTER    = 0x00e73ef4u, /* uint32_t g_RenderFrameCounter */
    PD_GVA_DYN_VERTEX_BATCHER      = 0x00e75c38u, /* pd_dyn_vertex_batcher_t* */
    PD_GVA_CUSTOM_FMT_BASE_ZERO    = 0x00e77028u, /* indexed as fmt_id*12 (fmt 0x10..0x1f) */
    PD_GVA_CUSTOM_FMT_TABLE        = 0x00e770e8u, /* pd_custom_fmt_entry_t[16] */
    PD_GVA_CUSTOM_FMT_10_DESC      = 0x00e770f0u, /* V3FT2FC4B_L4B_W4B (32B) desc* */
    PD_GVA_CUSTOM_FMT_11_DESC      = 0x00e770fcu, /* V3F_T3F_T3FT2FC4B_L4B_W4B (56B) desc* */
    PD_GVA_EMITTER_CENTER_BUF      = 0x00e77484u, /* float[4] written to slot 0x226 */
    PD_GVA_SHARED_QUAD_IB          = 0x00e7b2d0u, /* pd_ib_wrap_t* (2046 quads = 12276 u16) */

    PD_GVA_GRAPHICS_GAME           = 0x00fe13f0u, /* SC::cGraphicsGame* */
    PD_GVA_VOL_DECAL_MGR           = 0x00fe141cu, /* SC::cVolumeDecalManager* */

    PD_GVA_PARTICLE_GLOBAL_RNG     = 0x01037954u, /* Swarm global RNG state */
    PD_GVA_PARTICLE_EXPANDER_TBL   = 0x01037a58u, /* fn ptrs indexed by cb+0x244 */
    PD_GVA_PARTICLE_SLAB_POOL      = 0x01037c14u, /* Swarm 0x48B particle node slab pool */
    PD_GVA_RIBBON_EXPANDER_TBL_0   = 0x01039e40u, /* flag bit12 == 0, idx cb+0x130 */
    PD_GVA_RIBBON_EXPANDER_TBL_1   = 0x01039ec8u, /* flag bit12 == 1, idx cb+0x130 */

    PD_GVA_SORT_CONST_TWO          = 0x00cf850cu  /* float 2.0f used in 0x004c24cc */
};

/* =========================================================================
 * 2. Guest Vtables (Swarm Effects, Renderer, Decals)
 * ========================================================================= */
enum {
    PD_VTBL_EFF_REND_MAIN          = 0x00d047d8u, /* cEffectsRenderer (+0x00) */
    PD_VTBL_EFF_REND_STREAMER      = 0x00d047ccu, /* cEffectsRenderer (+0x04) */
    PD_VTBL_EFF_REND_IREND         = 0x00d047a0u, /* cEffectsRenderer (+0x18) */

    /* Direct render callbacks registered in pd_effect_desc_t::cb_va (+0x3c) */
    PD_VTBL_PARTICLES_CB           = 0x00d662fcu, /* EA::Swarm::cParticlesEffect (+0x00, LA-01!) */
    PD_VTBL_ANIM_PARTICLES_CB      = 0x00d21430u, /* SC::cAnimatingParticleEffect (+0x00, LA-01) */
    PD_VTBL_RIBBON_CB              = 0x00d678d8u, /* EA::Swarm::cRibbonEffect (+0x00, LA-01) */

    /* All 9 Swarm component update subobject vtables */
    PD_VTBL_COMP_PARTICLES         = 0x00d662b8u, /* EA::Swarm::cParticlesEffect (+0x08) */
    PD_VTBL_COMP_VISUAL_EFFECT     = 0x00d68098u, /* EA::Swarm::cVisualEffect (+0x04) */
    PD_VTBL_COMP_META_PARTICLES    = 0x00d67d08u, /* EA::Swarm::cMetaParticlesEffect */
    PD_VTBL_COMP_LIGHT             = 0x00d2134cu, /* SC::cLightEffect */
    PD_VTBL_COMP_SOUND             = 0x00d0adc8u, /* SC::cSoundEffect */
    PD_VTBL_COMP_COMPOSITE_PROXY   = 0x00d05f38u, /* SC::cCompositeProxyEffect */
    PD_VTBL_COMP_MODEL             = 0x00d66708u, /* EA::Swarm::cModelEffect */
    PD_VTBL_COMP_RIBBON_OR_FAST    = 0x00d67898u, /* EA::Swarm::cRibbonEffect (+0x04) */
    PD_VTBL_COMP_DIST_OR_SEQ       = 0x00d67bb8u, /* EA::Swarm::cDistributeOrSequenceEffect */

    PD_VTBL_VOL_DECAL_IREND        = 0x00d26458u  /* SC::cVolumeDecalManager (+0x18) */
};

/* =========================================================================
 * 3. Guest Function VAs (EA App retail 10.3.6.0, ImageBase 0x00400000)
 * ========================================================================= */
enum {
    /* Shader scope / param slots */
    PD_FN_SCOPE_IS_DIRTY           = 0x004233d0u, /* returns 1 iff top scope pushed slot != 0 */
    PD_FN_SET_PARAM_SLOT           = 0x00425160u, /* pushes iff new_val != old_val */
    PD_FN_APPLY_PARAM_OVERRIDES    = 0x004251d0u, /* pushes unconditionally when non-empty */

    /* Dynamic vertex batcher ([0x00e75c38]) */
    PD_FN_DYN_SET_FMT              = 0x004adfd0u, /* selects slot / aligns slot-0 cursor */
    PD_FN_DYN_UNLOCK               = 0x004ae060u, /* unlocks active dynamic VB (no flush) */
    PD_FN_DYN_FLUSH                = 0x004ae190u, /* emits DIP/DP for [base, cur) */
    PD_FN_DYN_UNLOCK_GLOBAL        = 0x004ae860u,
    PD_FN_DYN_FLUSH_AND_BEGIN      = 0x004ae870u,
    PD_FN_DYN_ALLOC_VERTS          = 0x004aeac0u, /* ring-wrap check + Lock(DISCARD/NOOVERWRITE) */
    PD_FN_DYN_ALLOC_WRAP           = 0x004aeed0u,
    PD_FN_DYN_COMMIT_DRAW          = 0x00437190u, /* draws quad batch with shared quad IB */

    /* Frustum helpers */
    PD_FN_FRUSTUM_EXPAND           = 0x004ac140u, /* optional AppConfig expansion */
    PD_FN_FRUSTUM_AABB_FAST        = 0x004ac1b0u, /* bit 0x40 = outside */
    PD_FN_FRUSTUM_TEST_AABB        = 0x004ac530u,
    PD_FN_FRUSTUM_FROM_VIEWPROJ    = 0x004ac710u, /* D3D9 near plane: P[4] = -T2 */

    /* cEffectsRenderer */
    PD_FN_FMT_ID_LOOKUP            = 0x004b8e30u, /* (fmt_id, &prim_kind, &slot_or_desc) */
    PD_FN_STREAMER_ALLOC           = 0x004b9160u, /* vf[0] of cEffectsRenderer+0x04 */
    PD_FN_STREAMER_ALLOC_IDX       = 0x004b9250u, /* vf[1] */
    PD_FN_STREAMER_END             = 0x004b9290u, /* vf[2]: unlocks & increments +0x32c/+0x330 */
    PD_FN_INSERTION_SORT           = 0x004b93a0u, /* descending u32 key */
    PD_FN_UNGUARDED_INSERT_SORT    = 0x004b93f0u,
    PD_FN_PUSH_HEAP                = 0x004b9440u,
    PD_FN_ADJUST_HEAP              = 0x004bb960u,
    PD_FN_RENDER_PARTICLE_BUCKET   = 0x004bce60u, /* cull + scope + batch + emit */
    PD_FN_EXPAND_PARTICLES_FMT10   = 0x004bd540u, /* 32B V3FT2FC4B_L4B_W4B */
    PD_FN_EXPAND_PARTICLES_FMT11   = 0x004bd850u, /* 56B V3F_T3F_T3FT2FC4B_L4B_W4B */
    PD_FN_MAKE_HEAP                = 0x004be170u,
    PD_FN_SORT_HEAP                = 0x004be1d0u,
    PD_FN_RENDER_ALL_BUCKETS       = 0x004be440u, /* loops bucket 0..3 */
    PD_FN_HOARE_PARTITION          = 0x004be560u, /* descending u32 key */
    PD_FN_PARTIAL_SORT             = 0x004be5c0u, /* heapsort fallback */
    PD_FN_INTROSORT_LOOP           = 0x004beb50u, /* threshold 0x1c = 28 (0xe0 B) */
    PD_FN_EASTL_QUICK_SORT         = 0x004bf080u, /* max_depth = 2*bitlen(n) - 2 */
    PD_FN_SORT_AND_COMPACT         = 0x004c23f0u, /* flag 0x800: sort key + lazy compact */
    PD_FN_EFF_DISPATCH             = 0x004c2aa0u, /* master cEffectsRenderer dispatcher */
    PD_FN_EFF_IREND_DRAW           = 0x004c2fb0u, /* vf[3] of +0x18 */

    /* Swarm particle & ribbon renderers */
    PD_FN_PARTICLES_RENDER_CB      = 0x00a4b1e0u, /* vf[0] of 0x00d662fc & 0x00d21430 */
    PD_FN_BUILD_PARTICLE_QUADS     = 0x00a4d1e0u, /* SwarmVfx::BuildParticleQuads (4-vertex quad expansion) */
    PD_FN_EXPAND_PARTICLES_FMT00   = 0x00a4e9b0u, /* 24B V3FC4BT2F */
    PD_FN_EXPAND_PARTICLES_FMT02   = 0x00a4ec70u,
    PD_FN_EXPAND_PARTICLES_FMT03   = 0x00a4eeb0u,
    PD_FN_RIBBON_RENDER_CB         = 0x00a6bee0u, /* vf[0] of 0x00d678d8 */
    PD_FN_RIBBON_EMIT_QUAD_2X      = 0x00a6c000u, /* flag bit12=0, (n_pts-1)*2 quads */
    PD_FN_RIBBON_EMIT_QUAD_1X      = 0x00a6faa0u, /* flag bit12=1, fmt 0, (n_pts-1) quads */
    PD_FN_RIBBON_EMIT_STRIP        = 0x00a70a20u, /* flag bit12=1, fmt 8, n_pts*2 strip verts */

    /* Decals & AO volumes */
    PD_FN_SCDECALS_CALLBACK        = 0x0067df70u, /* SCMain "scDecals" entry */
    PD_FN_DECAL_MGR_RENDER         = 0x007f1440u, /* SC::cDecalManager::Render */
    PD_FN_REGION_DECALS_CALLBACK   = 0x006baf10u, /* SCMain "regionDecals" (region view only) */
    PD_FN_REGION_DECALS_RENDER     = 0x008435d0u,
    PD_FN_RBTREE_INCREMENT         = 0x008f0c90u, /* EASTL rb_tree node increment */
    PD_FN_VOL_DECAL_DRAW_DYN       = 0x006fd2f0u, /* dynamic 3D AO box batches */
    PD_FN_VOL_DECAL_DRAW_STATIC    = 0x006ff390u, /* static 3D AO box batches */
    PD_FN_VOL_DECAL_IREND_DRAW     = 0x006ffdd0u, /* vf[3] of cVolumeDecalManager+0x18 */
    PD_FN_VOL_DECAL_HASH_FIND      = 0x00a8f790u  /* res -> static instance count */
};

/* =========================================================================
 * 4. Relevant SCMain Layer IDs & AppConfig Property Keys
 * ========================================================================= */
enum {
    PD_LAYER_GBUFFER               = 0x89a42b88u, /* CanP12 */
    PD_LAYER_DEFERRED_LIGHTS_DECAL = 0xda6c50fdu, /* CanP13: local lights + scDecals(1,0,2) */
    PD_LAYER_AO_VOLUMES_WRAP       = 0xaf01e83fu, /* CanP22 wrapper */
    PD_LAYER_AO_VOLUMES_CALL       = 0x0c32a51cu, /* CanP22 CALL_LAYER (flags=0x2) */
    PD_LAYER_HDR_MAIN_SCENE        = 0xb711ae7bu, /* CanP23: scDecals(1,0) */
    PD_LAYER_FULLRES_EFFECTS_WRAP  = 0xd99d4b0cu, /* CanP30 sub-layer (0x6 + 0x4e469577) */
    PD_LAYER_EFFECTS_SORT_OR_BKT_A = 0x00000006u, /* CanP30 registered effects layer A */
    PD_LAYER_EFFECTS_BKT_B         = 0x4e469577u, /* CanP30 registered effects layer B */
    PD_LAYER_LOWRES_EFFECTS_WRAP   = 0x61cb1649u, /* CanP31 wrapper */
    PD_LAYER_LOWRES_EFFECTS_CALL   = 0x7f36eb68u, /* CanP31 CALL_LAYER (flags=0x80000) */
    PD_LAYER_COMPOSITE_LOWRES      = 0x2333b108u, /* CanP32 bilateral upsample */

    PD_APPCFG_FRUSTUM_EXPAND_A     = 0x013d7382u,
    PD_APPCFG_FRUSTUM_EXPAND_B     = 0x063b0756u,

    /* cEffectsRenderer::Dispatch (0x004c2aa0) flag bits */
    PD_EFF_FLAG_MODEL_SETS         = 0x00000002u, /* 0x004c21d0 (instanced model sets) */
    PD_EFF_FLAG_SINGLE_MODELS      = 0x00000004u, /* 0x004c0900 (single prop models) */
    PD_EFF_FLAG_AUX_LIST           = 0x00000080u, /* 0x004baa20 (eff+0x1fc, stride 0xd0) */
    PD_EFF_FLAG_DEBUG_BOUNDS       = 0x00000100u, /* 0x004bca10 */
    PD_EFF_FLAG_SORT_AND_COMPACT   = 0x00000800u, /* 0x004c23f0 */
    PD_EFF_FLAG_BUCKET_0           = 0x00001000u,
    PD_EFF_FLAG_BUCKET_1           = 0x00002000u,
    PD_EFF_FLAG_BUCKET_2           = 0x00004000u,
    PD_EFF_FLAG_BUCKET_3           = 0x00008000u,
    PD_EFF_FLAG_BUCKET_MASK        = 0x0000f000u,
    PD_EFF_FLAG_REQ_BIT3           = 0x00020000u, /* requires desc.flags_4a & 0x08 */
    PD_EFF_FLAG_REQ_BIT6           = 0x00040000u, /* requires desc.flags_4a & 0x40 */

    /* pd_effect_desc_t::flags_4a (+0x4a) bit definitions */
    PD_DESC_FLAG_LIGHT_MODE_MASK   = 0x03u, /* != 3 writes shader slot 0x226 = 0x00e77484 */
    PD_DESC_FLAG_STATIC_MESH       = 0x04u, /* (flags_4a >> 2) & 1: static mesh emitter */
    PD_DESC_FLAG_FILTER_BIT3       = 0x08u, /* matched by dispatch flag 0x20000 */
    PD_DESC_FLAG_NO_FRUSTUM_CULL   = 0x10u, /* skips 0x004ac530 frustum test when set */
    PD_DESC_FLAG_FILTER_BIT6       = 0x40u, /* matched by dispatch flag 0x40000 */

    /* Dynamic vertex batcher primitive kinds */
    PD_PRIM_TRILIST                = 2u,    /* 1x vertices requested */
    PD_PRIM_QUADLIST               = 3u,    /* 4x vertices, 6 indices/quad via shared quad IB */
    PD_PRIM_TRISTRIP               = 4u,    /* 2x vertices, +2 degenerate bridge if prev != 0 */

    /* Shared quad IB ([0x00e7b2d0]) geometry */
    PD_SHARED_QUAD_IB_QUADS        = 2046u,
    PD_SHARED_QUAD_IB_INDICES      = 12276u, /* 24,552 bytes (FMT_INDEX16) */
    PD_PARTICLE_CHUNK_MAX          = 256u,   /* max particles per streamer->vf[0] call */
    PD_INTROSORT_THRESHOLD         = 28u     /* 0x1c entries = 0xe0 bytes */
};

/* =========================================================================
 * 5. Common Auxiliary Guest Containers
 * ========================================================================= */
typedef struct pd_vec3_t {
    float x, y, z;
} pd_vec3_t;
_Static_assert(sizeof(pd_vec3_t) == 12u, "pd_vec3_t");

typedef struct pd_eastl_vec_t {
    uint32_t mp_begin;
    uint32_t mp_end;
    uint32_t mp_capacity;
    uint32_t mp_allocator;
} pd_eastl_vec_t;
_Static_assert(sizeof(pd_eastl_vec_t) == 16u, "pd_eastl_vec_t");

typedef struct pd_scope_entry_t {
    uint16_t slot;       /* +0x00 (0 = scope sentinel) */
    uint16_t _pad_02;    /* +0x02 */
    uint32_t prev_value; /* +0x04 restored on scope pop */
} pd_scope_entry_t;
_Static_assert(sizeof(pd_scope_entry_t) == 8u, "pd_scope_entry_t");

typedef struct pd_layer_reg_entry_t {
    uint32_t layer_id;     /* +0x00 */
    uint32_t irend_va;     /* +0x04 IRenderable* */
    uint32_t arg;          /* +0x08 user arg */
    uint32_t flags;        /* +0x0c default dispatch flags */
    uint8_t  enabled;      /* +0x10 */
    uint8_t  _pad_11[7];   /* +0x11 */
} pd_layer_reg_entry_t;
_Static_assert(sizeof(pd_layer_reg_entry_t) == 0x18u, "pd_layer_reg_entry_t");

typedef struct pd_custom_fmt_entry_t {
    uint32_t active;       /* +0x00 non-zero => override active */
    uint32_t prim_kind;    /* +0x04 PD_PRIM_* (3 = QUADLIST) */
    uint32_t fmt_desc_va;  /* +0x08 -> pd_vtx_fmt_desc_t */
} pd_custom_fmt_entry_t;
_Static_assert(sizeof(pd_custom_fmt_entry_t) == 0x0cu, "pd_custom_fmt_entry_t");

typedef struct pd_vtx_fmt_desc_t {
    uint8_t  _pad_00[0x0f];
    uint8_t  stride;       /* +0x0f vertex stride in bytes */
    uint8_t  _pad_10[0x10];
} pd_vtx_fmt_desc_t;
_Static_assert(offsetof(pd_vtx_fmt_desc_t, stride) == 0x0fu, "pd_vtx_fmt_desc_t.stride");
_Static_assert(sizeof(pd_vtx_fmt_desc_t) == 0x20u, "pd_vtx_fmt_desc_t");

typedef struct pd_frustum_plane_t {
    float    nx, ny, nz, d; /* +0x00..+0x0f plane equation n.x + d >= 0 */
    uint8_t  _pad_10[0x18]; /* +0x10..+0x27 sign masks / abs normal */
} pd_frustum_plane_t;
_Static_assert(sizeof(pd_frustum_plane_t) == 0x28u, "pd_frustum_plane_t");

typedef struct pd_frustum_t {
    pd_frustum_plane_t planes[6]; /* 0x00..0xef */
} pd_frustum_t;
_Static_assert(sizeof(pd_frustum_t) == 0xf0u, "pd_frustum_t");

/* =========================================================================
 * 6. Swarm Effect Render Descriptor & cEffectsRenderer (0x344 B)
 * ========================================================================= */
typedef struct pd_sort_item_t {
    uint32_t sort_key;     /* +0x00 descending unsigned: top4=prio, low28=flipped f32 */
    uint32_t desc_va;      /* +0x04 -> pd_effect_desc_t */
} pd_sort_item_t;
_Static_assert(sizeof(pd_sort_item_t) == 8u, "pd_sort_item_t");

typedef struct pd_effect_desc_t {
    pd_vec3_t aabb_min;       /* +0x00 */
    pd_vec3_t aabb_max;       /* +0x0c */
    uint8_t   active;         /* +0x18 0 => lazily compacted out by 0x004c23f0 */
    uint8_t   _pad_19[0x13];  /* +0x19 */
    uint32_t  mat_va;         /* +0x2c cMaterial* (batch key) */
    uint32_t  mat_params_va;  /* +0x30 override list (batch key) */
    uint32_t  sd219_ptr;      /* +0x34 if != 0, sets shader slot 0x219 = *sd219_ptr */
    uint32_t  sd_ovr_va;      /* +0x38 if != 0, applies override list (0x004251d0) */
    uint32_t  cb_va;          /* +0x3c render callback object (cParticlesEffect/cRibbonEffect) */
    uint32_t  _pad_40[2];     /* +0x40 */
    uint8_t   fmt_id;         /* +0x48 vertex format id (0x00=24B, 0x08=strip, 0x10=32B, 0x11=56B) */
    uint8_t   _pad_49;        /* +0x49 */
    uint8_t   flags_4a;       /* +0x4a PD_DESC_FLAG_* */
    uint8_t   bucket;         /* +0x4b sort bucket index 0..3 */
    int16_t   sort_priority;  /* +0x4c top4 = ((sort_priority - 8) & 0xf) << 28 */
    uint16_t  _pad_4e;        /* +0x4e */
    float     sort_bias;      /* +0x50 val = ((d2 * 2.0f) + bias) * bias + d2 */
    uint8_t   _pad_54[0x0c];  /* +0x54 */
    uint32_t  tex0_va;        /* +0x60 texture 0 handle (batch key) */
    uint32_t  tex1_va;        /* +0x64 texture 1 handle (batch key) */
    uint32_t  static_mesh_va; /* +0x68 static mesh when flags_4a & 0x04 */
    uint32_t  _pad_6c;        /* +0x6c */
} pd_effect_desc_t;
_Static_assert(offsetof(pd_effect_desc_t, active) == 0x18u, "pd_effect_desc_t.active");
_Static_assert(offsetof(pd_effect_desc_t, mat_va) == 0x2cu, "pd_effect_desc_t.mat_va");
_Static_assert(offsetof(pd_effect_desc_t, cb_va) == 0x3cu, "pd_effect_desc_t.cb_va");
_Static_assert(offsetof(pd_effect_desc_t, fmt_id) == 0x48u, "pd_effect_desc_t.fmt_id");
_Static_assert(offsetof(pd_effect_desc_t, flags_4a) == 0x4au, "pd_effect_desc_t.flags_4a");
_Static_assert(offsetof(pd_effect_desc_t, bucket) == 0x4bu, "pd_effect_desc_t.bucket");
_Static_assert(offsetof(pd_effect_desc_t, sort_priority) == 0x4cu, "pd_effect_desc_t.sort_priority");
_Static_assert(offsetof(pd_effect_desc_t, sort_bias) == 0x50u, "pd_effect_desc_t.sort_bias");
_Static_assert(offsetof(pd_effect_desc_t, tex0_va) == 0x60u, "pd_effect_desc_t.tex0_va");
_Static_assert(sizeof(pd_effect_desc_t) == 0x70u, "pd_effect_desc_t");

typedef struct pd_effects_renderer_t {
    uint32_t       vtbl_main;        /* +0x000 0x00d047d8 */
    uint32_t       vtbl_streamer;    /* +0x004 0x00d047cc */
    uint8_t        _pad_008[0x10];   /* +0x008 */
    uint32_t       vtbl_irend;       /* +0x018 0x00d047a0 (vf[3]=0x004c2fb0) */
    uint8_t        _pad_01c[0x24];   /* +0x01c */
    pd_eastl_vec_t desc_pool;        /* +0x040 vector<pd_effect_desc_t> (stride 0x70) */
    pd_eastl_vec_t active_slots;     /* +0x050 vector<uint16_t> (compacted in 0x004c23f0) */
    uint8_t        _pad_060[0x90];   /* +0x060 */
    pd_eastl_vec_t buckets[4];       /* +0x0f0..+0x12f vector<pd_sort_item_t> (stride 8) */
    uint8_t        _pad_130[0x10];   /* +0x130 */
    uint32_t       cur_alloc_verts;  /* +0x140 (streamer+0x13c) */
    uint32_t       cur_fmt_id;       /* +0x144 (streamer+0x140) */
    uint8_t        _pad_148[0xb4];   /* +0x148 */
    pd_eastl_vec_t aux_list;         /* +0x1fc flag 0x80 list (stride 0xd0) */
    uint8_t        _pad_20c[0x1c];   /* +0x20c */
    pd_frustum_t   frustum;          /* +0x228..+0x317 built by 0x004ac710 */
    uint8_t        _pad_318[0x10];   /* +0x318 */
    uint32_t       cur_material_ctx; /* +0x328 (streamer+0x324) */
    uint32_t       stat_fmt0_draws;  /* +0x32c (streamer+0x328) */
    uint32_t       stat_fmt0_sets;   /* +0x330 (streamer+0x32c) */
    uint32_t       stat_other_sets;  /* +0x334 (streamer+0x330) */
    uint8_t        _pad_338[0x0c];   /* +0x338 */
} pd_effects_renderer_t;
_Static_assert(offsetof(pd_effects_renderer_t, desc_pool) == 0x40u, "desc_pool");
_Static_assert(offsetof(pd_effects_renderer_t, active_slots) == 0x50u, "active_slots");
_Static_assert(offsetof(pd_effects_renderer_t, buckets) == 0xf0u, "buckets");
_Static_assert(offsetof(pd_effects_renderer_t, frustum) == 0x228u, "frustum");
_Static_assert(sizeof(pd_effects_renderer_t) == 0x344u, "pd_effects_renderer_t");

/* =========================================================================
 * 7. Dynamic Vertex Batcher ([0x00e75c38])
 * ========================================================================= */
typedef struct pd_vb_obj_t {
    uint32_t fmt_desc_va;  /* +0x00 */
    uint32_t d3d9_vb_va;   /* +0x04 guest IDirect3DVertexBuffer9* proxy */
    uint32_t base_vertex;  /* +0x08 */
    uint32_t num_vertices; /* +0x0c */
    uint32_t _pad_10;      /* +0x10 */
    uint8_t  stride;       /* +0x14 */
    uint8_t  _pad_15[0x0b];
} pd_vb_obj_t;
_Static_assert(sizeof(pd_vb_obj_t) == 0x20u, "pd_vb_obj_t");

typedef struct pd_ib_obj_t {
    uint32_t d3d9_ib_va;   /* +0x00 guest IDirect3DIndexBuffer9* proxy */
    uint32_t base_index;   /* +0x04 */
    uint32_t num_indices;  /* +0x08 */
    uint32_t _pad_0c[2];   /* +0x0c */
    uint32_t prim_type;    /* +0x14 D3DPRIMITIVETYPE */
    uint32_t _pad_18[2];   /* +0x18 */
} pd_ib_obj_t;
_Static_assert(sizeof(pd_ib_obj_t) == 0x20u, "pd_ib_obj_t");

typedef struct pd_dyn_vertex_batcher_t {
    uint32_t vb_va[10];        /* +0x000..+0x027 pd_vb_obj_t* per slot */
    uint32_t ib_va;            /* +0x028 */
    uint32_t fmt_desc_va[10];  /* +0x02c..+0x053 pd_vtx_fmt_desc_t* per slot */
    uint32_t lock_ptr;         /* +0x054 */
    uint8_t  _pad_058[0x14];   /* +0x058 */
    uint32_t slot0_init_stride;/* +0x06c byte multiplier for slot-0 capacity */
    uint32_t write_cur[10];    /* +0x070..+0x097 vertex write cursor */
    uint32_t base_cur[10];     /* +0x098..+0x0bf vertex flush base cursor */
    uint32_t vtx_cap[10];      /* +0x0c0..+0x0e7 vertex capacity per slot */
    uint32_t strip_prev[10];   /* +0x0e8..+0x10f non-zero => add +2 bridge verts */
    uint8_t  _pad_110[0x78];   /* +0x110 */
    uint8_t  vb_locked;        /* +0x188 */
    uint8_t  _pad_189[3];      /* +0x189 */
    uint32_t ib_write_cur;     /* +0x18c */
    uint32_t ib_base_cur;      /* +0x190 */
    uint8_t  ib_locked;        /* +0x194 */
    uint8_t  _pad_195[0x0b];   /* +0x195 */
    uint32_t active_slot;      /* +0x1a0 0..9 (0x0a = none) */
    uint32_t prim_kind;        /* +0x1a4 PD_PRIM_* (6 = none) */
    uint8_t  _pad_1a8[0x08];   /* +0x1a8 */
    uint32_t multi_pass_cnt;   /* +0x1b0 */
    uint32_t multi_pass_mat;   /* +0x1b4 */
    uint32_t multi_pass_ovr;   /* +0x1b8 */
    uint8_t  auto_flush;       /* +0x1bc */
    uint8_t  _pad_1bd[3];      /* +0x1bd */
    uint32_t ext_ib_va;        /* +0x1c0 */
    uint32_t ext_ib_base;      /* +0x1c4 */
    uint32_t ext_ib_cnt;       /* +0x1c8 */
} pd_dyn_vertex_batcher_t;
_Static_assert(offsetof(pd_dyn_vertex_batcher_t, fmt_desc_va) == 0x2cu, "fmt_desc_va");
_Static_assert(offsetof(pd_dyn_vertex_batcher_t, slot0_init_stride) == 0x6cu, "slot0_init_stride");
_Static_assert(offsetof(pd_dyn_vertex_batcher_t, write_cur) == 0x70u, "write_cur");
_Static_assert(offsetof(pd_dyn_vertex_batcher_t, base_cur) == 0x98u, "base_cur");
_Static_assert(offsetof(pd_dyn_vertex_batcher_t, vtx_cap) == 0xc0u, "vtx_cap");
_Static_assert(offsetof(pd_dyn_vertex_batcher_t, strip_prev) == 0xe8u, "strip_prev");
_Static_assert(offsetof(pd_dyn_vertex_batcher_t, active_slot) == 0x1a0u, "active_slot");
_Static_assert(offsetof(pd_dyn_vertex_batcher_t, auto_flush) == 0x1bcu, "auto_flush");
_Static_assert(sizeof(pd_dyn_vertex_batcher_t) == 0x1ccu, "pd_dyn_vertex_batcher_t");

/* =========================================================================
 * 8. Particle & Ribbon Callback Objects (Render Side + LA-01 Counters)
 * ========================================================================= */
/* Both EA::Swarm::cParticlesEffect (0x00d662fc) and SC::cAnimatingParticleEffect (0x00d21430) */
typedef struct pd_particles_effect_cb_t {
    uint32_t vtbl_cb;            /* +0x000 0x00d662fc or 0x00d21430 (vf[0]=0x00a4b1e0) */
    uint32_t _pad_004;           /* +0x004 */
    uint32_t vtbl_comp;          /* +0x008 0x00d662b8 or 0x00d213e4 */
    uint8_t  _pad_00c[0x0c];     /* +0x00c */
    uint32_t head_node_va;       /* +0x018 0x48B particle doubly-linked list head */
    uint32_t _pad_01c;           /* +0x01c */
    int32_t  particle_count;     /* +0x020 live particle count (4 verts each) */
    uint32_t def_va;             /* +0x024 particle definition pointer */
    uint8_t  _pad_028[0x124];    /* +0x028 */
    uint16_t m_rendered_count;   /* +0x14c LA-01: incremented by 0x00a4b1e0 (comp+0x144) */
    uint16_t m_prev_rendered;    /* +0x14e LA-01: snapshot read in 0x00a52cde (comp+0x146) */
    uint8_t  _pad_150[0xf4];     /* +0x150 */
    uint8_t  expander_idx;       /* +0x244 index into 0x01037a58 (0,2,3,0x10,0x11) */
    uint8_t  _pad_245[3];        /* +0x245 */
} pd_particles_effect_cb_t;
_Static_assert(offsetof(pd_particles_effect_cb_t, particle_count) == 0x20u, "particle_count");
_Static_assert(offsetof(pd_particles_effect_cb_t, m_rendered_count) == 0x14cu, "m_rendered_count");
_Static_assert(offsetof(pd_particles_effect_cb_t, expander_idx) == 0x244u, "expander_idx");
_Static_assert(sizeof(pd_particles_effect_cb_t) == 0x248u, "pd_particles_effect_cb_t");

/* EA::Swarm::cRibbonEffect (0x00d678d8, subobject +0x04 = 0x00d67898) */
typedef struct pd_ribbon_effect_cb_t {
    uint32_t vtbl_cb;            /* +0x000 0x00d678d8 (vf[0]=0x00a6bee0) */
    uint32_t vtbl_comp;          /* +0x004 0x00d67898 */
    uint8_t  _pad_008[0x0c];     /* +0x008 */
    uint32_t def_va;             /* +0x014 ([def+0x08] >> 12) & 1 chooses tbl 0 vs 1 */
    uint8_t  _pad_018[0x20];     /* +0x018 */
    int32_t  active_segments;    /* +0x038 emit skipped when < 1 */
    uint8_t  _pad_03c[0xb0];     /* +0x03c */
    uint16_t m_rendered_count;   /* +0x0ec LA-01: incremented by 0x00a6bee0 */
    uint16_t m_prev_rendered;    /* +0x0ee LA-01 */
    uint8_t  _pad_0f0[0x3c];     /* +0x0f0 */
    uint32_t render_params;      /* +0x12c passed as arg3 (&cb+0x12c) */
    uint8_t  expander_idx;       /* +0x130 index into 0x01039e40 / 0x01039ec8 */
    uint8_t  _pad_131[3];        /* +0x131 */
    uint32_t pts_begin;          /* +0x134 vector<pd_vec3_t> begin (stride 12) */
    uint32_t pts_end;            /* +0x138 vector<pd_vec3_t> end */
} pd_ribbon_effect_cb_t;
_Static_assert(offsetof(pd_ribbon_effect_cb_t, def_va) == 0x14u, "ribbon.def_va");
_Static_assert(offsetof(pd_ribbon_effect_cb_t, active_segments) == 0x38u, "ribbon.active_segments");
_Static_assert(offsetof(pd_ribbon_effect_cb_t, m_rendered_count) == 0xecu, "ribbon.m_rendered_count");
_Static_assert(offsetof(pd_ribbon_effect_cb_t, expander_idx) == 0x130u, "ribbon.expander_idx");
_Static_assert(offsetof(pd_ribbon_effect_cb_t, pts_begin) == 0x134u, "ribbon.pts_begin");
_Static_assert(sizeof(pd_ribbon_effect_cb_t) == 0x13cu, "pd_ribbon_effect_cb_t");

/* =========================================================================
 * 9. Particle GPU Vertex Layouts (Packed Wire Formats)
 * ========================================================================= */
/* fmt_id = 0x00, VD SHA-256 prefix 3ad5b8ef (24 bytes) */
typedef struct pd_vtx_v3fc4bt2f_t {
    float    px, py, pz;   /* +0x00 POSITION0 FLOAT3 */
    uint32_t color_bgra;   /* +0x0c COLOR0 D3DCOLOR */
    float    u, v;         /* +0x10 TEXCOORD0 FLOAT2 */
} pd_vtx_v3fc4bt2f_t;
_Static_assert(sizeof(pd_vtx_v3fc4bt2f_t) == 24u, "pd_vtx_v3fc4bt2f_t");

/* fmt_id = 0x10, VD SHA-256 prefix 3304fcbb (32 bytes, V3FT2FC4B_L4B_W4B) */
typedef struct pd_vtx_soft_32_t {
    float    px, py, pz;   /* +0x00 POSITION0 FLOAT3 */
    float    u, v;         /* +0x0c TEXCOORD0 FLOAT2 */
    uint32_t color_bgra;   /* +0x14 COLOR0 D3DCOLOR */
    uint32_t light_rgba;   /* +0x18 COLOR1 UBYTE4N (L4B) */
    uint32_t weight_rgba;  /* +0x1c BLENDWEIGHT0 UBYTE4N (W4B) */
} pd_vtx_soft_32_t;
_Static_assert(sizeof(pd_vtx_soft_32_t) == 32u, "pd_vtx_soft_32_t");

/* fmt_id = 0x11 (56 bytes, V3F_T3F_T3FT2FC4B_L4B_W4B) */
typedef struct pd_vtx_soft_56_t {
    float    px, py, pz;   /* +0x00 POSITION0 FLOAT3 */
    float    tx, ty, tz;   /* +0x0c tangent / normal FLOAT3 */
    float    bx, by, bz;   /* +0x18 binormal / aux FLOAT3 */
    float    u, v;         /* +0x24 TEXCOORD FLOAT2 */
    uint32_t color_bgra;   /* +0x2c COLOR0 */
    uint32_t light_rgba;   /* +0x30 L4B */
    uint32_t weight_rgba;  /* +0x34 W4B */
} pd_vtx_soft_56_t;
_Static_assert(sizeof(pd_vtx_soft_56_t) == 56u, "pd_vtx_soft_56_t");

/* =========================================================================
 * 10. SC::cDecalManager ("scDecals", 0x0067df70 -> 0x007f1440)
 * ========================================================================= */
typedef struct pd_decal_rbtree_node_t {
    uint32_t right_va;     /* +0x00 */
    uint32_t left_va;      /* +0x04 */
    uint32_t parent_va;    /* +0x08 */
    uint32_t color;        /* +0x0c */
    uint32_t end_index;    /* +0x10 exclusive index end (or max) */
    uint32_t start_index;  /* +0x14 inclusive start index */
} pd_decal_rbtree_node_t;
_Static_assert(sizeof(pd_decal_rbtree_node_t) == 0x18u, "pd_decal_rbtree_node_t");

/* Inner vector element at [grp + 0x44 .. +0x48), stride 0xd4c (3,404 B) */
typedef struct pd_decal_item_t {
    uint32_t mat_va;         /* +0x000 cMaterial* */
    uint32_t _pad_004;       /* +0x004 */
    uint32_t decal_pass_arg; /* +0x008 matched against SCMain scDecals arg (0, 1, 2) */
    uint32_t vb_wrap_va;     /* +0x00c [+0x34] -> pd_vb_obj_t */
    uint32_t ib_wrap_va;     /* +0x010 [+0x34] -> pd_ib_obj_t */
    uint32_t rb_pad_14;      /* +0x014 eastl::rb_tree base */
    uint32_t rb_root_va;     /* +0x018 sentinel anchor (addr = item + 0x18) */
    uint32_t rb_leftmost_va; /* +0x01c leftmost active node */
    uint32_t rb_rightmost_va;/* +0x020 rightmost node */
    uint32_t rb_count;       /* +0x024 */
    uint8_t  _pad_028[0x24]; /* +0x028 */
    float    skin_bones[768];/* +0x04c..+0xc4b SkinBones[192] (192 * float4 = 0xc00 B) */
    uint8_t  slot_206[0x100];/* +0xc4c..+0xd4b customParams[16] (shader slot 0x206) */
} pd_decal_item_t;
_Static_assert(offsetof(pd_decal_item_t, decal_pass_arg) == 0x08u, "decal_pass_arg");
_Static_assert(offsetof(pd_decal_item_t, vb_wrap_va) == 0x0cu, "vb_wrap_va");
_Static_assert(offsetof(pd_decal_item_t, rb_root_va) == 0x18u, "rb_root_va");
_Static_assert(offsetof(pd_decal_item_t, rb_leftmost_va) == 0x1cu, "rb_leftmost_va");
_Static_assert(offsetof(pd_decal_item_t, skin_bones) == 0x4cu, "skin_bones");
_Static_assert(offsetof(pd_decal_item_t, slot_206) == 0xc4cu, "slot_206");
_Static_assert(sizeof(pd_decal_item_t) == 0xd4cu, "pd_decal_item_t");

/* Outer vector element at [dm + 0x4c4 .. +0x4c8), stride 0x64 (100 B) */
typedef struct pd_decal_group_t {
    uint8_t        _pad_00[0x20];
    uint32_t       tex_count;     /* +0x20 */
    uint8_t        _pad_24[0x10]; /* +0x24 */
    uint32_t       tex_va[4];     /* +0x34 texture handles */
    pd_eastl_vec_t items;         /* +0x44 vector<pd_decal_item_t> (stride 0xd4c) */
    uint8_t        _pad_54[0x10]; /* +0x54 */
} pd_decal_group_t;
_Static_assert(offsetof(pd_decal_group_t, tex_count) == 0x20u, "tex_count");
_Static_assert(offsetof(pd_decal_group_t, tex_va) == 0x34u, "tex_va");
_Static_assert(offsetof(pd_decal_group_t, items) == 0x44u, "items");
_Static_assert(sizeof(pd_decal_group_t) == 0x64u, "pd_decal_group_t");

/* Inner SC::cDecalManager object: dm = *(*([0x00fe13f0] + 0x1f8) + 4) */
typedef struct pd_decal_manager_t {
    uint8_t        _pad_000[0x4c4];
    pd_eastl_vec_t groups;        /* +0x4c4 vector<pd_decal_group_t> (stride 0x64) */
    uint8_t        _pad_4d4[0x118];
} pd_decal_manager_t;
_Static_assert(offsetof(pd_decal_manager_t, groups) == 0x4c4u, "dm.groups");
_Static_assert(sizeof(pd_decal_manager_t) == 0x5ecu, "pd_decal_manager_t");

/* Deferred decal static vertex formats */
/* VD 76abdf46: 144 bytes (P13 8876483e/1242fe16 & P30 c94e52e0/13e2ab44, 97866c1f/76c34c00) */
typedef struct pd_vtx_decal_144_t {
    float    pos[3];         /* +0x00 POSITION0 FLOAT3 */
    uint8_t  blend_idx[4];   /* +0x0c BLENDINDICES0 UBYTE4 (x = SkinBones index) */
    float    texcoord[8][4]; /* +0x10..+0x8f TEXCOORD0..7 FLOAT4 */
} pd_vtx_decal_144_t;
_Static_assert(sizeof(pd_vtx_decal_144_t) == 144u, "pd_vtx_decal_144_t");

/* VD ff891053: 96 bytes (P30 81e60307/2015af73) */
typedef struct pd_vtx_decal_96_t {
    float    pos[3];         /* +0x00 POSITION0 FLOAT3 */
    uint8_t  blend_idx[4];   /* +0x0c BLENDINDICES0 UBYTE4 */
    float    texcoord[5][4]; /* +0x10..+0x5f TEXCOORD0..4 FLOAT4 */
} pd_vtx_decal_96_t;
_Static_assert(sizeof(pd_vtx_decal_96_t) == 96u, "pd_vtx_decal_96_t");

/* =========================================================================
 * 11. SC::cVolumeDecalManager (3D AO Volume Projection, CanP22, [0x00fe141c])
 * ========================================================================= */
typedef struct pd_vol_ao_static_desc_t {
    uint8_t  _pad_00[0x34];
    uint32_t res_va;         /* +0x34 resource ptr; [+0xa8] -> 3D volume tex handle */
    uint8_t  _pad_38[0x14];
} pd_vol_ao_static_desc_t;
_Static_assert(sizeof(pd_vol_ao_static_desc_t) == 0x4cu, "pd_vol_ao_static_desc_t");

typedef struct pd_vol_ao_hash_node_t {
    uint32_t res_key;        /* +0x00 res_va */
    uint16_t _pad_04;        /* +0x04 */
    uint16_t inst_count;     /* +0x06 static instance count for this res_va */
    uint32_t next_va;        /* +0x08 next chained bucket node */
} pd_vol_ao_hash_node_t;
_Static_assert(sizeof(pd_vol_ao_hash_node_t) == 0x0cu, "pd_vol_ao_hash_node_t");

typedef struct pd_vol_ao_dyn_group_t {
    uint8_t  _pad_00[0x18];
    uint32_t tex0_va;        /* +0x18 3D volume texture handle (0 => skip) */
    uint8_t  _pad_1c[0x10];
} pd_vol_ao_dyn_group_t;
_Static_assert(sizeof(pd_vol_ao_dyn_group_t) == 0x2cu, "pd_vol_ao_dyn_group_t");

/* Instance stream 1 element (VD c90cccab, s1 stride 48 B: 3x4 affine world matrix) */
typedef struct pd_vol_ao_inst_48_t {
    float row0[4];           /* +0x00 TEXCOORD0 FLOAT4 */
    float row1[4];           /* +0x10 TEXCOORD1 FLOAT4 */
    float row2[4];           /* +0x20 TEXCOORD2 FLOAT4 */
} pd_vol_ao_inst_48_t;
_Static_assert(sizeof(pd_vol_ao_inst_48_t) == 48u, "pd_vol_ao_inst_48_t");

/* Partial layout of SC::cVolumeDecalManager covering verified render offsets */
typedef struct pd_vol_decal_manager_t {
    uint8_t        _pad_0000[0x18];
    uint32_t       vtbl_irend;       /* +0x0018 0x00d26458 (vf[3]=0x006ffdd0) */
    uint8_t        _pad_001c[0x18];
    pd_eastl_vec_t static_handles;   /* +0x0034 count = (end - begin) >> 2 */
    uint32_t       static_descs_va;  /* +0x0044 pd_vol_ao_static_desc_t* (stride 0x4c) */
    uint8_t        _pad_0048[0x20];
    uint32_t       hash_pad_68;      /* +0x0068 eastl::hash_map<u32, u16> base */
    uint32_t       hash_buckets_va;  /* +0x006c pd_vol_ao_hash_node_t** */
    uint32_t       hash_bucket_cnt;  /* +0x0070 */
    uint8_t        _pad_0074[0x5044];
    uint32_t       static_order_va;  /* +0x50b8 uint16_t[n_st] (0xffff => skip) */
    uint8_t        _pad_50bc[0x2438];
    uint32_t       cube_ib_va;       /* +0x74f4 36 u16 unit cube IB (72 B) */
    uint32_t       cube_vb_va;       /* +0x74f8 8 float3 [0,1]^3 cube VB (96 B) */
    uint32_t       cube_vd_va;       /* +0x74fc VD c90cccab */
    uint32_t       _pad_7500[2];     /* +0x7500 */
    uint32_t       static_inst_vb_va;/* +0x7508 stream 1 static 48B inst VB */
    uint32_t       dyn_inst_vb_va;   /* +0x750c stream 1 dynamic 48B inst VB */
    uint32_t       mat_va;           /* +0x7510 cMaterial* (vs b19ce0b1 / ps 70bb2795) */
    uint8_t        static_dirty;     /* +0x7514 non-zero triggers static VB rebuild */
    uint8_t        _pad_7515[0x13];
    pd_eastl_vec_t dyn_groups;       /* +0x7528 vector<pd_vol_ao_dyn_group_t> (stride 0x2c) */
    uint32_t       dyn_inst_vecs_va; /* +0x7538 pd_eastl_vec_t[] (elem stride 0x38) */
} pd_vol_decal_manager_t;
_Static_assert(offsetof(pd_vol_decal_manager_t, vtbl_irend) == 0x18u, "vdm.vtbl_irend");
_Static_assert(offsetof(pd_vol_decal_manager_t, static_handles) == 0x34u, "vdm.static_handles");
_Static_assert(offsetof(pd_vol_decal_manager_t, static_descs_va) == 0x44u, "vdm.static_descs_va");
_Static_assert(offsetof(pd_vol_decal_manager_t, hash_buckets_va) == 0x6cu, "vdm.hash_buckets_va");
_Static_assert(offsetof(pd_vol_decal_manager_t, static_order_va) == 0x50b8u, "vdm.static_order_va");
_Static_assert(offsetof(pd_vol_decal_manager_t, cube_ib_va) == 0x74f4u, "vdm.cube_ib_va");
_Static_assert(offsetof(pd_vol_decal_manager_t, static_inst_vb_va) == 0x7508u, "vdm.static_inst_vb_va");
_Static_assert(offsetof(pd_vol_decal_manager_t, static_dirty) == 0x7514u, "vdm.static_dirty");
_Static_assert(offsetof(pd_vol_decal_manager_t, dyn_groups) == 0x7528u, "vdm.dyn_groups");
_Static_assert(offsetof(pd_vol_decal_manager_t, dyn_inst_vecs_va) == 0x7538u, "vdm.dyn_inst_vecs_va");

#endif /* SC2013_RW_GUEST_LAYOUTS_PARTICLES_DECALS_H */
