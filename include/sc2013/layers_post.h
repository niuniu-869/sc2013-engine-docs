#ifndef SC2013_RW_GUEST_LAYOUTS_LAYERS_POST_H
#define SC2013_RW_GUEST_LAYOUTS_LAYERS_POST_H

/*
 * Guest memory layouts, VAs, and enums for SimCity 2013 render script (SCMain),
 * layer manager, post-processing chain, and shader parameter slot system.
 *
 * Sources of truth:
 *   - SimCity (2013) Windows x86 EA App retail 10.3.6.0
 *     (ImageBase 0x00400000, SizeOfImage 0x00C6E000, TimeDateStamp 0x69EBFE4D)
 *   - SimCity_App.package (T=0x0469a3f7, G=0x40212002/04/05, I=0x00000003)
 *
 * Pure layout, VA, and enum header (no runtime logic).
 */

#include <stddef.h>
#include <stdint.h>

/* ============================================================================
 * 1. DBPF Resource System Keys (SimCity_App.package)
 * ============================================================================ */
#define LP_DBPF_TYPE_SHADER_SYSTEM          0x0469a3f7u
#define LP_DBPF_GROUP_TABLE_VA              0x00dea3e0u /* [this+0x288] != 2 -> D3D9, == 2 -> alt/GL */
#define LP_DBPF_GROUP_D3D9_META             0x40212000u
#define LP_DBPF_GROUP_D3D9_FRAGMENTS        0x40212002u /* HLSL ShaderFragments */
#define LP_DBPF_GROUP_D3D9_COMPILED_SHADERS 0x40212004u /* 2,261 DXSO + ShaderDataRef tables */
#define LP_DBPF_GROUP_D3D9_RENDERSCRIPT     0x40212005u /* Active SCMain (I=3, id=0xd72255f8, ver=0x0d) */
#define LP_DBPF_GROUP_ALT_META              0x40212010u
#define LP_DBPF_GROUP_ALT_FRAGMENTS         0x40212012u
#define LP_DBPF_GROUP_ALT_COMPILED_SHADERS  0x40212014u
#define LP_DBPF_GROUP_ALT_RENDERSCRIPT      0x40212015u
#define LP_SCMAIN_SCRIPT_ID                 0xd72255f8u
#define LP_SCMAIN_BYTECODE_VERSION          0x0du
#define LP_SCMAIN_RESOURCE_KEY_WIRE_BYTES   16u         /* 4 x BE uint32 (0x0092e980) */

/* ============================================================================
 * 2. Top-Level SCMain Layer IDs (lowercase FNV-1)
 * ============================================================================ */
#define LP_LAYER_CITY_ROOT                  0x4ccfb6f1u /* City frame root */
#define LP_LAYER_CITY_MAIN_SCENE            0x2492c2a6u /* Core 3D + Water FFT + Post (via temporalAA/noTemporalAA) */
#define LP_LAYER_CITY_WORLD_UI_PRESENT      0xd828de6du /* World UI alerts (P135) + BackBuffer blit + UI (P136) */
#define LP_LAYER_UI_OVERLAY                 0x4b07ff08u /* EAWebKit UI overlay + cursor */
#define LP_LAYER_DEBUG_OVERLAY              0x6d50021bu /* Debug visualization overlay */
#define LP_LAYER_REGION_ROOT                0x471fb4a7u /* Region view root */
#define LP_LAYER_WATER_FFT                  0x38773a8eu /* 85-pass Water FFT (P039..P123) */
#define LP_LAYER_UI_WORLD_EFFECTS           0xa2b09ff5u /* Sub-layer inside 0xd828de6d (P135) */
#define LP_LAYER_UI_WORLD_ALERTS            0x0c3eaf0eu /* 3D alertInfo billboards (P135) */

/* ============================================================================
 * 3. Guest Vtables & Function VAs (cScriptRenderer, SC::cLayerManager, Shaders)
 * ============================================================================ */
#define LP_VTABLE_SCRIPT_RENDERER_PRI       0x00d02e88u /* cScriptRenderer +0x00 */
#define LP_VTABLE_SCRIPT_RENDERER_SEC       0x00d02e78u /* cScriptRenderer +0x04 */
#define LP_VA_SCRIPT_RENDERER_CTOR          0x0048b6a0u /* sizeof = 0xd4 */
#define LP_VA_SCRIPT_RENDERER_FACTORY       0x0048ba60u /* allocates 0xd4 */
#define LP_VA_SCRIPT_RENDERER_DRAW_LAYER    0x0048a580u /* DrawLayer(layerId, ...) */
#define LP_VA_SCRIPT_RENDERER_WRITE         0x00487460u /* bytecode serializer */
#define LP_VA_SCRIPT_RENDERER_READ          0x0048c640u /* bytecode deserializer */
#define LP_VA_SCRIPT_RENDERER_UPDATE_FLAGS  0x0048bb00u /* UpdateFlagConditions */
#define LP_VA_SCRIPT_RENDERER_RESET_FLAGS   0x0048c200u /* ResetFlagsToDefaults */
#define LP_VA_SCRIPT_RENDERER_JT_READ       0x0048d968u /* 17-entry jump table (op 0x00..0x10) */
#define LP_VA_SCRIPT_RENDERER_JT_WRITE      0x00487f64u /* 17-entry jump table (op 0x00..0x10) */
#define LP_VA_SCRIPT_RENDERER_JT_DRAW       0x0048afb4u /* 17-entry jump table (op 0x00..0x10) */
#define LP_VA_SHADER_GROUP_SELECT_A         0x004f4173u
#define LP_VA_SHADER_GROUP_SELECT_B         0x004f3f8cu

#define LP_RTTI_TD_LAYER_MANAGER            0x00dfdf94u /* SC::cLayerManager */
#define LP_VTABLE_LAYER_MANAGER_00          0x00d25158u /* SC::cLayerManager +0x00 */
#define LP_VTABLE_LAYER_MANAGER_04          0x00d250acu /* SC::cLayerManager +0x04 */
#define LP_VTABLE_LAYER_MANAGER_08          0x00d250a0u /* SC::cLayerManager +0x08 */
#define LP_VTABLE_LAYER_MANAGER_18          0x00d2508cu /* SC::cLayerManager +0x18 */
#define LP_VA_LAYER_MANAGER_CTOR            0x006affe0u /* alloc site 0x00635a3d, push 0x1bd8 */
#define LP_VA_LAYER_MANAGER_DTOR            0x006acf00u /* scalar deleting dtor 0x006b05a0 */
#define LP_SIZEOF_LAYER_MANAGER             0x1bd8u

/* Shader parameter slot system & flusher VAs */
#define LP_VA_SHADER_COMMIT_CONST_F         0x00422ef0u /* cdecl(const float* data, u32 startReg, u32 vec4Cnt, u32 isVS) */
#define LP_VA_SHADER_SET_PARAM_SLOT         0x00425160u /* RenderStateCache::SetParamSlot(slot, val, forceDirty) */
#define LP_VA_SHADER_GET_PARAM_SLOT         0x004232f0u /* GetParamSlot(slot) -> g_ParamValues[slot] */
#define LP_VA_SHADER_REGISTER_DATA          0x004272b0u /* RegisterShaderData(slot, bytes, fn_up, fn_b, fn_c, cached) */
#define LP_VA_SHADER_INIT_DATA_START        0x00427520u /* direct init block 0x00427520..0x00428170 */
#define LP_VA_SHADER_REPLAY_PREINIT         0x00428180u /* replays deferred queue [0x00e54c9c] */
#define LP_VA_SHADER_FLUSH_PS               0x00546cf0u /* cdecl(u32 dirtyMask, u8 forceAll) */
#define LP_VA_SHADER_FLUSH_VS               0x005498f0u /* cdecl(u32 dirtyMask, u8 forceAll) */

