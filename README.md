# SimCity (2013) Engine Reverse-Engineering Docs & C11 Layout Headers

Clean-room technical documentation, verified x86-32 guest struct headers (pure C11 with `_Static_assert` checks), machine-readable `RenderCmdQueue` opcode tables, and GlassBox symbol registries for **SimCity (2013)** (RenderWare 4.5 / GlassBox engine).

No proprietary EA binaries, memory dumps, shaders, or copyrighted game assets are included.

## Target PE Identity

All virtual addresses, vtables, struct offsets, and function entries in this repository are verified 1:1 against the Windows x86 EA App retail binary:

| Field | Value |
|---|---|
| Product | SimCity (2013) — Windows x86 (EA App retail) |
| File Version | `10.3.6.0` |
| `ImageBase` | `0x00400000` |
| `SizeOfImage` | `0x00C6E000` |
| `TimeDateStamp` | `0x69EBFE4D` |
| Architecture | x86-32 (`PE32`, little-endian; unpacked memory offset = `VA - 0x00400000`) |

> **VA Alignment Warning:** Do **not** apply raw virtual addresses from this repository directly to older retail disc builds, dev/beta builds, or the macOS x86-64 binary without byte-signature verification — those binaries have significant VA drift.

## Repository Layout

```text
sc2013-engine-docs/
├── LICENSE                         # MIT License
├── README.md
├── include/sc2013/                 # Pure C11 x86-32 guest struct headers (zero runtime deps)
│   ├── assets.h                    # DBPF 3.0, DBBF 2.0, RW4.5, RASTER v2, ShaderSystem, cTextureManager
│   ├── camera.h                    # cCameraDirector, cCameraManager, Glide/Region/Mouse/WASD, cCameraRig, cViewer
│   ├── layers_post.h               # SCMain RenderScript v0x0d, 77 flags, 72 RTs, 45 callbacks, 105 shader slots
│   ├── lighting_shadow.h           # cLightRenderer, cGlobalShadowRenderer, CSM, 128B local lights, cPreethamSky
│   ├── particles_decals.h          # cEffectsRenderer, Swarm 9 components, dynamic VB batcher, decals & 3D AO
│   ├── rcq.h                       # RenderCmdQueue 73 opcodes, RcqStreamGuest, RcqLinearArenaGuest, RcqPlayerGuest
│   ├── roads.h                     # cGraphicsPathNetwork, cGraphicsBucket, 56B/60B/24B/4B vertex formats
│   ├── scene_buckets.h             # cGraphicsUnitMeshBatcher, cGraphicsZone, cEffectsRenderer props, cModelWorld
│   ├── terrain_water.h             # cTerrainGame, cTerrain, CDLOD quadtree, strata, cTessendorfWater FFT
│   └── units_impostors.h           # GB::cHandlePool, cModelLODSet, cImpostorRenderer 36B quads, cUnitImpostorRenderer
├── data/
│   ├── rcq_opcodes.json            # Machine-readable RenderCmdQueue 73-opcode specification (0x00..0x48)
│   └── glassbox_symbols.toml       # 304 verified GlassBox layout offsets, entry VAs, vtables, properties & rules
├── docs/
│   ├── rcq.md                      # RenderCmdQueue architecture, stream layouts, variable-length rules & 73-op table
│   ├── rendering-pipeline.md       # SCMain v0x0d, 45 callbacks, 137-pass frame graph, DBPF/RW4/ShaderSystem & AO bug
│   ├── terrain-and-water.md        # Terrain height formula, L16 strata bake, CDLOD quadtree & 85-pass Tessendorf FFT
│   ├── roads-and-scene.md          # cGraphicsPathNetwork, eastl::hash_map gotcha, scene buckets & frustum culling
│   ├── lighting-and-shadows.md     # CSM cascades, depth bias / DXVK NVIDIA 2^23 rule, local lights & Preetham sky
│   ├── camera-and-units.md         # Frame clocks, 4 camera controllers, cGameUI erratum, GB::cHandlePool & impostors
│   ├── particles-and-decals.md     # Swarm components, sort keys, mRenderedCount erratum, 0x004bce60 bug & decals
│   └── errata-and-perf-notes.md    # Consolidated engine errata & megacity CPU/GPU performance findings
└── tests/
    └── compile_check.c             # All-headers C11 strict compile & zero-collision check
```

