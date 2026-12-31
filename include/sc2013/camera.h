#ifndef SC2013_RW_GUEST_LAYOUTS_CAMERA_H
#define SC2013_RW_GUEST_LAYOUTS_CAMERA_H

/*
 * Guest memory layouts and constants for SimCity 2013 camera controllers and viewer.
 * Target binary: SimCity (2013) Windows x86 EA App retail 10.3.6.0
 * (ImageBase 0x00400000, SizeOfImage 0x00C6E000, TimeDateStamp 0x69EBFE4D;
 * unpacked memory image offset = VA - 0x400000).
 *
 * Pure layout, VA, and enum header (no runtime logic).
 */

#include <stddef.h>
#include <stdint.h>

/* ============================================================================
 * Key Guest Virtual Addresses (SimCity.exe, base 0x00400000)
 * ============================================================================ */

/* Global singleton pointers (uint32_t guest VA stored at address) */
#define CAM_VA_APP_MODE_MGR_PTR       0x00e4ff48u /* cAppModeManager* (getter 0x00405c80) */
#define CAM_VA_APP_ENGINE_PTR         0x00e4ff44u /* AppEngine* (getter 0x00405c70) */
#define CAM_VA_CAM_DIRECTOR_PTR       0x00fe13d0u /* SC::cCameraDirector* (getter 0x00638270) */
#define CAM_VA_GAME_UI_PTR            0x00fe13bcu /* SC::cGameUI* (getter 0x00638230) */
#define CAM_VA_INPUT_MGR_PTR          0x00fe13c0u /* SC::cGameInputManager* (getter 0x00638240) */
#define CAM_VA_TERRAIN_GAME_PTR       0x00fe13f4u /* SC::cTerrainGame* (+0x18 = heightmap ctx, getter 0x006382b0) */
#define CAM_VA_PHYSICS_WORLD_PTR      0x00fd91f8u /* SC::cPhysicsWorld* (getter 0x0058e6f0) */
#define CAM_VA_MOUSE_BTN_MASK         0x00e50d14u /* uint32_t mouse button bitmask (0x08=LMB,0x10=MMB,0x20=RMB) */

/* Shader semantic upload path & global matrix staging buffers */
#define CAM_VA_SHADER_SEMANTIC_ENTRY  0x00425160u /* Shader semantic ID parameter uploader */
#define CAM_VA_SEM_VIEW_MATRIX        0x00e73ea0u /* float[16] view matrix (cols 1&2 swapped) */
#define CAM_VA_SEM_PROJ_MATRIX        0x00e73e60u /* float[16] projection matrix (row-cycled + jitter) */
#define CAM_VA_SEM_VIEWPROJ_MATRIX    0x00e73e20u /* float[16] view*proj matrix */
#define CAM_VA_SEM_VIEWPROJ_T_MATRIX  0x00e73de0u /* float[16] transposed view*proj matrix */
#define CAM_VA_ACTIVE_FRUSTUM_PTR     0x00e75a08u /* pointer to active cViewer+0x180 frustum */
#define CAM_VA_ACTIVE_FRUSTUM_VALID   0x00e75a0cu /* uint32_t valid flag */

/* Vtables (primary base +0x00) */
#define CAM_VTABLE_APP_MODE_MGR       0x00d02338u /* cAppModeManager */
#define CAM_VTABLE_MANAGER            0x00d06b98u /* cCameraManager (24 slots) */
#define CAM_VTABLE_DIRECTOR           0x00d25a7cu /* SC::cCameraDirector */
#define CAM_VTABLE_BASE_MODULE        0x00d2854cu /* SC::cGameCameraBaseModule */
#define CAM_VTABLE_GLIDE              0x00d233acu /* SC::cCameraControllerGlide (47 slots) */
#define CAM_VTABLE_REGION             0x00d23194u /* SC::cRegionCameraController (47 slots) */
#define CAM_VTABLE_MOUSE              0x00cf8cf8u /* SP::cMouseCameraController (23 slots) */
#define CAM_VTABLE_WASD               0x00d22ebcu /* SC::cWASDCameraController (23 slots) */
#define CAM_VTABLE_GAME_UI            0x00d278b4u /* SC::cGameUI */
#define CAM_VTABLE_PHYSICS_WORLD      0x00d22d14u /* SC::cPhysicsWorld */

/* Camera controller factory IDs (registered in cCameraManager at 0x00404ad4..0x00404b24) */
#define CAM_FACTORY_ID_MOUSE          0x00edd3bbu /* factory 0x0040de20, size 0x128 */
#define CAM_FACTORY_ID_GLIDE          0x08e2f50eu /* factory 0x0065d6c0, size 0x620 */
#define CAM_FACTORY_ID_REGION         0x0d01c641u /* factory 0x0065a920, size 0x550 */
#define CAM_FACTORY_ID_WASD           0x0d789e13u /* factory 0x00658bd0, size 0x310 */

