#ifndef SC2013_RW_GUEST_LAYOUTS_ROADS_H
#define SC2013_RW_GUEST_LAYOUTS_ROADS_H

/*
 * Pure x86 guest memory layout definitions for SimCity 2013 procedural road
 * networks (SC::cGraphicsPathNetwork), generic procedural mesh buckets
 * (SC::cGraphicsBucket), neighboring-city impostor road networks
 * (SC::cGraphicsGameImpostorManager / SC::cGraphicsGameImpostor), post-tonemap
 * world city-border overlay (kLayerPostTonemapOverlay 0x0bb29132), and
 * companion procedural vertex/index formats.
 *
 * Target binary: SimCity (2013) Windows x86 EA App retail 10.3.6.0
 * (ImageBase 0x00400000, SizeOfImage 0x00C6E000, TimeDateStamp 0x69EBFE4D),
 * live-verified across 3 retail city saves.
 *
 * Conventions:
 *   - All guest pointers are 32-bit guest virtual addresses (`uint32_t`).
 *   - All symbols use `SC_RD_` / `sc_road_` prefixes so this header may be
 *     included alongside `scene_buckets.h`, `terrain_water.h`, and
 *     `layers_post.h` with zero identifier collisions.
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
    SC_RD_PATH_NETWORK_SIZE      = 0x02e0u, /* sizeof(SC::cGraphicsPathNetwork) */
    SC_RD_GRAPHICS_BUCKET_SIZE   = 0x0030u, /* sizeof(SC::cGraphicsBucket) */
    SC_RD_BUCKET_ENTRY_SIZE      = 0x0258u, /* stride of cGraphicsPathNetwork::buckets (+0x250) */
    SC_RD_SUBRANGE_TREE_SIZE     = 0x0038u, /* size of each embedded sub-range eastl::rbtree */
    SC_RD_SUBRANGE_TREE_COUNT    = 8u,      /* 8 sub-range trees at bucket +0x00..+0x1b8 */
    SC_RD_SUBRANGE_NODE_SIZE     = 0x0018u, /* eastl::rbtree_node<{end_idx, start_idx}> */
    SC_RD_BUCKET_KEY_SIZE        = 0x0050u, /* RB-tree sort key (mat, kind, flags, cell, flag20, 5x TGI) */
    SC_RD_BUCKET_RBT_NODE_SIZE   = 0x0064u, /* 0x10 rbtree_node_base + 0x50 key + 0x04 bucket_idx */
    SC_RD_TEX_KEY_SIZE           = 0x000cu, /* 12-byte resource key (instance, type, group) */
    SC_RD_TEX_KEY_SLOTS          = 5u,      /* 5 texture slots per road bucket key */

    SC_RD_PIECE_STRIDE           = 0x0034u, /* sizeof(sc_road_bucket_piece_t) = 52 B */
    SC_RD_PATH_HASH_NEXT_OFF     = 0x03fcu, /* mpNext in this+0x08 SC::cGraphicsPath hash_node */
    SC_RD_ISEC_HASH_NEXT_OFF     = 0x2ae4u, /* mpNext in this+0x28 SC::cPathIntersection hash_node */
    SC_RD_PATH_OBJ_SIZE          = 0x03f4u, /* sizeof(SC::cGraphicsPath) inside hash_node (+0x08) */
    SC_RD_ISEC_OBJ_SIZE          = 0x2adcu, /* sizeof(SC::cPathIntersection) inside hash_node (+0x08) */
    SC_RD_IMPOSTOR_SIZE          = 0x230cu, /* sizeof(SC::cGraphicsGameImpostor) */
    SC_RD_IMPOSTOR_NET_OFF       = 0x16f4u, /* embedded cGraphicsPathNetwork inside cGraphicsGameImpostor */
    SC_RD_DATAVIEW_SIZE          = 0x1588u, /* sizeof(SC::cGraphicsDataView) */

    SC_RD_VTX_STRIDE_ROAD        = 56u,     /* s0 stride for procedural road/rail/bridge/tunnel */
    SC_RD_VTX_STRIDE_ZONE        = 60u,     /* s0 stride for procedural cGraphicsZone lot bucket */
    SC_RD_VTX_STRIDE_BORDER      = 24u,     /* s0 stride for P124/P123 city-border overlay strip */
    SC_RD_VTX_STRIDE_UNIT_ID     = 4u,      /* s1 stride synthesized by cGraphicsUnitMeshBatcher */

    SC_RD_MAX_INDEX16_VERTS      = 0xffffu, /* 65,535 (16-bit bit-smear ceiling in 0x00856363) */
    SC_RD_SHARED_QUAD_COUNT      = 2046u,   /* 0x07fe quads in [0x00e7b2d0] shared IB */
    SC_RD_SHARED_QUAD_INDICES    = 12276u,  /* 0x2ff4 INDEX16 = 24,552 bytes */
    SC_RD_BORDER_VB_CAP          = 4095u,   /* 2^12 - 1 = 4,095 verts (98,280 bytes) */
    SC_RD_BORDER_IB_CAP          = 9830u,   /* floor(6144 * 1.6) = 9,830 INDEX16 (19,660 bytes) */

    SC_RD_D3DPT_TRIANGLELIST     = 4u,
    SC_RD_D3DUSAGE_WRITEONLY     = 8u,
    SC_RD_D3DPOOL_MANAGED        = 1u,
    SC_RD_D3DFMT_INDEX16         = 101u,
    SC_RD_CELL_Y_SHIFT           = 10u      /* spatial_cell_key = (cell_y << 10) + cell_x */
};

/* =========================================================================
 * Verified guest global singleton & constant addresses (base 0x00400000)
 * ========================================================================= */
enum {
    SC_RD_GVA_RENDERER           = 0x00e4ff5cu, /* cRenderer* (getter 0x00405cd0) */
    SC_RD_GVA_SCRIPT_RENDERER    = 0x00e4ff60u, /* cScriptRenderer* (getter 0x00405ce0) */
    SC_RD_GVA_TEXTURE_MGR        = 0x00e4ff64u, /* cTextureManager* (getter 0x00405cf0) */
    SC_RD_GVA_MATERIAL_MGR       = 0x00e4ff68u, /* cMaterialManager* (getter 0x00405d00) */
    SC_RD_GVA_APP_CONFIG         = 0x00e4ffc4u, /* global property/config singleton */