/* Shader parameter global table VAs */
#define LP_VA_ACTIVE_PS_PTR                 0x00e7d658u /* LpCompiledShaderGuest* g_ActivePixelShader */
#define LP_VA_ACTIVE_VS_PTR                 0x00e998e4u /* LpCompiledShaderGuest* g_ActiveVertexShader */
#define LP_VA_SHADER_DATA_TABLE             0x00e5cf30u /* LpShaderDataEntryGuest[0x300], stride 0x14 */
#define LP_VA_SHADER_DATA_TABLE_FN_UPLOAD   0x00e5cf40u /* &g_ShaderDataTable[0].fn_upload */
#define LP_VA_SHADER_DATA_CACHED_FLAGS      0x00e53c20u /* uint8_t[0x300] */
#define LP_VA_SHADER_DATA_BYTE_SIZES        0x00e53f20u /* uint32_t[0x300] */
#define LP_VA_SHADER_SCOPE_SAVE_STACK       0x00e53020u
#define LP_VA_SHADER_SCOPE_SAVE_DEPTH       0x00e54b20u
#define LP_VA_SHADER_INIT_DONE_FLAG         0x00e54b24u /* uint8_t */
#define LP_VA_SHADER_PREINIT_QUEUE_PTR      0x00e54c9cu
#define LP_VA_SHADER_DIRTY_BITMASK          0x00e71448u /* uint32_t[0x40] per-slot dirty bits (slot>>5, 1<<(slot&31)) */
#define LP_VA_SHADER_VALUE_TABLE            0x00e71548u /* uint32_t[0x300+] raw value/pointer slots */
#define LP_VA_SHADER_GLOBAL_DIRTY_MASK      0x00e73ddcu /* uint32_t global dirty bitmask */
#define LP_VA_SHADER_ZERO_VECTOR_POOL       0x00e52f04u
#define LP_VA_MATERIAL_COLOR_VEC            0x00e738c4u /* float[4] read by 0x00423b60 (slot 0x0022 materialColor) */
#define LP_VA_ACTIVE_VIEWER_INNER_PTR       0x00e739b4u /* +0x30 eye, +0x40 target, +0x70 near, +0x74 far */
#define LP_VA_WORLD_MATRIX_PTR              0x00e73eecu /* float(*)[16] g_WorldMatPtr */
#define LP_VA_SEM_VIEWPROJ_T                0x00e73de0u
#define LP_VA_SEM_VIEWPROJ                  0x00e73e20u
#define LP_VA_SEM_PROJ                      0x00e73e60u
#define LP_VA_SEM_VIEW                      0x00e73ea0u
#define LP_SHADER_DATA_SLOT_CAPACITY        0x300u
#define LP_SHADER_MAX_BINDINGS_PER_STAGE    32u

/* Key post-process & callback VAs */
#define LP_VA_DOF_UPDATE                    0x0078b8c0u /* SC::cGameCameraBaseModule::UpdateDoF -> slot 0x02a5 */
#define LP_VA_DRAW_MOTION_BLUR              0x0082bf40u /* cGraphicsMotionBlur::DrawMotionBlur */
#define LP_VA_TEMPORAL_AA_IMPL              0x00680080u /* called by callback temporalAA (0x00681370) */

/* RCQ replay constant handlers */
#define LP_VA_RCQ_HANDLER_SET_VS_CONST_F    0x0047af70u /* RCQ opcode 0x35 */
#define LP_VA_RCQ_HANDLER_SET_PS_CONST_F    0x0047b0e0u /* RCQ opcode 0x38 */

/* ============================================================================
 * 4. Dirty Mask Bits (ShaderDataRefGuest::dirty_mask)
 * ============================================================================ */
typedef enum LpDirtyMaskBit {
    LP_DIRTY_WORLD_TRANSFORM   = 0x00000001u,
    LP_DIRTY_CUSTOM_PARAM_SLOT = 0x00000008u, /* triggers per-slot bit check in 0x00e71448 */
    LP_DIRTY_MATERIAL_COLOR    = 0x00000010u,
    LP_DIRTY_AMBIENT           = 0x00000020u,
    LP_DIRTY_LIGHTS_MASK       = 0x00003fc0u,
    LP_DIRTY_CAMERA            = 0x00004000u,
    LP_DIRTY_ALWAYS_PER_DRAW   = 0x000ffffdu,
    LP_DIRTY_SAMPLER           = 0x00400000u
} LpDirtyMaskBit;

/* ============================================================================
 * 5. DXVK D3D9SpecData::alphaPrecision Encoding (sm3_converter.cpp)
 * ============================================================================ */
/* DXVK dxbc-spirv sm3/sm3_converter.cpp (lines 2303-2349):
 * alphaPrecision encodes (accuracy_bits - 8), NOT literal bit width. */
typedef enum LpDxvkAlphaPrecisionEnc {
    LP_DXVK_ALPHA_PREC_UNORM8  = 0u,  /* 8-bit UNORM  (alphaFactor = 255.0) */
    LP_DXVK_ALPHA_PREC_UNORM16 = 8u,  /* 16-bit UNORM */
    LP_DXVK_ALPHA_PREC_FLOAT   = 15u  /* floating-point RT0 */
} LpDxvkAlphaPrecisionEnc;

/* ============================================================================
 * 6. RenderScript Bytecode Opcodes (version 0x0d, 17 ops: 0x00..0x10)
 * ============================================================================ */
typedef enum LpScriptOp {
    LP_SCOP_IF                       = 0x00u,
    LP_SCOP_ENDIF                    = 0x01u,
    LP_SCOP_SET_RENDER_TARGET        = 0x02u,
    LP_SCOP_BIND_TEXTURE_RT          = 0x03u,
    LP_SCOP_CLEAR                    = 0x04u,
    LP_SCOP_CALLBACK                 = 0x05u,
    LP_SCOP_CALL_VIEWER_LAYER        = 0x06u,
    LP_SCOP_SET_MATERIAL_OVERRIDE    = 0x07u,
    LP_SCOP_SET_RENDER_FLAGS         = 0x08u,
    LP_SCOP_DRAW_QUAD                = 0x09u,
    LP_SCOP_SET_STATE_0A             = 0x0au,
    LP_SCOP_SET_SHADER_PARAM_F4      = 0x0bu,
    LP_SCOP_COPY_RT                  = 0x0cu,
    LP_SCOP_CALL_LAYER               = 0x0du,
    LP_SCOP_CALL_LAYER_EX            = 0x0eu,
    LP_SCOP_DEBUG_MARKER             = 0x0fu,
    LP_SCOP_SWAP_RT                  = 0x10u
} LpScriptOp;

/* ============================================================================
 * 7. Guest Struct Layouts (32-bit x86 pointers represented as uint32_t VAs)
 * ============================================================================ */

/* eastl::vector<T> prefix (32-bit guest, 12 bytes without trailing allocator) */
typedef struct LpEastlVector32 {
    uint32_t begin_va;  /* +0x00 */
    uint32_t end_va;    /* +0x04 */
    uint32_t cap_va;    /* +0x08 */
} LpEastlVector32;
_Static_assert(sizeof(LpEastlVector32) == 0x0cu, "LpEastlVector32 size");

