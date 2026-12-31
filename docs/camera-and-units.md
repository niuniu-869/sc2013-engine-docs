# SimCity (2013) Camera Controllers, Agent Identity & Impostor Atlases

Target binary: SimCity (2013) Windows x86 EA App retail `10.3.6.0` (`ImageBase = 0x00400000`, `SizeOfImage = 0x00C6E000`, `TimeDateStamp = 0x69EBFE4D`).

Companion headers:
- [`include/sc2013/camera.h`](../include/sc2013/camera.h)
- [`include/sc2013/units_impostors.h`](../include/sc2013/units_impostors.h)

---

## Part I — Frame Clocks, Input Routing & Camera Controllers

### 1. Frame Clock & `real_dt` vs `sim_dt`

1. **`SC::cSimCityApp::TimerTick` (`0x00401730`):**
   - Calls Win32 `QueryPerformanceCounter` (IAT `[0x00cee2a0]`).
   - Truncates elapsed time to integer milliseconds: `dt_ms = (uint32_t)((float)(now_qpc - last_qpc) * inv_qpf_ms)`, then advances `last_qpc += (int64_t)((float)dt_ms * qpf_per_ms)` so sub-millisecond remainder carries into the next frame.
2. **`AppEngine::Tick` (`0x00419460`, singleton `[0x00e4ff44]`):**
   - Clamps `if (dt_ms > 100) dt_ms = 100;`, overridden by `fixed_dt_ms (+0x188)` if non-zero.
   - Computes **`real_dt = (float)dt_ms * 0.001f`** and **`sim_dt = real_dt * (pause_count > 0 ? 0.0f : time_scale)`** (`+0x180`, `+0x184`; speed 1 = `0.25f`, speed 2 = `1.0f`).
   - Calls `cCameraManager::Update(sim_dt, real_dt)` (`0x00512ee0`) -> `active_ctrl->Update(sim_dt, real_dt, viewer)`.
   - **All 4 camera controllers read `real_dt` exclusively and ignore `sim_dt`.** Camera kinematics are completely identical whether paused or running at any simulation speed.
   - Increments `AppEngine::tick_counter (+0x268)` as its final instruction (`0x004195a5`), after all camera and `cViewer` matrices have been written.

### 2. Input Routing & `SC::cGameUI` Picking Erratum

- Event dispatcher `0x0040bd10` routes Win32 events in strict priority order: **(1) Top-level UI / Modal Overlays** (`cAppModeManager+0x38`, reverse order) -> **(2) Active `cAppMode` / Tool** -> **(3) Active `cICameraController`**.
- Mouse button mask `[0x00e50d14]`: `0x08` = LMB, `0x10` = MMB, `0x20` = RMB.
- Keyboard actions (`BaseModule+0x40c..+0x415`: pan, yaw, pitch, zoom) are polled per frame via `SC::cGameCameraBaseModule::PollInputs` (`0x0078cc70`) from `SC::cGameInputManager` (`[0x00fe13c0]`), suppressed when `cGameUI+0x357 != 0` (`0x00772a60`).

> **`SC::cGameUI` Singleton & Picking Erratum:** The sole global `SC::cGameUI*` pointer is **`[0x00fe13bc]`** (getter `0x00638230`, vtable `0x00d278b4`) — **not** `0x00fe13e8`. Bullet raycast pick results are written to `cGameUI+0xf8`, and the sole screen-picking entry point is `0x00438230` (14 `call` sites, 0 `jmp`).

### 3. Camera Director, Manager & All 4 Controllers

`cCameraManager` (`[cAppModeManager+0x48]`, vtbl `0x00d06b98`, `sizeof = 0x8c`) registers 4 controller factories (`0x00404ad4..0x00404b24`):

| Factory ID | Class | Vtable | Size | `Update` VA | Role |
|---:|---|---:|---:|---:|---|
| `0x08e2f50e` | `SC::cCameraControllerGlide` | `0x00d233ac` | `0x620` | `0x0065c8f0` | Active in-city camera (8-state FSM, embeds `BaseModule` at `+0x20`) |
| `0x0d01c641` | `SC::cRegionCameraController` | `0x00d23194` | `0x550` | `0x006593b0` | Region view camera (embeds `BaseModule` at `+0x20`, no terrain raycast) |
| `0x00edd3bb` | `SP::cMouseCameraController` | `0x00cf8cf8` | `0x128` | `0x0040e460` | Legacy orbit/pan/zoom debug camera (pure kinematics, zero world deps) |
| `0x0d789e13` | `SC::cWASDCameraController` | `0x00d22ebc` | `0x310` | `0x00658c40` | Free-fly / cardinal-ortho debug camera (inherits `Mouse`, zero world deps) |