/* Key guest function VAs */
#define CAM_VA_MAIN_LOOP              0x00401ed0u /* cSimCityApp::StepFrame */
#define CAM_VA_TIMER_TICK             0x00401730u /* cSimCityApp::TimerTick (QPC -> dt_ms) */
#define CAM_VA_APP_ENGINE_TICK        0x00419460u /* AppEngine::Tick(dt_ms -> sim_dt, real_dt) */
#define CAM_VA_EVENT_DISPATCH         0x0040bd10u /* SP::cIAppEventHandler router */
#define CAM_VA_MANAGER_UPDATE         0x00512ee0u /* cCameraManager::Update(sim_dt, real_dt) */
#define CAM_VA_DIRECTOR_SWITCH        0x006d3a50u /* SC::cCameraDirector::SwitchCamera(id, immediate) */
#define CAM_VA_GLIDE_UPDATE           0x0065c8f0u /* SC::cCameraControllerGlide::Update */
#define CAM_VA_GLIDE_KEY_PAN          0x0065b500u /* SC::cCameraControllerGlide::ApplyKeyPan */
#define CAM_VA_GLIDE_PRE_APPLY        0x0065c6b0u /* SC::cCameraControllerGlide::PreApply */
#define CAM_VA_GLIDE_POST_APPLY       0x0065bb90u /* SC::cCameraControllerGlide::PostApply */
#define CAM_VA_REGION_UPDATE          0x006593b0u /* SC::cRegionCameraController::Update */
#define CAM_VA_MOUSE_UPDATE           0x0040e460u /* SP::cMouseCameraController::Update */
#define CAM_VA_WASD_UPDATE            0x00658c40u /* SC::cWASDCameraController::Update */
#define CAM_VA_WASD_UPDATE_ALT        0x00658290u /* SC::cWASDCameraController::UpdateOrthoFree */
#define CAM_VA_BASE_UPDATE            0x0078c220u /* SC::cGameCameraBaseModule::Update */
#define CAM_VA_BASE_POLL_INPUTS       0x0078cc70u /* SC::cGameCameraBaseModule::PollInputs */
#define CAM_VA_BASE_ORBIT_EYE         0x0078c7c0u /* SC::cGameCameraBaseModule::ComputeEyeFromOrbit */
#define CAM_VA_BASE_APPLY_VIEWER      0x0078dff0u /* SC::cGameCameraBaseModule::ApplyToViewer */
#define CAM_VA_BASE_ZOOM_DELTA        0x0078e1a0u /* SC::cGameCameraBaseModule::ZoomDelta */
#define CAM_VA_BASE_EVAL_DIST_CURVE   0x0078df30u /* SC::cGameCameraBaseModule::EvalDistCurve */
#define CAM_VA_BASE_EVAL_LENS_CURVES  0x0078c050u /* SC::cGameCameraBaseModule::EvalLensCurves */
#define CAM_VA_BASE_INV_CURVE         0x0078bec0u /* Inverse lookup curve */
#define CAM_VA_RIG_UPDATE             0x00c17020u /* cCameraRig::Update(dt) */
#define CAM_VA_RIG_REBUILD_BASIS      0x00c15b40u /* cCameraRig::RebuildBasis */
#define CAM_VA_RIG_GET_TRANSFORM      0x00c170d0u /* cCameraRig::GetTransform */
#define CAM_VA_VIEWER_SET_TRANSFORM   0x0043ac10u /* cViewer::SetTransform */
#define CAM_VA_VIEWER_SET_NEAR        0x0043aa70u /* cViewer::SetNear */
#define CAM_VA_VIEWER_SET_FAR         0x0043aa90u /* cViewer::SetFar */
#define CAM_VA_VIEWER_SET_FOV         0x0043af30u /* cViewer::SetFOV */
#define CAM_VA_VIEWER_REBUILD_MATS    0x0043a530u /* cViewer::RebuildMatrices */
#define CAM_VA_VIEWER_UPLOAD_SEM      0x0043a370u /* cViewer::UploadSemantics -> 0x00425160 */
#define CAM_VA_TERRAIN_HEIGHT_QUERY   0x007927e0u /* Ground height query (cGameUI +0x5c / fallback 0x00bf2ad0) */
#define CAM_VA_TERRAIN_FALLBACK       0x00bf2ad0u /* Heightmap tile cache fallback */
#define CAM_VA_CITY_AABB_CLAMP        0x0065af90u /* City AABB 0.996x clamp */

/* ============================================================================
 * Enumerations
 * ============================================================================ */

/* Mouse button bits in CAM_VA_MOUSE_BTN_MASK (0x00e50d14) and event mods */
typedef enum CamMouseButtonMask {
  CAM_MOUSE_LMB = 0x08u, /* internal button 0x3e8 -> VK_LBUTTON (1) */
  CAM_MOUSE_MMB = 0x10u, /* internal button 0x3e9 -> VK_MBUTTON (4) */
  CAM_MOUSE_RMB = 0x20u  /* internal button 0x3ea -> VK_RBUTTON (2) */
} CamMouseButtonMask;

/* SC::cCameraControllerGlide interaction state machine (+0x508) */
typedef enum CamGlideState {
  CAM_GLIDE_STATE_IDLE           = 0u, /* keyboard/edge pan active */
  CAM_GLIDE_STATE_MOUSE_DRAG_PAN = 1u, /* RMB held: continuous glide pan from anchor */
  CAM_GLIDE_STATE_GESTURE_PAN    = 2u, /* touch/trackpad pan */
  CAM_GLIDE_STATE_MOUSE_ORBIT    = 3u, /* LMB/MMB or RMB+LMB held: yaw + pitch_blend */
  CAM_GLIDE_STATE_GESTURE_ORBIT  = 4u, /* touch/trackpad rotate */
  CAM_GLIDE_STATE_LOCKED_5       = 5u, /* inert/external lock */
  CAM_GLIDE_STATE_CINEMATIC_6    = 6u, /* SubMod448 driven */
  CAM_GLIDE_STATE_TRANSITION_7   = 7u  /* SubMod448 smoothstep transition */
} CamGlideState;

/* ============================================================================
 * Primitive Math & Damping Guest Structs
 * ============================================================================ */

typedef struct CamVec3Guest {
  float x;
  float y;
  float z;
} CamVec3Guest;

_Static_assert(sizeof(CamVec3Guest) == 0x0cu, "CamVec3Guest size");

typedef struct CamVec4Guest {
  float x;
  float y;
  float z;
  float w;
} CamVec4Guest;

_Static_assert(sizeof(CamVec4Guest) == 0x10u, "CamVec4Guest size");

/* eastl::vector<T> in 32-bit guest (16 bytes including allocator/pad) */
typedef struct CamEastlVectorGuest {
  uint32_t begin;      /* +0x00: T* */
  uint32_t end;        /* +0x04: T* */
  uint32_t cap;        /* +0x08: T* */
  uint32_t allocator;  /* +0x0c: allocator / pad */
} CamEastlVectorGuest;

_Static_assert(sizeof(CamEastlVectorGuest) == 0x10u, "CamEastlVectorGuest size");

/* Scalar or angle damped channel (16 bytes).
 * Scalar step: inline in BaseModule::Update (0x0078c2a4..0x0078c587).
 * Angle step:  0x0040c330 (shortest arc on [-pi, pi]). */
typedef struct CamDampedFloatGuest {
  float cur;        /* +0x00: current value */
  float tgt;        /* +0x04: target value */
  float rate;       /* +0x08: damping rate (1/s); snap if rate*dt >= 1.0 */
  float min_thresh; /* +0x0c: linear tail threshold */
} CamDampedFloatGuest;

_Static_assert(offsetof(CamDampedFloatGuest, cur)        == 0x00u, "CamDampedFloatGuest::cur");
_Static_assert(offsetof(CamDampedFloatGuest, tgt)        == 0x04u, "CamDampedFloatGuest::tgt");
_Static_assert(offsetof(CamDampedFloatGuest, rate)       == 0x08u, "CamDampedFloatGuest::rate");
_Static_assert(offsetof(CamDampedFloatGuest, min_thresh) == 0x0cu, "CamDampedFloatGuest::min_thresh");
_Static_assert(sizeof(CamDampedFloatGuest)               == 0x10u, "CamDampedFloatGuest size");

/* 3D vector damped channel (32 bytes; step function 0x0040c690). */
typedef struct CamDampedVec3Guest {
  CamVec3Guest cur; /* +0x00: current position */
  CamVec3Guest tgt; /* +0x0c: target position */
  float rate;       /* +0x18: damping rate (1/s) */
  float min_thresh; /* +0x1c: linear tail threshold */
} CamDampedVec3Guest;

