# SimCity (2013) Consolidated Errata & Megacity Performance Notes

Target binary: SimCity (2013) Windows x86 EA App retail `10.3.6.0` (`ImageBase = 0x00400000`, `SizeOfImage = 0x00C6E000`, `TimeDateStamp = 0x69EBFE4D`).

---

## 1. Consolidated Engine & Reverse-Engineering Errata

These verified findings correct common misconceptions and subtle bugs encountered when instrumenting, modding, or reimplementing SimCity (2013) subsystems:

| # | Area | Common Assumption / Bug | Verified Engine Truth (`10.3.6.0`) |
|---:|---|---|---|
| **1** | `RenderCmdQueue` `op 0x1f` / `0x2d` / `0x0b` / `0x24` | `op 0x1f` mislabeled as `SetFVF` | `0x1f` (`0x0047ab50`) is **`EndStateBlock(ppSB)`** (`vtbl+0x0f4`); **`0x2d`** (`0x0047ada0`) is **`SetFVF`** (`vtbl+0x164`); `0x0b` (`0x00479ba0`) is `BeginStateBlock` (`vtbl+0x0f0`); `0x24` (`0x0047ac00`) is `ValidateDevice` (`vtbl+0x118`). |
| **2** | `cGraphicsUnitMeshBatcher` `s0` vertices | Assumed CPU-pretransformed to world space | At `0x0081cff6..0x0081d010`, **`s0` (`node.vb0`) binds the unmodified local-space RW4 `0x00020005` VB directly**. Only **`s1` (4B/vertex unit ID)** is synthesized on the CPU; the VS looks up transforms from the `1024x{64,8}` `A32B32G32R32F` atlas. |
| **3** | `SC::cGameUI` singleton & picking | Listed as `0x00fe13e8` in older notes | Sole `SC::cGameUI*` global is **`[0x00fe13bc]`** (getter `0x00638230`); Bullet raycast pick result is at `cGameUI+0xf8`; sole picking entry is `0x00438230`. |
| **4** | `cGraphicsPathNetwork` `eastl::hash_map` | Assumed `mpNext` at node `+0x00` | `mpNext` sits at the **end** of each node: **`+0x3fc`** for `cGraphicsPath` (`+0x08` map) and **`+0x2ae4`** for `cPathIntersection` (`+0x28` map); `+0x00` is the 64-bit key. |
| **5** | `GraphicsCache.package` 3D AO `0x00500610` | Assumed valid persisted 3D `voltex` cache | `0x00485ff0` omits `volume_depth (+0x06)`, truncating all `16x16x16` AO volumes on write to **1,024 B (`z=0` only)**. On read, `0x00500140` allocates 1,024 B without depth validation and `0x00486280` `memcpy`s **16,384 B** past the heap allocation. |
| **6** | Swarm `mRenderedCount` (`LA-01`) | Only checking `SC::cAnimatingParticleEffect` (`0x00d21430`) | Base class **`EA::Swarm::cParticlesEffect` (`0x00d662fc`)** shares `vf[0] = 0x00a4b1e0` (`inc word [esi+0x14c]`) and accounts for ~1,161 active instances in dense cities (`0x00d21430` has 0). |
| **7** | `P016` (`2048x1024`) shadow atlas scissor | Clamping D3D9 `RECT` to `(1, 1, 2047, 1023)` | `P016` inherits `(1, 1, 4095, 4095)` from `4096x4096` CSM. Because D3D9 `RECT` is half-open, correct clamp is **`(1, 1, 2048, 1024)`**, matching Vulkan `VkRect2D{ offset = {1, 1}, extent = {2047, 1023} }`. Using `2047/1023` in D3D9 clips the far pixel row/column. |
| **8** | Pass identities & dynamic pass drift | Hardcoding `P002`, `P012`, `P125`, `P135` | `P002` is persistent `unitDiffuse/unitNormal` impostor bake (omitted on cities with 0 dirty tiles -> 136 passes); `P004..P010` are `256x256` terrain `L16`/normal bakes; `P125` FXAA luma reuses `RT[19] lightScalar`; `P030` includes `scDecals(0)`; `P135` is 3D world UI/`alertInfo`. Never hardcode pass numbers. |
| **9** | Water FFT clock & cascade 4 | Assumed wall-clock driven with 4 active cascades | `0x00c07540` integrates pausable **`dt_sim`** (completely frozen while paused); cascade 4 (`L3 = 545 > L2 = 500`) has `k_min > k_max_axis` and is **identically zero** (`0 / 65,536` non-zero texels). |
| **10** | `0x028b sunSky` camera coupling | Treated as pure Time-of-Day constant | `ApplyToViewer` (`0x00be7940`) dynamically overwrites **`mPerezB.w`** and **`mPerezC.w`** from camera altitude and pitch every frame. |
| **11** | `DXVK` `alphaPrecision` & NVIDIA depth bias | Literal bit width / fixed `2^24` bias scale | DXVK `D3D9SpecData::alphaPrecision` encodes `accuracy_bits - 8` (`0` = UNORM8, `8` = UNORM16, `15` = float). On NVIDIA without `depthBiasExact`, `FORMAT_EXT` / core `vkCmdSetDepthBias` must halve `D24S8` scale to **`2^23`**. |
| **12** | `PackLight` fade quirk (`0x0079d336`) | Linear threshold comparison | `cInstancedLightBatcher+0x22c` stores **squared** distances `[160000, 1e6, 4e6, FLT_MAX]` compared against **linear** `sqrt(d^2)`, keeping fade `t == 0` under 160 km. |
| **13** | Camera lens curve divisor (`0x0078c050`) | Assumed `k / (N - 1)` | Both `EvalLensCurves` (`0x0078c050`) and `InvCurve` (`0x0078bec0`) divide by **`N`**, not `N - 1`. |
| **14** | Frustum near plane (`0x004ac710`) | OpenGL `-(T2 + T3)` (`z >= -w`) | Vanilla `0x004ac710` computes standard D3D9 near plane **`P[4] = -T2`** (`z >= 0`). |
| **15** | `cGraphicsBucket::LockVB` (`0x00856330`) | Bit-smear of `n - 1` | Smears **`n` itself** (`n = 16 -> cap = 31`, `2^k - 1`, capped at `65,535`). `LockIB` (`0x00856290`) allocates `floor(n * 1.6)`. |
| **16** | `0x00a419a0` x87 24-bit precision hazard | Safe under D3D9 FPU precision mode | Under D3D9 24-bit x87 precision (without `D3DCREATE_FPU_PRESERVE`), `0x00a419a0` can cause 32-bit `EAWebKit` `WTF::currentTime` future-timestamp stalls (0–8.5 min load hangs). |