    SC_RD_GVA_WORLD_MAT_MODE     = 0x00e66ff0u, /* set to 3 in cGraphicsPathNetwork::RenderImpl */
    SC_RD_GVA_WORLD_MAT_PTR      = 0x00e66ff4u, /* -> 0x00e68240 */
    SC_RD_GVA_WORLD_MAT_DIRTY    = 0x00e68110u, /* bit 0 set on world matrix write */
    SC_RD_GVA_WORLD_MAT_BUF      = 0x00e68240u, /* float[16] world transform */

    SC_RD_GVA_SHADER_STATE_TABLE = 0x00e71548u, /* uint32_t[] (0x201 pass idx, 0x2d override, 0x258 fallback) */
    SC_RD_GVA_PROXY_D3D9_DEVICE  = 0x00e738a8u, /* IDirect3DDevice9* (RCQ encoder) */
    SC_RD_GVA_RENDER_FRAME_CNT   = 0x00e73ef4u, /* uint32_t g_RenderFrameCounter */
    SC_RD_GVA_SHARED_QUAD_IB     = 0x00e7b2d0u, /* sc_road_ib_wrapper_t* (2,046 quads, 0x00523640) */
    SC_RD_GVA_SHARED_QUAD_IB_REF = 0x00e7b2d4u, /* uint32_t refcount for [0x00e7b2d0] */

    SC_RD_GVA_ENV_TIME_MGR       = 0x00fd9208u, /* time-of-day singleton (getter 0x0058e740) */
    SC_RD_GVA_IMPOSTOR_MGR       = 0x00fe13ccu, /* SC::cGraphicsGameImpostorManager* (setter 0x006383b0) */
    SC_RD_GVA_GRAPHICS_GAME      = 0x00fe13f0u, /* SC::cGraphicsGame* (getter 0x006382a0) */
    SC_RD_GVA_TERRAIN_GAME       = 0x00fe13f4u, /* SC::cTerrainGame* (getter 0x006382b0) */
    SC_RD_GVA_GRAPHICS_ZONE      = 0x00fe1404u, /* SC::cGraphicsZone* (getter 0x006382f0) */

    SC_RD_GVA_CONST_TOD_NIGHT    = 0x00d2a880u, /* float 0.875f (21:00 nightfall) */
    SC_RD_GVA_CONST_TOD_DAWN     = 0x00d2a884u, /* float 0.215273f (~05:10 sunrise) */
    SC_RD_GVA_CONST_HALF         = 0x00d852bcu, /* float 0.5f */
    SC_RD_GVA_CONST_FLT_MAX      = 0x00d2a7fcu, /* float +FLT_MAX (0x7f7fffff) */
    SC_RD_GVA_CONST_NEG_FLT_MAX  = 0x00cfa5b0u  /* float -FLT_MAX (0xff7fffff) */
};

/* =========================================================================
 * Verified vtables & RTTI TypeDescriptors
 * ========================================================================= */
enum {
    SC_RD_VTBL_PATH_NET_MAIN       = 0x00d2a90cu, /* SC::cGraphicsPathNetwork (+0x00) */
    SC_RD_VTBL_PATH_NET_RENDERABLE = 0x00d2a8f8u, /* SC::cGraphicsPathNetwork (+0x04 IRenderable) */
    SC_RD_VTBL_MESH_EXTRUSION_INFO = 0x00d2a88cu, /* SC::cMeshExtrusionInfo */
    SC_RD_VTBL_PATH_PART           = 0x00d2a894u, /* SC::cGraphicsPathPart */
    SC_RD_VTBL_PATH_SEGMENT        = 0x00d2a8b0u, /* SC::cGraphicsPath */
    SC_RD_VTBL_PATH_INTERSECTION   = 0x00d2a8e0u, /* SC::cPathIntersection */
    SC_RD_VTBL_GRAPHICS_BUCKET     = 0x00d25bbcu, /* SC::cGraphicsBucket */
    SC_RD_VTBL_ZONE_BUCKET         = 0x00d25c5cu, /* SC::cGraphicsZoneBucket */
    SC_RD_VTBL_ROAD_MANAGER        = 0x00d25884u, /* SC::cRoadManager */
    SC_RD_VTBL_IMPOSTOR_MGR        = 0x00d253d4u, /* SC::cGraphicsGameImpostorManager */
    SC_RD_VTBL_IMPOSTOR            = 0x00d2b6a4u, /* SC::cGraphicsGameImpostor */
    SC_RD_VTBL_DATAVIEW            = 0x00d2a9f0u  /* SC::cGraphicsDataView */
};

/* =========================================================================
 * Verified layer IDs, config hashes, material IDs & special flags
 * (Values >= 0x80000000u use #define so standalone -Wpedantic -Werror passes.)
 * ========================================================================= */
#define SC_RD_LAYER_GBUFFER          0x89a42b88u /* G-Buffer root layer (P012 / P011) */
#define SC_RD_LAYER_CSM_GEOMETRY     0xbf9e0f67u /* CSM shadow cascade geometry (P015,P019,P021 / -1) */
#define SC_RD_LAYER_HDR_OPAQUE       0xb711ae7bu /* Main HDR opaque/blended scene (P023 / P022) */
#define SC_RD_LAYER_PATH_ALT_NORMAL  0xac04e0f1u /* Same kind filter as kLayerPaths */
#define SC_RD_MAT_OVERRIDE_UNLIT     0xb673a7ccu /* override material applied to secondary split sub-range */
#define SC_RD_MAT_OVERRIDE_HIGHLIGHT 0xbe925834u /* override material applied on layer 0x0ec3349e */