_Static_assert(offsetof(CamDampedVec3Guest, cur)        == 0x00u, "CamDampedVec3Guest::cur");
_Static_assert(offsetof(CamDampedVec3Guest, tgt)        == 0x0cu, "CamDampedVec3Guest::tgt");
_Static_assert(offsetof(CamDampedVec3Guest, rate)       == 0x18u, "CamDampedVec3Guest::rate");
_Static_assert(offsetof(CamDampedVec3Guest, min_thresh) == 0x1cu, "CamDampedVec3Guest::min_thresh");
_Static_assert(sizeof(CamDampedVec3Guest)               == 0x20u, "CamDampedVec3Guest size");

/* Engine transform (56 bytes; converted to 4x4 matrix by 0x004a7850). */
typedef struct CamTransformGuest {
  uint16_t     flags;   /* +0x00: bit1=has_rot, bit2=has_pos */
  uint16_t     ver;     /* +0x02: monotonic mutation counter */
  CamVec3Guest pos;     /* +0x04: world translation (eye position for cameras) */
  float        scale;   /* +0x10: uniform scale (1.0f for cameras) */
  float        rot[9];  /* +0x14: 3x3 basis rows (row0=+0x14, row1=+0x20, row2=+0x2c) */
} CamTransformGuest;

_Static_assert(offsetof(CamTransformGuest, flags) == 0x00u, "CamTransformGuest::flags");
_Static_assert(offsetof(CamTransformGuest, ver)   == 0x02u, "CamTransformGuest::ver");
_Static_assert(offsetof(CamTransformGuest, pos)   == 0x04u, "CamTransformGuest::pos");
_Static_assert(offsetof(CamTransformGuest, scale) == 0x10u, "CamTransformGuest::scale");
_Static_assert(offsetof(CamTransformGuest, rot)   == 0x14u, "CamTransformGuest::rot");
_Static_assert(sizeof(CamTransformGuest)          == 0x38u, "CamTransformGuest size");

/* ============================================================================
 * cCameraRig (embedded at BaseModule+0x2a0 = Glide/Region+0x2c0, size 0x110)
 * Proven from: 0x00c15760 (ctor), 0x00c15680 (SetRate), 0x00c15b40 (RebuildBasis),
 *              0x00c16d90 (GetRotMat), 0x00c17020 (Update), 0x00c170d0 (GetTransform).
 * ============================================================================ */

typedef struct CamRigGuest {
  uint8_t             flags;           /* +0x00: bit0=dirty basis, bit1=negate right/up */
  uint8_t             pad_01[3];
  uint32_t            mode;            /* +0x04: 0=look-at(eye->target), 1=euler */
  uint32_t            up_axis;         /* +0x08: 0=general, 1=X, 2=Z-up, 3=Y */
  uint32_t            axis_right_idx;  /* +0x0c: output row index for right vector (0..2) */
  uint32_t            axis_fwd_idx;    /* +0x10: output row index for forward vector (0..2) */
  uint32_t            axis_up_idx;     /* +0x14: output row index for up vector (0..2) */
  CamDampedVec3Guest  target_pos;      /* +0x18: damped look-at target */
  CamDampedVec3Guest  eye_pos;         /* +0x38: damped eye position */
  CamDampedFloatGuest roll;            /* +0x58: damped roll angle (rad) */
  CamDampedFloatGuest pitch;           /* +0x68: damped pitch angle (rad, euler mode) */
  CamDampedFloatGuest yaw;             /* +0x78: damped yaw angle (rad, [-pi, pi]) */
  uint8_t             pad_88[8];
  CamVec4Guest        base_axis_x;     /* +0x90: SIMD aligned base axis 0 */
  CamVec4Guest        base_axis_y;     /* +0xa0: SIMD aligned base axis 1 */
  CamVec4Guest        base_axis_z;     /* +0xb0: SIMD aligned base axis 2 */
  CamVec4Guest        simd_target;     /* +0xc0: SIMD copy of target_pos.cur */
  CamVec4Guest        basis_fwd;       /* +0xd0: normalized look-at forward (target - eye) */
  CamVec4Guest        basis_right;     /* +0xe0: orthonormal right vector */
  CamVec4Guest        basis_up;        /* +0xf0: orthonormal up vector */
  CamVec4Guest        simd_eye;        /* +0x100: SIMD copy of eye_pos.cur */
} CamRigGuest;

_Static_assert(offsetof(CamRigGuest, mode)        == 0x04u,  "CamRigGuest::mode");
_Static_assert(offsetof(CamRigGuest, up_axis)     == 0x08u,  "CamRigGuest::up_axis");
_Static_assert(offsetof(CamRigGuest, target_pos)  == 0x18u,  "CamRigGuest::target_pos");
_Static_assert(offsetof(CamRigGuest, eye_pos)     == 0x38u,  "CamRigGuest::eye_pos");
_Static_assert(offsetof(CamRigGuest, roll)        == 0x58u,  "CamRigGuest::roll");
_Static_assert(offsetof(CamRigGuest, pitch)       == 0x68u,  "CamRigGuest::pitch");
_Static_assert(offsetof(CamRigGuest, yaw)         == 0x78u,  "CamRigGuest::yaw");
_Static_assert(offsetof(CamRigGuest, simd_target) == 0xc0u,  "CamRigGuest::simd_target");
_Static_assert(offsetof(CamRigGuest, basis_fwd)   == 0xd0u,  "CamRigGuest::basis_fwd");
_Static_assert(offsetof(CamRigGuest, basis_right) == 0xe0u,  "CamRigGuest::basis_right");
_Static_assert(offsetof(CamRigGuest, basis_up)    == 0xf0u,  "CamRigGuest::basis_up");
_Static_assert(offsetof(CamRigGuest, simd_eye)    == 0x100u, "CamRigGuest::simd_eye");
_Static_assert(sizeof(CamRigGuest)                == 0x110u, "CamRigGuest size");

/* ============================================================================
 * SC::cGameCameraBaseModule (vtable 0x00d2854c, size 0x420)
 * Embedded at +0x20 inside SC::cGameCameraSkeleton (Glide / Region).
 * ============================================================================ */