`SC::cCameraDirector` (`[0x00fe13d0]`, vtbl `0x00d25a7c`, `0x18 B`) exposes `input_locked (+0x14, 0x00503d80)`, `pan_locked (+0x15, 0x006d39b0)`, and `SwitchCamera` (`0x006d3a50`, delegates smooth transitions to `Glide::submod_cinematic +0x448`, cubic Hermite `t^2 * (3 - 2t)`).

### 4. `cGameCameraBaseModule`, `cCameraRig` & Zoom Curve `k / N` Formula

- **Damping primitives (`a = rate * dt`, snap if `a >= 1.0f`):**
  - `DampedFloat` (`0x0078c2a4`): linear tail when `|tgt - cur| < min_thresh` (`step = min(min_thresh * a, |d|)`), else exponential `d * a`.
  - `DampVec3` (`0x0040c690`): linear tail using `min((min_thresh / sqrt(d^2 + 1e-8f)) * a, 1.0f)` when `d^2 < min_thresh^2`.
  - `DampAngle` (`0x0040c330`): shortest arc on `[-pi, +pi]` with `2*pi = 6.2831855f`.
- **6 Zoom Curves (`BaseModule+0x224..+0x27f`):** `curve_dist` (26 pts: `75..2632`), `curve_fov` (26 pts: `35..20 deg`), `curve_near` (3 pts: `10, 50, 200`), `curve_far` (4 pts: `12000..40000`), `curve_pitch_min` (`14 deg`), `curve_pitch_max` (`80 deg`).
- **Critical `k / N` divisor in `ZoomDelta` (`0x0078e1a0`):**
  1. `EvalDistCurve` (`0x0078df30`) evaluates `curve_dist` continuously at `zoom_norm_tgt` and stores the smallest index `k` with `curve_dist[k] >= zoom_dist_target` into `zoom_index (+0x210)`.
  2. **`EvalLensCurves` (`0x0078c050`) computes `t_lens = (float)zoom_index / (float)N` — dividing by `N`, NOT `N - 1`!** It evaluates `curve_fov`, `curve_near`, and `curve_far` at `t_lens`.
  3. **`InvCurve` (`0x0078bec0`)** likewise divides by **`N`**: `((val - C[i]) / (C[i+1] - C[i]) + i) / N`.
- **Orbit & `Glide` quirks:**
  - `ComputeEyeFromOrbit` (`0x0078c7c0`): `t = tan(pitch)`, `horiz = dist / sqrt(1 + t*t)`, `eye = target + (horiz*cos(yaw), horiz*sin(yaw), horiz*t)`.
  - `cCameraRig::RebuildBasis` (`0x00c1650a`): uses SSE `rsqrtps` + 2 Newton-Raphson iterations; when `flags & 2` (`0x00c16d90`), negates `right` (and `up` if `up_axis != 0`).
  - **`Glide` state `3` (`MOUSE_ORBIT`) quirk:** `Glide::Update` (`0x0065c8f0`) does **not** reset `mouse_prev = mouse_cur` after consuming orbit delta, so if a frame arrives without a new `WM_MOUSEMOVE` while dragging, `mouse_prev - mouse_cur` continues accumulating angular velocity.
  - `Glide::PreApply` (`0x0065c6b0`) shifts `target.z` upward for negative `pitch_blend` (low-angle sky tilt) and enforces terrain clearance `eye.z >= gz + min(near_clip.cur, curve_dist[0])` via `0x007927e0`, then `PostApply` (`0x0065bb90`) restores the unshifted target.
  - **Terrain height query (`0x007927e0` -> `0x0076cd80` -> `0x00c28790`):** Intersects a vertical ray against only the static `128x128` `SCBvhHeightField` (`[cPhysicsWorld+0xb0]->+0x94`, 256 KiB) and static ground plane (`cGameUI+0x368..0x374`), never against buildings or GlassBox agents. Thus free-camera stepping can safely run on a decoupled render thread with a read-only heightfield + city AABB snapshot whenever `follow_slot_idx == -1 && cinematic_state == 0 && !input_locked && !pan_locked`.