enum {
    SC_RD_LAYER_REGION_PATHS_SUB   = 0x5825640cu, /* regionCityPaths G-Buffer sublayer */
    SC_RD_LAYER_SELECTION_MASK     = 0x0c575ad7u, /* Selection silhouette mask (P025 / P024) */
    SC_RD_LAYER_PATHS              = 0x0bdb7edau, /* kLayerPaths (normal roads: bucket_kind != 1,2) */
    SC_RD_LAYER_PATH_OVERLAYS      = 0x0bdb7edbu, /* kLayerPathOverlays (bucket_kind == 1 or 2) */
    SC_RD_LAYER_PATH_ALL_KINDS     = 0x0e251395u, /* Accepts all bucket_kind values */
    SC_RD_LAYER_PATH_DATAVIEW_HL   = 0x0ec3349eu, /* Highlight layer: (flags&0x10)&&!(flags&2)&&net[+0xa0] */
    SC_RD_LAYER_POST_TONEMAP_OV    = 0x0bb29132u, /* kLayerPostTonemapOverlay (P124 / P123 city border) */

    SC_RD_CFG_PATH_LIGHTING_QUAL   = 0x0de08224u, /* >= 1 enables alt/night sub-range split in 0x007faa90 */
    SC_RD_CFG_PATH_RENDER_OPT      = 0x0c0376a3u, /* queried when DrawLayer flags & 0x10 */
    SC_RD_CFG_BORDER_ENABLE        = 0x0e86afb5u, /* bool checked in 0x008174e0 (city border) */

    SC_RD_MAT_NIGHT_SPLIT          = 0x4d206e9eu, /* splits to sub_night_lit (+0xe0) / sub_night_unlit (+0x118) */
    SC_RD_MAT_ALT_SPLIT_A          = 0x63be6b6eu, /* splits to sub_alt_a (+0x150) / sub_alt_b (+0x188) */
    SC_RD_MAT_ALT_SPLIT_B          = 0x12bddbbeu, /* splits to sub_alt_a (+0x150) / sub_alt_b (+0x188) */

    SC_RD_SKIP_TAG_1D4             = 0x230976b2u, /* bucket+0x1d4 skipped when viewer_type == 7 */
    SC_RD_VIEWER_TYPE_GBUFFER_LIVE = 1u,          /* live cViewer+0x280 observed in G-Buffer (0x89a42b88) */
    SC_RD_VIEWER_TYPE_HDR_LIVE     = 2u,          /* live cViewer+0x280 observed in HDR scene (0xb711ae7b) */
    SC_RD_VIEWER_TYPE_SPECIAL_7    = 7u,          /* skips bucket+0x1d4 == 0x230976b2 (0x007fadea) */
    SC_RD_VIEWER_TYPE_CSM_SHADOW   = 10u,         /* 0x0a: set by SCMain 0xbf9e0f67[1] op 8 (0x0048ad00); requires bit 0x20 */
    SC_RD_FLAG_CAST_SHADOW         = 0x20u,       /* layer_flags bit 5 required when viewer_type == 10 */
    SC_RD_FLAG_UNDERGROUND_ALT     = 0x40u,       /* layer_flags bit 6 selected when net+0x20a != 0 */

    SC_RD_IMPOSTOR_MASK_94         = 0x18u,       /* written to net+0x94 by 0x00843d80 */
    SC_RD_IMPOSTOR_MASK_98         = 0x01u,       /* written to net+0x98 by 0x00843d80 */
    SC_RD_DEFAULT_MASK_94          = 0x7cu,       /* restored at 0x007fb0bb when net+0x1e8 == 0 */
    SC_RD_DEFAULT_MASK_98          = 0x03u,       /* restored at 0x007fb0b1 */
    SC_RD_MASK_94_ALT_FALSE        = 0x3cu,       /* restored when net+0x1e8 != 0 && net+0x20a == 0 */
    SC_RD_MASK_94_ALT_TRUE         = 0x40u        /* restored when net+0x1e8 != 0 && net+0x20a != 0 */
};

/* =========================================================================
 * Verified guest function entry VAs (base 0x00400000)
 * ========================================================================= */
enum {
    SC_RD_FN_PATH_NET_CTOR         = 0x00809fa0u, /* cGraphicsPathNetwork::cGraphicsPathNetwork */
    SC_RD_FN_PATH_NET_RENDER       = 0x007fc220u, /* cGraphicsPathNetwork::IRenderable::Render (ret 0x10) */
    SC_RD_FN_PATH_NET_RENDER_IMPL  = 0x007faa90u, /* cGraphicsPathNetwork::RenderImpl (ret 0x14) */
    SC_RD_FN_PATH_NET_RENDER_SEL   = 0x007fa9e0u, /* Render selection sub-ranges (+0x70 / +0xa8) */
    SC_RD_FN_PATH_NET_UPDATE       = 0x0080bcd0u, /* Per-frame dirty topology/bucket update */
    SC_RD_FN_PATH_NET_REBUILD_TOPO = 0x0080b090u, /* Topology & intersection sync (+0x9c dirty) */
    SC_RD_FN_PATH_NET_REBUILD_BKT  = 0x007fd1c0u, /* Dirty bucket VB/IB assembly & upload (+0x9d dirty) */
    SC_RD_FN_PATH_NET_UNREG_PART   = 0x007fd0b0u, /* Subtract part counts & mark old buckets dirty */
    SC_RD_FN_PATH_NET_REG_PART     = 0x0080a580u, /* Assign part pieces to spatial/material buckets */
    SC_RD_FN_PATH_NET_KEY_CTOR     = 0x007f8cf0u, /* Construct 0x50-byte RB-tree sort key */
    SC_RD_FN_PATH_NET_KEY_LESS     = 0x007f8d60u, /* Strict weak ordering comparator for +0x238 */
    SC_RD_FN_PATH_NET_SUBRANGE_UPD = 0x007fcaf0u, /* Rebuild bucket sub-range RB-trees */
    SC_RD_FN_PATH_NET_MARK_DIRTY_A = 0x007f8c90u, /* Set net+0x9c = 1 */
    SC_RD_FN_PATH_NET_MARK_DIRTY_B = 0x007f8ca0u, /* Set net+0x9c = 1 */
    SC_RD_FN_PATH_NET_MARK_DIRTY_C = 0x007f8cc0u, /* Conditional set net+0x9c = 1 */

