/* lighting_shadow.h -- Pure guest layout header for SimCity 2013 lighting, shadow & sun/sky.
 *
 * Target: SimCity (2013) Windows x86 EA App retail 10.3.6.0 (ImageBase 0x00400000,
 *         SizeOfImage 0x00C6E000, TimeDateStamp 0x69EBFE4D). All guest pointers
 *         are 32-bit virtual addresses (`uint32_t`).
 *
 * Verified by static disassembly + live read-only instrumentation across 3 retail city saves.
 *
 * Pure layout definitions only: no host function declarations, no logic, no runtime deps.
 * Syntax gate: gcc -std=c11 -Wall -Wextra -Werror -fsyntax-only lighting_shadow.h
 */
#ifndef SC2013_RW_GUEST_LAYOUTS_LIGHTING_SHADOW_H
#define SC2013_RW_GUEST_LAYOUTS_LIGHTING_SHADOW_H

#include <stddef.h>
#include <stdint.h>

/* ---------------- Guest global virtual addresses ---------------- */
enum {
  LS_VA_APP_MODE_MGR_PTR      = 0x00e4ff48u, /* cAppModeManager* ([+0x4c] -> cCameraManager*) */
  LS_VA_RENDERER_PTR          = 0x00e4ff5cu, /* cRenderer* (0x00405cd0) */
  LS_VA_SCRIPT_RENDERER_PTR   = 0x00e4ff60u, /* cScriptRenderer* (0x00405ce0) */
  LS_VA_TEXTURE_MGR_PTR       = 0x00e4ff64u, /* cTextureManager* (0x00405cf0) */
  LS_VA_CONFIG_MGR_PTR        = 0x00e4ffc4u, /* cConfigManager* */
  LS_VA_SHADER_SLOT_TABLE     = 0x00e71548u, /* uint32_t[id] -> value ptr (0x004232f0) */
  LS_VA_SHADOW_OVERRIDE_PTR   = 0x00e72050u, /* optional shadow tuning override struct* (NULL default) */
  LS_VA_RENDER_FRAME_CNT      = 0x00e73ef4u, /* uint32_t monotonic render frame counter */
  LS_VA_TIME_SVC_PTR          = 0x00fd9208u, /* global ToD/lighting service* (0x0058e740) */
  LS_VA_GAME_UI_PTR           = 0x00fe13bcu, /* cGameUI* ([+0x78] city/menu state) */
  LS_VA_WEATHER_MGR_PTR       = 0x00fe13d4u, /* weather/sim manager* (0x00638280, vt+0x20 -> [+0x27a44]) */
  LS_VA_GRAPHICS_GAME_PTR     = 0x00fe13f0u, /* SC::cGraphicsGame* ([+0x0c]=clock, [+0x28]=cLightRenderer*, [+0x2c]=cLightingMgr*) */
  LS_VA_TERRAIN_GAME_PTR      = 0x00fe13f4u, /* SC::cTerrainGame* */
  LS_VA_WORLD_TO_LIGHT        = 0x00fe27f0u, /* float[16] transposed worldToLight (slot 0x02ac) */
  LS_VA_SHADOW_Z_BIAS_DEFAULT = 0x00fe2854u, /* float default z_bias_offset (0.0f) */
  LS_VA_PARALLEL_LIGHTS_02AB  = 0x00fe2870u, /* LsParallelLight[4] (320 B, slot 0x02ab) */
  LS_VA_LIGHT_FADE_COLOR      = 0x00fe95acu, /* float[4] distance-fade target color (0,0,0,0) */
  LS_VA_SUN_IRRAD_LUT         = 0x00e47478u, /* float[16][16][3] Preetham spectral irradiance LUT (3072 B) */
  LS_VA_SUN_IRRAD_FALLBACK    = 0x0103df68u, /* float[3] below-horizon fallback irradiance (0,0,0) */
  LS_VA_RS_DEPTH_BIAS         = 0x00e05e70u, /* float D3DRS_DEPTHBIAS default (0x3a83126f = 0.001f) */
  LS_VA_RS_SLOPE_BIAS         = 0x00e05e74u, /* float D3DRS_SLOPESCALEDEPTHBIAS default (0x40000000 = 2.0f) */
  LS_VA_WORLD_UP_VEC3         = 0x00e05edcu, /* float[3] = {0.0f, 0.0f, 1.0f} */
};

/* ---------------- Known guest vtables & function VAs ---------------- */
enum {
  LS_VT_LIGHT_RENDERER        = 0x00d23758u, /* SC::cLightRenderer */
  LS_VT_SHADOW_RENDERER       = 0x00d2906cu, /* SC::cShadowRenderer */
  LS_VT_GLOBAL_SHADOW_REND    = 0x00d290dcu, /* SC::cGlobalShadowRenderer */
  LS_VT_SUNSKY_WORLD          = 0x00da45dcu, /* SC::cSunSkyLightingWorld */
  LS_VT_SIM_GAME_MGR_0        = 0x00da66c4u, /* cSimGameManager primary vtable */