### 5. `cViewer` Z-Up Matrix Pipeline (`0x0043ac10` -> `0x0043a530` -> `0x0043a370`)

SimCity (2013) uses **Z-up, row-vector** matrices (`v' = v * M`):
- `cViewer::RebuildMatrices` (`0x0043a5a4..0x0043a613`) **swaps rows 1 and 2 of `proj_mat`** (`+0x80`) so local camera Y (forward) maps to D3D depth Z and local Z (up) maps to screen Y.
- `cViewer::UploadSemantics` (`0x0043a370 -> 0x0043a0c0`) **swaps columns 1 and 2 of `view_mat`** into global `0x00e73ea0` (`g_SemView`), and writes `0x00e73e60` (`Proj`), `0x00e73e20` (`ViewProj`), and `0x00e73de0` (`ViewProj^T`).

---

## Part II — Units, `GB::cHandlePool` Identity & Impostor Atlases

### 6. Generational Agent Identity (`GB::cHandlePool`)

Every simulation agent (vehicle, pedestrian, train, ship, aircraft) has a stable **64-bit generational handle `(agent_idx: uint32_t, slot_tag: uint32_t)`** stored at `GB::cGame + 0x164c` (`[0x00fe13f0] + 0x0c -> GB::cGame*`):

- `+0x164c`: `eastl::vector<uint32_t> mFreeSlots`
- `+0x165c`: `eastl::vector<uint32_t> mSlotTags`
- `+0x166c`: `eastl::vector<GB::cAgent> mAgents`
- `+0x17a0`: `uint32_t sim_tick`

**Tag bit semantics:**
- `slot_tag & 1 == 0` (even) -> **ALIVE**
- `slot_tag & 1 == 1` (odd) -> **FREE**
- `slot_tag >> 1` -> **31-bit monotonic generation**

| Function | VA | Behavior |
|---|---:|---|
| `GB::cGame::GetAgentHandle` | `0x005e4900` | Returns `[0x00df7d5c]` sentinel if OOB or odd, else `(slot_idx, mSlotTags[slot_idx])` |
| `GB::cHandlePool::Alloc` | `0x006234b0` | Pops `mFreeSlots` and increments `mSlotTags[idx]++` (odd -> even), or appends `0` |
| `GB::cHandlePool::Free` | `0x00623510` | Pushes `mFreeSlots` and increments `mSlotTags[idx]++` (even -> odd; called at `0x005e5cbe`) |
| `GB::cHandlePool::Bump` | `0x00623390` | `mSlotTags[idx] += 2` (in-place identity change; called at `0x005e5f6c`) |
| `cGraphicsGame::OnAgentCreated` | `0x00689b00` | `vtbl 0x00d24e54 vf[+0x88]` — fired after `Alloc` |
| `cGraphicsGame::OnAgentChanged` | `0x00684980` | `vf[+0x8c]` — transport/type transition (may accompany `Bump += 2`) |
| `cGraphicsGame::OnAgentDestroyed` | `0x006832d0` | `vf[+0x98]` — fired **before** `Free` increments `slot_tag`; clears `agent_states[idx]` & frees `modelset_slot` |

*(For comparison, greedy spatial nearest-neighbor matching without handles yields a **50.27%** mis-association rate in dense cities.)*

### 7. Interpolation Edge Cases: Off-Map Sentinel & `desc[38]` Elevators

1. **Off-map parking sentinel `(0.0f, 0.0f, -100000.0f)`:** Newly spawned, hidden, or temporarily off-network 3D vehicles and impostor pedestrians have their coordinates set to exact `(0.0f, 0.0f, -100000.0f)` (100% of all `|coord| >= 50,000` observations).
2. **Dynamic pool descriptor `desc[38]` (Cities of Tomorrow vertical/skybridge elevator pods):** Among all 467 3D descriptors (`kind == 0x0d897503`), **only `desc[38]`** (`num_lods = 1`, `max_draw_dist = 750.0`) dynamically allocates/releases `cModelLODSet::xform_pool` slots (`modelset_slot: -1 <-> valid`) while the owning `GB::cAgent` stays alive with an unchanged `slot_tag` (e.g., a pedestrian `kind = 0x0d897504` boarding a MegaTower elevator). All other 466/467 3D descriptors pair 100% with lifecycle callbacks.