    SC_RD_FN_PATH_PART_REBUILD     = 0x0080ac70u, /* cGraphicsPathPart::Rebuild (vf[0]) */
    SC_RD_FN_PATH_SEG_GEN_GEO      = 0x008076d0u, /* cGraphicsPath::GenerateGeometry (vf[3]) */
    SC_RD_FN_PATH_ISEC_PREP        = 0x00802be0u, /* cPathIntersection pre-geometry setup (vf[2]) */
    SC_RD_FN_PATH_ISEC_GEN_GEO     = 0x00809bb0u, /* cPathIntersection::GenerateGeometry (vf[3]) */
    SC_RD_FN_PATH_PART_PROPS       = 0x00803050u, /* Update attached street props/lights */

    SC_RD_FN_BUCKET_RELEASE        = 0x00856250u, /* cGraphicsBucket::ReleaseBuffers */
    SC_RD_FN_BUCKET_LOCK_IB        = 0x00856290u, /* Grow to floor(n*1.6) & lock INDEX16 IB */
    SC_RD_FN_BUCKET_UNLOCK_IB      = 0x00856310u, /* Unlock IB */
    SC_RD_FN_BUCKET_LOCK_VB        = 0x00856330u, /* Grow to bit_smear_16(n)=2^k-1 & lock VB */
    SC_RD_FN_BUCKET_UNLOCK_VB      = 0x008563c0u, /* Unlock VB */
    SC_RD_FN_BUCKET_RESET          = 0x008563e0u, /* Clear material & release VB/IB */
    SC_RD_FN_BUCKET_DRAW_FULL      = 0x00856420u, /* Single DIP over [0..index_count) */
    SC_RD_FN_BUCKET_DRAW_SUBRANGES = 0x008564b0u, /* Multi-DIP over eastl::rbtree index ranges */

    SC_RD_FN_DRAW_INDEXED_FULL     = 0x00437050u, /* Low-level single-stream DIP */
    SC_RD_FN_DRAW_INDEXED_RANGES   = 0x00437aa0u, /* Low-level RB-tree sub-range DIP loop */
    SC_RD_FN_XFORM_AABB            = 0x004df630u, /* Transform local AABB by sc_road_xform_t */
    SC_RD_FN_FRUSTUM_FROM_VP       = 0x004ac710u, /* Extract 6 frustum planes (D3D9 near = -T2) */
    SC_RD_FN_FRUSTUM_TEST_AABB     = 0x004ac1b0u, /* Fast n-vertex AABB test (0x40 = outside) */
    SC_RD_FN_RBTREE_INCREMENT      = 0x008f0c90u, /* eastl::RBTreeIncrement */

    SC_RD_FN_IMPOSTOR_PATHS_CB     = 0x006bb400u, /* script callback "regionCityPaths" */
    SC_RD_FN_IMPOSTOR_MGR_PATHS    = 0x006baff0u, /* cGraphicsGameImpostorManager::RenderPaths */
    SC_RD_FN_IMPOSTOR_RENDER_PATH  = 0x00843d80u, /* Sets mask 0x18/0x01 & jumps to net+4 Render */
    SC_RD_FN_IMPOSTOR_TOPDOWN_CB   = 0x006bb420u, /* script callback "regionCityTopDownTexture" */

    SC_RD_FN_BORDER_CTOR           = 0x00817350u, /* City border overlay ctor (cGraphicsGame+0x7f0) */
    SC_RD_FN_BORDER_RENDER         = 0x008174e0u, /* City border overlay render (P124/P123) */
    SC_RD_FN_SHARED_QUAD_IB_INIT   = 0x00523640u, /* Lazy init [0x00e7b2d0] 2,046-quad IB */
    SC_RD_FN_UNIT_BATCH_S1_CREATE  = 0x0081d00bu  /* CreateVBWrapper callsite for s1:4B unit ID VB */
};

/* =========================================================================
 * Procedural vertex formats (matching verified D3DVERTEXELEMENT9 blobs)
 * ========================================================================= */

/* VD SHA-256: 3d05050a8e833ba5f80091389d4be81d4323be7694388e3bf530049625858bd5 */
typedef struct sc_road_vertex_t {
    float pos[3];      /* +0x00 FLOAT3 POSITION0 */
    float normal[3];   /* +0x0c FLOAT3 NORMAL0 */
    float tangent[3];  /* +0x18 FLOAT3 TANGENT0 */
    float uv0[2];      /* +0x24 FLOAT2 TEXCOORD0 */
    float uv1[3];      /* +0x2c FLOAT3 TEXCOORD1 */
} sc_road_vertex_t;
_Static_assert(sizeof(sc_road_vertex_t) == 56u, "sc_road_vertex_t must be 56 B");
_Static_assert(offsetof(sc_road_vertex_t, normal)  == 0x0cu, "normal offset");
_Static_assert(offsetof(sc_road_vertex_t, tangent) == 0x18u, "tangent offset");
_Static_assert(offsetof(sc_road_vertex_t, uv0)     == 0x24u, "uv0 offset");
_Static_assert(offsetof(sc_road_vertex_t, uv1)     == 0x2cu, "uv1 offset");

/* VD SHA-256: ef7bbf30e8cee91f64300bded717b1372f85abc8f8115928b20bf09a26b247e1 */
typedef struct sc_road_zone_vertex_t {
    float    pos[3];          /* +0x00 FLOAT3 POSITION0 */
    float    normal[3];       /* +0x0c FLOAT3 NORMAL0 */
    float    tangent[3];      /* +0x18 FLOAT3 TANGENT0 */
    uint32_t color;           /* +0x24 D3DCOLOR COLOR0 */
    float    uv0[4];          /* +0x28 FLOAT4 TEXCOORD0 */
    uint8_t  blend_indices[4];/* +0x38 UBYTE4 BLENDINDICES0 */
} sc_road_zone_vertex_t;
_Static_assert(sizeof(sc_road_zone_vertex_t) == 60u, "sc_road_zone_vertex_t must be 60 B");

/* VD SHA-256: 3ad5b8ef34b58958287da8aa9238a1510ca4b395ddac49a0fcc1ca6dcf3ff54f */
typedef struct sc_road_border_vertex_t {
    float    pos[3];  /* +0x00 FLOAT3 POSITION0 */
    uint32_t color;   /* +0x0c D3DCOLOR COLOR0 */
    float    uv0[2];  /* +0x10 FLOAT2 TEXCOORD0 */
} sc_road_border_vertex_t;
_Static_assert(sizeof(sc_road_border_vertex_t) == 24u, "sc_road_border_vertex_t must be 24 B");

