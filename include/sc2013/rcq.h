#ifndef SC2013_RW_GUEST_LAYOUTS_RCQ_H
#define SC2013_RW_GUEST_LAYOUTS_RCQ_H

/*
 * Guest memory layouts and opcode definitions for SimCity 2013 RenderCmdQueue.
 * Target binary: SimCity (2013) Windows x86 EA App retail 10.3.6.0
 * (ImageBase 0x00400000, SizeOfImage 0x00C6E000, TimeDateStamp 0x69EBFE4D;
 * unpacked memory image offset = VA - 0x400000).
 *
 * Pure layout & enum header (no runtime logic).
 */

#include <stddef.h>
#include <stdint.h>

/* ============================================================================
 * Key Guest Virtual Addresses (SimCity.exe, base 0x00400000)
 * ============================================================================ */

#define RCQ_VA_PLAY                   0x0047a520u /* RenderCmdQueue::Play (thiscall) */
#define RCQ_VA_HANDLER_TABLE          0x00de5638u /* uint32_t[73] handler VA table (op 0x00..0x48) */
#define RCQ_VA_STREAM_RESET           0x00c033c0u /* RcqStream::ResetCursor (stream->cursor = stream->begin) */
#define RCQ_VA_STREAM_DESTROY         0x00478760u /* RcqStream::Destroy */
#define RCQ_VA_STREAM_SHIFT           0x004787a0u /* RcqStream::ShiftUnconsumed */
#define RCQ_VA_STREAM_GROW            0x004787d0u /* RcqStream::Grow */
#define RCQ_VA_STREAM_TERMINATE       0x004788c0u /* RcqStream::WriteTerminator (appends 0x49) */
#define RCQ_VA_STREAM_INIT            0x00478a10u /* RcqStream::Init(init_cap, grow_step) */
#define RCQ_VA_PLAYER_CTOR            0x0047b260u /* RcqPlayer::RcqPlayer */
#define RCQ_VA_PLAYER_INIT            0x0047b2b0u /* RcqPlayer::Init */
#define RCQ_VA_PLAYER_DTOR            0x0047b3a0u /* RcqPlayer::Shutdown */
#define RCQ_VA_VBIB_LOCK_HANDLER      0x0047a3f0u /* Shared guest handler for ops 0x3f (VB) & 0x41 (IB) */
#define RCQ_VA_VBIB_UNLOCK_HANDLER    0x0047a440u /* Shared guest handler for ops 0x40 (VB) & 0x42 (IB) */
#define RCQ_VA_QUERY_ISSUE_HANDLER    0x0047a460u /* Guest handler for op 0x3b (Query::Issue + Release) */
#define RCQ_VA_SHADER_PARAM_ENTRY     0x00422ef0u /* Shader parameter uniform upload entry */
#define RCQ_VA_SHADER_PARAM_SEMANTIC  0x00425160u /* Shader semantic ID parameter entry */
#define RCQ_VA_CPU_INSTANCED_DRAW     0x00a4d1e0u /* CPU-instanced draw (bypasses 0x00422ef0) */
#define RCQ_VA_REC_DEVICE_GLOBAL      0x00e738a8u /* Global recording IDirect3DDevice9 proxy pointer */

#define RCQ_OPCODE_COUNT              73u
#define RCQ_OPCODE_MAX                0x48u
#define RCQ_OP_SENTINEL_END           0x49u       /* Any op >= 0x49 terminates Play() loop */

/* Bit 31 set on deferred VB/IB lock opcodes in RcqPlayer::vbib_stream while locked */
#define RCQ_DEFERRED_LOCK_PENDING_BIT 0x80000000u

/* ============================================================================
 * RenderCmdQueue Opcodes (0x00..0x48)
 * Verified against handler dispatch table at 0x00de5638 and IDirect3DDevice9 vtable.
 * ============================================================================ */