typedef struct CamBaseModuleGuest {
  uint32_t            vtable;            /* +0x00: 0x00d2854c */
  uint32_t            unk_04;            /* +0x04 */
  int32_t             follow_slot_idx;   /* +0x08: -1 when not following an entity */
  uint32_t            follow_array_ptr;  /* +0x0c: follow target descriptors (stride 0x24) */
  uint8_t             pad_10[0x178];     /* +0x10..+0x187: presets/message/state data */
  uint32_t            game_ui_ptr;       /* +0x188: SC::cGameUI* (world/city/raycast) */
  uint32_t            terrain_ctx_ptr;   /* +0x18c: terrain heightmap tile cache ([0x00fe13f4]+0x18) */
  CamTransformGuest   curr_transform;    /* +0x190: latest applied camera-to-world transform */
  CamTransformGuest   prev_transform;    /* +0x1c8: previous frame camera-to-world transform */
  uint32_t            tuning_props_ptr;  /* +0x200: IPropertyList* active camera tuning */
  uint32_t            tuning_props_204;  /* +0x204: secondary property list */
  uint8_t             mouse_moved_flag;  /* +0x208: set by OnMouseDown/Move; gates edge scroll */
  uint8_t             pad_209[3];
  int32_t             zoom_step_delta;   /* +0x20c: step size for discrete zoom messages */
  int32_t             zoom_index;        /* +0x210: discrete index into dist_curve (used by 0x0078c050) */
  float               prop_214;          /* +0x214: tuning prop 0x0abd89fd */
  float               zoom_dist_target;  /* +0x218: target distance evaluated from dist_curve */
  float               zoom_norm_cur;     /* +0x21c: InvCurve(dist_curve, distance.cur) in [0,1] */
  float               zoom_norm_tgt;     /* +0x220: target zoom normalized parameter in [0,1] */
  CamEastlVectorGuest curve_dist;        /* +0x224: float[] zoom distance curve (prop 0x00fc5228) */
  CamEastlVectorGuest curve_fov;         /* +0x234: float[] vertical FOV deg curve (prop 0x00fc6857) */
  CamEastlVectorGuest curve_near;        /* +0x244: float[] near clip curve (prop 0x00fc7047) */
  CamEastlVectorGuest curve_far;         /* +0x254: float[] far clip curve (prop 0x00fc704c) */
  CamEastlVectorGuest curve_pitch_min;   /* +0x264: float[] pitch min deg curve (prop 0x00fc71fc) */
  CamEastlVectorGuest curve_pitch_max;   /* +0x274: float[] pitch max deg curve (prop 0x00fc7205) */
  float               mouse_anchor_x;    /* +0x284: mouse-down X */
  float               mouse_anchor_y;    /* +0x288: -mouse-down Y */
  float               mouse_cur_x;       /* +0x28c: latest mouse X */
  float               mouse_cur_y;       /* +0x290: -latest mouse Y */
  float               mouse_prev_x;      /* +0x294: previous mouse X */
  float               mouse_prev_y;      /* +0x298: -previous mouse Y */
  uint32_t            pad_29c;           /* +0x29c: 16B alignment padding for CamRigGuest */
  CamRigGuest         rig;               /* +0x2a0..+0x3af: embedded cCameraRig */
  CamDampedFloatGuest pitch_blend;       /* +0x3b0: clamped [-1,1]; interpolates pitch_min..pitch_max */
  CamDampedFloatGuest distance;          /* +0x3c0: orbit distance from target to eye */
  CamDampedFloatGuest near_clip;         /* +0x3d0: near clip plane */
  CamDampedFloatGuest far_clip;          /* +0x3e0: far clip plane */
  CamDampedFloatGuest fov_deg;           /* +0x3f0: vertical FOV in degrees */
  uint32_t            dof_helper_ptr;    /* +0x400: tilt-shift DoF calculator (updated in 0x0078b8c0) */
  uint8_t             pad_404[8];
  uint8_t             key_pan_up;        /* +0x40c: pan +Y (Up/W) */
  uint8_t             key_pan_down;      /* +0x40d: pan -Y (Down/S) */
  uint8_t             key_pan_left;      /* +0x40e: pan -X (Left/A) */
  uint8_t             key_pan_right;     /* +0x40f: pan +X (Right/D) */
  uint8_t             key_yaw_left;      /* +0x410: rotate yaw CCW (Q) */
  uint8_t             key_yaw_right;     /* +0x411: rotate yaw CW (E) */
  uint8_t             key_pitch_up;      /* +0x412: pitch + */
  uint8_t             key_pitch_down;    /* +0x413: pitch - */
  uint8_t             key_zoom_in;       /* +0x414: zoom in */
  uint8_t             key_zoom_out;      /* +0x415: zoom out */
  uint8_t             pad_416[4];
  uint8_t             msg_flag_41a;      /* +0x41a: set by msg 0x0101b52d */
  uint8_t             msg_flag_41b;      /* +0x41b: set by msg 0x0101b52f */
  uint8_t             pad_41c[4];
} CamBaseModuleGuest;

_Static_assert(offsetof(CamBaseModuleGuest, follow_slot_idx)  == 0x008u, "CamBaseModuleGuest::follow_slot_idx");
_Static_assert(offsetof(CamBaseModuleGuest, game_ui_ptr)      == 0x188u, "CamBaseModuleGuest::game_ui_ptr");
_Static_assert(offsetof(CamBaseModuleGuest, terrain_ctx_ptr)  == 0x18cu, "CamBaseModuleGuest::terrain_ctx_ptr");
_Static_assert(offsetof(CamBaseModuleGuest, curr_transform)   == 0x190u, "CamBaseModuleGuest::curr_transform");
_Static_assert(offsetof(CamBaseModuleGuest, prev_transform)   == 0x1c8u, "CamBaseModuleGuest::prev_transform");
_Static_assert(offsetof(CamBaseModuleGuest, tuning_props_ptr) == 0x200u, "CamBaseModuleGuest::tuning_props_ptr");
_Static_assert(offsetof(CamBaseModuleGuest, zoom_index)       == 0x210u, "CamBaseModuleGuest::zoom_index");
_Static_assert(offsetof(CamBaseModuleGuest, zoom_dist_target) == 0x218u, "CamBaseModuleGuest::zoom_dist_target");
_Static_assert(offsetof(CamBaseModuleGuest, zoom_norm_cur)    == 0x21cu, "CamBaseModuleGuest::zoom_norm_cur");
_Static_assert(offsetof(CamBaseModuleGuest, zoom_norm_tgt)    == 0x220u, "CamBaseModuleGuest::zoom_norm_tgt");
_Static_assert(offsetof(CamBaseModuleGuest, curve_dist)       == 0x224u, "CamBaseModuleGuest::curve_dist");
_Static_assert(offsetof(CamBaseModuleGuest, curve_pitch_max)  == 0x274u, "CamBaseModuleGuest::curve_pitch_max");
_Static_assert(offsetof(CamBaseModuleGuest, mouse_anchor_x)   == 0x284u, "CamBaseModuleGuest::mouse_anchor_x");
_Static_assert(offsetof(CamBaseModuleGuest, mouse_prev_y)     == 0x298u, "CamBaseModuleGuest::mouse_prev_y");
_Static_assert(offsetof(CamBaseModuleGuest, rig)              == 0x2a0u, "CamBaseModuleGuest::rig");
_Static_assert(offsetof(CamBaseModuleGuest, pitch_blend)      == 0x3b0u, "CamBaseModuleGuest::pitch_blend");
_Static_assert(offsetof(CamBaseModuleGuest, distance)         == 0x3c0u, "CamBaseModuleGuest::distance");
_Static_assert(offsetof(CamBaseModuleGuest, near_clip)        == 0x3d0u, "CamBaseModuleGuest::near_clip");
_Static_assert(offsetof(CamBaseModuleGuest, far_clip)         == 0x3e0u, "CamBaseModuleGuest::far_clip");
_Static_assert(offsetof(CamBaseModuleGuest, fov_deg)          == 0x3f0u, "CamBaseModuleGuest::fov_deg");
_Static_assert(offsetof(CamBaseModuleGuest, key_pan_up)       == 0x40cu, "CamBaseModuleGuest::key_pan_up");
_Static_assert(offsetof(CamBaseModuleGuest, key_zoom_out)     == 0x415u, "CamBaseModuleGuest::key_zoom_out");
_Static_assert(sizeof(CamBaseModuleGuest)                     == 0x420u, "CamBaseModuleGuest size");

