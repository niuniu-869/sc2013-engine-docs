# SimCity (2013) Particles, Swarm Visual Effects & Decals

Target binary: SimCity (2013) Windows x86 EA App retail `10.3.6.0` (`ImageBase = 0x00400000`, `SizeOfImage = 0x00C6E000`, `TimeDateStamp = 0x69EBFE4D`).

Companion header: [`include/sc2013/particles_decals.h`](../include/sc2013/particles_decals.h)

---

## 1. Swarm 9 Component Vtables & Render Dispatch

Swarm (`[0x00e4ff84]` `EA::Swarm::cEffectsManager`) updates 9 component types; only **two** (`cParticlesEffect` / `cAnimatingParticleEffect` and `cRibbonEffect`) emit directly into `cEffectsRenderer`'s dynamic vertex batcher (`[0x00e75c38]`):

| # | Update Subobject Vtable | Class | Render Callback Vtable (`desc+0x3c`) | Render Path |
|---:|---|---|---|---|
| 1 | `0x00d662b8` | `EA::Swarm::cParticlesEffect` | **`0x00d662fc`** (`vf[0] = 0x00a4b1e0`) | Dynamic quad VB (`4 verts/particle`, via `0x00a4d1e0`) |
| — | `0x00d213e4` | `SC::cAnimatingParticleEffect` (derived) | `0x00d21430` (`vf[0] = 0x00a4b1e0`) | Dynamic quad VB (shares `0x00a4b1e0`) |
| 2 | `0x00d67898` | `EA::Swarm::cRibbonEffect` | **`0x00d678d8`** (`vf[0] = 0x00a6bee0`) | Dynamic quad or triangle strip VB |
| 3 | `0x00d68098` | `EA::Swarm::cVisualEffect` | — | Recursive container (`[subobj+0x140..+0x144)`, stride `0x58`) |
| 4 | `0x00d67d08` | `EA::Swarm::cMetaParticlesEffect` | — | Spawns child `cVisualEffect` / `cModelEffect` |
| 5 | `0x00d66708` | `EA::Swarm::cModelEffect` | — | Static / HW-instanced prop model paths (`0x004c0900` / `0x004c21d0`) |
| 6 | `0x00d2134c` | `SC::cLightEffect` | — | Registers into deferred local lights (`P013`, 128B VB) |
| 7 | `0x00d0adc8` | `SC::cSoundEffect` | — | Wwise audio cue only (no graphics output) |
| 8 | `0x00d05f38` | `SC::cCompositeProxyEffect` | — | Proxy child container (`[this+0xb8..+0xbc)`, stride `0x40`) |
| 9 | `0x00d67bb8` | `EA::Swarm::cDistributeOrSequenceEffect` | — | Timed child effect spawner |

`cEffectsRenderer` (`[0x00e4ff90]`, `sizeof = 0x344`) registers two active city effect layers on `cRenderer` (`[0x00e4ff5c]`):
- **`0x4e469577` (full-res `P030`):** `flags = 0x00001800` (`SORT_AND_COMPACT 0x0800 | BUCKET_0 0x1000`) — sorts all 4 buckets and lazily compacts `active_slots (+0x50)`, then draws `bucket 0`.
- **`0x7f36eb68` (half-res soft particles `P031`):** `flags = 0x00008000` (`BUCKET_3`) — reuses already-sorted `bucket 3` without re-sorting, later composited via depth-aware bilateral upsampling in `P032` (`d0b9bebc / b7558b4b`).

---

## 2. Vertex Formats & Particle/Ribbon Expanders

`0x004b8e30` maps `desc->fmt_id (+0x48)` to `(prim_kind, slot_or_custom_desc)`:

- **`fmt_id = 0x10`** (custom table `0x00e770e8`, **`32 B`** `V3FT2FC4B_L4B_W4B`, `QUADLIST`, `VD 3304fcbb`):
  `+0x00 FLOAT3 POSITION0`, `+0x0c FLOAT2 TEXCOORD0`, `+0x14 D3DCOLOR COLOR0`, `+0x18 UBYTE4N COLOR1`, `+0x1c UBYTE4N BLENDWEIGHT0`.