/* cScriptRenderer (ctor 0x0048b6a0, alloc 0x0048ba60, sizeof = 0xd4) */
typedef struct LpScriptRendererGuest {
    uint32_t        vtable_pri_va;        /* +0x00 = 0x00d02e88 */
    uint32_t        vtable_sec_va;        /* +0x04 = 0x00d02e78 */
    uint32_t        ref_count;            /* +0x08 */
    LpEastlVector32 name_str;             /* +0x0c eastl::string (init 7-char @ 0x00cfa638) */
    uint32_t        name_alloc;           /* +0x18 */
    LpEastlVector32 vec_1c;               /* +0x1c */
    uint32_t        alloc_28;             /* +0x28 */
    LpEastlVector32 layers_vec;           /* +0x2c vector<ScriptLayerEntry>; cmd stride 0x8c at +0x08 */
    uint32_t        pad_38[2];            /* +0x38 */
    LpEastlVector32 vec_40;               /* +0x40 */
    uint32_t        alloc_4c;             /* +0x4c */
    LpEastlVector32 vec_50;               /* +0x50 */
    uint32_t        alloc_5c;             /* +0x5c */
    LpEastlVector32 flags_meta_vec;       /* +0x60 vector<ScriptFlagEntry>, element stride = 0x18 (24 B) */
    uint32_t        pad_6c[2];            /* +0x6c */
    uint32_t        map_buckets_va;       /* +0x74 init 0x00e15558 */
    uint32_t        map_bucket_count;     /* +0x78 init 1 */
    uint32_t        map_elem_count;       /* +0x7c init 0 */
    float           map_max_load_factor;  /* +0x80 init 1.0f (0x00d84cdc) */
    float           map_growth_factor;    /* +0x84 init [0x00cf850c] */
    uint32_t        map_next_resize;      /* +0x88 init 0 */
    uint32_t        pad_8c;               /* +0x8c */
    uint8_t         flags_dirty;          /* +0x90 triggers 0x0048b7d0(1) in UpdateFlagConditions */
    uint8_t         pad_91[11];           /* +0x91 */
    uint32_t        field_9c;             /* +0x9c */
    LpEastlVector32 flag_bits_words;      /* +0xa0 eastl::bitvector<uint32_t> active bool flags (77 bits -> 3 dwords) */
    uint32_t        flag_bits_alloc;      /* +0xac */
    uint32_t        flag_bits_unused_tail;/* +0xb0 (word_count * 32) - n_flags */
    uint32_t        field_b4;             /* +0xb4 */
    uint32_t        field_b8;             /* +0xb8 */
    uint32_t        field_bc;             /* +0xbc */
    uint32_t        pad_c0;               /* +0xc0 */
    LpEastlVector32 vec_c4;               /* +0xc4 */
    uint32_t        alloc_d0;             /* +0xd0 */
} LpScriptRendererGuest;
_Static_assert(offsetof(LpScriptRendererGuest, layers_vec) == 0x2cu, "layers_vec offset");
_Static_assert(offsetof(LpScriptRendererGuest, flags_meta_vec) == 0x60u, "flags_meta_vec offset");
_Static_assert(offsetof(LpScriptRendererGuest, flags_dirty) == 0x90u, "flags_dirty offset");
_Static_assert(offsetof(LpScriptRendererGuest, flag_bits_words) == 0xa0u, "flag_bits_words offset");
_Static_assert(offsetof(LpScriptRendererGuest, flag_bits_unused_tail) == 0xb0u, "flag_bits_unused_tail offset");
_Static_assert(sizeof(LpScriptRendererGuest) == 0xd4u, "cScriptRenderer size");

#define LP_SCRIPT_FLAG_ENTRY_STRIDE         0x18u /* 24 B (ResetFlagsToDefaults 0x0048c200) */
#define LP_SCRIPT_LAYER_CMD_STRIDE          0x8cu /* 140 B (UpdateFlagConditions 0x0048bb00) */

/* SC::cLayerManager known header prefix (ctor 0x006affe0, dtor 0x006acf00, sizeof = 0x1bd8) */
typedef struct LpLayerManagerPrefixGuest {
    uint32_t vtable_00_va; /* +0x00 = 0x00d25158 */
    uint32_t vtable_04_va; /* +0x04 = 0x00d250ac */
    uint32_t vtable_08_va; /* +0x08 = 0x00d250a0 */
    uint32_t pad_0c[3];    /* +0x0c */
    uint32_t vtable_18_va; /* +0x18 = 0x00d2508c */
} LpLayerManagerPrefixGuest;
_Static_assert(offsetof(LpLayerManagerPrefixGuest, vtable_18_va) == 0x18u, "vtable_18_va offset");
_Static_assert(sizeof(LpLayerManagerPrefixGuest) == 0x1cu, "LpLayerManagerPrefixGuest size");

/* g_ShaderDataTable entry @ 0x00e5cf30 + slot_id * 0x14 */
typedef struct LpShaderDataEntryGuest {
    uint16_t slot_id;      /* +0x00 */
    uint16_t pad_02;       /* +0x02 */
    uint32_t fn_b_va;      /* +0x04 secondary callback */
    uint32_t fn_c_va;      /* +0x08 */
    uint32_t fn_c2_va;     /* +0x0c */
    uint32_t fn_upload_va; /* +0x10 cdecl(u32 startReg, u32 regCount, u32 isVS) */
} LpShaderDataEntryGuest;
_Static_assert(offsetof(LpShaderDataEntryGuest, fn_upload_va) == 0x10u, "fn_upload_va offset");
_Static_assert(sizeof(LpShaderDataEntryGuest) == 0x14u, "LpShaderDataEntryGuest size");

/* ShaderDataRef wire entry in G40212004 (13 bytes, big-endian, packed) */
#define LP_SHADER_DATA_REF_WIRE_BYTES       13u

/* ShaderDataRefGuest read by PS/VS flushers (0x00546cf0 / 0x005498f0) */
typedef struct LpShaderDataRefGuest {
    uint32_t pad_00[4];     /* +0x00..+0x0f header / ref / name */
    uint16_t slot_id;       /* +0x10 index into g_ShaderDataTable */
    uint16_t dirty_slot_id; /* +0x12 bit index into g_DirtyBitmask (0x00e71448) */
    uint16_t reg_count;     /* +0x14 declared float4 register count */
    uint16_t pad_16;        /* +0x16 */
    uint32_t dirty_mask;    /* +0x18 bitmask tested against frame/draw dirty flags */
} LpShaderDataRefGuest;
_Static_assert(offsetof(LpShaderDataRefGuest, slot_id) == 0x10u, "slot_id offset");
_Static_assert(offsetof(LpShaderDataRefGuest, dirty_slot_id) == 0x12u, "dirty_slot_id offset");
_Static_assert(offsetof(LpShaderDataRefGuest, reg_count) == 0x14u, "reg_count offset");
_Static_assert(offsetof(LpShaderDataRefGuest, dirty_mask) == 0x18u, "dirty_mask offset");
_Static_assert(sizeof(LpShaderDataRefGuest) == 0x1cu, "LpShaderDataRefGuest size");