/* ============================================================================
 * SC::cCameraControllerGlide (vtable 0x00d233ac, size 0x620, 16B aligned)
 * Active in-city camera controller.
 * ============================================================================ */

typedef struct CamGlideGuest {
  uint32_t           vt_cam_ctrl;        /* +0x00: 0x00d233ac (cIGameCameraController) */
  uint32_t           vt_unk04;           /* +0x04: IUnknown32 (+0x04) */
  uint32_t           vt_handler08;       /* +0x08: IHandlerRC (+0x08) */
  uint32_t           vt_rc0c;            /* +0x0c: RefCountTemplate (+0x0c) */
  int32_t            ref_count;          /* +0x10 */
  uint8_t            pad_14[0x0c];
  CamBaseModuleGuest base;               /* +0x20..+0x43f: embedded cGameCameraBaseModule */
  uint8_t            pad_440[8];
  uint8_t            submod_cinematic[0x94]; /* +0x448..+0x4db: SubMod448 (smoothstep transitions, +0x44c=state) */
  uint8_t            submod_follow[0x14];    /* +0x4dc..+0x4ef: SubMod4dc (follow moving sim unit) */
  uint8_t            submod_edge[0x14];      /* +0x4f0..+0x503: SubMod4f0 (screen-edge scroll) */
  uint32_t           tuning_version;     /* +0x504: cached tuning property version */
  uint32_t           state;              /* +0x508: CamGlideState (0..7) */
  uint32_t           last_click_mask;    /* +0x50c: mouse button mask for double-click detect */
  uint8_t            dblclick_timer[0x18]; /* +0x510..+0x527: stopwatch (0x008e7e20 / 0x0040e700) */
  float              drag_pan_scale;     /* +0x528: RMB drag pan speed scale */
  float              unk_52c;            /* +0x52c */
  float              unk_530;            /* +0x530 */
  float              orbit_yaw_scale;    /* +0x534: mouse orbit yaw sensitivity */
  float              orbit_pitch_scale;  /* +0x538: mouse orbit pitch_blend sensitivity */
  float              key_yaw_speed;      /* +0x53c: keyboard yaw speed (rad/s) */
  float              key_pitch_speed;    /* +0x540: keyboard pitch_blend speed (1/s) */
  float              move_pos_thresh;    /* +0x544: target movement detect threshold */
  float              move_dist_thresh;   /* +0x548: distance movement detect threshold */
  float              move_yaw_thresh;    /* +0x54c: yaw movement detect threshold */
  float              key_zoom_speed;     /* +0x550: keyboard zoom speed */
  float              wheel_max_step;     /* +0x554: max zoom_norm_tgt step per wheel tick (default 0.25) */
  int32_t            wheel_accum;        /* +0x558: accumulated -wheel_delta (cleared after consume) */
  float              wheel_scale;        /* +0x55c: wheel delta -> zoom_norm_tgt multiplier */
  uint8_t            pad_560[0x10];
  float              gesture_zoom_accum; /* +0x570: gesture zoom accumulator */
  float              gesture_zoom_scale; /* +0x574 */
  float              gesture_rot_accum;  /* +0x578: gesture rotate accumulator */
  float              gesture_rot_scale;  /* +0x57c */
  uint8_t            pad_580;
  uint8_t            is_moving_flag;     /* +0x581: posts 0x0c3e746e / 0x0c3e746f on transitions */
  uint8_t            pad_582[2];
  float              input_step_period;  /* +0x584: orbit/wheel batch period (default 0.0167s, prop 0x0f5961fa) */
  float              input_accum_dt;     /* +0x588: accumulated dt for orbit/wheel step */
  float              orbit_accum_dx;     /* +0x58c: accumulated mouse dx in state 3/4 */
  float              orbit_accum_dy;     /* +0x590: accumulated mouse dy in state 3 */
  uint8_t            pad_594[0x18];
  float              saved_neg_pitch;    /* +0x5ac: PreApply/PostApply temp saved negative pitch_blend */
  float              saved_tilt_dz;      /* +0x5b0: PreApply/PostApply temp target.z offset */
  CamVec3Guest       saved_target_tgt;   /* +0x5b4: PreApply/PostApply temp saved target.tgt */
  float              key_pan_speed;      /* +0x5c0: keyboard pan speed multiplier */
  float              key_pan_dir_x;      /* +0x5c4: normalized 2D key pan X */
  float              key_pan_dir_y;      /* +0x5c8: normalized 2D key pan Y */
  uint8_t            pad_5cc[0x30];
  float              orbit_hold_limit;   /* +0x5fc: threshold for orbit_hold_timer */
  uint32_t           unk_600;            /* +0x600 */
  float              orbit_hold_timer;   /* +0x604 */
  uint8_t            orbit_hold_en;      /* +0x608 */
  uint8_t            orbit_hold_done;    /* +0x609 */
  uint8_t            pad_60a[0x16];
} CamGlideGuest;