typedef enum RcqOpcode {
  RCQ_OP_ADD_REF                       = 0x00u, /* 0x00479b50 -> IDirect3DDevice9::AddRef (+0x004) */
  RCQ_OP_RELEASE                       = 0x01u, /* 0x00479b60 -> IDirect3DDevice9::Release (+0x008) */
  RCQ_OP_DRAW_PRIMITIVE                = 0x02u, /* 0x0047a570 -> IDirect3DDevice9::DrawPrimitive (+0x144) */
  RCQ_OP_DRAW_INDEXED_PRIMITIVE        = 0x03u, /* 0x0047a5a0 -> IDirect3DDevice9::DrawIndexedPrimitive (+0x148) */
  RCQ_OP_SET_STREAM_SOURCE             = 0x04u, /* 0x0047a5f0 -> IDirect3DDevice9::SetStreamSource (+0x190) */
  RCQ_OP_SET_STREAM_SOURCE_FREQ        = 0x05u, /* 0x0047a620 -> IDirect3DDevice9::SetStreamSourceFreq (+0x198) */
  RCQ_OP_SET_VERTEX_DECLARATION        = 0x06u, /* 0x0047a650 -> IDirect3DDevice9::SetVertexDeclaration (+0x15c) */
  RCQ_OP_SET_INDICES                   = 0x07u, /* 0x0047a670 -> IDirect3DDevice9::SetIndices (+0x1a0) */
  RCQ_OP_TEST_COOPERATIVE_LEVEL        = 0x08u, /* 0x00479b70 -> IDirect3DDevice9::TestCooperativeLevel (+0x00c) */
  RCQ_OP_BEGIN_SCENE                   = 0x09u, /* 0x00479b80 -> IDirect3DDevice9::BeginScene (+0x0a4) */
  RCQ_OP_END_SCENE                     = 0x0au, /* 0x00479b90 -> IDirect3DDevice9::EndScene (+0x0a8) */
  RCQ_OP_BEGIN_STATE_BLOCK             = 0x0bu, /* 0x00479ba0 -> IDirect3DDevice9::BeginStateBlock (+0x0f0) */
  RCQ_OP_SET_CURSOR_PROPERTIES         = 0x0cu, /* 0x0047a690 -> IDirect3DDevice9::SetCursorProperties (+0x028) */
  RCQ_OP_SET_DIALOG_BOX_MODE           = 0x0du, /* 0x0047a6c0 -> IDirect3DDevice9::SetDialogBoxMode (+0x050) */
  RCQ_OP_RESET                         = 0x0eu, /* 0x0047a6e0 -> IDirect3DDevice9::Reset (+0x040) */
  RCQ_OP_PRESENT                       = 0x0fu, /* 0x00479ce0 -> IDirect3DDevice9::Present (+0x044) */
  RCQ_OP_UPDATE_SURFACE                = 0x10u, /* 0x0047a700 -> IDirect3DDevice9::UpdateSurface (+0x078) */
  RCQ_OP_UPDATE_TEXTURE                = 0x11u, /* 0x0047a780 -> IDirect3DDevice9::UpdateTexture (+0x07c) */
  RCQ_OP_STRETCH_RECT                  = 0x12u, /* 0x0047a7a0 -> IDirect3DDevice9::StretchRect (+0x088) */
  RCQ_OP_COLOR_FILL                    = 0x13u, /* 0x0047a830 -> IDirect3DDevice9::ColorFill (+0x08c) */
  RCQ_OP_SET_RENDER_TARGET             = 0x14u, /* 0x0047a880 -> IDirect3DDevice9::SetRenderTarget (+0x094) */
  RCQ_OP_SET_DEPTH_STENCIL_SURFACE     = 0x15u, /* 0x0047a8b0 -> IDirect3DDevice9::SetDepthStencilSurface (+0x09c) */
  RCQ_OP_CLEAR                         = 0x16u, /* 0x0047a8d0 -> IDirect3DDevice9::Clear (+0x0ac) */
  RCQ_OP_SET_TRANSFORM                 = 0x17u, /* 0x0047a970 -> IDirect3DDevice9::SetTransform (+0x0b0) */
  RCQ_OP_MULTIPLY_TRANSFORM            = 0x18u, /* 0x0047a9d0 -> IDirect3DDevice9::MultiplyTransform (+0x0b8) */
  RCQ_OP_SET_VIEWPORT                  = 0x19u, /* 0x00479bb0 -> IDirect3DDevice9::SetViewport (+0x0bc) */
  RCQ_OP_SET_MATERIAL                  = 0x1au, /* 0x00479bf0 -> IDirect3DDevice9::SetMaterial (+0x0c4) */
  RCQ_OP_SET_LIGHT                     = 0x1bu, /* 0x0047aa30 -> IDirect3DDevice9::SetLight (+0x0cc) */
  RCQ_OP_LIGHT_ENABLE                  = 0x1cu, /* 0x0047aa90 -> IDirect3DDevice9::LightEnable (+0x0d4) */
  RCQ_OP_SET_CLIP_PLANE                = 0x1du, /* 0x0047aac0 -> IDirect3DDevice9::SetClipPlane (+0x0dc) */
  RCQ_OP_SET_RENDER_STATE              = 0x1eu, /* 0x0047ab20 -> IDirect3DDevice9::SetRenderState (+0x0e4) */
  RCQ_OP_END_STATE_BLOCK               = 0x1fu, /* 0x0047ab50 -> IDirect3DDevice9::EndStateBlock (+0x0f4) */
  RCQ_OP_SET_CLIP_STATUS               = 0x20u, /* 0x00479c30 -> IDirect3DDevice9::SetClipStatus (+0x0f8) */
  RCQ_OP_SET_TEXTURE                   = 0x21u, /* 0x0047ab70 -> IDirect3DDevice9::SetTexture (+0x104) */
  RCQ_OP_SET_TEXTURE_STAGE_STATE       = 0x22u, /* 0x0047aba0 -> IDirect3DDevice9::SetTextureStageState (+0x10c) */
  RCQ_OP_SET_SAMPLER_STATE             = 0x23u, /* 0x0047abd0 -> IDirect3DDevice9::SetSamplerState (+0x114) */
  RCQ_OP_VALIDATE_DEVICE               = 0x24u, /* 0x0047ac00 -> IDirect3DDevice9::ValidateDevice (+0x118) */
  RCQ_OP_SET_PALETTE_ENTRIES           = 0x25u, /* 0x0047ac20 -> IDirect3DDevice9::SetPaletteEntries (+0x11c) */
  RCQ_OP_SET_CURRENT_TEXTURE_PALETTE   = 0x26u, /* 0x0047ac80 -> IDirect3DDevice9::SetCurrentTexturePalette (+0x124) */
  RCQ_OP_SET_SCISSOR_RECT              = 0x27u, /* 0x00479c70 -> IDirect3DDevice9::SetScissorRect (+0x12c) */
  RCQ_OP_SET_SOFTWARE_VERTEX_PROC      = 0x28u, /* 0x0047aca0 -> IDirect3DDevice9::SetSoftwareVertexProcessing (+0x134) */
  RCQ_OP_SET_NPATCH_MODE               = 0x29u, /* 0x00479cb0 -> IDirect3DDevice9::SetNPatchMode (+0x13c) */
  RCQ_OP_DRAW_PRIMITIVE_UP             = 0x2au, /* 0x0047acc0 -> IDirect3DDevice9::DrawPrimitiveUP (+0x14c) */
  RCQ_OP_DRAW_INDEXED_PRIMITIVE_UP     = 0x2bu, /* 0x0047acf0 -> IDirect3DDevice9::DrawIndexedPrimitiveUP (+0x150) */
  RCQ_OP_PROCESS_VERTICES              = 0x2cu, /* 0x0047ad50 -> IDirect3DDevice9::ProcessVertices (+0x154) */
  RCQ_OP_SET_FVF                       = 0x2du, /* 0x0047ada0 -> IDirect3DDevice9::SetFVF (+0x164) */
  RCQ_OP_SET_VERTEX_SHADER             = 0x2eu, /* 0x0047adc0 -> IDirect3DDevice9::SetVertexShader (+0x170) */
  RCQ_OP_SET_PIXEL_SHADER              = 0x2fu, /* 0x0047ade0 -> IDirect3DDevice9::SetPixelShader (+0x1ac) */
  RCQ_OP_DRAW_RECT_PATCH               = 0x30u, /* 0x0047ae00 -> IDirect3DDevice9::DrawRectPatch (+0x1cc) */
  RCQ_OP_DRAW_TRI_PATCH                = 0x31u, /* 0x0047ae60 -> IDirect3DDevice9::DrawTriPatch (+0x1d0) */
  RCQ_OP_DELETE_PATCH                  = 0x32u, /* 0x0047aec0 -> IDirect3DDevice9::DeletePatch (+0x1d4) */
  RCQ_OP_SET_GAMMA_RAMP                = 0x33u, /* 0x0047aee0 -> IDirect3DDevice9::SetGammaRamp (+0x054) */
  RCQ_OP_SET_CURSOR_POSITION           = 0x34u, /* 0x0047af40 -> IDirect3DDevice9::SetCursorPosition (+0x02c) */
  RCQ_OP_SET_VS_CONST_F                = 0x35u, /* 0x0047af70 -> IDirect3DDevice9::SetVertexShaderConstantF (+0x178) */
  RCQ_OP_SET_VS_CONST_I                = 0x36u, /* 0x0047afe0 -> IDirect3DDevice9::SetVertexShaderConstantI (+0x180) */
  RCQ_OP_SET_VS_CONST_B                = 0x37u, /* 0x0047b060 -> IDirect3DDevice9::SetVertexShaderConstantB (+0x188) */
  RCQ_OP_SET_PS_CONST_F                = 0x38u, /* 0x0047b0e0 -> IDirect3DDevice9::SetPixelShaderConstantF (+0x1b4) */
  RCQ_OP_SET_PS_CONST_I                = 0x39u, /* 0x0047b160 -> IDirect3DDevice9::SetPixelShaderConstantI (+0x1bc) */
  RCQ_OP_SET_PS_CONST_B                = 0x3au, /* 0x0047b1e0 -> IDirect3DDevice9::SetPixelShaderConstantB (+0x1c4) */
  RCQ_OP_QUERY_ISSUE_AND_RELEASE       = 0x3bu, /* 0x0047a460 -> IDirect3DQuery9::Issue (+0x18) + Release (+0x08) */
  RCQ_OP_D3DPERF_BEGIN_EVENT           = 0x3cu, /* 0x0047a490 -> d3d9!D3DPERF_BeginEvent (IAT 0x00cee87c) */
  RCQ_OP_D3DPERF_END_EVENT             = 0x3du, /* 0x0047a4d0 -> d3d9!D3DPERF_EndEvent (IAT 0x00cee874) */
  RCQ_OP_D3DPERF_SET_MARKER            = 0x3eu, /* 0x0047a4e0 -> d3d9!D3DPERF_SetMarker (IAT 0x00cee878) */
  RCQ_OP_VB_LOCK_AND_COPY              = 0x3fu, /* 0x0047a3f0 -> IDirect3DVertexBuffer9::Lock (+0x2c) + memcpy */
  RCQ_OP_VB_UNLOCK                     = 0x40u, /* 0x0047a440 -> IDirect3DVertexBuffer9::Unlock (+0x30) */
  RCQ_OP_IB_LOCK_AND_COPY              = 0x41u, /* 0x0047a3f0 -> IDirect3DIndexBuffer9::Lock (+0x2c) + memcpy */
  RCQ_OP_IB_UNLOCK                     = 0x42u, /* 0x0047a440 -> IDirect3DIndexBuffer9::Unlock (+0x30) */
  RCQ_OP_NOP4_ALLOC_MARKER             = 0x43u, /* 0x0047a330 -> skip 4B (post_cb_stream alloc marker, 0x00479dc0) */
  RCQ_OP_CALLBACK_1                    = 0x44u, /* 0x0047a340 -> cdecl fn(a0) */
  RCQ_OP_CALLBACK_2                    = 0x45u, /* 0x0047a360 -> cdecl fn(a0, a1) */
  RCQ_OP_CALLBACK_3                    = 0x46u, /* 0x0047a380 -> cdecl fn(a0, a1, a2) */
  RCQ_OP_CALLBACK_4                    = 0x47u, /* 0x0047a3b0 -> cdecl fn(a0, a1, a2, a3) */
  RCQ_OP_NOP8_QUERY_LINK               = 0x48u, /* 0x0047a3e0 -> skip 8B (abort-cleanup query chain, 0x0044b7a0) */
  RCQ_OP_END                           = 0x49u  /* 0x0047a544 -> end-of-stream sentinel */
} RcqOpcode;

