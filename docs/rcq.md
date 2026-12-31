# SimCity (2013) `RenderCmdQueue` Specification

Target binary: SimCity (2013) Windows x86 EA App retail `10.3.6.0` (`ImageBase = 0x00400000`, `SizeOfImage = 0x00C6E000`, `TimeDateStamp = 0x69EBFE4D`).

Companion files:
- Pure C11 header: [`include/sc2013/rcq.h`](../include/sc2013/rcq.h)
- Machine-readable opcode table: [`data/rcq_opcodes.json`](../data/rcq_opcodes.json)

---

## 1. Architecture & Replay Pipeline

SimCity (2013) decouples D3D9 command generation from D3D9 device submission using an in-memory command stream (`RenderCmdQueue`):

1. **Recording:** The main thread calls methods on a proxy `IDirect3DDevice9` (`[0x00e738a8]`, vtable `0x00cfb900`). Each device method encodes a 4-byte little-endian opcode (`0x00..0x48`) followed by fixed-length or variable-length operands into an `RcqStreamGuest` buffer.
2. **Staging Arena:** Bulk vertex/index lock payloads (`op 0x3f` / `op 0x41`) and user-pointer draw payloads (`op 0x2a` / `op 0x2b`) are copied into a 16-byte-aligned linear/ring staging arena (`RcqLinearArenaGuest`), and the stream records the 32-bit guest virtual address of that staged payload.
3. **Termination & Replay (`RenderCmdQueue::Play` @ `0x0047a520`):**
   - Before submission, callers (e.g. `0x004200cc`) invoke `0x004788c0` to append sentinel opcode `0x00000049` (`stream->cursor += 4`).
   - `RenderCmdQueue::Play` (`__thiscall`, `ecx = RcqPlayerGuest*`):
     1. Resets `stream->cursor = stream->begin` (`0x00c033c0`), clears `player->device_lost (+0x1d)` and `player->did_present (+0x1e)`. If `player->enabled (+0x1c) == 0`, returns immediately.
     2. Reads `op = *(uint32_t*)cursor; cursor += 4;`. If `op >= 0x49`, resets `stream->cursor = stream->begin` and returns.
     3. For `0x00 <= op <= 0x48`, dispatches `((void(__thiscall*)(RcqPlayerGuest*))(*(uint32_t*)(0x00de5638 + op * 4)))(player)`.
4. **Deferred VB/IB Lock Patching:** While async VB/IB hooking is active (`player->vbib_hooks_active +0x20`), locked VB/IB commands in `vbib_stream` have bit 31 (`0x80000000`) set on their opcode (`0x8000003f` / `0x80000041`) and are tracked in `player->pending_locks[16]`. `0x0047a1a0` clears bit 31 once unlocked before replay.

---

## 2. Guest Struct Layouts

All sizes and offsets below are verified by `_Static_assert` in [`include/sc2013/rcq.h`](../include/sc2013/rcq.h).

### 2.1 `RcqStreamGuest` (`0x14` bytes)

Proven from `0x00478760` (`Destroy`), `0x004787a0` (`ShiftUnconsumed`), `0x004787d0` (`Grow`), `0x004788c0` (`WriteTerminator`), `0x00478a10` (`Init`), and `0x00c033c0` (`ResetCursor`).

| Offset | Type | Field | Meaning |
|---:|---|---|---|
| `+0x00` | `uint32_t` | `begin` | Heap buffer base guest VA |
| `+0x04` | `uint32_t` | `cursor` | Write cursor while recording (`cursor - begin` = total bytes incl. `0x49`); read cursor during `Play()` |
| `+0x08` | `uint32_t` | `limit` | Guard VA (`begin + capacity - 4`, reserving 4 bytes for sentinel `0x49`) |
| `+0x0c` | `uint32_t` | `capacity` | Allocated capacity in bytes (256B aligned, min `0x2000`) |
| `+0x10` | `uint32_t` | `grow_step` | Growth increment in bytes (256B aligned, min `0x2000`) |

### 2.2 `RcqLinearArenaGuest` (`0x40` bytes)

Proven from `0x00478820..0x00478980`. Provides 16-byte-aligned bump/ring staging for dynamic VB/IB uploads and callback data, reset after `Play()` completes.