  LS_FN_APPLY_GLOBAL_SHADOWS  = 0x006639e0u,
  LS_FN_RENDER_GLOBAL_SHADOWS = 0x00664100u,
  LS_FN_RENDER_CLOUD_SHADOWS  = 0x006645a0u,
  LS_FN_EMIT_LOCAL_SHADOW     = 0x00664830u,
  LS_FN_EMIT_LOCAL_NONSHADOW  = 0x00664980u,
  LS_FN_LIGHT_RENDERER_CTOR   = 0x00664b40u,
  LS_FN_CULL_LOCAL_LIGHTS     = 0x006657c0u,
  LS_FN_EMIT_GLOBAL_DIR       = 0x00665860u,
  LS_FN_RENDER_LOCAL_LIGHTS   = 0x00665d70u,
  LS_FN_GAMMA_FOG_LOAD        = 0x0067e850u,
  LS_FN_GAMMA_FOG_APPLY       = 0x0067f980u,
  LS_FN_GFX_UPDATE_SUN        = 0x00682740u,
  LS_FN_EASE_TRAPEZOID        = 0x00791d80u,
  LS_FN_PACK_LIGHT            = 0x0079d2d0u,
  LS_FN_PACK_LIGHT_RANGE      = 0x0079d530u,
  LS_FN_INST_BATCHER_SUBMIT   = 0x0079d7c0u,
  LS_FN_SPATIAL_CULL          = 0x0079e070u,
  LS_FN_SHADOW_BEGIN_RENDER   = 0x0079e3c0u,
  LS_FN_RAY_SPHERE_INTERSECT  = 0x0079e770u,
  LS_FN_SET_SUN_DIR           = 0x0079ea50u,
  LS_FN_SETUP_CASCADE         = 0x0079eb40u,
  LS_FN_FRUSTUM_FROM_MATRIX   = 0x004ac710u,
  LS_FN_HUE_LERP              = 0x00be4280u,
  LS_FN_PREETHAM_TICK         = 0x00be4420u,
  LS_FN_CURVE_EVAL            = 0x00be4540u,
  LS_FN_PREETHAM_ZENITH       = 0x00be62b0u,
  LS_FN_PREETHAM_SOLAR_ORBIT  = 0x00be66f0u,
  LS_FN_SUNSKY_APPLY_VIEWER   = 0x00be7940u,
  LS_FN_SUNSKY_RAD_SCALES     = 0x00be7b10u,
  LS_FN_SUN_IRRADIANCE        = 0x00be8af0u,
  LS_FN_PREETHAM_PEREZ        = 0x00be9b20u,
  LS_FN_PREETHAM_SET_POLLUT   = 0x00bea240u, /* scale=10.0f @ 0x00d29da0, eps=0.01f @ 0x00d2de38 */
  LS_FN_PREETHAM_SET_OVERCAST = 0x00bea2d0u,
  LS_FN_PREETHAM_FILL_INFO    = 0x00bea310u,
  LS_FN_PREETHAM_SET_HOUR     = 0x00bea9c0u,
  LS_FN_PREETHAM_SET_DIR      = 0x00beaa30u,
  LS_FN_SUNSKY_BLEND_DN       = 0x00beaab0u,
  LS_FN_SUNSKY_UPDATE         = 0x00bebc90u,
};

/* ---------------- Shader semantic slot IDs ---------------- */
enum {
  LS_SEM_DIR_LIGHTS_WORLD     = 0x0214u, /* dirLightsWorld (inactive in retail city frames) */
  LS_SEM_SUN_SKY              = 0x028bu, /* cSunSkyInfo (176 B = 11 float4) */
  LS_SEM_DEFERRED_LIGHT       = 0x02aau, /* deferredLight (80 B reg, 4 float4 in VS; legacy non-instanced) */
  LS_SEM_PARALLEL_LIGHTS      = 0x02abu, /* parallel[4] (320 B = 20 float4) */
  LS_SEM_WORLD_TO_LIGHT       = 0x02acu, /* float4x4 transposed worldToLight (64 B = 4 float4) */
  LS_SEM_SHADOW_FRUSTUM_INFO  = 0x02c3u, /* float4 (0, 0, z_split, z_split) (16 B = 1 float4) */
  LS_SEM_GAMMA_AND_FOG_INFO   = 0x02d4u, /* float4[3] mGammaAndFogInfo (48 B = 3 float4) */
  LS_SEM_SUN_SKY_RAD_SCALES   = 0x02d7u, /* float4 thetaGammaMinMax[4] (64 B = 4 float4) */
  /* Note: 0x02a2/0x02c4/0x02ce/0x02d5 belong to impostors and region decals, not lighting. */
};