/* ============================================================================
 * Guest Struct Layouts (32-bit x86 guest addresses represented as uint32_t)
 * ============================================================================ */

/* Command stream buffer object (size 0x14).
 * Proven from: 0x00478760 (Destroy), 0x004787a0 (Shift), 0x004787d0 (Grow),
 *              0x004788c0 (WriteTerminator), 0x00478a10 (Init), 0x00c033c0 (ResetCursor). */
typedef struct RcqStreamGuest {
  uint32_t begin;     /* +0x00: base VA of command stream heap buffer */
  uint32_t cursor;    /* +0x04: write cursor while recording; read cursor during Play() */
  uint32_t limit;     /* +0x08: begin + capacity - 4 (guard VA checked before 4B write) */
  uint32_t capacity;  /* +0x0c: allocated buffer size in bytes (256B aligned, min 0x2000) */
  uint32_t grow_step; /* +0x10: growth increment in bytes (256B aligned, min 0x2000) */
} RcqStreamGuest;

_Static_assert(offsetof(RcqStreamGuest, begin)     == 0x00u, "RcqStreamGuest::begin");
_Static_assert(offsetof(RcqStreamGuest, cursor)    == 0x04u, "RcqStreamGuest::cursor");
_Static_assert(offsetof(RcqStreamGuest, limit)     == 0x08u, "RcqStreamGuest::limit");
_Static_assert(offsetof(RcqStreamGuest, capacity)  == 0x0cu, "RcqStreamGuest::capacity");
_Static_assert(offsetof(RcqStreamGuest, grow_step) == 0x10u, "RcqStreamGuest::grow_step");
_Static_assert(sizeof(RcqStreamGuest)              == 0x14u, "RcqStreamGuest size");