| Offset | Type | Field | Meaning |
|---:|---|---|---|
| `+0x00` | `uint32_t` | `base` | Active 16B-aligned slab base VA |
| `+0x04` | `uint32_t` | `write_cur` | Bump allocation pointer |
| `+0x08` | `uint32_t` | `end` | `base + capacity` |
| `+0x0c` | `uint32_t` | `wrap_cur` | Wrap-around cursor (non-growable ring mode) |
| `+0x10` | `uint32_t` | `retired_mark` | High-water retired pointer (`0x00478840`) |
| `+0x14` | `uint32_t` | `capacity` | Current capacity (256B aligned) |
| `+0x18` | `uint8_t` | `growable` | `1` = allocate 1.5x slab on overflow; `0` = ring-wrap |
| `+0x1c` | `uint32_t[8]` | `old_slabs` | Up to 8 retired slab base VAs freed at reset |
| `+0x3c` | `uint32_t` | `old_slab_count` | Valid entry count in `old_slabs[]` |

### 2.3 `RcqPlayerGuest` (`0x108fc` bytes)

Proven from `0x0047b260` (`ctor`), `0x0047b2b0` (`Init`), `0x0047b3a0` (`Shutdown`), `0x0047b4f0` (`FlushVBIB`), `0x0047bc10` (`SubmitAsync`), and `0x0047a520` (`Play`).

| Offset | Type | Field | Meaning |
|---:|---|---|---|
| `+0x00` | `uint32_t` | `cmd_stream` | `RcqStreamGuest*` main D3D9 command stream |
| `+0x04` | `uint32_t` | `cmd_arena` | `RcqLinearArenaGuest*` main staging arena |
| `+0x08` | `uint32_t` | `vbib_stream` | `RcqStreamGuest*` deferred VB/IB lock/unlock stream |
| `+0x0c` | `uint32_t` | `vbib_arena` | `RcqLinearArenaGuest*` deferred VB/IB staging arena |
| `+0x10` | `uint32_t` | `post_cb_stream` | `RcqStreamGuest*` post-frame callback stream (`0x43..0x47`) |
| `+0x14` | `uint32_t` | `post_cb_arena` | `RcqLinearArenaGuest*` post-frame callback arena |
| `+0x18` | `uint32_t` | `d3d9_device` | Target `IDirect3DDevice9*` guest COM proxy VA |
| `+0x1c` | `uint8_t` | `enabled` | `Play()` executes only when non-zero (init `1`) |
| `+0x1d` | `uint8_t` | `device_lost` | Cleared at `Play()` entry; set to `1` if `Present()` returns `D3DERR_DEVICELOST (0x88760868)` |
| `+0x1e` | `uint8_t` | `did_present` | Cleared at `Play()` entry; set to `1` by `op 0x0f` (`Present`) |
| `+0x1f` | `uint8_t` | `async_vbib_enabled` | Set to `1` in `Init()` (`0x0047b332`) |
| `+0x20` | `uint8_t` | `vbib_hooks_active` | Set in `SubmitAsync()` (`0x0047bc8f`), cleared in `FlushVBIB()` |
| `+0x28..0x4f` | `uint8_t[40]` | `vbib_mutex` | Win32 mutex/CS wrapper (`0x8ee200` / `0x8ee110` / `0x8ee1d0`) |
| `+0x50..0x68` | `uint32_t[7]` | `job_*` | Async play job (`+0x50`), sync handles, VB/IB flush job (`+0x68`) |
| `+0x6c` | `uint32_t` | `overflow_alloc_head` | Singly-linked list of overflow heap allocations (`0x0047b75c`) |
| `+0x70` | `uint32_t[512]` | `lock_buckets` | 512-bucket hash table of `RcqLockHashNodeGuest*` |
| `+0x870` | `RcqLockHashNodeGuest[4096]` | `lock_pool` | 4096-entry node pool (`0x10000` bytes; `16 B` each) |
| `+0x10870` | `uint32_t` | `lock_pool_free` | Free-list head for `lock_pool` |
| `+0x10874` | `uint32_t` | `lock_pool_used` | Bump count in `lock_pool` (max 4096) |
| `+0x10878` | `RcqPendingLockGuest[16]` | `pending_locks` | Active pending VB/IB lock patch slots (`8 B` each) |
| `+0x108f8` | `uint32_t` | `pending_lock_count` | Active count in `pending_locks[]` |

---

## 3. Variable-Length Encoding Rules