- **`fmt_id = 0x11`** (**`56 B`** `V3F_T3F_T3FT2FC4B_L4B_W4B`, `QUADLIST`): adds `FLOAT3` tangent & binormal.
- **`fmt_id = 0x00`** (built-in slot 3, **`24 B`** `V3FC4BT2F`, `QUADLIST`, `VD 3ad5b8ef`):
  `+0x00 FLOAT3 POSITION0`, `+0x0c D3DCOLOR COLOR0`, `+0x10 FLOAT2 TEXCOORD0`.
- **`fmt_id = 0x08`**: `TRISTRIP` (`24 B`).

Expander dispatch tables in `.bss`:
- Particles (`0x00a4b1e0`, index `u8 [cb+0x244]` -> `0x01037a58`): `0x00 -> 0x00a4e9b0` (24B), `0x02 -> 0x00a4ec70`, `0x03 -> 0x00a4eeb0`, `0x10 -> 0x004bd540` (32B), `0x11 -> 0x004bd850` (56B). Loops in chunks of at most **256 particles** (`1,024` vertices) calling `streamer->vf[0]` (`0x004b9160`), `0x00a4d1e0` (`BuildParticleQuads`), and `streamer->vf[2]` (`0x004b9290` -> unlocks VB without flushing).
- Ribbons (`0x00a6bee0`, flag `([[cb+0x14]+8] >> 12) & 1` selects `0x01039e40` vs `0x01039ec8`, index `u8 [cb+0x130]`): `0x00a6c000` emits `(n_pts - 1) * 2` quads; `0x00a6faa0` emits `n_pts - 1` quads; `0x00a70a20` emits `n_pts * 2` strip vertices (+2 degenerate bridge vertices if appended).

---

## 3. Exact Sort-Key Formula & EASTL Introsort

In `0x004c23f0` (`0x004c2470..0x004c250e`), each active descriptor (`desc->active +0x18 != 0`; inactive slots are compacted out in place) computes a 32-bit unsigned descending sort key using strict binary32 SSE order against `cam = *(Vec3*)(viewer + 0x30)`:

```c
float cx = (aabb_max.x + aabb_min.x) * 0.5f - cam.x;
float cy = (aabb_max.y + aabb_min.y) * 0.5f - cam.y;
float cz = (aabb_max.z + aabb_min.z) * 0.5f - cam.z;
float d2 = ((cz * cz) + (cy * cy)) + (cx * cx);   /* Z + Y + X order; squared distance (no sqrt) */
float bias = desc->sort_bias;                     /* +0x50 */
float val = ((d2 * 2.0f) + bias) * bias + d2;     /* 2*d2*bias + bias^2 + d2 */
uint32_t bits = float_bits(val);
uint32_t mask = (bits & 0x80000000u) ? 0xffffffffu : 0u;
uint32_t flipped = mask ^ (bits | 0x8000000fu);
uint32_t top4 = ((uint32_t)((int32_t)desc->sort_priority - 8) & 0xfu) << 28;
uint32_t sort_key = (flipped >> 4) + top4;        /* mod 2^32 addition */
```

- **No secondary tie-breaker:** Equal keys preserve order solely according to EASTL's unstable descending `quick_sort` (`0x004bf080`, `a.key > b.key`): `max_depth = 2 * bit_length(n) - 2`, introsort threshold `28` (`0x1c` items = `0xe0` B), median-of-three pivot (`0x004beb8e`), Hoare partition (`0x004be560`), heapsort fallback (`0x004be5c0`), and final insertion sort (`0x004b93a0` + `0x004b93f0`).

---

## 4. Frustum Culling & `LA-01` `mRenderedCount` (`0x00d662fc` Erratum)