/* CompiledShaderGuest (pointed to by [0x00e7d658] PS and [0x00e998e4] VS) */
typedef struct LpCompiledShaderGuest {
    uint8_t  pad_00[0x48];          /* +0x00..+0x47 */
    int32_t  binding_count;         /* +0x48 number of ShaderDataRef entries (<= 32) */
    uint32_t binding_ref_vas[32];   /* +0x4c..+0xcb LpShaderDataRefGuest* array */
    uint32_t start_regs[32];        /* +0xcc..+0x14b float4 base register c[N] */
    uint32_t union_dirty_mask;      /* +0x14c bitwise OR of all binding dirty_mask */
} LpCompiledShaderGuest;
_Static_assert(offsetof(LpCompiledShaderGuest, binding_count) == 0x48u, "binding_count offset");
_Static_assert(offsetof(LpCompiledShaderGuest, binding_ref_vas) == 0x4cu, "binding_ref_vas offset");
_Static_assert(offsetof(LpCompiledShaderGuest, start_regs) == 0xccu, "start_regs offset");
_Static_assert(offsetof(LpCompiledShaderGuest, union_dirty_mask) == 0x14cu, "union_dirty_mask offset");
_Static_assert(sizeof(LpCompiledShaderGuest) == 0x150u, "LpCompiledShaderGuest size");

/* Active viewer inner struct prefix (pointed to by [0x00e739b4]) */
typedef struct LpViewerInnerPrefixGuest {
    uint8_t pad_00[0x30]; /* +0x00..+0x2f */
    float   eye_xyz[3];   /* +0x30 */
    float   pad_3c;       /* +0x3c */
    float   target_xyz[3];/* +0x40 */
    uint8_t pad_4c[0x24]; /* +0x4c..+0x6f */
    float   near_plane;   /* +0x70 read by slots 0x002e (nearFar) & 0x0222 (cameraParams) */
    float   far_plane;    /* +0x74 read by slots 0x002e (nearFar) & 0x0222 (cameraParams) */
} LpViewerInnerPrefixGuest;
_Static_assert(offsetof(LpViewerInnerPrefixGuest, eye_xyz) == 0x30u, "eye_xyz offset");
_Static_assert(offsetof(LpViewerInnerPrefixGuest, target_xyz) == 0x40u, "target_xyz offset");
_Static_assert(offsetof(LpViewerInnerPrefixGuest, near_plane) == 0x70u, "near_plane offset");
_Static_assert(offsetof(LpViewerInnerPrefixGuest, far_plane) == 0x74u, "far_plane offset");

/* ============================================================================
 * 8. All 45 Verified SCMain Layer Callback Guest VAs
 * ============================================================================ */
#define LP_CB_NOTEMPORALAA                       0x00474980u /* noTemporalAA */
#define LP_CB_IMPOSTOROFFSCREEN                  0x0067df30u /* ImpostorOffscreen */
#define LP_CB_IMPOSTORSPRITES                    0x0067df50u /* ImpostorSprites */
#define LP_CB_SCDECALS                           0x0067df70u /* scDecals */
#define LP_CB_RENDERGLOBALSHADOWS                0x0067df90u /* RenderGlobalShadows */
#define LP_CB_RENDERCLOUDSHADOWS                 0x0067dfb0u /* RenderCloudShadows */
#define LP_CB_APPLYGLOBALSHADOWS                 0x0067dfd0u /* ApplyGlobalShadows */
#define LP_CB_RENDERLOCALLIGHTS                  0x0067e010u /* RenderLocalLights */
#define LP_CB_DEBUGDRAWLIGHTS                    0x0067e030u /* DebugDrawLights */
#define LP_CB_BEGINCLUT                          0x0067e730u /* BeginCLUT */
#define LP_CB_TEMPORALAA                         0x00681370u /* temporalAA */
#define LP_CB_TEXTUREREFLECTIONMAP               0x00681390u /* textureReflectionMap end=0x0067e750 */
#define LP_CB_PATHSTOPDOWN                       0x006830c0u /* pathsTopDown */
#define LP_CB_REGIONDECALS                       0x006baf10u /* regionDecals */
#define LP_CB_UNITIMPOSTOROFFSCREEN              0x006bb3c0u /* UnitImpostorOffscreen */
#define LP_CB_UNITIMPOSTORPARTICLES              0x006bb3e0u /* UnitImpostorParticles */
#define LP_CB_REGIONCITYPATHS                    0x006bb400u /* regionCityPaths */
#define LP_CB_REGIONCITYTOPDOWNTEXTURE           0x006bb420u /* regionCityTopDownTexture */
#define LP_CB_CAMERAUIDRAW                       0x006d3c60u /* cameraUIDraw */
#define LP_CB_LOTPREVIEWTOPDOWN                  0x006d49c0u /* lotPreviewTopDown */
#define LP_CB_CAPTURESCREEN                      0x00792170u /* captureScreen */
#define LP_CB_CAPTURESCREENNOUI                  0x007921c0u /* captureScreenNoUI */
#define LP_CB_PATHHIGHLIGHT                      0x0080cf60u /* PathHighlight */
#define LP_CB_UNITZONES                          0x0080cf90u /* UnitZones */
#define LP_CB_COMBINEECOMAPSFORLAYERS            0x0080cfc0u /* combineEcoMapsForLayers */
#define LP_CB_TRAFFICOVERLAY                     0x0080f760u /* TrafficOverlay */
#define LP_CB_TRADEARROWS                        0x0080f790u /* TradeArrows */
#define LP_CB_PATHDISTANCE                       0x00816970u /* PathDistance */
#define LP_CB_PIPEOVERLAY                        0x00816a70u /* PipeOverlay */
#define LP_CB_BARGRAPHS                          0x00816e50u /* BarGraphs */
#define LP_CB_DRAWMOTIONBLUR                     0x0082c130u /* DrawMotionBlur */
#define LP_CB_UPDATEMOTIONBLUR                   0x0082c290u /* UpdateMotionBlur */
#define LP_CB_RADIALVISUALIZATION                0x00832c20u /* RadialVisualization */
#define LP_CB_RADIALVISUALIZATIONMIN             0x00833970u /* RadialVisualizationMin */
#define LP_CB_UIBLURBACKGROUND                   0x00a3cd30u /* uiBlurBackground */
#define LP_CB_ECOMAPCOMBINER                     0x00be3c70u /* EcoMapCombiner */
#define LP_CB_WATERINITFFT                       0x00be3c90u /* WaterInitFFT */
#define LP_CB_WATERFFTX                          0x00be3cc0u /* WaterFFTX */
#define LP_CB_WATERFFTY                          0x00be3cf0u /* WaterFFTY */
#define LP_CB_WATERHEIGHT                        0x00be3d20u /* WaterHeight */
#define LP_CB_WATERCHOPPY                        0x00be3d50u /* WaterChoppy */
#define LP_CB_WATERNORMALS                       0x00be3d80u /* WaterNormals */
#define LP_CB_BINDCURRENTHEIGHTMAP               0x00c02740u /* bindCurrentHeightMap end=0x00c02760 */
#define LP_CB_BINDCURRENTHEIGHTMAPASTARGET       0x00c02780u /* bindCurrentHeightMapAsTarget end=0x00c027a0 */
#define LP_CB_GENERATETERRAINGRASSBILLBOARDS     0x00c0ea40u /* generateTerrainGrassBillboards */

/* ============================================================================
 * 9. SCMain 77 Boolean Flag Indices (G=0x40212005, I=3)
 * ============================================================================ */