/* ---------------- Config property hashes ---------------- */
enum {
  LS_CFG_LIGHT_ENABLE_FLAG    = 0x00000054u, /* bool: enable local/dir lights */
  LS_CFG_LIGHT_INST_ENABLE    = 0x00000056u, /* bool: enable instanced local lights */
  LS_CFG_LIGHT_NOCULL_FLAG    = 0x00000058u, /* bool: disable frustum cull in 0x006657c0 */
  LS_CFG_LIGHT_SHADOW_FLAG    = 0x0c9d4447u, /* bool: sets cLightRenderer+0x25c bit 3 */
  LS_CFG_CSM_CASCADE_COUNT    = 0x0dd9de09u, /* uint: active CSM cascades (<=4, default 3) */
  LS_CFG_LIGHT_TIER0_DIST     = 0x0e095e11u, /* float: tier 0 max distance */
  LS_CFG_LIGHT_TIER1_DIST     = 0x0e095e12u, /* float: tier 1 max distance */
  LS_CFG_LIGHT_TIER2_DIST     = 0x0e095e13u, /* float: tier 2 max distance (tier 3 = FLT_MAX) */
  LS_CFG_GAMMA_FOG_H0         = 0x0e65b757u,
  LS_CFG_GAMMA_FOG_H1         = 0x0e9cccdbu,
  LS_CFG_GAMMA_FOG_H2         = 0x0e9ccdceu,
  LS_CFG_GAMMA_FOG_H3         = 0x0e9cf389u,
  LS_CFG_GAMMA_FOG_H4         = 0x0eba1e9eu,
  LS_CFG_GAMMA_FOG_H5         = 0x0e9cf3cfu,
  LS_CFG_SH_LIGHT_SCALE_A     = 0x0c1acb73u,
  LS_CFG_SH_LIGHT_SCALE_B     = 0x0c1acb7cu,
};

/* ---------------- Local light types, flags & bucket indexing ---------------- */
typedef enum LsLightType {
  LS_LIGHT_NONE    = 0,
  LS_LIGHT_POINT   = 1,
  LS_LIGHT_SPOT    = 2,
  LS_LIGHT_CAPSULE = 3,
} LsLightType;

enum {
  LS_LIGHT_FLAG_CAST_SHADOW = 0x0004u, /* meta & 0x0004 -> shadow_buckets */
  LS_LIGHT_FLAG_VOLUMETRIC  = 0x0020u, /* meta & 0x0020 -> enables MRT1 (lightingFog) */
  LS_LIGHT_ATTR_ALT_BIT     = 0x40u,   /* cLight+0x52 & 0x40 -> 1.0f flag in packed VB */
  LS_LIGHT_BUCKET_COUNT     = 16u,     /* bucket = type*4 + lod*2 + is_vol (indices 4..15 used) */
  LS_LIGHT_DEFAULT_FADE     = 100u,    /* float 100.0f @ cLightRenderer+0x234 */
  LS_SIM_TICK_OFFSET        = 0x17a0u, /* *(uint32_t*)(sim_va + 0x17a0) stagnation pause check */
};

/* ---------------- Helper containers (x86-32 eastl::vector) ---------------- */
typedef struct LsVec3 {
  float x, y, z;
} LsVec3;

typedef struct LsVec4 {
  float x, y, z, w;
} LsVec4;

typedef struct LsEastlVec32 {
  uint32_t begin;
  uint32_t end;
  uint32_t cap;
  uint32_t alloc;
} LsEastlVec32;
_Static_assert(sizeof(LsEastlVec32) == 16u, "LsEastlVec32 size");

/* ---------------- GPU shader constant & instance layouts ---------------- */
typedef struct LsShadowFrustumInfo {
  float pad0;
  float pad1;
  float z_split_a;
  float z_split_b;
} LsShadowFrustumInfo;
_Static_assert(sizeof(LsShadowFrustumInfo) == 16u, "LsShadowFrustumInfo size");

/* Slot 0x028b (sunSky): 11 x float4 = 176 bytes (0xb0) */
typedef struct LsSunSkyInfo {
  LsVec4 mPerezA;          /* +0x00: (A_x, A_y, A_Y, world+0x1560) */
  LsVec4 mPerezB;          /* +0x10: (B_x, B_y, B_Y, height_adj_B / world+0x1564) */
  LsVec4 mPerezC;          /* +0x20: (C_x, C_y, C_Y, height_adj_C) */
  LsVec4 mPerezD;          /* +0x30: (D_x, D_y, D_Y, 1.0f) */
  LsVec4 mPerezE;          /* +0x40: (E_x, E_y, E_Y, 1.0f) */
  LsVec4 mInvDensity;      /* +0x50: (x_z/F_x, y_z/F_y, Y_z_scaled*skyScale/F_Y, 1.0f) */
  LsVec4 mSunDir;          /* +0x60: (sx, sy, sz, cos(0.53deg/2)=0.999957f) */
  LsVec4 mZenith;          /* +0x70: (x_z, y_z, Y_z_scaled, 1.0f/exposure) */
  LsVec4 mSunColor;        /* +0x80: (irrad_rgb * 683 * 2*pi * 4.2974949e-5, exposure) */
  LsVec4 mSkyColorTuning;  /* +0x90: (sky+0xf0, sky+0xec, pad_z, pad_w) */
  LsVec4 mDynamicWeather;  /* +0xa0: (sky+0x724 * sky+0xf4, sky+0xf8, sky+0xfc, sky+0x100) */
} LsSunSkyInfo;
_Static_assert(sizeof(LsSunSkyInfo) == 0xb0u, "LsSunSkyInfo must be 176 bytes");
_Static_assert(offsetof(LsSunSkyInfo, mInvDensity) == 0x50u, "mInvDensity off");
_Static_assert(offsetof(LsSunSkyInfo, mSunDir) == 0x60u, "mSunDir off");
_Static_assert(offsetof(LsSunSkyInfo, mZenith) == 0x70u, "mZenith off");
_Static_assert(offsetof(LsSunSkyInfo, mSunColor) == 0x80u, "mSunColor off");
_Static_assert(offsetof(LsSunSkyInfo, mSkyColorTuning) == 0x90u, "mSkyColorTuning off");
_Static_assert(offsetof(LsSunSkyInfo, mDynamicWeather) == 0xa0u, "mDynamicWeather off");