## Quick Compile Check

All 10 headers depend only on `<stddef.h>` and `<stdint.h>` and can be included together in a single translation unit with zero symbol collisions:

```bash
gcc -std=c11 -Wall -Wextra -Werror -Iinclude tests/compile_check.c -fsyntax-only
```

## High-Impact Findings

- **`RenderCmdQueue` 73-opcode spec (`0x0047a520`, table `0x00de5638`) & `op 0x1f` erratum:** Opcode `0x1f` (`0x0047ab50`) is **`IDirect3DDevice9::EndStateBlock(ppSB)`** (`vtbl+0x0f4`), **not** `SetFVF`. Real `SetFVF` is `op 0x2d` (`0x0047ada0`, `vtbl+0x164`); `BeginStateBlock` is `op 0x0b` (`0x00479ba0`); `ValidateDevice` is `op 0x24` (`0x0047ac00`). See [`docs/rcq.md`](docs/rcq.md) and [`data/rcq_opcodes.json`](data/rcq_opcodes.json).
- **`0x004bce60` particle dirty-flag `VB_LockAndCopy` bug:** In `cEffectsRenderer`, every particle emitter with `(flags_4a & 3) != 3` pushes shader slot `0x226` (`0x00e77484`) inside the inner scope and pops it back to `0`, forcing `ScopeIsDirty() == 1` on every emitter. That breaks all cross-emitter batching (855+ unnecessary `VB_LockAndCopy` + DIP splits per frame and ~15 `LOCK_DISCARD` wraps on the 130,944-byte dynamic ring), even for unlit shaders that never sample `shCoeffs`. See [`docs/particles-and-decals.md`](docs/particles-and-decals.md).
- **`GraphicsCache.package` 3D AO `0x00500610` truncation & heap OOB read bug:** `cRasterV2::WriteResource` calls `rw::Raster::GetLevelByteSize` (`0x00485ff0`), which omits `volume_depth` (`+0x06`), truncating 16x16x16 3D AO volume textures to only the `z=0` slice (1,024 B instead of 16,384 B). On readback, `0x00500140` allocates 1,024 B without validating `slice * depth`, and `0x00486280` `memcpy`s 16,384 B past the heap buffer. See [`docs/rendering-pipeline.md`](docs/rendering-pipeline.md).
- **`SC::cGraphicsPathNetwork` `eastl::hash_map` `mpNext` at node end:** The intrusive chain pointer `mpNext` is stored at the **end** of each hash node (`+0x3fc` for `SC::cGraphicsPath`, `+0x2ae4` for `SC::cPathIntersection`), not at offset `+0x00` (which holds the 64-bit key). See [`docs/roads-and-scene.md`](docs/roads-and-scene.md).
- **`SC::cGameUI` singleton & picking erratum:** The sole `SC::cGameUI*` global pointer is **`[0x00fe13bc]`** (getter `0x00638230`; Bullet pick hit at `cGameUI+0xf8`; sole picking entry `0x00438230`), not `0x00fe13e8`. See [`docs/camera-and-units.md`](docs/camera-and-units.md).
- **`SC::cGraphicsUnitMeshBatcher` local-space `s0` + `s1:4B` erratum:** At `0x0081cff6..0x0081d010`, `stream 0` binds unmodified local-space RW4 `0x00020005` vertex buffers directly with zero CPU world-space pre-transformation. Only `stream 1` (4-byte per-vertex unit IDs) is synthesized so the vertex shader fetches per-unit transforms from the `1024x{64,8}` `A32B32G32R32F` atlas. See [`docs/roads-and-scene.md`](docs/roads-and-scene.md).
- **DXVK 3.2 vs native Vulkan GPU cost finding:** In 500-frame RTX 5080 ablations, pure DXVK 3.2 trails a native Vulkan renderer by only **`0.02 ms` GPU time**. The real megacity frame-rate ceiling is single-threaded CPU simulation, serial RenderCmdQueue submission, and hot-loop / allocator bottlenecks (`0x0073f7f0` pedestrian hash list, Bullet `btDbvt` `0x00a1aef0`, `PPMalloc::Consolidate` `0x008e6440`). See [`docs/errata-and-perf-notes.md`](docs/errata-and-perf-notes.md).

## License

MIT — see [`LICENSE`](LICENSE).
