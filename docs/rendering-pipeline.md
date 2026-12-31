# SimCity (2013) Rendering Pipeline, RenderScript & Asset Formats

Target binary: SimCity (2013) Windows x86 EA App retail `10.3.6.0` (`ImageBase = 0x00400000`, `SizeOfImage = 0x00C6E000`, `TimeDateStamp = 0x69EBFE4D`).

Companion headers:
- [`include/sc2013/layers_post.h`](../include/sc2013/layers_post.h)
- [`include/sc2013/assets.h`](../include/sc2013/assets.h)

---

## 1. `SCMain` RenderScript (`version 0x0d`)

The city and region frame graphs are driven by a compiled bytecode script named `SCMain` (`script_id = 0xd72255f8`, `version = 0x0d`, `34,434 B`) stored in `SimCity_App.package` under `Type = 0x0469a3f7`.

### 1.1 ShaderSystem Resource Group Selection (`0x00dea3e0`)

Functions `0x004f4173` and `0x004f3f8c` select the active ShaderSystem group table based on `[this+0x288]`:

| Group ID (D3D9, `[+0x288] != 2`) | Alt/GL Group (`[+0x288] == 2`) | Contents (Quality Instance `I = 3`) |
|---|---|---|
| `0x40212000` | `0x40212010` | Material index (`24,470 B`, 387 materials + default textures + 16 pass slots) |
| `0x40212001` *(Type `0x2f4e681b`)* | — | CompiledState bank (`185,364 B`, RW4 `0xCAFED00D`, 671 `0x0002000b` entries) |
| `0x40212002` | `0x40212012` | HLSL `ShaderFragments` source (`1,241,926 B`) |
| `0x40212004` | `0x40212014` | Compiled shaders (`6,651,761 B`, 307 defs, 1,695 non-empty VS + 599 non-empty PS DXSO + `ShaderDataRef` tables) |
| `0x40212005` | `0x40212015` | Active `SCMain` RenderScript (`34,434 B`; `I=0` is `33,804 B`) |

### 1.2 `cScriptRenderer` & `SC::cLayerManager`

- **`cScriptRenderer`** (`sizeof = 0xd4`, factory `0x0048ba60`, ctor `0x0048b6a0`, vtables `+0x00 = 0x00d02e88` / `+0x04 = 0x00d02e78`):
  - `DrawLayer(renderFlags, layerId, renderParams*, renderCtx*)` at `0x0048a580` (`__thiscall`, `ret 0x10` — note `arg1` is the FNV-1 `layer_id` hash, **not** `arg0`).
  - Deserializer `Read` at `0x0048c640`, serializer `Write` at `0x00487460`, `UpdateFlagConditions` at `0x0048bb00`, `ResetFlagsToDefaults` at `0x0048c200`.
  - 17-entry bytecode jump tables (`op 0x00..0x10`): Read `0x0048d968`, Write `0x00487f64`, Draw `0x0048afb4`.
  - Key fields: `+0x2c` `layers_vec` (command stride `0x8c` = 140 B), `+0x60` `flags_meta_vec` (stride `0x18` = 24 B), `+0x90` `flags_dirty`, `+0xa0` `eastl::bitvector<uint32_t>` storing the 77 live boolean flags (3 dwords, `+0xb0` unused tail bit count).
- **`SC::cLayerManager`** (RTTI TD `0x00dfdf94`, `sizeof = 0x1bd8`, alloc at `0x00635a3d`, ctor `0x006affe0`, dtor `0x006acf00`; vtables `+0x00 = 0x00d25158`, `+0x04 = 0x00d250ac`, `+0x08 = 0x00d250a0`, `+0x18 = 0x00d2508c`).
- Wire `ResourceKey` serialization (`0x0092e980`) is 16 bytes (`4 x BE uint32`). `SCMain` contains **77** boolean flags, **72** declared RenderTargets (including **6** aliases), and **53** layers (`1,645` instructions).

### 1.3 All 17 RenderScript Bytecodes (`0x00..0x10`)