/* Linear/ring staging arena object (size 0x40).
 * Proven from: 0x00478820 (ctor), 0x00478840 (retire/advance), 0x00478860 (free_old),
 *              0x004788a0 (reset), 0x004788f0 (dtor), 0x00478930 (init), 0x00478980 (alloc). */
typedef struct RcqLinearArenaGuest {
  uint32_t base;            /* +0x00: active 16B-aligned buffer base VA */
  uint32_t write_cur;       /* +0x04: bump allocation pointer */
  uint32_t end;             /* +0x08: base + capacity */
  uint32_t wrap_cur;        /* +0x0c: wrap-around allocation cursor (non-growable mode) */
  uint32_t retired_mark;    /* +0x10: high-water retired pointer (updated by 0x00478840) */
  uint32_t capacity;        /* +0x14: current buffer capacity (256B aligned) */
  uint8_t  growable;        /* +0x18: 1 = allocate new 1.5x slab on overflow, 0 = ring-wrap */
  uint8_t  pad_19[3];       /* +0x19: padding */
  uint32_t old_slabs[8];    /* +0x1c: up to 8 retired slab base VAs freed at reset */
  uint32_t old_slab_count;  /* +0x3c: number of valid entries in old_slabs[] */
} RcqLinearArenaGuest;

_Static_assert(offsetof(RcqLinearArenaGuest, base)           == 0x00u, "RcqLinearArenaGuest::base");
_Static_assert(offsetof(RcqLinearArenaGuest, write_cur)      == 0x04u, "RcqLinearArenaGuest::write_cur");
_Static_assert(offsetof(RcqLinearArenaGuest, end)            == 0x08u, "RcqLinearArenaGuest::end");
_Static_assert(offsetof(RcqLinearArenaGuest, wrap_cur)       == 0x0cu, "RcqLinearArenaGuest::wrap_cur");
_Static_assert(offsetof(RcqLinearArenaGuest, retired_mark)   == 0x10u, "RcqLinearArenaGuest::retired_mark");
_Static_assert(offsetof(RcqLinearArenaGuest, capacity)       == 0x14u, "RcqLinearArenaGuest::capacity");
_Static_assert(offsetof(RcqLinearArenaGuest, growable)       == 0x18u, "RcqLinearArenaGuest::growable");
_Static_assert(offsetof(RcqLinearArenaGuest, old_slabs)      == 0x1cu, "RcqLinearArenaGuest::old_slabs");
_Static_assert(offsetof(RcqLinearArenaGuest, old_slab_count) == 0x3cu, "RcqLinearArenaGuest::old_slab_count");
_Static_assert(sizeof(RcqLinearArenaGuest)                   == 0x40u, "RcqLinearArenaGuest size");