/* Synthesized stream-1 unit/batch ID element (cGraphicsUnitMeshBatcher) */
typedef struct sc_road_unit_id_vertex_t {
    uint32_t unit_id; /* +0x00 indexes 1024x{64,8} A32B32G32R32F instance transform atlas */
} sc_road_unit_id_vertex_t;
_Static_assert(sizeof(sc_road_unit_id_vertex_t) == 4u, "sc_road_unit_id_vertex_t must be 4 B");

/* =========================================================================
 * Common EASTL / engine helper sub-structures (all 32-bit guest pointers)
 * ========================================================================= */
typedef struct sc_road_vec_t {
    uint32_t mp_begin;     /* +0x00 */
    uint32_t mp_end;       /* +0x04 */
    uint32_t mp_capacity;  /* +0x08 */
    uint32_t allocator;    /* +0x0c */
} sc_road_vec_t;
_Static_assert(sizeof(sc_road_vec_t) == 0x10u, "sc_road_vec_t must be 0x10 B");

typedef struct sc_road_hashmap_hdr_t {
    uint32_t _pad_00;        /* +0x00 */
    uint32_t mp_bucket_array;/* +0x04 uint32_t* (length mn_bucket_count + 1; [n] = sentinel) */
    uint32_t mn_bucket_count;/* +0x08 */
    uint32_t mn_element_cnt; /* +0x0c */
    float    mf_max_load;    /* +0x10 */
    float    mf_growth;      /* +0x14 */
    uint32_t mn_next_resize; /* +0x18 */
    uint32_t allocator;      /* +0x1c */
} sc_road_hashmap_hdr_t;
_Static_assert(sizeof(sc_road_hashmap_hdr_t) == 0x20u, "sc_road_hashmap_hdr_t must be 0x20 B");

typedef struct sc_road_rbt_node_base_t {
    uint32_t mp_right;  /* +0x00 (in anchor: rightmost node) */
    uint32_t mp_left;   /* +0x04 (in anchor: leftmost/begin node) */
    uint32_t mp_parent; /* +0x08 (in anchor: root node, 0 if empty) */
    uint8_t  color;     /* +0x0c */
    uint8_t  _pad_0d[3];
} sc_road_rbt_node_base_t;
_Static_assert(sizeof(sc_road_rbt_node_base_t) == 0x10u, "sc_road_rbt_node_base_t must be 0x10 B");

typedef struct sc_road_xform_t {
    uint16_t flags;     /* +0x00 bit1 (0x02) = has rotation/non-trivial 3x3 */
    uint16_t _pad_02;   /* +0x02 */
    float    pos[3];    /* +0x04 */
    float    scale;     /* +0x10 */
    float    rot[9];    /* +0x14 row-major 3x3 rotation */
} sc_road_xform_t;
_Static_assert(sizeof(sc_road_xform_t) == 0x38u, "sc_road_xform_t must be 0x38 B");

typedef struct sc_road_aabb_t {
    float min[3]; /* +0x00 */
    float max[3]; /* +0x0c */
} sc_road_aabb_t;
_Static_assert(sizeof(sc_road_aabb_t) == 0x18u, "sc_road_aabb_t must be 0x18 B");

typedef struct sc_road_tex_key_t {
    uint32_t instance_id; /* +0x00 */
    uint32_t type_id;     /* +0x04 */
    uint32_t group_id;    /* +0x08 */
} sc_road_tex_key_t;
_Static_assert(sizeof(sc_road_tex_key_t) == 0x0cu, "sc_road_tex_key_t must be 0x0c B");

typedef struct sc_road_vb_wrapper_t {
    uint32_t vtx_decl_wrap; /* +0x00 */
    uint32_t d3d_vb;        /* +0x04 IDirect3DVertexBuffer9* proxy VA */
    uint32_t start_vertex;  /* +0x08 */
    uint32_t vertex_count;  /* +0x0c allocated capacity (2^k - 1 for cGraphicsBucket) */
    uint32_t _pad_10;       /* +0x10 */
    uint8_t  stride;        /* +0x14 */
    uint8_t  _pad_15[3];
} sc_road_vb_wrapper_t;
_Static_assert(sizeof(sc_road_vb_wrapper_t) == 0x18u, "sc_road_vb_wrapper_t must be 0x18 B");

typedef struct sc_road_ib_wrapper_t {
    uint32_t d3d_ib;        /* +0x00 IDirect3DIndexBuffer9* proxy VA */
    uint32_t base_index;    /* +0x04 */
    uint32_t index_count;   /* +0x08 allocated capacity (floor(n * 1.6) for cGraphicsBucket) */
    uint32_t _pad_0c;       /* +0x0c */
    uint32_t _pad_10;       /* +0x10 */
    uint32_t prim_type;     /* +0x14 D3DPRIMITIVETYPE (4 = TRIANGLELIST) */
} sc_road_ib_wrapper_t;
_Static_assert(sizeof(sc_road_ib_wrapper_t) == 0x18u, "sc_road_ib_wrapper_t must be 0x18 B");

/* =========================================================================
 * SC::cGraphicsBucket (0x30 B, vtbl 0x00d25bbc)
 * Shared by cGraphicsPathNetwork, cGraphicsZone, cGraphicsDataView,
 * city-border overlay (cGraphicsGame+0x7f0), and cGraphicsLotBucket.
 * ========================================================================= */