| Op | Enum (`layers_post.h`) | Role |
|---|---|---|
| `0x00` | `LP_SCOP_IF` | Conditional block start (RPN boolean expression over the 77 flags) |
| `0x01` | `LP_SCOP_ENDIF` | Conditional block end |
| `0x02` | `LP_SCOP_SET_RENDER_TARGET` | Bind color render target slot (`SetRenderTarget`) |
| `0x03` | `LP_SCOP_BIND_TEXTURE_RT` | Bind depth-stencil target (`SetDepthStencilSurface`) |
| `0x04` | `LP_SCOP_CLEAR` | Clear color/depth/stencil (`Clear`) |
| `0x05` | `LP_SCOP_CALLBACK` | Invoke registered external layer ID (`cRenderer` renderables list) |
| `0x06` | `LP_SCOP_CALL_VIEWER_LAYER` | Call nested `SCMain` sub-layer |
| `0x07` | `LP_SCOP_SET_MATERIAL_OVERRIDE` | Invoke named C++ callback (table of 45 callbacks below) |
| `0x08` | `LP_SCOP_SET_RENDER_FLAGS` | Apply render flags / viewer type override (e.g. `0x0a` for CSM) |
| `0x09` | `LP_SCOP_DRAW_QUAD` | Swap two RT slot handles (`SWAP_RT`, drives Bloom ping-pong & 4-surface LDR ring) |
| `0x0a` | `LP_SCOP_SET_STATE_0A` | Copy / stretch RT (`StretchRect`, e.g. `HDRColor -> waterRefraction`) |
| `0x0b` | `LP_SCOP_SET_SHADER_PARAM_F4` | Draw fullscreen post-process quad / material (Hejl ToneMap, FXAA, DOF, etc.) |
| `0x0c` | `LP_SCOP_COPY_RT` | Bind RT texture to shader sampler stage |
| `0x0d` | `LP_SCOP_CALL_LAYER` | Set local/temporary flag or viewport state |
| `0x0e` | `LP_SCOP_CALL_LAYER_EX` | Set shader material / 16B `ResourceKey` |
| `0x0f` | `LP_SCOP_DEBUG_MARKER` | Push/pop RT or render state scope |
| `0x10` | `LP_SCOP_SWAP_RT` | Auxiliary / end-of-block control instruction |

### 1.4 The 6 RenderTarget Aliases (of 72 Declared RTs)

Six logical RTs share backing surfaces with earlier RTs and are time-multiplexed across passes (do not parallelize across alias hazards):

| Logical Index | Logical Name | Aliases RT Index | Backing Surface | Time-Multiplex Lifecycle |
|---:|---|---:|---|---|
| `20` | `particleLowRes` | `1` | `HDRColorHalfRes` | Overwrites `HDRColorHalfRes` at `P031` after `P023` refraction copy |
| `23` | `waterRefraction` | `1` | `HDRColorHalfRes` | Filled by `StretchRect` at end of `P023`, sampled by `P029/P030` water |
| `62` | `topDownImpostorDiffuse` | `27` | `combinedEcoMapRT` | Tree impostor bake (`P000`) overwritten by EcoMap combiner (`P011`) |
| `69` | `uiBlurBackgroundRT` | `6` | `DOFMini0` | Reused after DOF (`P129..P131`) if translucent UI blur is active |
| `70` | `uiBlurBackgroundRT2` | `7` | `DOFMini1` | Reused after DOF (`P130..P131`) if translucent UI blur is active |
| `71` | `lightingFog` | `0` | `HDRColor2` | Deferred volumetric fog MRT1 shares storage with Bloom `HDRColor2` |

In addition, `RT[19] lightScalar` (used in deferred lighting `P013` and CSM projection `P017..P022`) is directly reused as the temporary LDR luma target in `P125` (`FXAACalcLuma`).

### 1.5 The 77 Boolean Flags

Full enum with FNV-1 hashes is in `layers_post.h::LpScMainFlagIndex` (**38** default `true`, **39** default `false`):