/* Slot 0x02d7 (sunSkyRadianceScales): 4 x float4 = 64 bytes */
typedef struct LsSunSkyRadianceScales {
  LsVec4 thetaGammaMinMax[4];
} LsSunSkyRadianceScales;
_Static_assert(sizeof(LsSunSkyRadianceScales) == 0x40u, "LsSunSkyRadianceScales size");

/* Slot 0x02d4 (mGammaAndFogInfo): 3 x float4 = 48 bytes */
typedef struct LsGammaAndFogInfo {
  LsVec4 row[3];
} LsGammaAndFogInfo;
_Static_assert(sizeof(LsGammaAndFogInfo) == 0x30u, "LsGammaAndFogInfo size");

/* Slot 0x02ab (parallel[4]): 4 x 5 float4 = 320 bytes */
typedef struct LsParallelLight {
  LsVec4 lightDir;
  LsVec4 color;
  LsVec4 level;
  LsVec4 fillColor;
  LsVec4 fillLevel;
} LsParallelLight;
_Static_assert(sizeof(LsParallelLight) == 80u, "LsParallelLight size");

/* Stream 1 hardware-instanced local light VB record (written by 0x0079d2d0 PackLight): 128 B */
typedef struct LsLocalLightInstance {
  LsVec4 diffColor;        /* +0x00: rgb distance-faded toward [0xfe95ac]; w = cLight+0x1c */
  LsVec4 params;           /* +0x10: cLight+0x20..0x2c; z=z*w; capsule overwrites z=+0xc4, w=flag */
  LsVec4 position;         /* +0x20: cLight+0x30..0x3c; spot overwrites w=a/sqrt(b^2+a^2) */
  LsVec4 endPosition;      /* +0x30: cLight+0x40..0x4c; pt/spot overwrites x=+0xc4, y=flag; spot w=a/sqrt(c^2+a^2) */
  LsVec4 modelToWorld[4];  /* +0x40: cLight+0x70..0xaf (proxy volume 4x4 transform) */
} LsLocalLightInstance;
_Static_assert(sizeof(LsLocalLightInstance) == 128u, "LsLocalLightInstance must be 128 bytes");
_Static_assert(offsetof(LsLocalLightInstance, modelToWorld) == 0x40u, "modelToWorld off");

/* ---------------- Guest CPU class layouts ---------------- */

/* SC::cLight (minimum span accessed by PackLight 0x0079d2d0) */
typedef struct LsLightGuest {
  uint32_t vtable;           /* +0x00 */
  uint32_t next_light;       /* +0x04: intrusive list next pointer */
  uint8_t  pad_08[0x08];     /* +0x08 */
  LsVec4   color;            /* +0x10: rgb diffuse + w */
  LsVec4   params;           /* +0x20: x,y,z,w (spot: w = length a) */
  LsVec4   position;         /* +0x30: world xyz + w (spot: w = inner radius b) */
  LsVec4   end_position;     /* +0x40: capsule end xyz + w (spot: w = outer radius c) */
  uint8_t  light_type;       /* +0x50: LsLightType (1=point, 2=spot, 3=capsule) */
  uint8_t  pad_51;           /* +0x51 */
  uint8_t  attr_flags;       /* +0x52: bit 6 (0x40) -> 1.0f in instance record */
  uint8_t  pad_53[0x1d];     /* +0x53 */
  LsVec4   transform[4];     /* +0x70: 16-byte aligned 4x4 proxy transform */
  uint8_t  pad_b0[0x14];     /* +0xb0 */
  float    extra_param;      /* +0xc4: packed to inst+0x30 (pt/spot) or inst+0x18 (capsule) */
  uint8_t  pad_c8[0x18];     /* +0xc8 */
  uint8_t  tier;             /* +0xe0: distance tier 0..3 */
  uint8_t  pad_e1[0x07];     /* +0xe1 */
} LsLightGuest;
_Static_assert(sizeof(LsLightGuest) == 0xe8u, "LsLightGuest size");
_Static_assert(offsetof(LsLightGuest, color) == 0x10u, "cLight.color");
_Static_assert(offsetof(LsLightGuest, position) == 0x30u, "cLight.position");
_Static_assert(offsetof(LsLightGuest, light_type) == 0x50u, "cLight.light_type");
_Static_assert(offsetof(LsLightGuest, attr_flags) == 0x52u, "cLight.attr_flags");
_Static_assert(offsetof(LsLightGuest, transform) == 0x70u, "cLight.transform");
_Static_assert(offsetof(LsLightGuest, extra_param) == 0xc4u, "cLight.extra_param");
_Static_assert(offsetof(LsLightGuest, tier) == 0xe0u, "cLight.tier");