/* Deferred VB/IB lock hash-table node (size 0x10; proven from 0x0047a0b0 / 0x0047a120). */
typedef struct RcqLockHashNodeGuest {
  uint32_t next;     /* +0x00: next node VA in bucket or free list */
  uint32_t buf_va;   /* +0x04: IDirect3D{Vertex,Index}Buffer9* guest VA */
  uint32_t offset;   /* +0x08: OffsetToLock */
  uint32_t size;     /* +0x0c: SizeToLock */
} RcqLockHashNodeGuest;

_Static_assert(sizeof(RcqLockHashNodeGuest) == 0x10u, "RcqLockHashNodeGuest size");

/* Pending VB/IB lock patch slot (size 0x08; proven from 0x0047a1a0 / 0x0047b7e0). */
typedef struct RcqPendingLockGuest {
  uint32_t buf_va;        /* +0x00: locked buffer guest VA */
  uint32_t stream_offset; /* +0x04: byte offset into vbib_stream of the 0x8000003f/0x80000041 dword */
} RcqPendingLockGuest;

_Static_assert(sizeof(RcqPendingLockGuest) == 0x08u, "RcqPendingLockGuest size");

/* RenderCmdQueue Player object (prefix + deferred-lock tables; size 0x108fc).
 * Proven from: 0x0047a520 (Play), 0x0047b260 (ctor), 0x0047b2b0 (Init),
 *              0x0047b3a0 (Shutdown), 0x0047b4f0 (FlushVBIB), 0x0047bc10 (SubmitAsync),
 *              0x0047a0b0 / 0x0047a120 / 0x0047a1a0 (VB/IB lock tracker). */