- **Default `true` (38):** `testNewTreeRendering`, `grass`, `paths`, `batchedModels`, `terrain`, `terrainSkirt`, `terrainShadows`, `waterHD`, `impostors`, `impostorShadows`, `cityImpostors`, `lots`, `shadows`, `forest`, `decals`, `atmospherics`, `dof`, `motionBlur`, `bloom`, `tonemap`, `clut`, `fxaa`, `temporalSSAA`, `showHighlight`, `uiBlurBackground`, `waterFFTCalc`, `configDof`, `configAdaptiveDof`, `configAtmospherics`, `configBloom`, `configToneMap`, `configCascadedShadows`, `configEffectsShadows`, `configCloudShadows`, `configAoShadows`, `configGrass`, `configVolumetricLight`, `configMotionBlur`.
- **Default `false` (39):** `chromaKey`, `terrainAvailable`, `water`, `ui3DToneMap`, `blurSelection`, `atmHalf`, `debugDepth`, `debugNormal`, `debugHDRColor`, `debugWaterRefraction`, `debugWaterFFT`, `debugGrass`, `debugDiffuse`, `debugSpec`, `debugCombo`, `drawDebugLights`, `debugShadowMap`, `debugLightScalar`, `debugImpostors`, `debugImpostorsFullscreen`, `debugUnitImpostors`, `debugUnitImpostorsFullscreen`, `debugLowResParticles`, `debugCombinerAndMask`, `debugRegionCityPaths`, `debugGamma`, `debugDoF`, `debugSelection`, `debugTerrainMask3d`, `configAdaptiveDofHQ`, `configClut`, `configFxaa`, `configAoTerrainOntoWorld`, `configColorBlindMode`, `codeDataLayer`, `codeDataLayerMask`, `codeDataRadialVis`, `codeGigapixelCapture`, `codeLoadingScreen`.

### 1.6 All 45 Verified `SCMain` C++ Callbacks