**Exact pose interpolation reset conditions:** Discard cached previous pose whenever (1) `slot_tag` changes, (2) `(kind, desc_idx)` changes, (3) either endpoint has `max(|x|, |y|, |z|) >= 50000.0f`, or (4) the agent reappears after being absent/invisible.

### 8. Per-Render-Frame Agent Updates & `cModelLODSet`

- `SC::cGraphicsGame::Update` (`0x0068c1d0`) calls `UpdateAgents(dt)` (`0x0068ae40`) **every render frame** (not just on simulation tick boundaries), advancing transport poses and writing `prev_pos (+0x04)` and `vel = (pos - prev_pos) / dt (+0x10)` into `agent_states[agent_idx]` (`[gg+0x164]`, stride `0x28`).
- `agent_descs` (`[gg+0x54]`, stride `0x260`, 624–636 entries): `kind_ptr (+0x40)` selects `0x0d897503` (3D `cModelLODSet` at `+0x48`), `0x0d897504` (primary pedestrian impostors, keys `0x113a82bc`/`0x22706efa`/`0xa34e9eb1`), or `0x0d897505` (secondary impostors, key `0xc602cd31`).
- `cModelLODSet::UpdateLODs` (`0x00c14d50`): culls beyond `max_draw_dist^2 (+0x194)` and picks `lod_idx` by comparing biased `dist_sq` against `lod_dists[i]^2` (standard road vehicles: 4 LODs at `{300, 600, 1000}`, max `4000`).

### 9. `SC::cImpostorRenderer` (36B Quads) & All 4 Impostor Atlases

- **`SC::cImpostorRenderer`** (`[gg+0x1f4]`, vtbl `0x00d2a45c`):
  - `cImpostorParticleSet` holds SoA vectors: `pos_vec (+0x10, 12B)`, **`dir_vec (+0x20, 12B float[3] — NOT 8B!)`**, `scale_vec (+0x30, 4B)`, `color_vec (+0x40, D3DCOLOR)`, `model_mask_vec (+0x50, u64)`.
  - `0x007ebf60` builds **36-byte** `sc_ui_impostor_vert36_t` quad vertices (`pos[3], scale, model_idx, angle_idx, color_d3d, corner_idx 0..3, parent_attach`), quantizing heading via binary search over `cImpostorModelSet + 0x2d90` `angle_lut[16]` (when `dx^2 + dy^2 >= (1e-5f)^2`).
  - `0x007ef1f0` chunks at most **`2,046` quads (`8,184` verts, `294,624 B`)** per VB, sharing the global 2,046-quad IB `[0x00e7b2d0]` (`24,552 B`).

| Atlas Pass | Canonical Pass | Layer Hash | RT Signature | Notes |
|---|---|---|---|---|
| `small_128_atlas` | `P000` | — | `128x128 A8R8G8B8 MRT=2 D24S8` | Top-down tree impostor (4 draws) |
| `sim_impostor_atlas_bake` | `P001` | `0x51ec8d22` | `4096x2048 A8R8G8B8 MRT=2 D24S8` | Multi-angle Sim/tree atlas (`0x007ed390`, 35 draws) |
| `unit_impostor_atlas_bake` | `P002` | `0x73a83709` | `2048x2048 A8R8G8B8 MRT=2 D24S8`, `clears=0` | `cUnitImpostorRenderer` (`0x008bb090`): persistent 4x4 L-shaped 15-tile atlas, round-robin `max_per_frame = 8` (8 tiles even / 7 tiles odd); clears each dirty tile via `4 x 16B` `TRIANGLEFAN` (`0x008b9ca0`) with half-texel bias `(-0.5/atlas_w, +0.5/atlas_h)`; tile hash node `next` is at **`+0x3c`**; skipped completely when `(flags & 3) && initialized` |
| `sim_impostor_shadow_atlas_bake` | `P016` | `0xbf9e0f67` | `2048x1024 A8R8G8B8 MRT=1 D24S8` | Inherits CSM scissor; clamp to D3D9 `RECT (1, 1, 2048, 1024)` / Vulkan `offset=(1,1), extent=(2047,1023)` |

Six camera-coupled impostor shader slots must be updated whenever camera pose changes: `0x02a2` (`scImpostorAtlasPosition`), `0x02c4` (`impostorParticles`), `0x02cb` (`unitImpostorProjs`), `0x02cc` (`unitImpostorParticles`), `0x02ce` (`impostorAngles`), and `0x02d6` (`unitHighlightInfo`).