---

## 2. High-ROI Big-City Performance Findings

Empirical profiling across retail 2K cities and large 16K megacities (4K output, RTX 5080, 500-frame GPU ablations + CPU sampling) reveals where frame time actually goes — and where rewrites do **not** pay off.

### 2.1 DXVK 3.2 vs Native Vulkan GPU Cost (`0.02 ms` Delta)

- In controlled 500-frame RTX 5080 ablations comparing DXVK 3.2 directly against a native Vulkan renderer, **pure DXVK 3.2 adds only `0.02 ms` of GPU time**.
- Even hypothetically reducing all D3D9/DXVK submission overhead to `0.00 ms` saves only **`0.00–1.59 ms`** on the main thread (~`+0.9–2.0 FPS` at 35 FPS, or `+1.8–6.3 FPS` at 60 FPS).
- **Takeaway:** Rewriting the D3D9 layer into native Vulkan is **not** what unlocks 60+ FPS in megacities. The real bottleneck is single-threaded CPU simulation, serial `RenderCmdQueue` recording/material evaluation, and hot-loop/allocator churn. (Cross-device shared-surface KMT bridges, if added on top of DXVK, are far costlier than DXVK itself: `+0.59 ms` GPU and `+868 MiB` VRAM.)

### 2.2 Top CPU & Submission Bottlenecks