| Callback Name | Function VA | Register VA | Unregister VA | End CB VA | Responsibility |
|---|---|---|---|---|---|
| `noTemporalAA` | `0x00474980` | `0x0068cf35` | `0x00686c00` | `-` | No-op (`ret`) when `temporalSSAA`/`motionBlur` is disabled |
| `ImpostorOffscreen` | `0x0067df30` | `0x0068cb8a` | `0x00686bac` | `-` | Bake Sim/tree impostor atlas (`4096x2048` color or `2048x1024` shadow) |
| `ImpostorSprites` | `0x0067df50` | `0x0068cba5` | `0x00686bc7` | `-` | Draw Sim/tree impostor sprite cards in G-Buffer, shadows, and HDR |
| `scDecals` | `0x0067df70` | `0x0068ce51` | `0x00686b7b` | `-` | Draw deferred/emissive/ground decals (`arg`: `0`/`1`/`2`) |
| `RenderGlobalShadows` | `0x0067df90` | `0x0068ce69` | `0x00686ccf` | `-` | Render 3 CSM cascades into `4096x4096` shadow map (`0xbf9e0f67`) and project (`0x942b119b`) |
| `RenderCloudShadows` | `0x0067dfb0` | `0x0068ce81` | `0x00686cb7` | `-` | Modulate `lightScalar` with 3-layer scrolling cloud shadows |
| `ApplyGlobalShadows` | `0x0067dfd0` | `0x0068ce99` | `0x00686c9f` | `-` | Project CSM cascade onto `lightScalar` RT |
| `RenderLocalLights` | `0x0067e010` | `0x0068cec9` | `0x00686c6f` | `-` | Additive deferred point/spot/capsule local lights into `diffuse` + `lightingFog` |
| `DebugDrawLights` | `0x0067e030` | `0x0068cee1` | `0x00686c57` | `-` | Debug light-volume wireframe overlay |
| `BeginCLUT` | `0x0067e730` | `0x0068cef6` | `0x00686c3f` | `-` | Bind active 3D color-grading / color-blind LUT (`0x004ab980`) |
| `temporalAA` | `0x00681370` | `0x0068cf20` | `0x00686c15` | `-` | Tail-calls `0x00680080`: applies 2-phase projection jitter, writes slot `0x2a1`, calls `0x2492c2a6` |
| `textureReflectionMap` | `0x00681390` | `0x0068cf4e` | `0x00686beb` | `0x0067e750` | Bind precomputed reflection cubemap to sampler stage `arg` (`6`) |
| `pathsTopDown` | `0x006830c0` | `0x0068cf0b` | `0x00686c2a` | `-` | Rasterize road paths into terrain `controlMap` flattening target |
| `regionDecals` | `0x006baf10` | `0x006bce58` | `0x006bb953` | `-` | Draw region terrain decals (region view `0x471fb4a7` only) |
| `UnitImpostorOffscreen` | `0x006bb3c0` | `0x006bcdec` | `0x006bb9bb` | `-` | Incrementally bake dirty building impostor tiles into persistent `2048x2048` `unitDiffuse`+`unitNormal` |
| `UnitImpostorParticles` | `0x006bb3e0` | `0x006bce07` | `0x006bb9a1` | `-` | Draw baked building/neighbor impostor billboard cards |
| `regionCityPaths` | `0x006bb400` | `0x006bce22` | `0x006bb987` | `-` | Draw neighbor city / regional highway road networks |
| `regionCityTopDownTexture` | `0x006bb420` | `0x006bce3d` | `0x006bb96d` | `-` | Bake dirty `2048x2048` top-down city texture for region view |
| `cameraUIDraw` | `0x006d3c60` | `0x006d3cc8` | `0x006d3cf8` | `-` | Draw camera-attached HUD / screenshot guides |
| `lotPreviewTopDown` | `0x006d49c0` | `0x006d4a83` | `0x006d5376` | `-` | Render top-down building lot preview icon |
| `captureScreen` | `0x00792170` | `0x007922e9` | `0x00792329` | `-` | Screenshot/video readback hook (with UI) |
| `captureScreenNoUI` | `0x007921c0` | `0x007922ff` | `0x0079233f` | `-` | Screenshot readback hook (before 2D UI) |
| `PathHighlight` | `0x0080cf60` | `0x00816eb6` | `0x008171ba` | `-` | Draw hovered/selected road highlight overlay |
| `UnitZones` | `0x0080cf90` | `0x00816f52` | `0x00817256` | `-` | Draw R/C/I zoning strips & density bars |
| `combineEcoMapsForLayers` | `0x0080cfc0` | `0x00816f6c` | `0x00817270` | `-` | Combine eco-maps for active data-layer view |
| `TrafficOverlay` | `0x0080f760` | `0x00816f04` | `0x00817208` | `-` | Draw road traffic density overlay |
| `TradeArrows` | `0x0080f790` | `0x00816f38` | `0x0081723c` | `-` | Draw regional trade/commuter animated arrows |
| `PathDistance` | `0x00816970` | `0x00816ed0` | `0x008171d4` | `-` | Draw road path-distance visualization |
| `PipeOverlay` | `0x00816a70` | `0x00816eea` | `0x008171ee` | `-` | Draw underground utility pipe/power data-layer overlay |
| `BarGraphs` | `0x00816e50` | `0x00816f1e` | `0x00817222` | `-` | Render 3D data-layer bar graphs |
| `DrawMotionBlur` | `0x0082c130` | `0x0082c3e2` | `0x0082c423` | `-` | Thunk to `cGraphicsMotionBlur::DrawMotionBlur` (`0x0082bf40`) |
| `UpdateMotionBlur` | `0x0082c290` | `0x0082c3c7` | `0x0082c408` | `-` | Update camera motion velocity & previous-frame `worldToClip` |
| `RadialVisualization` | `0x00832c20` | `0x00833a2b` | `-` | `-` | Draw radial coverage rings; drains overlay queue (`0x00fefccc`) |
| `RadialVisualizationMin` | `0x00833970` | `0x00833a11` | `0x00833edc` | `-` | Minimal radial visualization overlay |
| `uiBlurBackground` | `0x00a3cd30` | `0x00a3cfb4` | `0x00a3cff2` | `-` | Downsample/blur `LDRColor` behind translucent UI panels |
| `EcoMapCombiner` | `0x00be3c70` | `0x00be3ded` | `0x00be3e99` | `-` | Combine up to 4 eco-maps + `controlMap` into `128x128` `combinedEcoMapRT` |
| `WaterInitFFT` | `0x00be3c90` | `0x00be3e03` | `0x00be3eaf` | `-` | Advance Phillips ocean spectrum into `fftA0..3` (MRT=4) and `fftA4` (MRT=1) |
| `WaterFFTX` | `0x00be3cc0` | `0x00be3e19` | `0x00be3ec5` | `-` | 8 radix-2 horizontal 1D FFT stages x 5 buffers (40 passes) |
| `WaterFFTY` | `0x00be3cf0` | `0x00be3e2f` | `0x00be3edb` | `-` | 8 radix-2 vertical 1D FFT stages x 5 buffers (40 passes) |
| `WaterHeight` | `0x00be3d20` | `0x00be3e45` | `0x00be3ef1` | `-` | Synthesize `256x256 R32F` `waterHeight` displacement map |
| `WaterChoppy` | `0x00be3d50` | `0x00be3e5b` | `0x00be3f07` | `-` | Synthesize `256x256 A16B16G16R16F` `waterChoppy` horizontal displacement |
| `WaterNormals` | `0x00be3d80` | `0x00be3e71` | `0x00be3f1d` | `-` | Synthesize `256x256 A8R8G8B8` `waterNormals` map |
| `bindCurrentHeightMap` | `0x00c02740` | `0x00c0299b` | `0x00c02a33` | `0x00c02760` | Bind active city `256x256 L16` heightmap to sampler stage `arg` |
| `bindCurrentHeightMapAsTarget` | `0x00c02780` | `0x00c029bc` | `-` | `0x00c027a0` | Bind active city `256x256 L16` heightmap as RT0 target |
| `generateTerrainGrassBillboards` | `0x00c0ea40` | `0x00c0ea98` | `0x00c0eab8` | `-` | Update/cull CPU-side terrain grass billboard geometry |