_Static_assert(offsetof(CamGlideGuest, base)              == 0x020u, "CamGlideGuest::base");
_Static_assert(offsetof(CamGlideGuest, submod_cinematic)  == 0x448u, "CamGlideGuest::submod_cinematic");
_Static_assert(offsetof(CamGlideGuest, submod_follow)     == 0x4dcu, "CamGlideGuest::submod_follow");
_Static_assert(offsetof(CamGlideGuest, submod_edge)       == 0x4f0u, "CamGlideGuest::submod_edge");
_Static_assert(offsetof(CamGlideGuest, state)             == 0x508u, "CamGlideGuest::state");
_Static_assert(offsetof(CamGlideGuest, drag_pan_scale)    == 0x528u, "CamGlideGuest::drag_pan_scale");
_Static_assert(offsetof(CamGlideGuest, orbit_yaw_scale)   == 0x534u, "CamGlideGuest::orbit_yaw_scale");
_Static_assert(offsetof(CamGlideGuest, orbit_pitch_scale) == 0x538u, "CamGlideGuest::orbit_pitch_scale");
_Static_assert(offsetof(CamGlideGuest, wheel_max_step)    == 0x554u, "CamGlideGuest::wheel_max_step");
_Static_assert(offsetof(CamGlideGuest, wheel_accum)       == 0x558u, "CamGlideGuest::wheel_accum");
_Static_assert(offsetof(CamGlideGuest, wheel_scale)       == 0x55cu, "CamGlideGuest::wheel_scale");
_Static_assert(offsetof(CamGlideGuest, input_step_period) == 0x584u, "CamGlideGuest::input_step_period");
_Static_assert(offsetof(CamGlideGuest, input_accum_dt)    == 0x588u, "CamGlideGuest::input_accum_dt");
_Static_assert(offsetof(CamGlideGuest, orbit_accum_dx)    == 0x58cu, "CamGlideGuest::orbit_accum_dx");
_Static_assert(offsetof(CamGlideGuest, orbit_accum_dy)    == 0x590u, "CamGlideGuest::orbit_accum_dy");
_Static_assert(offsetof(CamGlideGuest, saved_neg_pitch)   == 0x5acu, "CamGlideGuest::saved_neg_pitch");
_Static_assert(offsetof(CamGlideGuest, key_pan_speed)     == 0x5c0u, "CamGlideGuest::key_pan_speed");
_Static_assert(sizeof(CamGlideGuest)                      == 0x620u, "CamGlideGuest size");

/* ============================================================================
 * SC::cRegionCameraController (vtable 0x00d23194, size 0x550, 16B aligned)
 * ============================================================================ */

typedef struct CamRegionGuest {
  uint32_t           vt_cam_ctrl;       /* +0x00: 0x00d23194 */
  uint32_t           vt_unk04;          /* +0x04 */
  uint32_t           vt_handler08;      /* +0x08 */
  uint32_t           vt_rc0c;           /* +0x0c */
  int32_t            ref_count;         /* +0x10 */
  uint8_t            pad_14[0x0c];
  CamBaseModuleGuest base;              /* +0x20..+0x43f: embedded cGameCameraBaseModule */
  uint8_t            pad_440[0x9c];     /* +0x440..+0x4db: embedded transition/region helper */
  uint32_t           state;             /* +0x4dc: 0=idle, 0x0a=mouse orbit drag */
  uint32_t           unk_4e0;
  float              prop_4e4;          /* +0x4e4: prop 0x04d59165 */
  uint8_t            pad_4e8[0x1c];
  float              prop_504;          /* +0x504: prop 0x00c7c4fc */
  float              yaw_limit_rad;     /* +0x508: prop 0x0f17c26d * deg2rad */
  float              prop_50c;          /* +0x50c: prop 0x0f17c26e */
  uint8_t            pad_510[0x18];
  float              prop_528;          /* +0x528: prop 0x08e452f1 */
  uint8_t            pad_52c[0x10];
  float              prop_53c;          /* +0x53c: prop 0xd687d26f */
  float              prop_540;          /* +0x540: prop 0x8f4b3620 */
  float              prop_544;          /* +0x544: prop 0x0e813489 */
  uint8_t            pad_548[8];
} CamRegionGuest;

_Static_assert(offsetof(CamRegionGuest, base)          == 0x020u, "CamRegionGuest::base");
_Static_assert(offsetof(CamRegionGuest, state)         == 0x4dcu, "CamRegionGuest::state");
_Static_assert(offsetof(CamRegionGuest, yaw_limit_rad) == 0x508u, "CamRegionGuest::yaw_limit_rad");
_Static_assert(sizeof(CamRegionGuest)                  == 0x550u, "CamRegionGuest size");

/* ============================================================================
 * SP::cMouseCameraController (vtable 0x00cf8cf8, size 0x128)
 * SC::cWASDCameraController (vtable 0x00d22ebc, size 0x310, derives from Mouse)
 * ============================================================================ */

typedef struct CamMouseGuest {
  uint32_t            vt_cam_ctrl;       /* +0x00: 0x00cf8cf8 (or 0x00d22ebc for WASD) */
  uint32_t            vt_unk04;          /* +0x04 */
  uint32_t            vt_rc08;           /* +0x08 */
  int32_t             ref_count;         /* +0x0c */
  uint32_t            pad_10;            /* +0x10 */
  uint8_t             unk_14;            /* +0x14 */
  uint8_t             exp_zoom_flag;     /* +0x15: 1=exponential zoom & dist-scaled pan */
  uint8_t             world_pan_flag;    /* +0x16: 1=pan target_pos in world space, 0=screen pan */
  uint8_t             pad_17;
  uint32_t            drag_mode;         /* +0x18: 0=orbit, 1=pan, 2..4=zoom */
  uint8_t             pad_1c[8];
  float               speed_scale;       /* +0x24: movement multiplier */
  uint32_t            unk_28;
  float               pan_dist_scale;    /* +0x2c: distance multiplier for pan when exp_zoom_flag!=0 */
  uint8_t             pad_30[0x10];
  CamVec3Guest        last_eye_pos;      /* +0x40: last computed camera world position */
  CamDampedFloatGuest yaw;               /* +0x4c: yaw angle (rad, negated in ComputeTransform) */
  CamDampedFloatGuest pitch;             /* +0x5c: pitch angle (rad) */
  CamDampedFloatGuest roll;              /* +0x6c: roll angle (rad) */
  uint8_t             base_xform[0x24];  /* +0x7c..+0x9f: base orientation matrix / transform seed */
  CamDampedVec3Guest  target_pos;        /* +0xa0: damped target position */
  CamDampedFloatGuest fov_deg;           /* +0xc0: damped FOV */
  CamDampedVec3Guest  offset_dist;       /* +0xd0: (pan_x, pan_y, distance) damped vec3 */
  float               snap_yaw;          /* +0xf0: drag-start snapshot of yaw.cur */
  float               snap_pitch;        /* +0xf4: drag-start snapshot of pitch.cur */
  float               snap_dist;         /* +0xf8: drag-start snapshot of offset_dist.cur.z */
  float               snap_pan_x;        /* +0xfc: drag-start snapshot of offset_dist.cur.x */
  float               snap_pan_y;        /* +0x100: drag-start snapshot of offset_dist.cur.y */
  CamVec3Guest        snap_target;       /* +0x104: drag-start snapshot of target_pos.cur */
  float               pitch_min_rad;     /* +0x110 */
  float               pitch_max_rad;     /* +0x114 */
  float               dist_min;          /* +0x118 */
  float               dist_max;          /* +0x11c */
  float               near_clip;         /* +0x120 */
  float               far_clip;          /* +0x124 */
} CamMouseGuest;