#define LP_SCMAIN_FLAG_COUNT                77u
typedef enum LpScMainFlagIndex {
    LP_FLAG_TESTNEWTREERENDERING                 =  0, /* default=1 hash=0x8d968b0f */
    LP_FLAG_CHROMAKEY                            =  1, /* default=0 hash=0xfddb020c */
    LP_FLAG_TERRAINAVAILABLE                     =  2, /* default=0 hash=0x897c9ed1 */
    LP_FLAG_GRASS                                =  3, /* default=1 hash=0xfd3d2ed9 */
    LP_FLAG_PATHS                                =  4, /* default=1 hash=0xad52d3eb */
    LP_FLAG_BATCHEDMODELS                        =  5, /* default=1 hash=0xbe6e4e46 */
    LP_FLAG_TERRAIN                              =  6, /* default=1 hash=0x151db008 */
    LP_FLAG_TERRAINSKIRT                         =  7, /* default=1 hash=0x1b9a4521 */
    LP_FLAG_TERRAINSHADOWS                       =  8, /* default=1 hash=0xce0d0e0f */
    LP_FLAG_WATER                                =  9, /* default=0 hash=0x9e3c3dfa */
    LP_FLAG_WATERHD                              = 10, /* default=1 hash=0x8c331a76 */
    LP_FLAG_IMPOSTORS                            = 11, /* default=1 hash=0x7f036d65 */
    LP_FLAG_IMPOSTORSHADOWS                      = 12, /* default=1 hash=0xc1f8a665 */
    LP_FLAG_CITYIMPOSTORS                        = 13, /* default=1 hash=0x9dbafa2a */
    LP_FLAG_LOTS                                 = 14, /* default=1 hash=0x122fc661 */
    LP_FLAG_SHADOWS                              = 15, /* default=1 hash=0x10af8414 */
    LP_FLAG_FOREST                               = 16, /* default=1 hash=0x1d52be3e */
    LP_FLAG_DECALS                               = 17, /* default=1 hash=0xab25eddb */
    LP_FLAG_ATMOSPHERICS                         = 18, /* default=1 hash=0xc99de647 */
    LP_FLAG_DOF                                  = 19, /* default=1 hash=0x20953c2c */
    LP_FLAG_MOTIONBLUR                           = 20, /* default=1 hash=0x14b0c0c8 */
    LP_FLAG_BLOOM                                = 21, /* default=1 hash=0xea8341e2 */
    LP_FLAG_TONEMAP                              = 22, /* default=1 hash=0xeff5dfe9 */
    LP_FLAG_CLUT                                 = 23, /* default=1 hash=0xf2bf0633 */
    LP_FLAG_FXAA                                 = 24, /* default=1 hash=0xb687cd69 */
    LP_FLAG_TEMPORALSSAA                         = 25, /* default=1 hash=0x1009665f */
    LP_FLAG_SHOWHIGHLIGHT                        = 26, /* default=1 hash=0x816aeffa */
    LP_FLAG_UI3DTONEMAP                          = 27, /* default=0 hash=0x2785ddcc */
    LP_FLAG_UIBLURBACKGROUND                     = 28, /* default=1 hash=0x21883274 */
    LP_FLAG_WATERFFTCALC                         = 29, /* default=1 hash=0x4d071a95 */
    LP_FLAG_BLURSELECTION                        = 30, /* default=0 hash=0xe64cc174 */
    LP_FLAG_ATMHALF                              = 31, /* default=0 hash=0x58d8ec0c */
    LP_FLAG_DEBUGDEPTH                           = 32, /* default=0 hash=0x4063fd0d */
    LP_FLAG_DEBUGNORMAL                          = 33, /* default=0 hash=0x1b622aff */
    LP_FLAG_DEBUGHDRCOLOR                        = 34, /* default=0 hash=0x10977d4d */
    LP_FLAG_DEBUGWATERREFRACTION                 = 35, /* default=0 hash=0x9bccb5c2 */
    LP_FLAG_DEBUGWATERFFT                        = 36, /* default=0 hash=0x7edf4615 */
    LP_FLAG_DEBUGGRASS                           = 37, /* default=0 hash=0x6e486444 */
    LP_FLAG_DEBUGDIFFUSE                         = 38, /* default=0 hash=0xf62bfae4 */
    LP_FLAG_DEBUGSPEC                            = 39, /* default=0 hash=0x498d3663 */
    LP_FLAG_DEBUGCOMBO                           = 40, /* default=0 hash=0x97fd7438 */
    LP_FLAG_DRAWDEBUGLIGHTS                      = 41, /* default=0 hash=0x522b2967 */
    LP_FLAG_DEBUGSHADOWMAP                       = 42, /* default=0 hash=0xd1cc0fa8 */
    LP_FLAG_DEBUGLIGHTSCALAR                     = 43, /* default=0 hash=0x315cf836 */
    LP_FLAG_DEBUGIMPOSTORS                       = 44, /* default=0 hash=0xad3af12c */
    LP_FLAG_DEBUGIMPOSTORSFULLSCREEN             = 45, /* default=0 hash=0xa0779c5f */
    LP_FLAG_DEBUGUNITIMPOSTORS                   = 46, /* default=0 hash=0x50995d62 */
    LP_FLAG_DEBUGUNITIMPOSTORSFULLSCREEN         = 47, /* default=0 hash=0x791a1111 */
    LP_FLAG_DEBUGLOWRESPARTICLES                 = 48, /* default=0 hash=0x1a40c2cf */
    LP_FLAG_DEBUGCOMBINERANDMASK                 = 49, /* default=0 hash=0x0d244c84 */
    LP_FLAG_DEBUGREGIONCITYPATHS                 = 50, /* default=0 hash=0x330b63ed */
    LP_FLAG_DEBUGGAMMA                           = 51, /* default=0 hash=0xacbe019d */
    LP_FLAG_DEBUGDOF                             = 52, /* default=0 hash=0xe3f7ee15 */
    LP_FLAG_DEBUGSELECTION                       = 53, /* default=0 hash=0x80c9f4d8 */
    LP_FLAG_DEBUGTERRAINMASK3D                   = 54, /* default=0 hash=0x314ff09c */
    LP_FLAG_CONFIGDOF                            = 55, /* default=1 hash=0x3d07c3ca */
    LP_FLAG_CONFIGADAPTIVEDOF                    = 56, /* default=1 hash=0x5f487ac8 */
    LP_FLAG_CONFIGADAPTIVEDOFHQ                  = 57, /* default=0 hash=0x1ccd6d61 */
    LP_FLAG_CONFIGATMOSPHERICS                   = 58, /* default=1 hash=0xba66584d */
    LP_FLAG_CONFIGBLOOM                          = 59, /* default=1 hash=0x2900dd1c */
    LP_FLAG_CONFIGTONEMAP                        = 60, /* default=1 hash=0x4a90c3c7 */
    LP_FLAG_CONFIGCLUT                           = 61, /* default=0 hash=0x0160b2b1 */
    LP_FLAG_CONFIGFXAA                           = 62, /* default=0 hash=0xb5658a1f */
    LP_FLAG_CONFIGCASCADEDSHADOWS                = 63, /* default=1 hash=0x13452fe8 */
    LP_FLAG_CONFIGEFFECTSSHADOWS                 = 64, /* default=1 hash=0x8726f04a */
    LP_FLAG_CONFIGCLOUDSHADOWS                   = 65, /* default=1 hash=0x480fa1c5 */
    LP_FLAG_CONFIGAOSHADOWS                      = 66, /* default=1 hash=0xc26f4fc6 */
    LP_FLAG_CONFIGAOTERRAINONTOWORLD             = 67, /* default=0 hash=0xdd412656 */
    LP_FLAG_CONFIGGRASS                          = 68, /* default=1 hash=0xd9bd0657 */
    LP_FLAG_CONFIGVOLUMETRICLIGHT                = 69, /* default=1 hash=0xc4545f29 */
    LP_FLAG_CONFIGCOLORBLINDMODE                 = 70, /* default=0 hash=0x8368c7e8 */
    LP_FLAG_CONFIGMOTIONBLUR                     = 71, /* default=1 hash=0xa1b65a1e */
    LP_FLAG_CODEDATALAYER                        = 72, /* default=0 hash=0x035f2971 */
    LP_FLAG_CODEDATALAYERMASK                    = 73, /* default=0 hash=0x2946bacd */
    LP_FLAG_CODEDATARADIALVIS                    = 74, /* default=0 hash=0xdcfb5353 */
    LP_FLAG_CODEGIGAPIXELCAPTURE                 = 75, /* default=0 hash=0xc29f99f0 */
    LP_FLAG_CODELOADINGSCREEN                    = 76 /* default=0 hash=0x68ea8cea */
} LpScMainFlagIndex;