typedef struct RcqPlayerGuest {
  uint32_t cmd_stream;          /* +0x00: RcqStreamGuest* main D3D9 command stream */
  uint32_t cmd_arena;           /* +0x04: RcqLinearArenaGuest* main staging arena */
  uint32_t vbib_stream;         /* +0x08: RcqStreamGuest* deferred VB/IB lock/unlock stream */
  uint32_t vbib_arena;          /* +0x0c: RcqLinearArenaGuest* deferred VB/IB staging arena */
  uint32_t post_cb_stream;      /* +0x10: RcqStreamGuest* post-frame callback stream (0x43..0x47) */
  uint32_t post_cb_arena;       /* +0x14: RcqLinearArenaGuest* post-frame callback arena */
  uint32_t d3d9_device;         /* +0x18: IDirect3DDevice9* guest COM proxy VA */
  uint8_t  enabled;             /* +0x1c: Play() executes loop only if non-zero (init 1) */
  uint8_t  device_lost;         /* +0x1d: cleared at Play() entry; set to 1 if Present() == D3DERR_DEVICELOST */
  uint8_t  did_present;         /* +0x1e: cleared at Play() entry; set to 1 by op 0x0f (Present) */
  uint8_t  async_vbib_enabled;  /* +0x1f: set to 1 in Init() (0x0047b332) */
  uint8_t  vbib_hooks_active;   /* +0x20: set to 1 in SubmitAsync() (0x0047bc8f), cleared in FlushVBIB() */
  uint8_t  pad_21[7];           /* +0x21: alignment padding before lock object */
  uint8_t  vbib_mutex[0x28];    /* +0x28: Win32 mutex/CS wrapper (ctor 0x8ee200, lock 0x8ee110, unlock 0x8ee1d0) */
  uint32_t job_play;            /* +0x50: async job executing 0x0047b430 -> Play() */
  uint32_t job_54;              /* +0x54: sync job handle */
  uint32_t job_58;              /* +0x58: sync job handle */
  uint32_t job_5c;              /* +0x5c: sync job handle */
  uint32_t job_60;              /* +0x60: sync job handle */
  uint32_t job_64;              /* +0x64: sync job handle */
  uint32_t job_vbib_flush;      /* +0x68: async job executing 0x0047bc00 -> FlushVBIB() */
  uint32_t overflow_alloc_head; /* +0x6c: singly-linked list of overflow heap allocs (0x0047b75c) */
  uint32_t lock_buckets[512];   /* +0x70: 512-bucket hash table of RcqLockHashNodeGuest* */
  RcqLockHashNodeGuest lock_pool[4096]; /* +0x870: 4096-entry node pool (0x10000 bytes) */
  uint32_t lock_pool_free;      /* +0x10870: free-list head for lock_pool */
  uint32_t lock_pool_used;      /* +0x10874: bump count in lock_pool (max 4096) */
  RcqPendingLockGuest pending_locks[16]; /* +0x10878: active unlocked-pending VB/IB entries */
  uint32_t pending_lock_count;  /* +0x108f8: active count in pending_locks[] */
} RcqPlayerGuest;