---

## 2. Canonical 137-Pass City Frame Graph

Top-level entry is layer `0x4ccfb6f1` (`City Root`) -> `textureReflectionMap(6)` -> `temporalAA(0x2492c2a6)` (or `noTemporalAA` + `0x2492c2a6`) -> `0xd828de6d` (World UI + BackBuffer blit + `0x4b07ff08` EAWebKit UI) -> `0x6d50021b` (Debug).

> **Important:** Pass indices shift dynamically when `P002` (`unit_impostor_atlas_bake`) has zero dirty tiles (136 passes), when dynamic terrain/forest/controlMap prologue bakes run before `P003` (up to +53 passes), or when `temporalSSAA`/`motionBlur` are disabled (133 passes, folding `P135` into `P131`). Always identify passes by `layer_id` hash, RT signature, and shader SHA-256 rather than hardcoded indices.

### 2.1 Stage Group Summary

| Pass Range | Count | Share | Stage Group | Core Work & Cross-Frame Dependencies |
|---|---:|---:|---|---|
| *(prologue)* | 0–53 | — | Dynamic dirty-tile bakes | Optional `controlMap` raster/mips, dirty terrain height/color/normal tiles, `512x512` forest top-down tiles, `2048x2048` region city top-down texture |
| `P000–P002` | 3 | 2.2% | `offscreen_impostors` | `P000` `128x128` tree impostor; `P001` `4096x2048` Sim/tree atlas; `P002` `2048x2048` persistent dirty-tile `unitDiffuse`+`unitNormal` (`clear=0`, Period-2, omitted if 0 dirty tiles) |
| `P003` | 1 | 0.7% | `hdr_clear` | `HDRColor` (`A16B16G16R16F`) + `depthSurface` (`D24S8`) clear — invariant anchor of the 134-pass tail |
| `P004–P010` | 7 | 5.1% | `terrain_height_normal` | `256x256 L16` height strata (`P004–P006`), `controlMap -> L16` copy (`P007`), `256x256 A8R8G8B8` normal+AO (`P008–P010`) |
| `P011` | 1 | 0.7% | `ecomap` | `128x128` `combinedEcoMapRT` (aliases `P000` RT0) |
| `P012` | 1 | 0.7% | `gbuffer` | Main scene G-Buffer (`depth` + `normal` MRT=2 + `D24S8`, layer `0x89a42b88`) |
| `P013` | 1 | 0.7% | `deferred_lighting` | Additive local lights (`diffuse` + `lightingFog` MRT=2) + emissive `scDecals` (`0xda6c50fd`) |
| `P014–P022` | 9 | 6.6% | `cascaded_shadows` | `lightScalar` clear (`P014`), 3x `4096x4096` CSM cascades (`P015,P019,P021`), `2048x1024` impostor shadow atlas (`P016`), cascade projections (`P018,P020,P022`), 3-layer cloud shadows, 3D AO volume boxes, terrain AO |
| `P023` | 1 | 0.7% | `hdr_main_scene` | Forward/deferred-lit HDR opaque scene (`0xb711ae7b`) + trailing `StretchRect(HDRColor -> HDRColorHalfRes/waterRefraction)` |
| `P024–P027` | 4 | 2.9% | `selection_outline` | Selection silhouette mask (`3/4` resolution), edge detect, glow composite onto `HDRColor` |
| `P028–P030` | 3 | 2.2% | `water_and_translucency` | Half-res depth downsample (`P028`), water normal prepass (`P029`), water HDR + trees + `scDecals(0)` + sky quad + full-res Swarm particles (`P030`). **Water samples frame `N-1` FFT outputs** (`P121–P123`) |
| `P031–P032` | 2 | 1.5% | `lowres_particles` | Half-res soft particles (`P031`, reuses `HDRColorHalfRes`) + bilateral upsample & volumetric light composite (`P032`) |
| `P033–P038` | 6 | 4.4% | `bloom` | Bright extract, half/quarter Gaussian blur ping-pong, composite + HDR data-layer overlays (`0x0c90e5e1`) |
| `P039–P123` | 85 | **62.0%** | `water_fft` | 2 init (`P039–P040`) + 40 FFT-X (`P041–P080`) + 40 FFT-Y (`P081–P120`) + `waterHeight`/`waterChoppy`/`waterNormals` (`P121–P123`) for frame `N+1` |
| `P124–P134` | 11 | 8.0% | `post_process` | Hejl tone map + post-LDR border (`P124`), FXAA luma into `lightScalar` (`P125`), FXAA 3.11 (`P126`), 5-pass Adaptive Tilt-Shift DOF (`P127–P131`), TAA motion map + `DrawMotionBlur` + 4-surface LDR ring swap (`P132–P134`) |
| `P135–P136` | 2 | 1.5% | `present_and_ui` | 3D world UI & `alertInfo` (`P135`, layer `0xd828de6d`); BackBuffer blit + optional color-blind CLUT + EAWebKit UI (`0x4b07ff08`) + cursor + `Present` (`P136`) |