_Static_assert(offsetof(CamMouseGuest, yaw)           == 0x04cu, "CamMouseGuest::yaw");
_Static_assert(offsetof(CamMouseGuest, pitch)         == 0x05cu, "CamMouseGuest::pitch");
_Static_assert(offsetof(CamMouseGuest, roll)          == 0x06cu, "CamMouseGuest::roll");
_Static_assert(offsetof(CamMouseGuest, target_pos)    == 0x0a0u, "CamMouseGuest::target_pos");
_Static_assert(offsetof(CamMouseGuest, fov_deg)       == 0x0c0u, "CamMouseGuest::fov_deg");
_Static_assert(offsetof(CamMouseGuest, offset_dist)   == 0x0d0u, "CamMouseGuest::offset_dist");
_Static_assert(offsetof(CamMouseGuest, snap_yaw)      == 0x0f0u, "CamMouseGuest::snap_yaw");
_Static_assert(offsetof(CamMouseGuest, pitch_min_rad) == 0x110u, "CamMouseGuest::pitch_min_rad");
_Static_assert(offsetof(CamMouseGuest, far_clip)      == 0x124u, "CamMouseGuest::far_clip");
_Static_assert(sizeof(CamMouseGuest)                  == 0x128u, "CamMouseGuest size");

typedef struct CamWASDGuest {
  CamMouseGuest mouse;                   /* +0x000..+0x127: inherited SP::cMouseCameraController */
  uint32_t      key_mask;                /* +0x128: bits 0x01/0x02(fwd/back),0x04/0x08(L/R),0x10/0x20(U/D) */
  float         wasd_speed;              /* +0x12c: base WASD movement speed */
  float         unk_130;                 /* +0x130 */
  float         ortho_clip_half;         /* +0x134: ortho near=-val, far=+val */
  float         ortho_width;             /* +0x138: ortho view width (adjusted by fwd/back) */
  uint32_t      view_mode;               /* +0x13c: 0..5=cardinal ortho views, 6=perspective */
  uint8_t       pad_140[0x1d0];          /* +0x140..+0x30f: key blocker / debug fields */
} CamWASDGuest;

_Static_assert(offsetof(CamWASDGuest, key_mask)   == 0x128u, "CamWASDGuest::key_mask");
_Static_assert(offsetof(CamWASDGuest, view_mode)  == 0x13cu, "CamWASDGuest::view_mode");
_Static_assert(sizeof(CamWASDGuest)               == 0x310u, "CamWASDGuest size");

/* ============================================================================
 * cCameraManager (0x00d06b98, size 0x8c) & SC::cCameraDirector (0x00d25a7c, size 0x18)
 * ============================================================================ */

typedef struct CamManagerGuest {
  uint32_t            vtable;            /* +0x00: 0x00d06b98 */
  uint8_t             pad_04[0x5c];      /* +0x04..+0x5f: refcount, factory hash_map (+0x20), id->idx hash_map (+0x40) */
  CamEastlVectorGuest controllers;       /* +0x60: eastl::vector<SP::cICameraController*> (index 0 = null) */
  uint8_t             pad_70[0x10];
  int32_t             active_index;      /* +0x80: active index into controllers */
  uint32_t            last_prop_version; /* +0x84: triggers hot-reload 0x00512c70 on change */
  uint32_t            viewer_ptr;        /* +0x88: cViewer* passed to Update */
} CamManagerGuest;

_Static_assert(offsetof(CamManagerGuest, controllers)  == 0x60u, "CamManagerGuest::controllers");
_Static_assert(offsetof(CamManagerGuest, active_index) == 0x80u, "CamManagerGuest::active_index");
_Static_assert(offsetof(CamManagerGuest, viewer_ptr)   == 0x88u, "CamManagerGuest::viewer_ptr");
_Static_assert(sizeof(CamManagerGuest)                 == 0x8cu, "CamManagerGuest size");

typedef struct CamDirectorGuest {
  uint32_t vtable;          /* +0x00: 0x00d25a7c */
  int32_t  ref_count;       /* +0x04 */
  uint32_t unk_08;          /* +0x08 */
  uint32_t default_cam_id;  /* +0x0c: 0x2ca33bdb */
  uint32_t prev_cam_id;     /* +0x10: saved by SwitchCamera (0x006d3a50) */
  uint8_t  input_locked;    /* +0x14: checked by 0x00503d80 (blocks all camera input) */
  uint8_t  pan_locked;      /* +0x15: checked by 0x006d39b0 (blocks pan/edge/dblclick) */
  uint8_t  pad_16[2];
} CamDirectorGuest;

_Static_assert(offsetof(CamDirectorGuest, default_cam_id) == 0x0cu, "CamDirectorGuest::default_cam_id");
_Static_assert(offsetof(CamDirectorGuest, prev_cam_id)    == 0x10u, "CamDirectorGuest::prev_cam_id");
_Static_assert(offsetof(CamDirectorGuest, input_locked)   == 0x14u, "CamDirectorGuest::input_locked");
_Static_assert(offsetof(CamDirectorGuest, pan_locked)     == 0x15u, "CamDirectorGuest::pan_locked");
_Static_assert(sizeof(CamDirectorGuest)                   == 0x18u, "CamDirectorGuest size");

/* ============================================================================
 * cViewer (render camera pose sink, size >= 0x2a8)
 * Proven from: 0x0043ac10 (SetTransform), 0x0043ab40, 0x0043a530 (RebuildMatrices),
 *              0x0043aa70 (SetNear), 0x0043aa90 (SetFar), 0x0043af30 (SetFOV),
 *              0x0043a0c0 / 0x0043a370 (UploadSemantics -> 0x00425160).
 * ============================================================================ */