/* ============================================================================
 * 10. SCMain 72 RenderTarget Indices (G=0x40212005, I=3; includes 6 alias RTs)
 * ============================================================================ */
#define LP_SCMAIN_RT_COUNT                  72u
typedef enum LpScMainRtIndex {
    LP_RT_HDRCOLOR2                              =  0, /* fmt=113 */
    LP_RT_HDRCOLORHALFRES                        =  1, /* fmt=113 */
    LP_RT_HDRQUARTERRES0                         =  2, /* fmt=113 */
    LP_RT_HDRQUARTERRES1                         =  3, /* fmt=113 */
    LP_RT_DOFBLURRED0                            =  4, /* fmt=21 */
    LP_RT_DOFBLURRED1                            =  5, /* fmt=21 */
    LP_RT_DOFMINI0                               =  6, /* fmt=21 */
    LP_RT_DOFMINI1                               =  7, /* fmt=21 */
    LP_RT_HDRCOLOR                               =  8, /* fmt=113 */
    LP_RT_LDRCOLOR                               =  9, /* fmt=21 */
    LP_RT_LDRCOLORPREVFRAME                      = 10, /* fmt=21 */
    LP_RT_LDRCOLORTEMP                           = 11, /* fmt=21 */
    LP_RT_DEPTHSURFACE                           = 12, /* fmt=75 */
    LP_RT_MOTIONBLURRT                           = 13, /* fmt=21 */
    LP_RT_DEPTH                                  = 14, /* fmt=21 */
    LP_RT_NORMAL                                 = 15, /* fmt=21 */
    LP_RT_DIFFUSE                                = 16, /* fmt=113 */
    LP_RT_SHADOWMAPDEPTHRT                       = 17, /* fmt=75 */
    LP_RT_SHADOWMAPCOLORRT                       = 18, /* fmt=21 */
    LP_RT_LIGHTSCALAR                            = 19, /* fmt=21 */
    LP_RT_PARTICLELOWRES                         = 20, /* fmt=113 alias->RT[1] HDRColorHalfRes */
    LP_RT_PARTICLELOWRESDEPTH                    = 21, /* fmt=21 */
    LP_RT_PARTICLELOWRESDEPTHSURFACE             = 22, /* fmt=75 */
    LP_RT_WATERREFRACTION                        = 23, /* fmt=113 alias->RT[1] HDRColorHalfRes */
    LP_RT_SELECTIONHIGHLIGHT                     = 24, /* fmt=21 */
    LP_RT_SELECTIONEDGE                          = 25, /* fmt=21 */
    LP_RT_SELECTIONDEPTH                         = 26, /* fmt=75 */
    LP_RT_COMBINEDECOMAPRT                       = 27, /* fmt=21 */
    LP_RT_COMBINEDCONTOURMAPRT                   = 28, /* fmt=21 */
    LP_RT_CONTROLMAPRT                           = 29, /* fmt=21 */
    LP_RT_CONTROLMAPRT2                          = 30, /* fmt=21 */
    LP_RT_CONTROLMAPDEPTH                        = 31, /* fmt=75 */
    LP_RT_CONTROLMAP4CPU                         = 32, /* fmt=21 */
    LP_RT_CONTROLMAPRT_MIP1                      = 33, /* fmt=21 */
    LP_RT_CONTROLMAPRT_MIP2                      = 34, /* fmt=21 */
    LP_RT_CONTROLMAPRT_MIP3                      = 35, /* fmt=21 */
    LP_RT_CONTROLMAPRT_MIP4                      = 36, /* fmt=21 */
    LP_RT_CONTROLMAPRT_MIP5                      = 37, /* fmt=21 */
    LP_RT_CONTROLMAPDEPTH_MIP1                   = 38, /* fmt=75 */
    LP_RT_CONTROLMAPDEPTH_MIP2                   = 39, /* fmt=75 */
    LP_RT_CONTROLMAPDEPTH_MIP3                   = 40, /* fmt=75 */
    LP_RT_DATAVISDEPTH                           = 41, /* fmt=75 */
    LP_RT_GRASSXYNORMALRT                        = 42, /* fmt=21 */
    LP_RT_GRASSXYCOLORRT                         = 43, /* fmt=21 */
    LP_RT_FFTA0                                  = 44, /* fmt=113 */
    LP_RT_FFTA1                                  = 45, /* fmt=113 */
    LP_RT_FFTA2                                  = 46, /* fmt=113 */
    LP_RT_FFTA3                                  = 47, /* fmt=113 */
    LP_RT_FFTA4                                  = 48, /* fmt=113 */
    LP_RT_FFTB0                                  = 49, /* fmt=113 */
    LP_RT_FFTB1                                  = 50, /* fmt=113 */
    LP_RT_FFTB2                                  = 51, /* fmt=113 */
    LP_RT_FFTB3                                  = 52, /* fmt=113 */
    LP_RT_FFTB4                                  = 53, /* fmt=113 */
    LP_RT_WATERHEIGHT                            = 54, /* fmt=114 */
    LP_RT_WATERNORMALS                           = 55, /* fmt=21 */
    LP_RT_WATERCHOPPY                            = 56, /* fmt=113 */
    LP_RT_SIMDIFFUSE                             = 57, /* fmt=21 */
    LP_RT_SIMNORMAL                              = 58, /* fmt=21 */
    LP_RT_SIMDEPTHSTENCIL                        = 59, /* fmt=75 */
    LP_RT_SIMSHADOWDIFFUSE                       = 60, /* fmt=21 */
    LP_RT_SIMSHADOWDEPTHSTENCIL                  = 61, /* fmt=75 */
    LP_RT_TOPDOWNIMPOSTORDIFFUSE                 = 62, /* fmt=21 alias->RT[27] combinedEcoMapRT */
    LP_RT_TOPDOWNIMPOSTORNORMAL                  = 63, /* fmt=21 */
    LP_RT_TOPDOWNIMPOSTORDEPTHSTENCIL            = 64, /* fmt=75 */
    LP_RT_UNITDIFFUSE                            = 65, /* fmt=21 */
    LP_RT_UNITNORMAL                             = 66, /* fmt=21 */
    LP_RT_UNITDEPTHSTENCIL                       = 67, /* fmt=75 */
    LP_RT_REGIONCITYROADS                        = 68, /* fmt=21 */
    LP_RT_UIBLURBACKGROUNDRT                     = 69, /* fmt=21 alias->RT[6] DOFMini0 */
    LP_RT_UIBLURBACKGROUNDRT2                    = 70, /* fmt=21 alias->RT[7] DOFMini1 */
    LP_RT_LIGHTINGFOG                            = 71 /* fmt=113 alias->RT[0] HDRColor2 */
} LpScMainRtIndex;