typedef struct sc_road_graphics_bucket_t {
    uint32_t vtbl;            /* +0x00 0x00d25bbc */
    uint32_t material_va;     /* +0x04 sc_material_hdr_t* */
    uint32_t vdecl_wrap_va;   /* +0x08 vertex declaration wrapper */
    uint32_t pending_verts;   /* +0x0c desired vertex count for next LockVB (0x00856330) */
    uint32_t pending_indices; /* +0x10 desired index count for next LockIB (0x00856290) */
    uint32_t _pad_14;         /* +0x14 */
    uint8_t  is_dirty;        /* +0x18 nonzero triggers rebuild in 0x007fd1c0 */
    uint8_t  _pad_19[3];      /* +0x19 */
    uint32_t shader_data_va;  /* +0x1c per-bucket shader parameter block */
    uint32_t num_vertices;    /* +0x20 committed active vertex count for DrawFull */
    uint32_t index_count;     /* +0x24 committed active INDEX16 count for DrawFull */
    uint32_t vb_wrap_va;      /* +0x28 sc_road_vb_wrapper_t* */
    uint32_t ib_wrap_va;      /* +0x2c sc_road_ib_wrapper_t* */
} sc_road_graphics_bucket_t;
_Static_assert(sizeof(sc_road_graphics_bucket_t) == SC_RD_GRAPHICS_BUCKET_SIZE, "cGraphicsBucket size");
_Static_assert(offsetof(sc_road_graphics_bucket_t, is_dirty)     == 0x18u, "is_dirty offset");
_Static_assert(offsetof(sc_road_graphics_bucket_t, num_vertices) == 0x20u, "num_vertices offset");
_Static_assert(offsetof(sc_road_graphics_bucket_t, vb_wrap_va)   == 0x28u, "vb_wrap_va offset");
_Static_assert(offsetof(sc_road_graphics_bucket_t, ib_wrap_va)   == 0x2cu, "ib_wrap_va offset");

/* =========================================================================
 * Sub-range index RB-tree (0x38 B, 8 instances per 0x258-byte bucket)
 * Consumed by 0x008564b0 -> 0x00437aa0.
 * ========================================================================= */
typedef struct sc_road_subrange_node_t {
    sc_road_rbt_node_base_t base;        /* +0x00 */
    uint32_t                end_index;   /* +0x10 exclusive end in bucket IB */
    uint32_t                start_index; /* +0x14 inclusive start in bucket IB */
} sc_road_subrange_node_t;
_Static_assert(sizeof(sc_road_subrange_node_t) == SC_RD_SUBRANGE_NODE_SIZE, "subrange_node size");

typedef struct sc_road_subrange_tree_t {
    uint32_t                _pad_00;     /* +0x00 comparator / header pad */
    sc_road_rbt_node_base_t anchor;      /* +0x04 sentinel (+0x08 leftmost, +0x0c root) */
    uint32_t                mn_size;     /* +0x14 node count */
    uint8_t                 _pad_18[0x10];
    uint32_t                pool_free;   /* +0x28 inline node freelist head */
    uint8_t                 _pad_2c[0x0c];
} sc_road_subrange_tree_t;
_Static_assert(sizeof(sc_road_subrange_tree_t) == SC_RD_SUBRANGE_TREE_SIZE, "subrange_tree size");
_Static_assert(offsetof(sc_road_subrange_tree_t, anchor)  == 0x04u, "anchor offset");
_Static_assert(offsetof(sc_road_subrange_tree_t, mn_size) == 0x14u, "mn_size offset");

/* =========================================================================
 * Road bucket entry inside cGraphicsPathNetwork::buckets (0x258 B = 600 B)
 * ========================================================================= */
typedef struct sc_road_bucket_entry_t {
    sc_road_subrange_tree_t   sub_mode1;       /* +0x000 renderFlags&0xf == 1 */
    sc_road_subrange_tree_t   sub_mode2;       /* +0x038 renderFlags&0xf == 2 */
    sc_road_subrange_tree_t   sub_sel1;        /* +0x070 selection highlight arg=1 (0x007fa9e0) */
    sc_road_subrange_tree_t   sub_sel2;        /* +0x0a8 selection highlight arg=2 (0x007fa9e0) */
    sc_road_subrange_tree_t   sub_night_lit;   /* +0x0e0 mat 0x4d206e9e primary split */
    sc_road_subrange_tree_t   sub_night_unlit; /* +0x118 mat 0x4d206e9e override 0xb673a7cc */
    sc_road_subrange_tree_t   sub_alt_a;       /* +0x150 mat 0x63be6b6e/0x12bddbbe primary split */
    sc_road_subrange_tree_t   sub_alt_b;       /* +0x188 mat 0x63be6b6e/0x12bddbbe override 0xb673a7cc */
    uint8_t                   _pad_1c0[0x08];
    uint32_t                  sel_flags_1c8;   /* +0x1c8 bit6 (0x40) skips selection when net+0x1e8!=0 */
    uint8_t                   _pad_1cc[0x08];
    uint32_t                  special_tag_1d4; /* +0x1d4 0x230976b2 skipped when viewer_type == 7 */
    uint8_t                   _pad_1d8[0x38];
    sc_road_graphics_bucket_t gb;              /* +0x210 embedded cGraphicsBucket (is_dirty at +0x228) */
    sc_road_aabb_t            local_aabb;      /* +0x240 local-space bounding box */
} sc_road_bucket_entry_t;
_Static_assert(sizeof(sc_road_bucket_entry_t) == SC_RD_BUCKET_ENTRY_SIZE, "bucket_entry size");
_Static_assert(offsetof(sc_road_bucket_entry_t, sub_night_lit)   == 0x0e0u, "sub_night_lit");
_Static_assert(offsetof(sc_road_bucket_entry_t, sub_alt_a)       == 0x150u, "sub_alt_a");
_Static_assert(offsetof(sc_road_bucket_entry_t, special_tag_1d4) == 0x1d4u, "special_tag_1d4");
_Static_assert(offsetof(sc_road_bucket_entry_t, gb)              == 0x210u, "gb");
_Static_assert(offsetof(sc_road_bucket_entry_t, local_aabb)      == 0x240u, "local_aabb");

/* =========================================================================
 * Road bucket RB-tree sort key (0x50 B) & node (0x64 B)
 * Exact lexicographic comparator 0x007f8d60:
 *   1. viewer_0_or_2_only (bool: false < true)
 *   2. mat_id             (uint32_t unsigned <)
 *   3. bucket_kind        (int32_t signed <)
 *   4. layer_flags        (uint32_t unsigned <)
 *   5. spatial_cell_key   (int32_t signed <; (cell_y << 10) + cell_x)
 *   6. tex_keys[0..4]     (0x00463240 !=, 0x0044f450 <)
 * ========================================================================= */