1. **`0x004bce60` particle `slot 0x226` `scope_dirty` batch-splitting bug:**
   - Every visible particle emitter pushes `0x00e77484` into `slot 0x226` and restores `0` on scope exit, forcing `ScopeIsDirty() == 1` and **preventing all cross-emitter batching** (855+ unnecessary `VB_LockAndCopy` + DIP splits per frame and ~15 `LOCK_DISCARD` wraps on the 130,944-byte dynamic VB).
   - Skipping `slot 0x226` pushes for unlit shaders (`Soft32_unlit_VS`, `Basic24_unlit_VS`, which never read `shCoeffs`) and coalescing adjacent identical-state emitters eliminates most particle submission CPU overhead while preserving strict back-to-front draw order.
2. **`0x0073f7f0` pedestrian hash linked-list lookup:**
   - In dense megacities, this single function consumes **`5.35%`** of total main-thread CPU time chasing chained hash nodes.
   - Replacing or mirroring the linked list with a flat open-addressed shadow index removes pointer-chasing cache misses and flattens both average and p99 frame times.
3. **Bullet `btDbvt` (`0x00a1aef0` / `0x00a1ac50`) & EA `PPMalloc::GeneralAllocator::Consolidate` (`0x008e6440`):**
   - Dominant inner-loop CPU hotspots in large cities (>4.6M weighted loop-edge trips combined), alongside spatial/zoning queries (`0x006e3aa0`, `0x006e6c30`), road network deque traversal (`0x006c2550`), 3-key RB-tree lookups (`0x00700d60`), and pedestrian state reset (`0x007384d0`).
4. **Wwise Vorbis audio decoding:**
   - Background audio thread consumes a steady ~`7–11%` of one core (~`6.7–7.7%` of total process CPU) in Vorbis DSP routines; natively optimizing 4–6 hot leaf functions reclaims nearly all audio CPU cost.
5. **Water FFT 85-pass waste (`62.0%` of frame pass count):**
   - Skipping `P039..P123` whenever `cTessendorfWater::mTime` is unchanged saves 85 passes on every paused frame with zero visual difference.
   - For active frames, fusing the **8 non-zero** (skipping dead cascade 4) `256x256` complex 2D IFFTs into 1–2 compute dispatches eliminates 80 render-target switches (one 256-point row needs only `8 KiB` of shared memory).
6. **City load profile (where a ~44 s load actually goes):**
   - Once `.package` I/O is memory-mapped and RefPack (`0x0094bef0`) is fast, archive reads (`78 ms`, 154 MiB), RefPack (`369 ms`, 356 MiB, mostly background-threaded), and D3D9 `Create*` (`90 ms`, 11,889 objects) together take only **`~1.4%`** of city load time.
   - The remaining `~97.6%` is spent in: (a) **`~1.53 million` unbuffered tiny `ReadFile` calls (mean `3.45 B/call`)** during save/script stream parsing (`0x008e9630 <- 0x008f1640 <- 0x00959080 <- 0x00950d00`), (b) a `~10 s` pure-CPU GlassBox simulation & scene-graph rebuild plateau, and (c) procedural road/zone/building mesh generation.
7. **Multi-threading ceiling:**
   - In 16K megacities, the main simulation/recording thread saturates a single core at `97.5–98.0%` while 20+ host cores sit `85–95%` idle. Pushing beyond `60 FPS` toward `100+ FPS` requires decoupling simulation onto a fixed-step triple-buffered thread and parallelizing per-layer material evaluation / worker-local `RenderCmdQueue` recording with deterministic merge.