/* ============================================================================
 * 11. All 105 Shader-Referenced Parameter Slot IDs (G=0x40212004, I=3)
 * ============================================================================ */
#define LP_SHADER_REFERENCED_SLOT_COUNT     105u
typedef enum LpShaderParamSlot {
    LP_SLOT_SKINWEIGHTS                      = 0x0003u, /* inactive, fn=0x00423550 */
    LP_SLOT_SKINBONES                        = 0x0004u, /* active, fn=0x004234c0 */
    LP_SLOT_MODELTOCLIP                      = 0x0006u, /* active, fn=0x00423df0 [CAM] */
    LP_SLOT_MODELTOCAMERA                    = 0x0007u, /* active, fn=0x00423c70 [CAM] */
    LP_SLOT_MODELTOWORLD                     = 0x0008u, /* active, fn=0x00423b80 */
    LP_SLOT_WORLDTOCLIP                      = 0x000cu, /* active, fn=0x00424040 [CAM] */
    LP_SLOT_CAMERATOWORLD                    = 0x000du, /* active, fn=0x004240d0 [CAM] */
    LP_SLOT_WORLDTOCAMERA                    = 0x000eu, /* active, fn=0x00423f50 [CAM] */
    LP_SLOT_CAMERATOCLIP                     = 0x0012u, /* active, fn=0x00424200 [CAM] */
    LP_SLOT_MODELCAMERAPOSITION              = 0x001eu, /* inactive, fn=0x004243c0 [CAM] */
    LP_SLOT_WORLDCAMERAPOSITION              = 0x001fu, /* active, fn=0x00424500 [CAM] */
    LP_SLOT_MODELCAMERADIRECTION             = 0x0020u, /* active, fn=0x004245b0 [CAM] */
    LP_SLOT_WORLDCAMERADIRECTION             = 0x0021u, /* active, fn=0x00424680 [CAM] */
    LP_SLOT_MATERIALCOLOR                    = 0x0022u, /* active, fn=0x00423b60 */
    LP_SLOT_AMBIENT                          = 0x0023u, /* inactive, fn=0x00424f60 */
    LP_SLOT_PULSE                            = 0x0028u, /* inactive, fn=0x00426410 */
    LP_SLOT_WORLDTOMODEL                     = 0x002au, /* active, fn=0x00424290 */
    LP_SLOT_NEARFAR                          = 0x002eu, /* active, fn=0x00426470 [CAM] */
    LP_SLOT_OBJECTTYPECOLOR                  = 0x0202u, /* inactive, fn=0x00425660 */
    LP_SLOT_SCREENINFO                       = 0x0204u, /* active, fn=0x00425760 */
    LP_SLOT_MNOISESCALE                      = 0x0205u, /* inactive, fn=0x00425d60 */
    LP_SLOT_CUSTOMPARAMS                     = 0x0206u, /* active, fn=0x00425050 */
    LP_SLOT_TINTPARAMS                       = 0x020cu, /* active, fn=0x004257e0 */
    LP_SLOT_MATERIALPARAMS                   = 0x0210u, /* inactive, fn=0x00425960 */
    LP_SLOT_DIRLIGHTSWORLD                   = 0x0214u, /* inactive, fn=0x00425a00 */
    LP_SLOT_SHCOEFFS                         = 0x021au, /* active, fn=0x004235e0 */
    LP_SLOT_EXPANDAMOUNT                     = 0x0220u, /* inactive, fn=0x00423690 */
    LP_SLOT_TEXTURESIZES                     = 0x0221u, /* active, fn=0x00426e30 */
    LP_SLOT_CAMERAPARAMS                     = 0x0222u, /* active, fn=0x00425e60 [CAM] */
    LP_SLOT_RANGEANDSTRENGTH                 = 0x0223u, /* active, fn=0x00425fe0 */
    LP_SLOT_CLIPTOMODEL                      = 0x0227u, /* inactive, fn=0x004237f0 [CAM] */
    LP_SLOT_CLIPTOWORLD                      = 0x0228u, /* active, fn=0x004236b0 [CAM] */
    LP_SLOT_CLIPTOCAMERA                     = 0x0229u, /* active, fn=0x00423750 [CAM] */
    LP_SLOT_WORLDTOPATCH                     = 0x023eu, /* inactive, fn=0x004262e0 */
    LP_SLOT_POSEMATRICES                     = 0x0244u, /* active, fn=0x00425330 */
    LP_SLOT_GAMEINFO                         = 0x0248u, /* active, fn=0x004250f0 */
    LP_SLOT_RENDERTARGETINFO0                = 0x025au, /* active, fn=0x00426550 */
    LP_SLOT_SAMPLERINFO0                     = 0x025eu, /* active, fn=0x00426690 */
    LP_SLOT_SAMPLERINFO2                     = 0x0260u, /* active, fn=0x004266d0 */
    LP_SLOT_SAMPLERINFO3                     = 0x0261u, /* active, fn=0x004266f0 */
    LP_SLOT_SAMPLERINFO5                     = 0x0263u, /* active, fn=0x00426730 */
    LP_SLOT_SAMPLERINFO6                     = 0x0264u, /* inactive, fn=0x00426750 */
    LP_SLOT_SAMPLERINFO14                    = 0x026cu, /* active, fn=0x00426850 */
    LP_SLOT_TERRAININFOPS                    = 0x0282u, /* active, fn=0x00405430 [CAM] */
    LP_SLOT_INITFFTINFO                      = 0x0284u, /* active, fn=0x00405610 */
    LP_SLOT_FFTXINFO                         = 0x0286u, /* active, fn=0x00405640 */
    LP_SLOT_FFTYINFO                         = 0x0287u, /* active, fn=0x00405670 */
    LP_SLOT_WATERHEIGHTINFO                  = 0x0288u, /* active, fn=0x004056a0 */
    LP_SLOT_WATERCHOPPYINFO                  = 0x0289u, /* active, fn=0x004056d0 */
    LP_SLOT_WATERNORMALSINFO                 = 0x028au, /* active, fn=0x00405700 */
    LP_SLOT_SUNSKY                           = 0x028bu, /* active, fn=0x00405790 */
    LP_SLOT_WATERSTRATAINFOPS                = 0x028du, /* active, fn=0x004054c0 [CAM] */
    LP_SLOT_TERRAINNORMALSINFO               = 0x028eu, /* active, fn=0x00405730 */
    LP_SLOT_TERRAINHEIGHTINFO                = 0x028fu, /* active, fn=0x00405760 */
    LP_SLOT_GRASSVS                          = 0x0291u, /* inactive, fn=0x004055e0 */
    LP_SLOT_CONTOURINFO                      = 0x0292u, /* inactive, fn=0x004055b0 */
    LP_SLOT_TERRAINREGIONINFOVS              = 0x0293u, /* active, fn=0x00405460 [CAM] */
    LP_SLOT_SHADERDATATERRAININFO            = 0x0295u, /* inactive, fn=0x004057c0 */
    LP_SLOT_SHADERDATATERRAINEROSION         = 0x0296u, /* inactive, fn=0x004057f0 */
    LP_SLOT_BLITINFO                         = 0x0297u, /* active, fn=0x00405820 */
    LP_SLOT_TERRAINFORESTINFOVS              = 0x0298u, /* active, fn=0x004054f0 */
    LP_SLOT_TERRAINFORESTINFOPS              = 0x0299u, /* active, fn=0x00405520 */
    LP_SLOT_TERRAINTUNINGTRIPLANAR           = 0x029bu, /* active, fn=0x00405850 */
    LP_SLOT_TERRAINTUNINGBEACH               = 0x029cu, /* active, fn=0x00405880 */
    LP_SLOT_TERRAINTUNINGPATCHY              = 0x029du, /* active, fn=0x004058b0 */
    LP_SLOT_TEMPORALAA                       = 0x02a1u, /* inactive, fn=0x00661bc0 [CAM] */
    LP_SLOT_SCIMPOSTORATLASPOSITION          = 0x02a2u, /* active, fn=0x00661bf0 [CAM] */
    LP_SLOT_BATCHCOLORS                      = 0x02a3u, /* active, fn=0x00662000 */
    LP_SLOT_BATCHDATAS                       = 0x02a4u, /* active, fn=0x00662060 */
    LP_SLOT_TILTSHIFTDOFINFO                 = 0x02a5u, /* active, fn=0x00661c20 [CAM] */
    LP_SLOT_COLORMATRIX                      = 0x02a6u, /* inactive, fn=unregistered */
    LP_SLOT_CUBEINFO                         = 0x02a7u, /* inactive, fn=unregistered */
    LP_SLOT_VIEWFARCORNERS                   = 0x02a9u, /* active, fn=0x00662140 [CAM] */
    LP_SLOT_DEFERREDLIGHT                    = 0x02aau, /* inactive, fn=0x00662a20 */
    LP_SLOT_WORLDTOLIGHT                     = 0x02acu, /* active, fn=0x00661b60 [CAM] */
    LP_SLOT_DEFERREDINFO                     = 0x02adu, /* active, fn=0x00662370 */
    LP_SLOT_WORLDFARCORNERS                  = 0x02b6u, /* active, fn=0x006624e0 [CAM] */
    LP_SLOT_RTTINFOSHADOW                    = 0x02beu, /* active, fn=0x006627b0 */
    LP_SLOT_BATCHINSTANCEINFO                = 0x02bfu, /* active, fn=0x00661fb0 */
    LP_SLOT_VOLUMEINFO                       = 0x02c0u, /* active, fn=0x00661c50 */
    LP_SLOT_SHADOWFRUSTUMINFO                = 0x02c3u, /* active, fn=0x00661b90 [CAM] */
    LP_SLOT_IMPOSTORPARTICLES                = 0x02c4u, /* active, fn=0x00662870 [CAM] */
    LP_SLOT_CUSTOMCLIPPLANE                  = 0x02c5u, /* active, fn=0x00661c80 */
    LP_SLOT_GLOBALDATAVIEW                   = 0x02c6u, /* active, fn=0x00661cb0 */
    LP_SLOT_CONTOURCOLOR                     = 0x02c7u, /* inactive, fn=0x00661ce0 */
    LP_SLOT_LOTINSTANCEINFO                  = 0x02c8u, /* active, fn=0x00661d40 */
    LP_SLOT_SIMPALETTE                       = 0x02c9u, /* inactive, fn=0x006628d0 */
    LP_SLOT_UNITIMPOSTORINSTANCES            = 0x02cau, /* active, fn=0x00661d70 */
    LP_SLOT_UNITIMPOSTORPROJS                = 0x02cbu, /* active, fn=0x00661da0 [CAM] */
    LP_SLOT_UNITIMPOSTORPARTICLES            = 0x02ccu, /* active, fn=0x00661dd0 [CAM] */
    LP_SLOT_IMPOSTORATTACHMENTS              = 0x02cdu, /* active, fn=0x00662920 */
    LP_SLOT_IMPOSTORANGLES                   = 0x02ceu, /* active, fn=0x00662970 [CAM] */
    LP_SLOT_MOTIONBLURINFO                   = 0x02d1u, /* inactive, fn=0x00661e00 [CAM] */
    LP_SLOT_ZONEFILL                         = 0x02d3u, /* inactive, fn=0x00661e30 */
    LP_SLOT_MGAMMAANDFOGINFO                 = 0x02d4u, /* active, fn=0x00661e60 */
    LP_SLOT_REGIONDECALINFO                  = 0x02d5u, /* active, fn=0x00661e90 [CAM] */
    LP_SLOT_UNITHIGHLIGHTINFO                = 0x02d6u, /* active, fn=0x00661ec0 [CAM] */
    LP_SLOT_SUNSKYRADIANCESCALES             = 0x02d7u, /* active, fn=0x00661ef0 */
    LP_SLOT_LOTINFO                          = 0x02d8u, /* inactive, fn=0x00661d10 */
    LP_SLOT_SINGLEMODELBATCHDATA             = 0x02d9u, /* active, fn=0x006629c0 */
    LP_SLOT_FLATTENINGEXPANSION              = 0x02dau, /* active, fn=0x006629f0 */
    LP_SLOT_GROUNDCOLORS                     = 0x02dbu, /* inactive, fn=0x00662650 */
    LP_SLOT_ALERTINFO                        = 0x02dcu, /* active, fn=0x00661f20 */
    LP_SLOT_RADIALVISDATA                    = 0x02ddu, /* inactive, fn=0x00661f50 */
    LP_SLOT_FUTUREROADINFO                   = 0x02dfu /* active, fn=0x00661f80 */
} LpShaderParamSlot;