typedef struct sc_road_bucket_key_t {
    uint32_t          mat_id;             /* +0x00 (node +0x10) */
    int32_t           bucket_kind;        /* +0x04 (node +0x14) 0=road, 1|2=overlay */
    uint32_t          layer_flags;        /* +0x08 (node +0x18) tested against net+0x94 & +0x98 */
    int32_t           spatial_cell_key;   /* +0x0c (node +0x1c) */
    uint8_t           viewer_0_or_2_only; /* +0x10 (node +0x20) nonzero: only viewer_type 0 or 2 */
    uint8_t           _pad_11[3];         /* +0x11 */
    sc_road_tex_key_t tex_keys[SC_RD_TEX_KEY_SLOTS]; /* +0x14..+0x4f (node +0x24..+0x5f) */
} sc_road_bucket_key_t;
_Static_assert(sizeof(sc_road_bucket_key_t) == SC_RD_BUCKET_KEY_SIZE, "bucket_key size");

typedef struct sc_road_rbt_node_t {
    sc_road_rbt_node_base_t base;         /* +0x00 */
    sc_road_bucket_key_t    key;          /* +0x10 */
    uint32_t                bucket_index; /* +0x60 index into cGraphicsPathNetwork::buckets (+0x250) */
} sc_road_rbt_node_t;
_Static_assert(sizeof(sc_road_rbt_node_t) == SC_RD_BUCKET_RBT_NODE_SIZE, "rbt_node size");
_Static_assert(offsetof(sc_road_rbt_node_t, key)          == 0x10u, "key offset");
_Static_assert(offsetof(sc_road_rbt_node_t, bucket_index) == 0x60u, "bucket_index offset");

/* =========================================================================
 * Per-part bucket piece descriptor (0x34 B = 52 B) & cGraphicsPathPart header
 * ========================================================================= */
typedef struct sc_road_bucket_piece_t {
    uint32_t       bucket_index;     /* +0x00 target bucket index */
    sc_road_aabb_t aabb;             /* +0x04 local piece AABB */
    int32_t        dst_start_vertex; /* +0x1c vertex offset written in 0x007fd1c0 (-1 if unbuilt) */
    int32_t        dst_start_index;  /* +0x20 index offset written in 0x007fd1c0 (-1 if unbuilt) */
    uint32_t       src_start_vertex; /* +0x24 start vertex inside part::cpu_verts */
    uint32_t       vert_count;       /* +0x28 vertex count */
    uint32_t       src_start_index;  /* +0x2c start index inside part::cpu_indices */
    uint32_t       index_count;      /* +0x30 INDEX16 count */
} sc_road_bucket_piece_t;
_Static_assert(sizeof(sc_road_bucket_piece_t) == SC_RD_PIECE_STRIDE, "piece size");

typedef struct sc_road_path_part_hdr_t {
    uint32_t      vtbl;            /* +0x000 0x00d2a8b0 (path) or 0x00d2a8e0 (intersection) */
    uint32_t      owner_net_va;    /* +0x004 SC::cGraphicsPathNetwork* */
    uint32_t      _pad_008;        /* +0x008 */
    uint32_t      sim_obj_va;      /* +0x00c backing simulation segment/node ptr */
    sc_road_vec_t cpu_verts;       /* +0x010 eastl::vector<sc_road_vertex_t> (56 B stride) */
    sc_road_vec_t cpu_indices;     /* +0x020 eastl::vector<uint16_t> */
    uint8_t       _pad_030[0x1cc];
    sc_road_vec_t pieces;          /* +0x1fc eastl::vector<sc_road_bucket_piece_t> (0x34 B) */
    uint8_t       _pad_20c[0x108];
    sc_road_vec_t attached_props;  /* +0x314 street props/lights rebuilt by 0x00803050 */
    uint8_t       _pad_324[0x0a];
    uint8_t       is_dirty;        /* +0x32e triggers Unreg+Rebuild in 0x007fd1c0 */
    uint8_t       _pad_32f[0x61];
    uint32_t      bucket_kind_390; /* +0x390 passed to key ctor 0x007f8cf0 */
    uint32_t      _pad_394;        /* +0x394 */
    uint32_t      layer_flags_398; /* +0x398 bit1 enables spatial cell key */
} sc_road_path_part_hdr_t;
_Static_assert(offsetof(sc_road_path_part_hdr_t, cpu_verts)      == 0x010u, "cpu_verts");
_Static_assert(offsetof(sc_road_path_part_hdr_t, cpu_indices)    == 0x020u, "cpu_indices");
_Static_assert(offsetof(sc_road_path_part_hdr_t, pieces)         == 0x1fcu, "pieces");
_Static_assert(offsetof(sc_road_path_part_hdr_t, attached_props) == 0x314u, "attached_props");
_Static_assert(offsetof(sc_road_path_part_hdr_t, is_dirty)       == 0x32eu, "is_dirty");
_Static_assert(offsetof(sc_road_path_part_hdr_t, layer_flags_398)== 0x398u, "layer_flags_398");

/* =========================================================================
 * SC::cGraphicsPathNetwork (0x2e0 B = 736 B, ctor 0x00809fa0)
 * ========================================================================= */