/* cLightSpatialIndex (flat SoA culler @ cLightRenderer+0x224, culled by 0x0079e070) */
typedef struct LsLightSpatialIndexGuest {
  uint32_t pad_00;             /* +0x00 */
  uint32_t spheres_ptr;        /* +0x04: LsVec4* (x, y, z, radius) */
  uint8_t  pad_08[0x0c];       /* +0x08 */
  uint32_t light_ptrs;         /* +0x14: uint32_t* (cLight**) */
  uint8_t  pad_18[0x1c];       /* +0x18 */
  uint32_t count;              /* +0x34: active light count */
  uint32_t pad_38;             /* +0x38 */
  float    lod_dist_sq[2];     /* +0x3c: squared distance thresholds for LOD 0/1 */
  float    tier_max_dist_sq[4];/* +0x44: squared max distance per tier 0..3 */
  uint32_t meta_ptr;           /* +0x54: uint32_t* packed (u16 flags | u8 type<<16 | u8 tier<<24) */
  uint8_t  pad_58[0x08];       /* +0x58 */
} LsLightSpatialIndexGuest;
_Static_assert(sizeof(LsLightSpatialIndexGuest) == 0x60u, "LsLightSpatialIndexGuest size");
_Static_assert(offsetof(LsLightSpatialIndexGuest, spheres_ptr) == 0x04u, "spheres_ptr");
_Static_assert(offsetof(LsLightSpatialIndexGuest, light_ptrs) == 0x14u, "light_ptrs");
_Static_assert(offsetof(LsLightSpatialIndexGuest, count) == 0x34u, "count");
_Static_assert(offsetof(LsLightSpatialIndexGuest, lod_dist_sq) == 0x3cu, "lod_dist_sq");
_Static_assert(offsetof(LsLightSpatialIndexGuest, tier_max_dist_sq) == 0x44u, "tier_max_dist_sq");
_Static_assert(offsetof(LsLightSpatialIndexGuest, meta_ptr) == 0x54u, "meta_ptr");

/* cInstancedLightBatcher (@ cLightRenderer+0x238, 0x0079d7c0) */
typedef struct LsInstancedLightBatcherGuest {
  uint32_t ring_capacity;      /* +0x00: max instances in ring VB */
  uint8_t  pad_04[0x1c];       /* +0x04 */
  uint32_t vb_wrapper_ptr;     /* +0x20: dynamic ring VB wrapper */
  uint32_t last_start;         /* +0x24 */
  uint32_t ring_cursor;        /* +0x28: monotonic/wrapping instance offset */
  uint8_t  pad_2c[0x200];      /* +0x2c */
  float    tier_max_dist[4];   /* +0x22c: Maxis quirk -- stores SQUARED [160000, 1e6, 4e6, FLT_MAX], subtracted from linear sqrt(d^2) in 0x0079d336 */
  LsEastlVec32 deferred_jobs;  /* +0x23c: deferred PackLight job descriptors (0x30 B each) */
} LsInstancedLightBatcherGuest;
_Static_assert(offsetof(LsInstancedLightBatcherGuest, vb_wrapper_ptr) == 0x20u, "vb_wrapper_ptr");
_Static_assert(offsetof(LsInstancedLightBatcherGuest, ring_cursor) == 0x28u, "ring_cursor");
_Static_assert(offsetof(LsInstancedLightBatcherGuest, tier_max_dist) == 0x22cu, "tier_max_dist");
_Static_assert(offsetof(LsInstancedLightBatcherGuest, deferred_jobs) == 0x23cu, "deferred_jobs");

/* SC::cGlobalShadowRenderer (inherits SC::cShadowRenderer; vtable 0x00d290dc) */
typedef struct LsGlobalShadowRendererGuest {
  uint32_t vtable;              /* +0x00 */
  uint8_t  pad_04[0x40];        /* +0x04 */
  float    sm_width;            /* +0x44: 4096.0f */
  float    sm_height;           /* +0x48: 4096.0f */
  uint32_t light_viewer_ptr;    /* +0x4c: ortho cViewer* (size 0x2b4) */
  uint32_t pad_50;              /* +0x50 */
  float    extra_back_offset;   /* +0x54: from [0x00e72050]+0x48, default 0.0f */
  uint32_t pad_58;              /* +0x58 */
  float    z_bias_offset;       /* +0x5c: from [0x00e72050]+0x30, default 0.0f */
  uint8_t  pad_60[0xc4];        /* +0x60 */
  LsShadowFrustumInfo cur_split;  /* +0x124: current cascade split -> slot 0x02c3 */
  LsShadowFrustumInfo prev_split; /* +0x134: previous cascade split -> slot 0x02c3 */
  LsVec3   prev_anchor;         /* +0x144: previous cascade corner-ray sphere exit pt */
  uint8_t  pad_150[0x4c];       /* +0x150 */
  LsVec3   sun_dir;             /* +0x19c: light travel vector (sun->ground; skip if z>=0) */
  uint8_t  pad_1a8[0x2c];       /* +0x1a8 */
} LsGlobalShadowRendererGuest;
_Static_assert(sizeof(LsGlobalShadowRendererGuest) == 0x1d4u, "LsGlobalShadowRendererGuest size");
_Static_assert(offsetof(LsGlobalShadowRendererGuest, sm_width) == 0x44u, "sm_width");
_Static_assert(offsetof(LsGlobalShadowRendererGuest, light_viewer_ptr) == 0x4cu, "light_viewer_ptr");
_Static_assert(offsetof(LsGlobalShadowRendererGuest, extra_back_offset) == 0x54u, "extra_back_offset");
_Static_assert(offsetof(LsGlobalShadowRendererGuest, z_bias_offset) == 0x5cu, "z_bias_offset");
_Static_assert(offsetof(LsGlobalShadowRendererGuest, cur_split) == 0x124u, "cur_split");
_Static_assert(offsetof(LsGlobalShadowRendererGuest, prev_split) == 0x134u, "prev_split");
_Static_assert(offsetof(LsGlobalShadowRendererGuest, prev_anchor) == 0x144u, "prev_anchor");
_Static_assert(offsetof(LsGlobalShadowRendererGuest, sun_dir) == 0x19cu, "sun_dir");