1. **`opt_struct(N)`** (used by `0x0f, 0x10, 0x12, 0x13, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1d, 0x20, 0x25, 0x27, 0x30, 0x31, 0x33`):
   - Reads a 4-byte `flag`.
   - If `flag == 0`, the C++ pointer argument is `NULL`; consumes **4 bytes**.
   - Otherwise (`flag` is typically `0xffffffff`), `N` raw struct bytes immediately follow; consumes **`4 + N` bytes**.

2. **`opt_array(count * elem_size, pad16=false)`** (used by `0x16 Clear`, `0x36 VSConstI`, `0x37 VSConstB`, `0x38 PSConstF`, `0x39 PSConstI`, `0x3a PSConstB`):
   - Let `byte_sz = (count * elem_size) & 0xffffffff`.
   - **Zero-size edge case:** If `byte_sz == 0`, **no flag dword is written or read** — pointer is `NULL`, consumes **0 extra bytes**.
   - If `byte_sz != 0`: reads 4-byte `hdr` at `p2`. If `hdr == 0`, pointer is `NULL` and cursor advances to `p2 + 4`. Otherwise data starts at `p2 + 4` (`byte_sz` bytes) and cursor advances to `p2 + ((byte_sz + 7) & ~3)`.

3. **`opt_array_pad16(count * 16)`** (**exclusively `op 0x35 SetVertexShaderConstantF`**, encoder `0x0044bb10`, decoder `0x0047af70`):
   - Let `byte_sz = (count << 4) & 0xffffffff`. If `byte_sz == 0`, consumes **0 extra bytes** (no flag dword).
   - If `byte_sz != 0`: reads 4-byte `hdr` at `p2`. If `hdr == 0`, pointer is `NULL` and cursor advances to `p2 + 4`.
   - If `hdr != 0`: encoder writes `hdr = 0xfffffff0 | ((src - (p2 + 4)) & 0xf)` to preserve 16-byte alignment parity with the source pointer. Decoder extracts `pad = hdr & 0xf` (0/4/8/12), reads data from `p2 + pad + 4`, and advances cursor to `(p2 + pad) + ((byte_sz + 7) & ~3)`.

4. **`opt_wstr(wlen)`** (used by `0x3c D3DPERF_BeginEvent` and `0x3e D3DPERF_SetMarker`):
   - Let `byte_sz = (wlen * 2 + 2) & 0xffffffff`.
   - If `byte_sz == 0` (i.e. `wlen == 0xffffffff` encoding a `NULL` string), passes `NULL` and consumes **0 extra bytes**.
   - Otherwise reads UTF-16LE string including NUL terminator (`byte_sz` bytes) and advances cursor by `(byte_sz + 3) & ~3`.

5. **Stream Terminator:** Any opcode `>= 0x49` (canonical value `0x00000049`, 4 bytes) terminates `RenderCmdQueue::Play`.

---

## 4. Upstream Shader Constant & Particle Entry Points

- **`0x00422ef0` (`ShaderParam::CommitConstF`)**: `cdecl(const float* data, uint32_t startReg, uint32_t vec4Count, uint32_t isVS)`. Falls back to the global zero-vector buffer at `0x00e52f04` if `data == NULL`, then invokes `[0x00e738a8]->SetVertexShaderConstantF` (`op 0x35`, `isVS != 0`) or `SetPixelShaderConstantF` (`op 0x38`, `isVS == 0`). All shader constant writes in the engine pass through this function.
- **`0x00425160` (`RenderStateCache::SetParamSlot`)**: `cdecl(uint16_t slot, uint32_t value, uint8_t forceDirty)`. Updates `0x00e71548[slot]`, sets per-slot dirty bit in `0x00e71448[slot >> 5]`, ORs `0x00e73ddc |= 8`, and pushes old values onto the scope stack `0x00e53020` (depth `[0x00e54b20]`).
- **`0x00a4d1e0` (`SwarmVfx::BuildParticleQuads`)**: Expands Swarm particle linked lists directly into locked dynamic vertex buffers uploaded via `op 0x3f` (`VB_LockAndCopy`), bypassing `0x00422ef0`.

---

## 5. Complete 73-Opcode Table (`0x00..0x48`)

Observed counts below come from 300 captured 4K retail city frames (100 static paused + 100 camera pan/zoom + 100 high-speed interactive): **26/73** opcodes observed (`18,126,796` total commands, `1,437,966` draw calls), **47/73** unobserved in city gameplay (all 73 statically verified against `0x00de5638`).