/* Notable registered slots absent from the 2,261-shader D3D9 SM3 corpus */
#define LP_SLOT_EXTRA_FOGGING_CPU           0x0225u /* fn=0x00426020 [CAM] */
#define LP_SLOT_EXTRA_CAMERA_TO_MODEL       0x024cu /* fn=0x00423990 [CAM, inv(WV)] */
#define LP_SLOT_EXTRA_VIEW_TRANSFORM        0x0252u /* fn=0x004246f0 (reads [0x00e71e90], unused in SM3 corpus) */
#define LP_SLOT_EXTRA_UNUSED_02A8           0x02a8u /* fn=0x00662250 [CAM] */
#define LP_SLOT_EXTRA_PARALLEL              0x02abu /* fn=0x00662b50 [CAM] */

/* ============================================================================
 * 12. Canonical 137-Pass Stage Group Boundaries
 * ============================================================================ */
#define LP_CANON_TOTAL_PASSES               137u
#define LP_CANON_TAIL_START_PASS            3u   /* P003..P136 (134 invariant tail passes in canonical city frame) */
#define LP_CANON_TAIL_PASS_COUNT            134u
#define LP_CANON_WATER_FFT_FIRST_PASS       39u  /* P039 */
#define LP_CANON_WATER_FFT_LAST_PASS        123u /* P123 (85 passes = 62.0% of frame) */
#define LP_CANON_LDR_RING_SIZE              4u   /* P132..P136 4-surface LDR swap ring */

#endif /* SC2013_RW_GUEST_LAYOUTS_LAYERS_POST_H */