/* SC::cLightRenderer (vtable 0x00d23758, size 0x270, allocated at 0x0068cb36 -> [gfx+0x28]) */
typedef struct LsLightRendererGuest {
  uint32_t     vtable;                    /* +0x00 */
  uint32_t     all_lights_head;           /* +0x04: intrusive linked list of cLight* */
  LsEastlVec32 non_shadow_buckets[16];    /* +0x08..+0x107: indices 4..15 used */
  LsEastlVec32 shadow_buckets[16];        /* +0x108..+0x207: indices 4..15 used */
  uint32_t     dir_lights[3];             /* +0x208..+0x213: up to 3 global directional lights */
  uint8_t      pad_214[0x08];             /* +0x214 */
  uint32_t     global_shadow_ptr;         /* +0x21c: SC::cGlobalShadowRenderer* */
  uint32_t     local_shadow_ptr;          /* +0x220: SC::cShadowRenderer* */
  uint32_t     spatial_index_ptr;         /* +0x224: cLightSpatialIndex* */
  LsVec3       cam_pos;                   /* +0x228: cached camera world position */
  float        fade_range;                /* +0x234: linear fade range (100.0f) */
  uint32_t     inst_batcher_ptr;          /* +0x238: cInstancedLightBatcher* */
  uint8_t      pad_23c;                   /* +0x23c */
  uint8_t      reset_pending;             /* +0x23d */
  uint8_t      pad_23e[0x02];             /* +0x23e */
  uint32_t     warmup_frames;             /* +0x240 */
  uint32_t     last_viewer_ptr;           /* +0x244 */
  uint8_t      pad_248[0x14];             /* +0x248 */
  uint32_t     flags;                     /* +0x25c: bit 3 (0x08) = local shadows enabled */
  uint8_t      pad_260[0x10];             /* +0x260 */
} LsLightRendererGuest;
_Static_assert(sizeof(LsLightRendererGuest) == 0x270u, "LsLightRendererGuest must be 0x270 bytes");
_Static_assert(offsetof(LsLightRendererGuest, non_shadow_buckets) == 0x08u, "non_shadow_buckets");
_Static_assert(offsetof(LsLightRendererGuest, shadow_buckets) == 0x108u, "shadow_buckets");
_Static_assert(offsetof(LsLightRendererGuest, dir_lights) == 0x208u, "dir_lights");
_Static_assert(offsetof(LsLightRendererGuest, global_shadow_ptr) == 0x21cu, "global_shadow_ptr");
_Static_assert(offsetof(LsLightRendererGuest, spatial_index_ptr) == 0x224u, "spatial_index_ptr");
_Static_assert(offsetof(LsLightRendererGuest, cam_pos) == 0x228u, "cam_pos");
_Static_assert(offsetof(LsLightRendererGuest, fade_range) == 0x234u, "fade_range");
_Static_assert(offsetof(LsLightRendererGuest, inst_batcher_ptr) == 0x238u, "inst_batcher_ptr");
_Static_assert(offsetof(LsLightRendererGuest, flags) == 0x25cu, "flags");