typedef struct sc_road_path_network_t {
    uint32_t                vtbl_main;        /* +0x000 0x00d2a90c */
    uint32_t                vtbl_renderable;  /* +0x004 0x00d2a8f8 (IRenderable subobject) */
    sc_road_hashmap_hdr_t   path_map;         /* +0x008 SC::cGraphicsPath map (next=+0x3fc) */
    sc_road_hashmap_hdr_t   isec_map;         /* +0x028 SC::cPathIntersection map (next=+0x2ae4) */
    sc_road_xform_t         world_xform;      /* +0x048 world transform -> [0x00e68240] */
    uint32_t                world_host_va;    /* +0x080 vf[0xac]=city bounds, vf[0x208]=tod fallback */
    uint32_t                sim_net_a_va;     /* +0x084 backing sim path network ptr */
    uint32_t                sim_net_b_va;     /* +0x088 override/preview sim path network ptr */
    uint32_t                light_mgr_va;     /* +0x08c nonzero required for alt/night split */
    uint32_t                prop_mgr_va;      /* +0x090 street prop manager */
    uint32_t                layer_mask_94;    /* +0x094 active layer_flags mask A (default 0x7c) */
    uint32_t                layer_mask_98;    /* +0x098 active layer_flags mask B (default 0x03) */
    uint8_t                 topology_dirty;   /* +0x09c triggers 0x0080b090 in Update */
    uint8_t                 buckets_dirty;    /* +0x09d triggers 0x007fd1c0 in Update */
    uint8_t                 has_mode1_sub;    /* +0x09e set when any bucket sub_mode1 non-empty */
    uint8_t                 skip_props_9f;    /* +0x09f disables 0x00803050 prop rebuild */
    uint8_t                 highlight_en_a0;  /* +0x0a0 gates layer 0x0ec3349e */
    uint8_t                 enabled_a1;       /* +0x0a1 gates 0x0080b090 (init 1) */
    uint8_t                 _pad_0a2[0x146];
    uint8_t                 alt_mode_1e8;     /* +0x1e8 switches restored mask_94 to 0x3c/0x40 */
    uint8_t                 _pad_1e9[0x21];
    uint8_t                 alt_mask_sel_20a; /* +0x20a 0->0x3c, 1->0x40 when alt_mode_1e8!=0 */
    uint8_t                 _pad_20b[0x02];
    uint8_t                 post_upd_flag_20d;/* +0x20d triggers 0x00807060 after RebuildDirtyBuckets */
    uint8_t                 _pad_20e[0x02];
    uint32_t                prop_flag_mask_210;/* +0x210 init 0x7f */
    uint32_t                _pad_214;         /* +0x214 init 0xffffffff */
    uint8_t                 _pad_218[0x20];
    sc_road_rbt_node_base_t bucket_tree;      /* +0x238 eastl::multimap sentinel (+0x23c leftmost, +0x240 root) */
    uint32_t                bucket_tree_size; /* +0x248 node count */
    uint32_t                _pad_24c;         /* +0x24c */
    sc_road_vec_t           buckets;          /* +0x250 eastl::vector<sc_road_bucket_entry_t> (0x258 B) */
    uint8_t                 _pad_260[0x80];
} sc_road_path_network_t;
_Static_assert(sizeof(sc_road_path_network_t) == SC_RD_PATH_NETWORK_SIZE, "cGraphicsPathNetwork size");
_Static_assert(offsetof(sc_road_path_network_t, path_map)       == 0x008u, "path_map");
_Static_assert(offsetof(sc_road_path_network_t, isec_map)       == 0x028u, "isec_map");
_Static_assert(offsetof(sc_road_path_network_t, world_xform)    == 0x048u, "world_xform");
_Static_assert(offsetof(sc_road_path_network_t, layer_mask_94)  == 0x094u, "layer_mask_94");
_Static_assert(offsetof(sc_road_path_network_t, topology_dirty) == 0x09cu, "topology_dirty");
_Static_assert(offsetof(sc_road_path_network_t, buckets_dirty)  == 0x09du, "buckets_dirty");
_Static_assert(offsetof(sc_road_path_network_t, bucket_tree)    == 0x238u, "bucket_tree");
_Static_assert(offsetof(sc_road_path_network_t, buckets)        == 0x250u, "buckets");

/* =========================================================================
 * Neighboring-city impostor road container & post-tonemap border overlay
 * ========================================================================= */
typedef struct sc_road_impostor_mgr_hdr_t {
    uint32_t      vtbl_0;          /* +0x000 0x00d253d4 */
    uint8_t       _pad_004[0x24];
    sc_road_vec_t impostors;       /* +0x028 eastl::vector<SC::cGraphicsGameImpostor*> */
    uint8_t       _pad_038[0x7ed];
    uint8_t       hidden_flag_825; /* +0x825 nonzero skips all impostor rendering (0x006baff3) */
    uint8_t       _pad_826[2];
} sc_road_impostor_mgr_hdr_t;
_Static_assert(offsetof(sc_road_impostor_mgr_hdr_t, impostors)       == 0x028u, "impostors");
_Static_assert(offsetof(sc_road_impostor_mgr_hdr_t, hidden_flag_825) == 0x825u, "hidden_flag_825");

typedef struct sc_road_impostor_hdr_t {
    uint32_t               vtbl_0;         /* +0x0000 0x00d2b6a4 */
    uint32_t               vtbl_4;         /* +0x0004 0x00d2b698 */
    uint32_t               _pad_0008;      /* +0x0008 */
    uint32_t               active_0c;      /* +0x000c must be nonzero in 0x00843d80 */
    uint8_t                _pad_0010[0x16e0];
    uint8_t                flags_16f0;     /* +0x16f0 bit1 (0x02) set skips path render */
    uint8_t                _pad_16f1[3];
    sc_road_path_network_t path_net;       /* +0x16f4 embedded cGraphicsPathNetwork (0x2e0 B) */
} sc_road_impostor_hdr_t;
_Static_assert(offsetof(sc_road_impostor_hdr_t, active_0c)  == 0x000cu, "active_0c");
_Static_assert(offsetof(sc_road_impostor_hdr_t, flags_16f0) == 0x16f0u, "flags_16f0");
_Static_assert(offsetof(sc_road_impostor_hdr_t, path_net)   == 0x16f4u, "path_net");

/* Owner at [SC::cGraphicsGame + 0x7f0] (ctor 0x00817350, render 0x008174e0) */
typedef struct sc_road_border_overlay_t {
    uint32_t _pad_00;    /* +0x00 */
    uint32_t _pad_04;    /* +0x04 */
    uint32_t bucket_va;  /* +0x08 sc_road_graphics_bucket_t* (s0=24B, cap=4095, IB=9830) */
    uint8_t  dirty_0c;   /* +0x0c cleared to 0 after P124 draw at 0x0067f718 */
    uint8_t  _pad_0d[3];
} sc_road_border_overlay_t;
_Static_assert(sizeof(sc_road_border_overlay_t) == 0x10u, "border_overlay size");

#endif /* SC2013_RW_GUEST_LAYOUTS_ROADS_H */