_Static_assert(offsetof(RcqPlayerGuest, cmd_stream)          == 0x00u,    "RcqPlayerGuest::cmd_stream");
_Static_assert(offsetof(RcqPlayerGuest, vbib_stream)         == 0x08u,    "RcqPlayerGuest::vbib_stream");
_Static_assert(offsetof(RcqPlayerGuest, post_cb_stream)      == 0x10u,    "RcqPlayerGuest::post_cb_stream");
_Static_assert(offsetof(RcqPlayerGuest, d3d9_device)         == 0x18u,    "RcqPlayerGuest::d3d9_device");
_Static_assert(offsetof(RcqPlayerGuest, enabled)             == 0x1cu,    "RcqPlayerGuest::enabled");
_Static_assert(offsetof(RcqPlayerGuest, device_lost)         == 0x1du,    "RcqPlayerGuest::device_lost");
_Static_assert(offsetof(RcqPlayerGuest, did_present)         == 0x1eu,    "RcqPlayerGuest::did_present");
_Static_assert(offsetof(RcqPlayerGuest, async_vbib_enabled)  == 0x1fu,    "RcqPlayerGuest::async_vbib_enabled");
_Static_assert(offsetof(RcqPlayerGuest, vbib_hooks_active)   == 0x20u,    "RcqPlayerGuest::vbib_hooks_active");
_Static_assert(offsetof(RcqPlayerGuest, vbib_mutex)          == 0x28u,    "RcqPlayerGuest::vbib_mutex");
_Static_assert(offsetof(RcqPlayerGuest, job_play)            == 0x50u,    "RcqPlayerGuest::job_play");
_Static_assert(offsetof(RcqPlayerGuest, job_vbib_flush)      == 0x68u,    "RcqPlayerGuest::job_vbib_flush");
_Static_assert(offsetof(RcqPlayerGuest, overflow_alloc_head) == 0x6cu,    "RcqPlayerGuest::overflow_alloc_head");
_Static_assert(offsetof(RcqPlayerGuest, lock_buckets)        == 0x70u,    "RcqPlayerGuest::lock_buckets");
_Static_assert(offsetof(RcqPlayerGuest, lock_pool)           == 0x870u,   "RcqPlayerGuest::lock_pool");
_Static_assert(offsetof(RcqPlayerGuest, lock_pool_free)      == 0x10870u, "RcqPlayerGuest::lock_pool_free");
_Static_assert(offsetof(RcqPlayerGuest, lock_pool_used)      == 0x10874u, "RcqPlayerGuest::lock_pool_used");
_Static_assert(offsetof(RcqPlayerGuest, pending_locks)       == 0x10878u, "RcqPlayerGuest::pending_locks");
_Static_assert(offsetof(RcqPlayerGuest, pending_lock_count)  == 0x108f8u, "RcqPlayerGuest::pending_lock_count");
_Static_assert(sizeof(RcqPlayerGuest)                        == 0x108fcu, "RcqPlayerGuest size");

#endif /* SC2013_RW_GUEST_LAYOUTS_RCQ_H */