/* cPreethamSky sub-object (size 0x728; embedded at cSunSkyLightingWorld +0x614 and +0xd3c) */
typedef struct LsPreethamSkyGuest {
  uint32_t vtable_or_mode;     /* +0x00: sky luminance mode (0..3 in 0x00be8a80) */
  float    latitude_deg;       /* +0x04: phi in degrees (Preetham App. A.2) */
  float    longitude_deg;      /* +0x08: l in degrees */
  float    day_of_year;        /* +0x0c: Julian day J (1..365) */
  float    hour_of_day;        /* +0x10: local standard time t in hours [0, 24) */
  float    std_meridian_deg;   /* +0x14: SM in degrees */
  float    turbidity;          /* +0x18: atmospheric turbidity T (LUT range [2, 12]) */
  LsVec3   sun_dir;            /* +0x1c: direction TOWARD sun (negated for shadow dir) */
  float    theta_s;            /* +0x28: solar zenith angle (rad) */
  float    phi_s;              /* +0x2c: solar azimuth angle atan2(y, x) (rad) */
  float    sun_solid_angle_k;  /* +0x30: pi * 2.164488245816457e-5 */
  float    zenith_x;           /* +0x34: CIE x_z */
  float    zenith_y;           /* +0x38: CIE y_z */
  float    zenith_Y;           /* +0x3c: CIE Y_z (cd/m^2, scaled by norm_scale in UpdatePerez) */
  float    perez_x[5];         /* +0x40..+0x53: A_x, B_x, C_x, D_x, E_x */
  float    perez_y[5];         /* +0x54..+0x67: A_y, B_y, C_y, D_y, E_y */
  float    perez_Y[5];         /* +0x68..+0x7b: A_Y, B_Y, C_Y, D_Y, E_Y */
  float    inv_density[3];     /* +0x7c..+0x87: (x_z/F_x, y_z/F_y, Y_z*sky_scale*norm/F_Y) */
  uint8_t  pad_88[0x24];       /* +0x88 */
  float    exposure_base;      /* +0xac: base normalization multiplier in 0x00bea137 */
  uint32_t norm_mode;          /* +0xb0: 1..4 normalization switch in 0x00bea131 */
  float    sun_intensity;      /* +0xb4: extra sun radiance multiplier (0x00be8e4f) */
  float    sky_intensity;      /* +0xb8: extra sky luminance multiplier (0x00bea1f2) */
  float    norm_scale;         /* +0xbc: computed luminance scale (0x00bea20f) */
  float    sky_tint_angle;     /* +0xc0: normalized [0,1] -> *2*pi chromaticity shift */
  float    sky_tint_strength;  /* +0xc4: chromaticity shift magnitude added to A_x, A_y */
  float    sun_hue_target;     /* +0xc8: normalized [0,1] -> *360 deg HSV hue target */
  float    sun_hue_weight;     /* +0xcc: HSV hue/sat blend weight in 0x00be8d4d */
  float    night_d_scale;      /* +0xd0: scales D_x, D_y, D_Y when is_night != 0 */
  float    base_turbidity;     /* +0xd4: base turbidity before air pollution delta (0x00bea290, typ. 2.0f) */
  float    pollut_turb_delta;  /* +0xd8: pollution * 10.0f (@ 0x00d29da0), added to base_turbidity -> +0x18 */
  float    overcast;           /* +0xdc: [0,1] overcast blend in 0x00bea02f & 0x00be8e3f */
  float    day_factor;         /* +0xe0: [0,1] twilight/day ramp (written by orbit/blend) */
  uint8_t  is_night;           /* +0xe4: 1 when sun_z < -0.3 (night mirror) or night preset */
  uint8_t  use_simple_orbit;   /* +0xe5: 1 = Preetham App. A.2 orbit; 0 = external dir */
  uint8_t  pad_e6[0x02];       /* +0xe6 */
  float    inv_zenith_denom;   /* +0xe8: mSunColor.w; mZenith.w = 1 / this */
  float    sky_tuning_y;       /* +0xec: mSkyColorTuning.y */
  float    sky_tuning_x;       /* +0xf0: mSkyColorTuning.x */
  float    weather_sin_a;      /* +0xf4: updated by 0x00be4420 */
  float    weather_y;          /* +0xf8: mDynamicWeather.y */
  float    weather_z;          /* +0xfc: mDynamicWeather.z (2.5f in 0x00be4505) */
  float    weather_w;          /* +0x100: mDynamicWeather.w */
  uint8_t  lut_dirty;          /* +0x104: triggers 64-entry SH/radiance LUT rebuild */
  uint8_t  pad_105[0x03];      /* +0x105 */
  uint8_t  lut_theta_gamma[0x600]; /* +0x108..+0x707: 2 x 0x300 B Perez LUTs */
  float    weather_a_min;      /* +0x708 */
  float    weather_a_max;      /* +0x70c */
  float    weather_b_min;      /* +0x710 */
  float    weather_b_max;      /* +0x714 */
  float    weather_freq;       /* +0x718: multiplied by weather_time */
  float    weather_a_scale_min;/* +0x71c: lerp lo in 0x00bea274 (typ. 1.0f) */
  float    weather_a_scale_max;/* +0x720: lerp hi in 0x00bea27c (typ. 1.5f) */
  float    weather_a_scale;    /* +0x724: mDynamicWeather.x = this * weather_sin_a */
} LsPreethamSkyGuest;
_Static_assert(sizeof(LsPreethamSkyGuest) == 0x728u, "LsPreethamSkyGuest must be 0x728 bytes");
_Static_assert(offsetof(LsPreethamSkyGuest, sun_dir) == 0x1cu, "sun_dir");
_Static_assert(offsetof(LsPreethamSkyGuest, zenith_x) == 0x34u, "zenith_x");
_Static_assert(offsetof(LsPreethamSkyGuest, perez_x) == 0x40u, "perez_x");
_Static_assert(offsetof(LsPreethamSkyGuest, perez_y) == 0x54u, "perez_y");
_Static_assert(offsetof(LsPreethamSkyGuest, perez_Y) == 0x68u, "perez_Y");
_Static_assert(offsetof(LsPreethamSkyGuest, inv_density) == 0x7cu, "inv_density");
_Static_assert(offsetof(LsPreethamSkyGuest, norm_scale) == 0xbcu, "norm_scale");
_Static_assert(offsetof(LsPreethamSkyGuest, overcast) == 0xdcu, "overcast");
_Static_assert(offsetof(LsPreethamSkyGuest, is_night) == 0xe4u, "is_night");
_Static_assert(offsetof(LsPreethamSkyGuest, use_simple_orbit) == 0xe5u, "use_simple_orbit");
_Static_assert(offsetof(LsPreethamSkyGuest, weather_a_min) == 0x708u, "weather_a_min");
_Static_assert(offsetof(LsPreethamSkyGuest, weather_a_scale) == 0x724u, "weather_a_scale");