---

## 3. Shader Parameter Slot System

All shader float constants flow through `0x00422ef0` (`ShaderParam::CommitConstF`), invoked by registered upload callbacks stored in `g_ShaderDataTable` (`0x00e5cf30`, capacity `0x300`, stride `0x14`, `+0x10 fn_upload`). Active shaders (`[0x00e7d658]` PS, `[0x00e998e4]` VS) hold up to 32 `ShaderDataRef` bindings flushed before draws by `0x00546cf0` (PS) and `0x005498f0` (VS).

- **Native binding metadata (`G=0x40212004`):** Do not rely solely on D3D9 `CTAB` (some shaders strip `CTAB` and `fxc` trims array lengths). Each compiled shader in `G=0x40212004` carries its exact engine binding table:
  ```text
  [BE u32 count]
  [count x 13B ShaderDataRef: BE u16 slot_id, u16 dirty_slot_id, u16 reg_count, u32 flags_hi, u16 flags_lo, u8 pad]
  [count x BE u32 start_reg]
  [BE u32 union_dirty_mask]
  ```
  All **105** shader-referenced slots across the 2,261-shader SM3 corpus are enumerated in `layers_post.h::LpShaderParamSlot`.
- **`0x02b6 worldFarCorners` double-write quirk (`0x006624e0`):** First writes `count=1` (`eye_pos` with `w=0`) to `startReg` at `0x006625a8`, then immediately overwrites `startReg..startReg+3` with `count=4` far-plane rays at `0x0066263b`.
- **DXVK `D3D9SpecData::alphaPrecision` encoding:** In DXVK `dxbc-spirv/sm3/sm3_converter.cpp`, `alphaPrecision` stores `accuracy_bits - 8`, not the literal bit width: `0` = 8-bit UNORM (`alphaFactor = 255.0`), `8` = 16-bit UNORM, `15` = floating-point RT0.