In `0x004bce60`:
1. Filter mask `req_mask = (dispatch_flags & 0x20000 ? 0x08 : 0) | (dispatch_flags & 0x40000 ? 0x40 : 0)`; skip if `(flags_4a & req_mask) != req_mask`.
2. Unless `flags_4a & 0x10` (`NO_FRUSTUM_CULL`), run `FrustumTestAABB` (`0x004ac1b0`) against `eff+0x228` (built via `0x004ac710`, D3D9 near plane `P[4] = -T2`, test order `{0, 1, 2, 4, 5, 3}`). Culled emitters skip `cb->vf[0]` and do **not** increment `mRenderedCount`.
3. **Draw-time counter `mRenderedCount` (`LA-01`):** Every non-culled emitter entering `cb->vf[0]` **unconditionally increments `uint16_t mRenderedCount` by `+1` even when `particle_count == 0`** (simulation throttling reads `mRenderedCount` vs `mPrevRenderedCount` in `0x00a52cde`):
   - `EA::Swarm::cParticlesEffect` (`0x00d662fc`) & `SC::cAnimatingParticleEffect` (`0x00d21430`) -> `0x00a4b1e0` increments `uint16_t [cb + 0x14c]` (`comp + 0x144`).
   - `EA::Swarm::cRibbonEffect` (`0x00d678d8`) -> `0x00a6bee0` increments `uint16_t [cb + 0xec]`.

> **`0x00d662fc` Erratum:** Early notes listed only `SC::cAnimatingParticleEffect` (`0x00d21430`) and `cRibbonEffect` (`0x00d678d8`), omitting base class **`EA::Swarm::cParticlesEffect` (`0x00d662fc`)**. In live city saves, `0x00d662fc` accounts for almost all live particle emitters (~1,161 active instances; 11,182 increments across 30 frames), while `0x00d21430` has 0 active instances.

---

## 5. Engine Bug: `0x004bce60` `slot 0x226` `scope_dirty` Zero-Batching Bug

`0x004bce60` flushes the dynamic vertex batcher (`0x004ae870 -> 0x004ae190`) whenever any of 9 keys changes: `prev_scope_dirty`, `tex0`, `tex1`, `mat`, `mat_params`, `fmt_id`, `sd219`, `sd_ovr`, or `is_static_mesh`.

**Root cause of zero cross-emitter batching (855+ unnecessary `VB_LockAndCopy` splits per frame):**
1. Upon entering `0xd99d4b0c`, global shader slot `0x226` (`0x00e71de0`, emitter center pointer) is always `0x00000000`.
2. In retail cities, **100%** of particle emitters have `flags_4a in {0x0, 0x1}` (`(flags_4a & 3) != 3`) and `sd219 != 0`.
3. Inside the per-emitter inner scope, `0x004bce60` calls `SetParamSlot(0x226, 0x00e77484)` (`0x00425160`). Because `0x00e77484 != 0`, it **always pushes onto the scope stack (`0x00e53020`)**, forcing `ScopeIsDirty()` (`0x004233d0`) to return `1`. When the scope exits, slot `0x226` is restored to `0` — guaranteeing the next emitter hits the exact same push again.
4. Consequently, across 30 captured frames (`11,231` full-res draws), **`11,201` draws** were forced flushes from `scope_dirty` (the other `30` were end-of-bucket flushes) — **zero emitters ever batched together**, even though the dominant unlit shaders (`Soft32_unlit_VS 3da200b6`, ~53% of `P030`, and `Basic24_unlit_VS 351b670a`) **never read `shCoeffs` or slot `0x226`**!
5. **Dynamic VB ring details (`[0x00e75c38]`):** Only `vb[0]` is allocated (`8,184 * 16 = 130,944 B`: `5,456` 24B verts or `4,092` 32B verts), causing ~15 `LOCK_DISCARD` wraps per frame in dense cities. Also note `0x004bcee5` calls `DynBatcher::Begin(QUADLIST, slot=3 [24B])` on every `0x004bce60` entry, aligning the slot-0 cursor up across `32 -> 24 -> 32` transitions (`cur += 1` when `cur % 3 != 0`).

### Material Blend States & Pass Ordering Semantics