/* SC::cSunSkyLightingWorld (vtable 0x00da45dc) */
typedef struct LsSunSkyLightingWorldGuest {
  uint32_t vtable;                   /* +0x00 */
  uint8_t  pad_04[0x0c];             /* +0x04 */
  uint32_t lighting_def_ptr;         /* +0x10: [+0x00]=propList*, [+0x18]=vec3 primary sun_dir */
  uint8_t  pad_14[0x430];            /* +0x14 */
  LsVec3   target_sun_dir;           /* +0x444: secondary/blend target sun_dir */
  uint8_t  pad_450[0x1b0];           /* +0x450 */
  float    sun_dir_dirty_flag;       /* +0x600: >0 triggers SetSunDir on day_sky */
  float    transition_t;             /* +0x604: >0 triggers dual-sky BlendDayNight 0x00beaab0 */
  uint8_t  pad_608[0x0c];            /* +0x608 */
  LsPreethamSkyGuest day_sky;        /* +0x614..+0xd3b (active/target hourly preset when use_simple_orbit==0) */
  LsPreethamSkyGuest night_sky;      /* +0xd3c..+0x1463 (previous hourly preset during transition_t>0 blend) */
  LsSunSkyInfo       shader_info;    /* +0x1464..+0x1513 -> slot 0x028b (note: 0x00beaab0 leaves +0x1504 row 10 untouched) */
  LsSunSkyRadianceScales rad_scales; /* +0x1514..+0x1553 -> slot 0x02d7 */
  uint32_t sky_tex_a;                /* +0x1554 */
  uint32_t rad_tex_a;                /* +0x1558 */
  uint32_t rad_tex_b;                /* +0x155c */
  float    perez_a_w;                /* +0x1560: copied to shader_info.mPerezA.w (+0x1470) */
  float    perez_b_w_denom;          /* +0x1564: divides adjusted mPerezB.w (+0x1480) */
  float    perez_b_w_base;           /* +0x1568: base numerator for mPerezB.w */
  float    perez_c_w_base;           /* +0x156c: base value for mPerezC.w (+0x1490) */
  float    ease_in;                  /* +0x1570: arg1 to 0x00791d80 */
  float    ease_out;                 /* +0x1574: arg2 to 0x00791d80 */
  float    cam_dist_min;             /* +0x1578: height/pitch curve min distance */
  float    cam_dist_max;             /* +0x157c: height/pitch curve max distance */
  uint32_t curve_b_ptr;              /* +0x1580: float* piecewise linear LUT for mPerezB.w */
  uint32_t curve_b_count;            /* +0x1584 */
  uint32_t curve_c_ptr;              /* +0x1588: float* piecewise linear LUT for mPerezC.w */
  uint32_t curve_c_count;            /* +0x158c */
  float    cached_viewer_fov;        /* +0x1590: written by ApplyToViewer */
  LsVec3   cached_viewer_pos;        /* +0x1594: written by ApplyToViewer */
  uint32_t pad_15a0;                 /* +0x15a0 */
  uint32_t fx_sun_ptr;               /* +0x15a4 */
  uint32_t fx_moon_ptr;              /* +0x15a8 */
} LsSunSkyLightingWorldGuest;
_Static_assert(offsetof(LsSunSkyLightingWorldGuest, lighting_def_ptr) == 0x10u, "lighting_def_ptr");
_Static_assert(offsetof(LsSunSkyLightingWorldGuest, target_sun_dir) == 0x444u, "target_sun_dir");
_Static_assert(offsetof(LsSunSkyLightingWorldGuest, transition_t) == 0x604u, "transition_t");
_Static_assert(offsetof(LsSunSkyLightingWorldGuest, day_sky) == 0x614u, "day_sky");
_Static_assert(offsetof(LsSunSkyLightingWorldGuest, night_sky) == 0xd3cu, "night_sky");
_Static_assert(offsetof(LsSunSkyLightingWorldGuest, shader_info) == 0x1464u, "shader_info");
_Static_assert(offsetof(LsSunSkyLightingWorldGuest, rad_scales) == 0x1514u, "rad_scales");
_Static_assert(offsetof(LsSunSkyLightingWorldGuest, perez_a_w) == 0x1560u, "perez_a_w");
_Static_assert(offsetof(LsSunSkyLightingWorldGuest, ease_in) == 0x1570u, "ease_in");
_Static_assert(offsetof(LsSunSkyLightingWorldGuest, curve_b_ptr) == 0x1580u, "curve_b_ptr");
_Static_assert(offsetof(LsSunSkyLightingWorldGuest, curve_c_ptr) == 0x1588u, "curve_c_ptr");
_Static_assert(offsetof(LsSunSkyLightingWorldGuest, fx_moon_ptr) == 0x15a8u, "fx_moon_ptr");

#endif /* SC2013_RW_GUEST_LAYOUTS_LIGHTING_SHADOW_H */