| Op | Name | Size Rule | Operands | D3D9 Target / Semantics | Handler VA | 300-Frame Count |
|---|---|---|---|---|---|---:|
| `0x00` | `AddRef` | `fixed:4` | *(none)* | `IUnknown::AddRef` (`vtbl+0x004`) | `0x00479b50` | 0 |
| `0x01` | `Release` | `fixed:4` | *(none)* | `IUnknown::Release` (`vtbl+0x008`) | `0x00479b60` | 0 |
| `0x02` | `DrawPrimitive` | `fixed:16` | `u32 PrimitiveType`, `u32 StartVertex`, `u32 PrimitiveCount` | `IDirect3DDevice9::DrawPrimitive` (`vtbl+0x144`) | `0x0047a570` | 39,028 |
| `0x03` | `DrawIndexedPrimitive` | `fixed:28` | `u32 PrimitiveType`, `i32 BaseVertexIndex`, `u32 MinVertexIndex`, `u32 NumVertices`, `u32 StartIndex`, `u32 PrimitiveCount` | `IDirect3DDevice9::DrawIndexedPrimitive` (`vtbl+0x148`) | `0x0047a5a0` | 1,398,938 |
| `0x04` | `SetStreamSource` | `fixed:20` | `u32 StreamNumber`, `IDirect3DVertexBuffer9* pStreamData`, `u32 OffsetInBytes`, `u32 Stride` | `IDirect3DDevice9::SetStreamSource` (`vtbl+0x190`) | `0x0047a5f0` | 1,522,791 |
| `0x05` | `SetStreamSourceFreq` | `fixed:12` | `u32 StreamNumber`, `u32 Divider` | `IDirect3DDevice9::SetStreamSourceFreq` (`vtbl+0x198`) | `0x0047a620` | 707,816 |
| `0x06` | `SetVertexDeclaration` | `fixed:8` | `IDirect3DVertexDeclaration9* pDecl` | `IDirect3DDevice9::SetVertexDeclaration` (`vtbl+0x15c`) | `0x0047a650` | 672,107 |
| `0x07` | `SetIndices` | `fixed:8` | `IDirect3DIndexBuffer9* pIndexData` | `IDirect3DDevice9::SetIndices` (`vtbl+0x1a0`) | `0x0047a670` | 679,358 |
| `0x08` | `TestCooperativeLevel` | `fixed:4` | *(none)* | `IDirect3DDevice9::TestCooperativeLevel` (`vtbl+0x00c`) | `0x00479b70` | 0 |
| `0x09` | `BeginScene` | `fixed:4` | *(none)* | `IDirect3DDevice9::BeginScene` (`vtbl+0x0a4`); note engine calls `BeginScene` directly outside RCQ | `0x00479b80` | 0 |
| `0x0a` | `EndScene` | `fixed:4` | *(none)* | `IDirect3DDevice9::EndScene` (`vtbl+0x0a8`) | `0x00479b90` | 300 |
| `0x0b` | `BeginStateBlock` | `fixed:4` | *(none)* | `IDirect3DDevice9::BeginStateBlock` (`vtbl+0x0f0`) | `0x00479ba0` | 0 |
| `0x0c` | `SetCursorProperties` | `fixed:16` | `u32 XHotSpot`, `u32 YHotSpot`, `IDirect3DSurface9* pCursorBitmap` | `IDirect3DDevice9::SetCursorProperties` (`vtbl+0x028`) | `0x0047a690` | 0 |
| `0x0d` | `SetDialogBoxMode` | `fixed:8` | `u32 bEnableDialogs` | `IDirect3DDevice9::SetDialogBoxMode` (`vtbl+0x050`) | `0x0047a6c0` | 0 |
| `0x0e` | `Reset` | `fixed:8` | `ptr32 pPresentationParameters` (56B `D3DPRESENT_PARAMETERS`) | `IDirect3DDevice9::Reset` (`vtbl+0x040`) | `0x0047a6e0` | 0 |
| `0x0f` | `Present` | `var:4+opt_struct(16)+opt_struct(16)+8` | `opt<RECT,16> pSourceRect`, `opt<RECT,16> pDestRect`, `u32 hDestWindowOverride`, `ptr32 pDirtyRegion` | `IDirect3DDevice9::Present` (`vtbl+0x044`); sets `player+0x1e=1` and `player+0x1d=1` on `DEVICELOST` | `0x00479ce0` | 300 |
| `0x10` | `UpdateSurface` | `var:4+4+opt_struct(16)+4+opt_struct(8)` | `IDirect3DSurface9* pSrc`, `opt<RECT,16> pSrcRect`, `IDirect3DSurface9* pDst`, `opt<POINT,8> pDstPt` | `IDirect3DDevice9::UpdateSurface` (`vtbl+0x078`) | `0x0047a700` | 0 |
| `0x11` | `UpdateTexture` | `fixed:12` | `IDirect3DBaseTexture9* pSrc`, `IDirect3DBaseTexture9* pDst` | `IDirect3DDevice9::UpdateTexture` (`vtbl+0x07c`) | `0x0047a780` | 0 |
| `0x12` | `StretchRect` | `var:4+4+opt_struct(16)+4+opt_struct(16)+4` | `IDirect3DSurface9* pSrc`, `opt<RECT,16> pSrcRect`, `IDirect3DSurface9* pDst`, `opt<RECT,16> pDstRect`, `u32 Filter` | `IDirect3DDevice9::StretchRect` (`vtbl+0x088`) | `0x0047a7a0` | 300 |
| `0x13` | `ColorFill` | `var:4+4+opt_struct(16)+4` | `IDirect3DSurface9* pSurface`, `opt<RECT,16> pRect`, `u32 color` | `IDirect3DDevice9::ColorFill` (`vtbl+0x08c`) | `0x0047a830` | 0 |
| `0x14` | `SetRenderTarget` | `fixed:12` | `u32 RenderTargetIndex`, `IDirect3DSurface9* pRenderTarget` | `IDirect3DDevice9::SetRenderTarget` (`vtbl+0x094`) | `0x0047a880` | 45,495 |
| `0x15` | `SetDepthStencilSurface` | `fixed:8` | `IDirect3DSurface9* pNewZStencil` | `IDirect3DDevice9::SetDepthStencilSurface` (`vtbl+0x09c`) | `0x0047a8b0` | 9,979 |
| `0x16` | `Clear` | `var:4+4+opt_array(Count*16)+16` | `u32 Count`, `opt_arr<D3DRECT[Count]> pRects`, `u32 Flags`, `u32 Color`, `f32 Z`, `u32 Stencil` | `IDirect3DDevice9::Clear` (`vtbl+0x0ac`) | `0x0047a8d0` | 5,787 |
| `0x17` | `SetTransform` | `var:4+4+opt_struct(64)` | `u32 State`, `opt<D3DMATRIX,64> pMatrix` | `IDirect3DDevice9::SetTransform` (`vtbl+0x0b0`) | `0x0047a970` | 0 |
| `0x18` | `MultiplyTransform` | `var:4+4+opt_struct(64)` | `u32 State`, `opt<D3DMATRIX,64> pMatrix` | `IDirect3DDevice9::MultiplyTransform` (`vtbl+0x0b8`) | `0x0047a9d0` | 0 |
| `0x19` | `SetViewport` | `var:4+opt_struct(24)` | `opt<D3DVIEWPORT9,24> pViewport` | `IDirect3DDevice9::SetViewport` (`vtbl+0x0bc`) | `0x00479bb0` | 40,562 |
| `0x1a` | `SetMaterial` | `var:4+opt_struct(68)` | `opt<D3DMATERIAL9,68> pMaterial` | `IDirect3DDevice9::SetMaterial` (`vtbl+0x0c4`) | `0x00479bf0` | 0 |
| `0x1b` | `SetLight` | `var:4+4+opt_struct(104)` | `u32 Index`, `opt<D3DLIGHT9,104> pLight` | `IDirect3DDevice9::SetLight` (`vtbl+0x0cc`) | `0x0047aa30` | 0 |
| `0x1c` | `LightEnable` | `fixed:12` | `u32 Index`, `u32 Enable` | `IDirect3DDevice9::LightEnable` (`vtbl+0x0d4`) | `0x0047aa90` | 0 |
| `0x1d` | `SetClipPlane` | `var:4+4+opt_struct(16)` | `u32 Index`, `opt<float[4],16> pPlane` | `IDirect3DDevice9::SetClipPlane` (`vtbl+0x0dc`) | `0x0047aac0` | 0 |
| `0x1e` | `SetRenderState` | `fixed:12` | `u32 State`, `u32 Value` | `IDirect3DDevice9::SetRenderState` (`vtbl+0x0e4`) | `0x0047ab20` | 551,608 |
| `0x1f` | **`EndStateBlock`** | `fixed:8` | `ptr32 ppSB` (`IDirect3DStateBlock9**`) | **`IDirect3DDevice9::EndStateBlock` (`vtbl+0x0f4`) — NOT `SetFVF`!** | `0x0047ab50` | 0 |
| `0x20` | `SetClipStatus` | `var:4+opt_struct(8)` | `opt<D3DCLIPSTATUS9,8> pClipStatus` | `IDirect3DDevice9::SetClipStatus` (`vtbl+0x0f8`) | `0x00479c30` | 0 |
| `0x21` | `SetTexture` | `fixed:12` | `u32 Stage`, `IDirect3DBaseTexture9* pTexture` | `IDirect3DDevice9::SetTexture` (`vtbl+0x104`) | `0x0047ab70` | 6,029,139 |
| `0x22` | `SetTextureStageState` | `fixed:16` | `u32 Stage`, `u32 Type`, `u32 Value` | `IDirect3DDevice9::SetTextureStageState` (`vtbl+0x10c`) | `0x0047aba0` | 54,708 |
| `0x23` | `SetSamplerState` | `fixed:16` | `u32 Sampler`, `u32 Type`, `u32 Value` | `IDirect3DDevice9::SetSamplerState` (`vtbl+0x114`) | `0x0047abd0` | 2,017,133 |
| `0x24` | **`ValidateDevice`** | `fixed:8` | `ptr32 pNumPasses` (`DWORD*`) | **`IDirect3DDevice9::ValidateDevice` (`vtbl+0x118`) — NOT `BeginStateBlock`!** | `0x0047ac00` | 0 |
| `0x25` | `SetPaletteEntries` | `var:4+4+opt_struct(1024)` | `u32 PaletteNumber`, `opt<PALETTEENTRY[256],1024> pEntries` | `IDirect3DDevice9::SetPaletteEntries` (`vtbl+0x11c`) | `0x0047ac20` | 0 |
| `0x26` | `SetCurrentTexturePalette` | `fixed:8` | `u32 PaletteNumber` | `IDirect3DDevice9::SetCurrentTexturePalette` (`vtbl+0x124`) | `0x0047ac80` | 0 |
| `0x27` | `SetScissorRect` | `var:4+opt_struct(16)` | `opt<RECT,16> pRect` | `IDirect3DDevice9::SetScissorRect` (`vtbl+0x12c`) | `0x00479c70` | 900 |
| `0x28` | `SetSoftwareVertexProcessing` | `fixed:8` | `u32 bSoftware` | `IDirect3DDevice9::SetSoftwareVertexProcessing` (`vtbl+0x134`) | `0x0047aca0` | 0 |
| `0x29` | `SetNPatchMode` | `fixed:8` | `f32 nSegments` | `IDirect3DDevice9::SetNPatchMode` (`vtbl+0x13c`) | `0x00479cb0` | 0 |
| `0x2a` | `DrawPrimitiveUP` | `fixed:20` | `u32 PrimitiveType`, `u32 PrimitiveCount`, `ptr32 pVertexStreamZeroData`, `u32 Stride` | `IDirect3DDevice9::DrawPrimitiveUP` (`vtbl+0x14c`) | `0x0047acc0` | 0 |
| `0x2b` | `DrawIndexedPrimitiveUP` | `fixed:36` | `u32 PrimitiveType`, `u32 MinVertexIndex`, `u32 NumVertices`, `u32 PrimitiveCount`, `ptr32 pIndexData`, `u32 IndexDataFormat`, `ptr32 pVertexStreamZeroData`, `u32 Stride` | `IDirect3DDevice9::DrawIndexedPrimitiveUP` (`vtbl+0x150`) | `0x0047acf0` | 0 |
| `0x2c` | `ProcessVertices` | `fixed:28` | `u32 SrcStartIndex`, `u32 DestIndex`, `u32 VertexCount`, `IDirect3DVertexBuffer9* pDestBuffer`, `IDirect3DVertexDeclaration9* pVertexDecl`, `u32 Flags` | `IDirect3DDevice9::ProcessVertices` (`vtbl+0x154`) | `0x0047ad50` | 0 |
| `0x2d` | **`SetFVF`** | `fixed:8` | `u32 FVF` | **`IDirect3DDevice9::SetFVF` (`vtbl+0x164`) — invalidates bound vertex declaration** | `0x0047ada0` | 0 |
| `0x2e` | `SetVertexShader` | `fixed:8` | `IDirect3DVertexShader9* pShader` | `IDirect3DDevice9::SetVertexShader` (`vtbl+0x170`) | `0x0047adc0` | 173,131 |
| `0x2f` | `SetPixelShader` | `fixed:8` | `IDirect3DPixelShader9* pShader` | `IDirect3DDevice9::SetPixelShader` (`vtbl+0x1ac`) | `0x0047ade0` | 104,087 |
| `0x30` | `DrawRectPatch` | `var:4+4+opt_struct(16)+opt_struct(28)` | `u32 Handle`, `opt<float[4],16> pNumSegs`, `opt<D3DRECTPATCH_INFO,28> pInfo` | `IDirect3DDevice9::DrawRectPatch` (`vtbl+0x1cc`) | `0x0047ae00` | 0 |
| `0x31` | `DrawTriPatch` | `var:4+4+opt_struct(12)+opt_struct(16)` | `u32 Handle`, `opt<float[3],12> pNumSegs`, `opt<D3DTRIPATCH_INFO,16> pInfo` | `IDirect3DDevice9::DrawTriPatch` (`vtbl+0x1d0`) | `0x0047ae60` | 0 |
| `0x32` | `DeletePatch` | `fixed:8` | `u32 Handle` | `IDirect3DDevice9::DeletePatch` (`vtbl+0x1d4`) | `0x0047aec0` | 0 |
| `0x33` | `SetGammaRamp` | `var:4+8+opt_struct(1536)` | `u32 iSwapChain`, `u32 Flags`, `opt<D3DGAMMARAMP,1536> pRamp` | `IDirect3DDevice9::SetGammaRamp` (`vtbl+0x054`) | `0x0047aee0` | 0 |
| `0x34` | `SetCursorPosition` | `fixed:16` | `i32 X`, `i32 Y`, `u32 Flags` | `IDirect3DDevice9::SetCursorPosition` (`vtbl+0x02c`) | `0x0047af40` | 0 |
| `0x35` | `SetVertexShaderConstantF` | `var:4+8+opt_array_pad16(Count*16)` | `u32 StartRegister`, `u32 Vector4fCount`, `opt_arr<float4[Count],pad16> pConstantData` | `IDirect3DDevice9::SetVertexShaderConstantF` (`vtbl+0x178`) | `0x0047af70` | 1,814,579 |
| `0x36` | `SetVertexShaderConstantI` | `var:4+8+opt_array(Count*16)` | `u32 StartRegister`, `u32 Vector4iCount`, `opt_arr<int4[Count]> pConstantData` | `IDirect3DDevice9::SetVertexShaderConstantI` (`vtbl+0x180`) | `0x0047afe0` | 0 |
| `0x37` | `SetVertexShaderConstantB` | `var:4+8+opt_array(Count*4)` | `u32 StartRegister`, `u32 BoolCount`, `opt_arr<BOOL[Count]> pConstantData` | `IDirect3DDevice9::SetVertexShaderConstantB` (`vtbl+0x188`) | `0x0047b060` | 0 |
| `0x38` | `SetPixelShaderConstantF` | `var:4+8+opt_array(Count*16)` | `u32 StartRegister`, `u32 Vector4fCount`, `opt_arr<float4[Count]> pConstantData` | `IDirect3DDevice9::SetPixelShaderConstantF` (`vtbl+0x1b4`) | `0x0047b0e0` | 896,234 |
| `0x39` | `SetPixelShaderConstantI` | `var:4+8+opt_array(Count*16)` | `u32 StartRegister`, `u32 Vector4iCount`, `opt_arr<int4[Count]> pConstantData` | `IDirect3DDevice9::SetPixelShaderConstantI` (`vtbl+0x1bc`) | `0x0047b160` | 0 |
| `0x3a` | `SetPixelShaderConstantB` | `var:4+8+opt_array(Count*4)` | `u32 StartRegister`, `u32 BoolCount`, `opt_arr<BOOL[Count]> pConstantData` | `IDirect3DDevice9::SetPixelShaderConstantB` (`vtbl+0x1c4`) | `0x0047b1e0` | 0 |
| `0x3b` | `QueryIssueAndRelease` | `fixed:12` | `IDirect3DQuery9* pQuery`, `u32 dwIssueFlags` | `IDirect3DQuery9::Issue` (`vtbl+0x18`) + `IUnknown::Release` (`vtbl+0x08`) | `0x0047a460` | 0 |
| `0x3c` | `D3DPERF_BeginEvent` | `var:4+8+opt_wstr(wlen)` | `u32 col`, `u32 wlen`, `opt_wstr[wlen] wszName` | `d3d9!D3DPERF_BeginEvent` (IAT `0x00cee87c`) | `0x0047a490` | 0 |
| `0x3d` | `D3DPERF_EndEvent` | `fixed:4` | *(none)* | `d3d9!D3DPERF_EndEvent` (IAT `0x00cee874`) | `0x0047a4d0` | 0 |
| `0x3e` | `D3DPERF_SetMarker` | `var:4+8+opt_wstr(wlen)` | `u32 col`, `u32 wlen`, `opt_wstr[wlen] wszName` | `d3d9!D3DPERF_SetMarker` (IAT `0x00cee878`) | `0x0047a4e0` | 0 |
| `0x3f` | `VB_LockAndCopy` | `fixed:24` | `IDirect3DVertexBuffer9* pVB`, `u32 Offset`, `u32 Size`, `u32 Flags`, `ptr32 pSrcData` | `IDirect3DVertexBuffer9::Lock` (`vtbl+0x2c`) + `memcpy` (shared handler with `0x41`) | `0x0047a3f0` | 642,942 |
| `0x40` | `VB_Unlock` | `fixed:8` | `IDirect3DVertexBuffer9* pVB` | `IDirect3DVertexBuffer9::Unlock` (`vtbl+0x30`, shared handler with `0x42`) | `0x0047a440` | 642,942 |
| `0x41` | `IB_LockAndCopy` | `fixed:24` | `IDirect3DIndexBuffer9* pIB`, `u32 Offset`, `u32 Size`, `u32 Flags`, `ptr32 pSrcData` | `IDirect3DIndexBuffer9::Lock` (`vtbl+0x2c`) + `memcpy` (shared handler with `0x3f`) | `0x0047a3f0` | 38,316 |
| `0x42` | `IB_Unlock` | `fixed:8` | `IDirect3DIndexBuffer9* pIB` | `IDirect3DIndexBuffer9::Unlock` (`vtbl+0x30`, shared handler with `0x40`) | `0x0047a440` | 38,316 |
| `0x43` | `Nop4_AllocMarker` | `fixed:8` | `u32 alloc_bytes` | Advances cursor 4B (`post_cb_stream` arena marker, `0x00479dc0`) | `0x0047a330` | 0 |
| `0x44` | `Callback1` | `fixed:12` | `fn32 fn_va`, `u32 arg0` | Guest `cdecl`: `fn(arg0)` | `0x0047a340` | 0 |
| `0x45` | `Callback2` | `fixed:16` | `fn32 fn_va`, `u32 arg0`, `u32 arg1` | Guest `cdecl`: `fn(arg0, arg1)` | `0x0047a360` | 0 |
| `0x46` | `Callback3` | `fixed:20` | `fn32 fn_va`, `u32 arg0`, `u32 arg1`, `u32 arg2` | Guest `cdecl`: `fn(arg0, arg1, arg2)` | `0x0047a380` | 0 |
| `0x47` | `Callback4` | `fixed:24` | `fn32 fn_va`, `u32 arg0`, `u32 arg1`, `u32 arg2`, `u32 arg3` | Guest `cdecl`: `fn(arg0, arg1, arg2, arg3)` | `0x0047a3b0` | 0 |
| `0x48` | `Nop8_QueryLink` | `fixed:12` | `u32 prev_query_stream_offset`, `u32 reserved_zero` | Advances cursor 8B (abort-cleanup query link emitted before `0x3b` by `0x0044b7a0`) | `0x0047a3e0` | 0 |

### Notable Runtime Observations

- `op 0x0a` (`EndScene`) occurs once per frame (300/300 frames), whereas `op 0x09` (`BeginScene`) occurs 0 times in the queue — the engine invokes `BeginScene` directly on the D3D9 device at frame start and queues only `EndScene` and `Present`.
- `op 0x41`/`0x42` (`IB_LockAndCopy`/`IB_Unlock`) jump sharply during heavy UI panel interaction (0 in static paused frames vs 38,253 across 100 interactive frames).
- `op 0x44..0x47` (`Callback1..4`) are primarily queued on `post_cb_stream`, not `cmd_stream`.