typedef struct CamViewerInnerGuest {
  CamVec4Guest neg_row0;    /* +0x00: -cam_to_world row0 */
  CamVec4Guest row2;        /* +0x10:  cam_to_world row2 */
  CamVec4Guest row1;        /* +0x20:  cam_to_world row1 */
  CamVec4Guest pos;         /* +0x30:  cam_to_world row3 (eye pos) */
  uint8_t      pad_40[0x14];
  float        proj_off_x;  /* +0x54: projection center X offset (cleared to 0 in SetFOV) */
  float        proj_off_y;  /* +0x58: projection center Y offset */
  float        half_w_tan;  /* +0x5c: aspect * tan(fov/2) */
  float        half_h_tan;  /* +0x60: tan(fov/2) */
  float        inv_half_w;  /* +0x64: 1 / half_w_tan */
  float        inv_half_h;  /* +0x68: 1 / half_h_tan */
  uint32_t     proj_type;   /* +0x6c: 1=perspective, 2=ortho, 3=infinite */
  float        near_clip;   /* +0x70 */
  float        far_clip;    /* +0x74 */
  uint8_t      pad_78[8];
  uint16_t     vp_width;    /* +0x80: viewport width in pixels */
  uint16_t     pad_82;
  uint16_t     vp_height;   /* +0x84: viewport height in pixels */
  uint16_t     pad_86;
} CamViewerInnerGuest;

_Static_assert(offsetof(CamViewerInnerGuest, proj_off_x) == 0x54u, "CamViewerInnerGuest::proj_off_x");
_Static_assert(offsetof(CamViewerInnerGuest, half_w_tan) == 0x5cu, "CamViewerInnerGuest::half_w_tan");
_Static_assert(offsetof(CamViewerInnerGuest, proj_type)  == 0x6cu, "CamViewerInnerGuest::proj_type");
_Static_assert(offsetof(CamViewerInnerGuest, near_clip)  == 0x70u, "CamViewerInnerGuest::near_clip");
_Static_assert(offsetof(CamViewerInnerGuest, far_clip)   == 0x74u, "CamViewerInnerGuest::far_clip");
_Static_assert(offsetof(CamViewerInnerGuest, vp_width)   == 0x80u, "CamViewerInnerGuest::vp_width");
_Static_assert(offsetof(CamViewerInnerGuest, vp_height)  == 0x84u, "CamViewerInnerGuest::vp_height");

typedef struct CamViewerGuest {
  float    cam_to_world[16]; /* +0x000: 4x4 camera-to-world matrix (written by 0x004a7850) */
  float    view_mat[16];     /* +0x040: 4x4 view matrix (inverse of cam_to_world) */
  float    proj_mat[16];     /* +0x080: 4x4 projection matrix (rows 1 & 2 swapped in 0x0043a5a4) */
  float    view_proj[16];    /* +0x0c0: 4x4 view * proj */
  float    inv_view_proj[16];/* +0x100: 4x4 inv_proj * inv_view_swapped */
  float    inv_proj[16];     /* +0x140: 4x4 inverse projection */
  uint8_t  frustum[0x100];   /* +0x180..+0x27f: frustum planes built by 0x004ac710 */
  uint32_t sem_201_val;      /* +0x280 */
  uint32_t sem_201_flag;     /* +0x284 */
  float    transform_scale;  /* +0x288: scale passed to 0x0043ab40 */
  uint32_t sem_201_buf_ptr;  /* +0x28c: uploaded to shader semantic 0x201 */
  uint8_t  pad_290[0x14];
  uint32_t inner_ptr;        /* +0x2a4: CamViewerInnerGuest* */
} CamViewerGuest;

_Static_assert(offsetof(CamViewerGuest, cam_to_world)    == 0x000u, "CamViewerGuest::cam_to_world");
_Static_assert(offsetof(CamViewerGuest, view_mat)        == 0x040u, "CamViewerGuest::view_mat");
_Static_assert(offsetof(CamViewerGuest, proj_mat)        == 0x080u, "CamViewerGuest::proj_mat");
_Static_assert(offsetof(CamViewerGuest, view_proj)       == 0x0c0u, "CamViewerGuest::view_proj");
_Static_assert(offsetof(CamViewerGuest, inv_view_proj)   == 0x100u, "CamViewerGuest::inv_view_proj");
_Static_assert(offsetof(CamViewerGuest, inv_proj)        == 0x140u, "CamViewerGuest::inv_proj");
_Static_assert(offsetof(CamViewerGuest, frustum)         == 0x180u, "CamViewerGuest::frustum");
_Static_assert(offsetof(CamViewerGuest, transform_scale) == 0x288u, "CamViewerGuest::transform_scale");
_Static_assert(offsetof(CamViewerGuest, inner_ptr)       == 0x2a4u, "CamViewerGuest::inner_ptr");
_Static_assert(sizeof(CamViewerGuest)                    == 0x2a8u, "CamViewerGuest size");

/* ============================================================================
 * cAppModeManager (+0x48=cCameraManager*, +0x4c=cViewer*) & AppEngine (+0x268=tick)
 * ============================================================================ */

typedef struct CamAppModeManagerGuest {
  uint32_t vtable;          /* +0x00: 0x00d02338 */
  uint8_t  pad_04[0x44];
  uint32_t camera_mgr_ptr;  /* +0x48: CamManagerGuest* (returned by vtbl+0x6c) */
  uint32_t viewer_ptr;      /* +0x4c: CamViewerGuest* */
} CamAppModeManagerGuest;

_Static_assert(offsetof(CamAppModeManagerGuest, camera_mgr_ptr) == 0x48u, "CamAppModeManagerGuest::camera_mgr_ptr");
_Static_assert(offsetof(CamAppModeManagerGuest, viewer_ptr)     == 0x4cu, "CamAppModeManagerGuest::viewer_ptr");
_Static_assert(sizeof(CamAppModeManagerGuest)                   == 0x50u, "CamAppModeManagerGuest size");

typedef struct CamAppEngineGuest {
  uint8_t  pad_000[0x180];
  int32_t  pause_count;     /* +0x180: >0 forces sim_dt = 0.0f (real_dt unaffected) */
  float    time_scale;      /* +0x184: sim_dt = real_dt * time_scale */
  uint32_t fixed_dt_ms;     /* +0x188: >0 overrides clamped dt_ms */
  uint8_t  pad_18c[0xdc];
  uint32_t tick_counter;    /* +0x268: incremented once per AppEngine::Tick (0x004195a5) */
} CamAppEngineGuest;

_Static_assert(offsetof(CamAppEngineGuest, pause_count)  == 0x180u, "CamAppEngineGuest::pause_count");
_Static_assert(offsetof(CamAppEngineGuest, time_scale)   == 0x184u, "CamAppEngineGuest::time_scale");
_Static_assert(offsetof(CamAppEngineGuest, fixed_dt_ms)  == 0x188u, "CamAppEngineGuest::fixed_dt_ms");
_Static_assert(offsetof(CamAppEngineGuest, tick_counter) == 0x268u, "CamAppEngineGuest::tick_counter");

#endif /* SC2013_RW_GUEST_LAYOUTS_CAMERA_H */