---

## 4. Asset Containers, RW4.5 & `cTextureManager`

### 4.1 DBPF 3.0 (`.package`, Little-Endian)

Across the 7 non-audio retail `.package` archives (`SimCity_App`, `SimCity_DLC0`, `SimCity_Game`, `SimCity_Graphics`, `SimCity_RegionTerrain0`, `SimCity_RegionTerrain1`, `SimCityDataEP1`): **48,081 entries** (38,564 RefPack-compressed + 9,517 uncompressed; 1.58 GiB compressed -> 3.53 GiB uncompressed; **0 encryption**; **24 resource types**).

- **96-byte header (`sc_dbpf3_header_t`):** `magic = "DBPF"` (`+0x00`), `major = 3`, `minor = 0`, `idx_count` (`+0x24`), `idx_size` (`+0x2c`), `idx_minor = 3` (`+0x3c`), `uint64_t idx_offset64` (`+0x40`; `idx_offset32 +0x28` is 0).
- **Index entries:** All 7 packages use `index_flags = 0x4` (`const_inst_hi = 0`), with 28-byte entries (`sc_dbpf3_entry_f4_t`): `(type_id, group_id, inst_lo, data_offset, file_size | 0x80000000, mem_size, u16 comp_type, u16 comp_flags)`.
- **Compression:** `0x0000` = raw; `0xffff` = EA RefPack (only headers `0x10FB` [35,694 entries] and `0x50FB` [2,870 entries] occur).
- **TGI keys:** Wire/canonical key (`sc_asset_tgi16_be_t`) is 16 bytes BE `(type_id, group_id, inst_hi, inst_lo)`; in-memory guest key (`sc_asset_key12_t`) is 12 bytes LE `(instance_id, type_id, group_id)`.

### 4.2 DBBF 2.0 (`GraphicsCache.package`, Little-Endian)

User cache `SimCityUserData\GraphicsCache.package` uses **DBBF v2.0** (`magic = "DBBF"`, `major = 2`, `minor = 0`):
- 96-byte header (`sc_dbbf2_header_t`) with `idx_count` at `+0x24`, `idx_size` at `+0x28`, and **`idx_offset64` at `+0x38`** (note payload entries may reside past `idx_offset64`).
- 32-byte index entries (`sc_dbbf2_entry_f4_t`) carrying 64-bit `offset_lo` / `offset_hi`.
- Stores `0x2e5a9763` (`LRU1` catalog) and `0x2f4e681c` (RASTER v2 cached textures).

### 4.3 RenderWare 4.5 Arena (`0x2f4e681b`, Little-Endian) & RASTER v2 (`0x2f4e681c`, Big-Endian)

- **RW4w32 (`12,671` entries):** Starts with 12-byte magic `\x89RW4w32\0\r\n\x1a\n` (`sc_rw4_header_t`). `file_type (+0x1c)` is `0x00000001` (8,587 models), `0x04000000` (4,076 textures), or `0xCAFED00D` (8 `CompiledState` banks).
- **Section directory (`section_info_offset +0x30`, 24B/entry):** Sections of type `0x00010030` (`SEC_BASE_RESOURCE` — raw pixels, VBs, IBs) are offset relative to **`buffers_offset (+0x44)`**; all other 17 section types use absolute file offset `sec.ptr`.
- **Zero-copy D3D9 layout:** `0x00020003` Raster (32B), `0x00020005` VB (28B), and `0x00020007` IB (28B) reference `0x00010030` blobs whose byte layout matches D3D9 tightly-packed mip chains / vertex / index buffers directly.
- **`0x0002000b` `CompiledState`:** Two variants — external material (`flags0 & 0x08`: inline `VertexDescriptor` + TLV stream with tag `0x002d` material ID and tag `0x020d` texture slots; `tex_flags & 0x10` prefers `0x2f4e681c` over `0x2f4e681b`), and inline RW4 (`flags0 & 0x100000 && !(flags0 & 0x08)`: uses `+0x18 shader_id`, e.g. `0x80000002`, and binds embedded `0x00020003` rasters directly).
- **RASTER v2 (`0x2f4e681c`, `2,244` entries):** 24-byte BE header (`sc_raster_v2_hdr_be_t`) followed by `levels` pairs of `(u32_be mip_size, raw_bytes)`. Stripping the 4B per-mip length prefix yields raw D3D9 layout.