All 7 observed `mat_id` values (`mat+0x64`):
- `0x74ec0f47` (`soft32_unlit`, 32B): `SRCALPHA/ONE`, sep `ZERO/ONE`
- `0x112d77bb` (`soft32_unlit`, 32B), `0x898d1f04` (`soft32_lit`, 32B), `0xcadfcd56` (`soft32_normal_lit`, 32B, alpha-test): `SRCALPHA/INVSRCALPHA`, sep `ONE/INVSRCALPHA`
- `0x2f078f20` (`basic24_lit_alpha`, 24B, alpha-test): `SRCALPHA/INVSRCALPHA`
- `0xd0722bad`, `0x46894195` (`basic24_unlit_add`, 24B, alpha-test): `SRCALPHA/ONE`

Because `P030` and `P031` interleave alpha-blended and additive emitters, **strict back-to-front order is mandatory** (consecutive emitters sharing identical material/texture/state can still be merged safely when `slot 0x226` is unused).

---

## 6. Decals (`SC::cDecalManager`) & 3D AO Volumes (`SC::cVolumeDecalManager`)

### 6.1 `SC::cDecalManager` (`scDecals`, `0x0067df70 -> 0x007f1440`)

- Located at `*(*([0x00fe13f0] + 0x1f8) + 4)` (`sizeof = 0x5ec`).
- Outer `groups` vector (`+0x4c4`, stride `0x64`, holds up to 4 group textures at `+0x34`) -> inner `items` vector (`+0x44`, stride **`0xd4c`** = 3,404 B):
  - `+0x00 mat*`, `+0x08 decal_pass_arg` (`0/1/2` matched to `SCMain` `scDecals` argument), `+0x0c/+0x10` VB/IB wrappers (`usage = 520`), `+0x14` EASTL `rb_tree` of `(end_index, start_index)` ranges (`0x008f0c90`), **`+0x4c SkinBones[192]`** (`0xc00 B`, up to 64 3x4 building/lot transforms), `+0xc4c customParams[16]` (slot `0x206`).
- **Deferred box projection:** Vertex formats are `144 B` (`VD 76abdf46`, `POS + BLENDINDICES0 + 8x FLOAT4`) and `96 B` (`VD ff891053`, `5x FLOAT4`). VS skins bounding-box vertices via `BLENDINDICES0.x` into `SkinBones[192]`; PS reconstructs camera-space XYZ from `depthMap (s15)` + `viewFarCorners[4]`, projects into box local space, and `texkill`s outside `[-1, 1]^3`.
- **Pass locations:** Emissive/neon signs (`mat 0x73684efc`) render additively (`ONE/ONE`) in `P013` (`scDecals(1, 0, 2)`) and alpha-blended in **`P030` (`scDecals(0)`)** alongside `0xe5390a98` and backface-projected `0x4491de3a` (`CULL_CCW`, `ZFUNC_GREATER`). `regionDecals` (`0x006baf10`) runs only in region view (`0x471fb4a7`).

### 6.2 `SC::cVolumeDecalManager` (`[0x00fe141c]`, `P022`, `0x006ffdd0`)

- Renders hardware-instanced `[0, 1]^3` unit cubes (`96 B` VB at `+0x74f8`, `72 B` 36-index IB at `+0x74f4`, `VD c90cccab`) with a **48-byte** (`3 x float4` affine matrix) stream-1 instance buffer (`+0x7508` static, `+0x750c` dynamic).
- Static batches (`0x006ff390`) walk `+0x50b8` `uint16_t[]` indices into `+0x44` descriptors (`stride 0x4c`) and look up instance counts in the EASTL `hash_map` at `+0x68` (`0x00a8f790`); dynamic groups (`0x006fd2f0`) walk `+0x7528` (`stride 0x2c`) + `+0x7538` vectors (`stride 0x38`).
- Material `0x843ba4bd` (`VS b19ce0b1`, `PS 70bb2795`) uses backface projection (`CULL_CCW`, `ZFUNC_GREATER`, `ZWRITE=0`), samples `depthMap (s15)`, `normalMap (s14)`, and the 3D directional occlusion volume (`s0`), and blends `ONE / INVSRCALPHA` with `COLORWRITEENABLE = 2` (`G` channel only: `dst.g *= (1 - src_a)`, mathematically commutative).