### 4.4 `cTextureManager` Lifecycle (`[0x00e4ff64]`, vtbl `0x00d058c8`)

- Protected by mutex at `mgr+0x38` (`0x008ee110` / `0x008ee1d0`).
- Maintains an intrusive doubly-linked list (`mgr+0x60`) and `eastl::hash_map` (`mgr+0x68`) of `0x30`-byte `sc_asset_tex_entry_t` nodes.
- `TouchOrFind` (`0x004fc360`) resets `entry->ttl (+0x14)` to `mgr->default_ttl (+0xd0, default 10)` and enqueues unloaded textures into a 4-slot async ring (`mgr+0xdc`, drained by `0x004fb0f0`).
- `Update` (`0x004fb4a0`) scans up to `[0x00dea614] = 256` entries per frame from `mgr+0xd8`; entries with `ref_count == 1` decrement `ttl` and call `EvictEntry` (`0x004fac10`) when `ttl <= 0`, pushing freed nodes onto `[0x00e78ac8]`. `FlushUnusedRef1` (`0x004fad00`) evicts all `ref_count == 1` entries immediately on mode switches.

---

## 5. Engine Bug: `GraphicsCache.package` 3D AO `0x00500610` Truncation & Heap OOB Read

Building 3D ambient-occlusion volume textures (`16x16x16 A8R8G8B8`, 339 unique volumes in retail cities — **none exist inside the 7 game `.package` files**) are baked on the CPU from RW4 building meshes (`0x006f8d70 -> 0x004d4cf0 -> 0x006f8e40`), created via `cTextureManager::vf[14]` (`0x004f8d10`, `flags = 0x2008`, `group = (g & 0xffffe5ff) | 0xe500`), uploaded (`0x006f6740`), and persisted to `GraphicsCache.package` via `cTextureManager::vf[17]` (`0x004f90b0 -> 0x004314b0 -> cRasterV2::WriteResource 0x00500610`).

1. **Write-path truncation (`0x00500610` -> `0x00500780` -> `0x00485ff0`):**
   - `cRasterV2::WriteResource` calls `rw::Raster::GetLevelByteSize` (`0x00485ff0`) to compute the mip payload byte size.
   - `0x00485ff0` computes only the 2D slice size (`w * h * bpp = 16 * 16 * 4 = 1,024 B`) and **never multiplies by `sc_rw4_raster_t::volume_depth (+0x06) = 16`**.
   - As a result, **100%** of 3D AO volume entries written to `GraphicsCache.package` are truncated on disk to `24 + 4 + 1,024 = 1,052 B` (containing only the `z = 0` slice instead of `16,384 B`).
2. **Read-path heap out-of-bounds read (`0x00500140` -> `0x004fd860` -> `0x00486280`):**
   - `cRasterV2::ReadHeaderAndMips` (`0x00500140`) allocates a heap buffer sized strictly to the on-disk `mip_size` (`1,024 B`) and reads `1,024 B` **without checking `mip_size == slice_bytes * volume_depth`**.
   - `UploadMips` (`0x004fd860`) calls `rw::Raster::WriteLevelBytes` (`0x00486280`), which checks `flags & 0x2000` (`SC_RASTER_FLAG_VOLUME`) at `0x0048630c` and executes `memcpy` for `depth * slicePitch = 16,384 B` at `0x0048634c` — **reading 15,360 bytes past the end of the heap allocation** into the uploaded 3D volume texture (`z = 1..15` filled with adjacent heap garbage).
3. **Mitigation:** Any custom cache or engine fix must serialize all `w * h * depth * bpp` bytes (`16,384 B` for `16^3`) and validate `mip_size >= slice_bytes * volume_depth` before upload, rejecting truncated vanilla cache entries.
