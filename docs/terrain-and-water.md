# SimCity (2013) Terrain, Heightmap Strata & Tessendorf Water FFT

Target binary: SimCity (2013) Windows x86 EA App retail `10.3.6.0` (`ImageBase = 0x00400000`, `SizeOfImage = 0x00C6E000`, `TimeDateStamp = 0x69EBFE4D`).

Companion header: [`include/sc2013/terrain_water.h`](../include/sc2013/terrain_water.h)

---

## 1. Static Roots & Guest Memory Layout

All terrain and water state is reachable read-only from two static singletons:

```text
[0x00fe13f4] SC::cTerrainGame* (getter 0x006382b0)
  +0x18 : SC::cTerrain* (contiguous span ~0x28000 B)
    +0x00028 : cTerrainStrataManager (0x1c B; +0x10 eastl::vector<cTerrainStrata*>, 3 strata[0..2])
    +0x00048 : cTerrainChunkManager  (0x2c B; +0x20 eastl::vector<cTerrainChunk*>)
    +0x00180 : cTerrainRender (this for 0x00bfaf70 / 0x00bfd400)
      +0x00000 : fixed_vector<sc_terrain_patch_item_t> terrain_patches (item 0xbc B, block 0x8d10 B)
      +0x08d10 : fixed_vector<sc_terrain_patch_item_t> water_patches   (item 0xbc B, block 0x8d10 B)
      +0x11a20 : fixed_vector<sc_terrain_patch_item_t> skirt_patches   (item 0xbc B, block 0x8d10 B)
      +0x1a730 : fixed_vector<sc_terrain_patch_item_t> shadow_patches  (CSM terrain, cfg 0x0dd9de09 >= 2)
      +0x23440 : cTerrainTileCache (0x314 B; +0x2f0==+0x23730 level_table, +0x300 num_levels, +0x304 max_level)
      +0x23754 : cTerrainMeshRenderer (0x260 B)
        +0x040 : terrain_hi (61x61 = 3721v, 7378 tris, TRIANGLESTRIP, patch+0x74 == 0)
        +0x094 : terrain_lo (31x31 =  961v, 1888 tris, TRIANGLESTRIP, patch+0x74 != 0)
        +0x0e8 : water_hi   (41x41 = 1681v, 3318 tris, TRIANGLESTRIP, patch+0x74 == 0)
        +0x13c : water_lo   (21x21 =  441v,  858 tris, TRIANGLESTRIP, patch+0x74 != 0)
        +0x190 : skirt_hi   (122v, 122 tris, TRIANGLESTRIP, patch+0x74 == 0)
        +0x1e4 : skirt_lo   ( 62v,  62 tris, TRIANGLESTRIP, patch+0x74 != 0)
        +0x254 : world_table_mesh* (4v, 2 tris, TRIANGLELIST)
        +0x258 : back-ptr -> cTerrainRender
        +0x25c : back-ptr -> cTerrain
      +0x23a44 : SC::cTessendorfWater (0x120 B; == cTerrain + 0x23bc4, vtbl 0x00da5880)
      +0x24f50 : cTerrainForest (0x00c00940)
      +0x250f4 : uint8_t  mRenderEnabled
      +0x25100 : float    mLodBaseDist    (live: 2.0f)
      +0x25104 : float    mLodBias        (live: 1.0f)
      +0x25108 : float    mMiscY          (live: 0.0f)
      +0x25144 : float    mWaterLevel     (live: -870.0f)
      +0x25168 : float    mHalfWorldSize  (live: 16384.0f, == cTerrain + 0x252e8)
      +0x2516c : float    mWorldSize      (live: 16384.0f, region half-extent)
      +0x25170 : float    mLodWorldScale  (live: 512.0f, multiplier in 0x00bf7cb0)
      +0x2517c : uint32_t mMinLevel       (live: 6)
      +0x25184 : back-ptr -> cTerrain
      +0x25188 : cTerrainQuadtreeData (+0x2b4 frustum[6][4], +0x3a4 eye[3])
    +0x2797c : float   mOriginOffsetX
    +0x27980 : float   mOriginOffsetY
    +0x27990 : uint8_t mIsReady
    +0x27994 : uint8_t mCpuHeightReady
    +0x27b1c : sc_terrain_cpu_tile_t[4] (2x2 active region tiles, stride 0x14; +0x10->+0x14 end-ptr of 256x256 u16)

[0x010164a4] SC::cPhysicsWorld* -> +0xb0 terrain_coll -> +0x94 SCBvhHeightField* (vtbl 0x00d28194, +0x88 128x128 verts)
```

---

## 2. CPU `L16` Height Formula & GPU Strata Baking (`P004–P010`)

### 2.1 CPU Height Sampling (`0x00bef410`)

CPU heightfield tiles at `cTerrain + 0x27b1c` store `256 x 256` `uint16_t` samples in **bottom-up row order** (`sub edx, ecx` at `0x00bef48a`). Meters are decoded via:

```text
height_m = (float)u16 * (1.0f / 65535.0f) * g_HeightRange + g_HeightBias
```

- `1.0f / 65535.0f` constant at `0x00d03074` (`0x37800080`)
- `g_HeightRange` at `[0x0103e884]` (`2048.0f` in city play)
- `g_HeightBias` at `[0x0103e888]` (`-1024.0f` in city play)

### 2.2 GPU Strata Height & Normal Baking

`cTerrainRenderable::Render` (`0x00c02be0`) handles:
- Sub-layer `0x0cc9f32c` -> `cTerrainStrataManager::BakeHeights` (`0x00bf58a0`, **reverse** order `strata[2] -> strata[1] -> strata[0]`, shader slot `0x28f`).
- Sub-layer `0x0cc9f32b` -> `BakeNormals` (`0x00bf5850`, **forward** order `strata[0] -> strata[1] -> strata[2]`, shader slot `0x28e`).
- `0x00bf5810` selects the active city stratum via `strata->is_current (+0xa4) != 0` (`strata[1]`).
- Texture handle dereference chain on `cTerrainStrata`: `*(*(handle_va + 0x00) + 0x08)` yields the `IDirect3DTexture9*` proxy VA (`delta_height_tex_va +0x0c`, `height_map_rt_va +0x38`, `normal_map_rt_va +0x44`).

| Canonical Pass | Role | Target RT | PS SHA-256 | Reconstruction Rule |
|---|---|---|---|---|
| `P004` | `strata[2]` base | `256x256 L16` | `960c5e155936c84283fbc16bf0f3ffeb088bae753a0fd2e2e80621acf87f1d4b` | All zeros (`65,536` texels = `0`) |
| `P005` | `strata[1]` delta | `256x256 L16` | `14992d02b191901c005fbb2260642405e1550ce259f2921c9412d88105b8e300` | `strata[2]` (0) + 2x `CLAMP` bilinear upsample of `128x128 L16 mDeltaHeightTex` |
| `P006` | `strata[0]` copy | `256x256 L16` | `14992d02b191901c005fbb2260642405e1550ce259f2921c9412d88105b8e300` | Bit-exact copy of `P005` (`s1 = NULL`) |
| `P007` | `copy_controlmap_to_heightmap` | `256x256 L16` (`strata[1]`) | `fa9aa05c10809fc504a51950684f92582dd5d2c60b73784bf1cd663b0330e891` | 2x2 downsample & RGB height unpack from `512x512 A8R8G8B8 controlMapRT` |
| `P008–P010` | `strata[0..2]` normals+AO | `256x256 A8R8G8B8` | `5104beb1ed845a429612cf887d4818462f5db82d7832b0c9a264ff41e58ab166` | 8-neighbor cross-product normal (`normal.z^4` norm) + 10-tap horizon AO in `.a` |

Exact bit-accurate `L16` formulas (verified 0-texel error across 5,505,024 texels / 84 passes):
1. **`P005` 2x CLAMP bilinear (2-bit fractional weight):**
   - `t = (coord + 0.5) * 0.5 - 0.5`, `fl = floor(t)`, `c0 = clip(fl, 0, 127)`, `c1 = clip(fl + 1, 0, 127)`, `w = round((t - fl) * 4)` (in `{1, 3}`).
   - `L16 = ((4 - wy) * ((4 - wx) * h[y0, x0] + wx * h[y0, x1]) + wy * ((4 - wx) * h[y1, x0] + wx * h[y1, x1]) + 8) >> 4`.
   - Note: `c1` must use `clip(fl + 1, 0, 127)` (so `coord == 0` yields `fl = -1 -> c0 = 0, c1 = 0`).
2. **`P007` `controlMapRT` (512x512 BGRA8) -> `256x256 L16`:**
   - 2x2 UNORM8->UNORM16 RHU: `ch_u16 = ((c00 + c01 + c10 + c11) * 257 + 2) >> 2`, `ch_f = float32(ch_u16) / 65535.0f`.
   - `h32 = fma32(b_f, -1/4096, fma32(g_f, float32(0x3b808081), r_f))` (`0x3b808081` approx `1/255`).
   - D3D9 N.4 fixed-point ROP quantization: `u20 = floor(clamp(h32, 0, 1) * 1048576.0)`, `L16 = (u20 * 65535 + 524288) >> 20`.

Note: `0x00c07730` checks only `strata->source_ptr_va (+0x08) != 0`, so vanilla SimCity re-runs all 7 strata bake passes every frame even when paused.

---

## 3. CDLOD Quadtree & Patch Rendering

Each frame `0x00bfd400` calls `cTessendorfWater::Update` (`0x00c07540`), clears `terrain_patches` / `water_patches` / `skirt_patches`, and recursively evaluates the quadtree (`0x00bfd130 -> 0x00bfc850`):

### 3.1 LOD Distance Intervals (`0x00bf7cb0`, `0x00bf8830`)

For quadtree level `L`:
- `a = (L > 1) ? 2^(L-2) : 0`, `b = (L > 0) ? 2^(L-1) : 0`, `c = 2^L`, `d = 2^(L+1)`
- `bias = mLodBias (+0x25104)`, `S = mLodBaseDist (+0x25100) * mLodWorldScale (+0x25170)`
- `d_min(L) = (b - (b - a) * bias) * S`
- `d_max(L) = (c + (d - c) * bias) * S`
- A node matches level `L` iff `max(0, |center - eye| - r_xy) <= d_max(L)` and `max(0, |center - eye| + r_xy) > d_min(L)`.

### 3.2 Frustum & Dry-Water Culling (`0x00bf8af0` + `0x00bf86c0`)

- Queries `sc_terrain_height_bound_t {min_h, max_h}` from `cTerrainRender + 0x23730` (`tile_cache + 0x2f0`).
- **Water patches (`kind = 1`):** AABB Z is fixed at `[mWaterLevel, mWaterLevel]`. If **`min_h > mWaterLevel (+0x25144)`**, the entire dry subtree is immediately culled.
- **Skirt patches (`kind = 2`):** AABB Z is `[-1024.0f, max_h]` (constant `-1024.0f` at `0x00d229ec`).
- Frustum test calls `0x004ac1b0` against `cTerrainQuadtreeData + 0x2b4`.

### 3.3 Patch Dispatch (`0x00bfaf70 -> 0x00bfacf0 -> 0x00bf3820`)

`sc_terrain_patch_item_t::is_low_res (+0x74)`: **`0` selects the high-res grid mesh; non-zero selects the low-res grid mesh**. All 4 patch `fixed_vector` lists are populated before G-Buffer and remain immutable for the rest of the frame.

| Sub-Layer Hash | Source List | Meshes (`is_low_res == 0` / `!= 0`) | Notes |
|---|---|---|---|
| `0x912bfe8f`, `0x46735c96`, `0xa8709e67` | `terrain_patches (+0x00000)` | `terrain_hi` (3721v) / `terrain_lo` (961v) | Validated via `0x00c0a160 -> 0x00c08fb0` |
| `0xf0cb12d5` | `water_patches (+0x08d10)` | `water_hi` (1681v) / `water_lo` (441v) | Drawn in `water_prepass` (`P029`) & `water_hdr` (`P030`) |
| `0x0eb085c7` | `skirt_patches (+0x11a20)` | `skirt_hi` (122v) / `skirt_lo` (62v) | City perimeter skirt |
| `0x3d30ab76` | `shadow_patches (+0x1a730)` | `terrain_hi` / `terrain_lo` | CSM shadow terrain (`cfg 0x0dd9de09 >= 2`) |
| *(world table `0x00bf91b0`)* | `world_table_mesh (+0x254)` | `4v, 2 tris TRIANGLELIST` | Slot `0x293`, offset `(-mOriginOffsetX, -mOriginOffsetY)` |

### 3.4 Terrain & Water Shader SHA-256 Signatures

| Role | Element | VS SHA-256 | PS SHA-256 |
|---|---|---|---|
| `gbuffer_terrain` | `world_table` | `0252757b17a8c35ca6863eb561912a1029b9676b9595efc5d0fa4b7fde86b859` | `003fdc2350289463035bf82e188ba7d5ea0c8d8c39c16916e9cc8095bc89ff3a` |
| `gbuffer_terrain` | `skirt` | `37c436eece1893e53424bb82bf053c9f6a54767f1a1860750b4afa170fd89b69` | `df5903cf8f1e14da6c769c9422c772f542ef6584840a796ed9a5ab0b33e2c270` |
| `gbuffer_terrain` | `terrain_patch` | `e467de5f2cb9f1a652b4217fbdbd814d09b12c1dd76acdb4a0f5cd1e3af4e47a` | `de3aff546966cf68ecac54439cdf89eed8647c420d5159b87bdebf2262bd408e` |
| `hdr_terrain` | `world_table` | `be2af0136806b8370b9b68e567f15362f83d18f085608f661ec6241e91f3513e` | `c4573d4fa34e60e3065a48938906ca180fb83881a5ca3ef67c0f2edd2e1d6d80` |
| `hdr_terrain` | `skirt` | `31f89a3d207c11661a664d924f0f10479e26b7d0adaf86c0c47dee97cda0adf6` | `175332fcfb5ff4369d068bbd0f45e35762a8452d6d25cb9007bd521c51de8ad8` |
| `hdr_terrain` | `terrain_patch` | `e467de5f2cb9f1a652b4217fbdbd814d09b12c1dd76acdb4a0f5cd1e3af4e47a` | `83bf3d44ecf51ca345713a238762d2f6fae4cae37196fe17161c33c42ddf8958` |
| `csm_terrain` | `chunk_0` | `ba4bb3336a5ba17ad41b5b0f2e4c141a4cf5db748324fd94e97ecf3a3e1426ec` | `05df9ff5d8b738242cc4b0256683fb805a4fc25a8071146bfacb40d5a3dc20c9` |
| `water_prepass` | `water_patch` | `c828d99cb7691afa8eac0459cf20c6f81d2a915d8e4934c022c2dff1531e2a85` | `b0c8a2ec13b2f913563df7d45f5032d211ae538d846d2f1d913428009ef83f00` |
| `water_hdr` | `water_patch` | `c828d99cb7691afa8eac0459cf20c6f81d2a915d8e4934c022c2dff1531e2a85` | `89102d1c76cf494a1c376c514a96087fb720158f2cde042ab85643b1cbb33273` |

*(Note: `hdr_terrain` pass also contains a single `stride=16` `TRIANGLELIST (120v, 180t)` draw with `vs=5512dab7c1`, `ps=1816e3ed35` which is the sky dome — do not classify terrain purely by `stride == 16`.)*

---

## 4. `SC::cTessendorfWater` 85-Pass Ocean FFT (`P039–P123`)

- **Class:** `SC::cTessendorfWater` (RTTI `0x00e4b8d4`, vtbl `0x00da5880`, `sizeof = 0x120`) embedded at `cTerrain + 0x23bc4` (`cTerrainRender + 0x23a44`).
- **Original HLSL:** Located inside `SimCity_App.package` (`T=0x0469a3f7, G=0x40212002, I=3`, offsets `0xa63ac..0xa7e80`): `initFFTPS`, `FFTXPS`, `FFTYPS`, `WaterHeightPS`, `WaterChoppyPS`, `WaterNormalsPS`.
- **Time source (`0x00c07540`):** `mTime (+0xcc) += mTimeScale (+0xd0) * dt_sim`. Because `dt_sim` is **pausable simulation time** (not wall-clock time), `mTime` and all 85 pass outputs **completely freeze while paused** — yet the vanilla engine blindly re-executes all 85 passes every paused frame. Checking `if (mTime == prev_mTime) skip;` eliminates 85/137 passes (62.0%) on paused frames with zero visual delta.
- All 85 passes draw a 4-vertex `D3DPT_TRIANGLEFAN` (`v0 = ((px + 0.5)/256, (py + 0.5)/256)`) using `D3DTEXF_POINT + D3DTADDRESS_WRAP`.

### 4.1 All 16 FFT Textures (`256 x 256`)

| Name | Format | Size (B) | Role |
|---|---|---:|---|
| `Spectrum12` | `D3DFMT_A32B32G32R32F` (116) | 1,048,576 | Static initial half-plane spectrum: cascade 0 (`.rg`), cascade 1 (`.ba`) |
| `Spectrum34` | `D3DFMT_A32B32G32R32F` (116) | 1,048,576 | Static initial spectrum: cascade 2 (`.rg`), cascade 3 (`.ba`, **all zero**) |
| `Butterfly` | `D3DFMT_A32B32G32R32F` (116) | 1,048,576 | Static radix-2 butterfly index & twiddle LUT (only rows `0..7` non-zero) |
| `fftA0..fftA4` | `D3DFMT_A16B16G16R16F` (113) | 524,288 x 5 | Ping-pong complex pair buffers A (init + final output) |
| `fftB0..fftB4` | `D3DFMT_A16B16G16R16F` (113) | 524,288 x 5 | Ping-pong complex pair buffers B (odd stages) |
| `waterHeight` | `D3DFMT_R32F` (114) | 262,144 | Final displacement height (sampled on frame `N+1` by PS `s0` & VS `257`) |
| `waterChoppy` | `D3DFMT_A16B16G16R16F` (113) | 524,288 | Final horizontal choppy displacement (sampled on frame `N+1` by VS `258`) |
| `waterNormals` | `D3DFMT_A8R8G8B8` (21) | 262,144 | Final tangent-space water normals (sampled on frame `N+1` by PS `s1`) |

### 4.2 Four Cascades & the All-Zero Cascade 4 Quirk

| Cascade | Source Channels | `grid_size` (m) | `invGridSize = 2*pi*256/L` | `k_min` cutoff | `k_max_axis = pi*256/L` | Non-Zero Texels |
|---:|---|---:|---:|---:|---:|---:|
| 0 | `Spectrum12.rg` | `6704.0` | `0.23993072` | `0.00046861` | `0.11996535` | `32,767 / 65,536` |
| 1 | `Spectrum12.ba` | `1000.0` | `1.60849559` | `0.11996535` | `0.80424772` | `31,988 / 65,536` |
| 2 | `Spectrum34.rg` | `500.0` | `3.21699119` | `0.80424772` | `1.60849544` | `24,383 / 65,536` |
| 3 | `Spectrum34.ba` | **`545.0`** | `2.95136786` | **`1.60849544`** | **`1.47568389`** | **`0 / 65,536`** |

Because `L3 = 545 > L2 = 500`, `cTessendorfWater::GetSpectrumSample` (`0x00c04640`) sets `k_min = pi*256/500 = 1.6085 > k_max_axis = 1.4757`, zeroing out the entire 4th cascade (`Spectrum34.zw == 0`). Only **8 of the 10** complex 2D IFFTs are non-zero (`fftA2.zw`, `fftA4.zw`, and `fftA0.w` remain identically `0`).

### 4.3 Four-Stage Exact Equations

1. **`WaterInitFFT` (`P039` MRT=4 -> `fftA0..3`; `P040` MRT=1 -> `fftA4`):**
   - `uv = ((px + 0.5)/256, (py + 0.5)/256)`, `st = (px/256, py/256)`.
   - `x = (uv.x > 0.5) ? st.x - 1 : st.x` (same for `y`); conjugate `stc = (1 + 0.5/256) - st`.
   - Wave vector `k_m = (x, y) * INVERSE_GRID_SIZES[m]`, `K_m = |k_m|`, `IK_m = (K_m == 0) ? 0 : 1 / K_m`.
   - Deep-water + capillary dispersion (exact DXSO float bits: `9.81 = 0x411cf5c3`, `1/370^2 = 0x36f51a0d`):
     ```text
     omega(K) = sqrt(9.81 * K * (1.0 + K^2 / 370^2))
     ```
   - Hermitian evolution (`s = sin(omega * t)`, `c = cos(omega * t)`):
     ```text
     h = ((s0.x + s0c.x) * c - (s0.y + s0c.y) * s,
          (s0.x - s0c.x) * s + (s0.y - s0c.y) * c)
     ```
   - Dual-real packing (`i(z) = (-z.y, z.x)`):
     - `fftA0` = `(h1 + i(h2), h3 + i(h4))`
     - `fftA1` = `(i(k1.x*h1) - k1.y*h1, i(k2.x*h2) - k2.y*h2)`
     - `fftA2` = `(i(k3.x*h3) - k3.y*h3, i(k4.x*h4) - k4.y*h4)`
     - `fftA3` = `fftA1 * (IK1, IK1, IK2, IK2)`
     - `fftA4` = `fftA2 * (IK3, IK3, IK4, IK4)`

2. **`WaterFFTX` (`P041–P080`, 40 passes) & `WaterFFTY` (`P081–P120`, 40 passes):**
   - 8 radix-2 DIT stages (`s = 0..7`), sampling `Butterfly` row `s`:
     - `m = 2^(s+1)`, `half = 2^s`, `k = u mod half`
     - `s == 0`: `i0 = bitrev8(u - k)`, `i1 = bitrev8(u - k + 1)`; `s > 0`: `i0 = u & ~half`, `i1 = i0 | half`
     - `data.xy = ((i0 + 0.5)/256, (i1 + 0.5)/256)`, `data.zw = ±(cos(2*pi*k/m), sin(2*pi*k/m))` (negated on upper half).
   - Unnormalized positive-exponent inverse DFT (`= 65536 * ifft2`): `z_out = z1 + w * z2` on each of the two complex pairs in `vec4`, writing to `A16B16G16R16F` with hardware **FP16 round-toward-zero (RTZ)**. Using fp32 FMA + FP16 RTZ reproduces all 80 butterfly passes bit-for-bit (0 ULP across 20,971,520 channels).

3. **Final Synthesis (`P121–P123`):**
   - Let `uv_w = uv * gridScale` (`gridScale = 7000.0`), sampled at `uv_w / GRID_SIZES[m]` (`POINT + WRAP`):
     - `P121 WaterHeight (R32F)`: `H = 0.015 * sum_m(fftA0(uv_w / L_m)[m])`
     - `P122 WaterChoppy (A16B16G16R16F)`: `C2 = 1.0 * (fftA3.xy + fftA3.zw + fftA4.xy + fftA4.zw)` -> `normalize(-C2.x, 20.0, -C2.y)` (`.a = 0`)
     - `P123 WaterNormals (A8R8G8B8)`: `S2 = 1.25 * (fftA1.xy + fftA1.zw + fftA2.xy + fftA2.zw)` -> `N = normalize(-S2.x, -S2.y, 10.0)` -> `(N * 0.5 + 0.5, 0)`

### 4.4 FFT Shader SHA-256 Signatures

| Stage | Fragment / Callback | Passes | SHA-256 |
|---|---|---:|---|
| VS | passthrough (24 B) | 84 | `7102540d71d8695db10aabea2c76d6d1ecf8b2c13f33376dd991fe1b84884906` |
| VS | passthrough (20 B, `WaterChoppy`) | 1 | `93c8344f7052dad1b32574e3882fc4bceb33237c37039dc5cb2454d427a95767` |
| PS | `WaterInitFFT` / `initFFTPS` | 2 | `0777c1db57847ce536d685ffc139bf603782e830bf882b92c19f585c73122669` |
| PS | `WaterFFTX` / `FFTXPS` | 40 | `74c1f8b261404026990334c691fb160a7dccdf5ac6a0a4d0d2a3a4be7dd99f5e` |
| PS | `WaterFFTY` / `FFTYPS` | 40 | `b5629a358c46244b592ad52f8712a14f6b39432981df56428c1f85443f9335d1` |
| PS | `WaterHeight` / `WaterHeightPS` | 1 | `981fef6511d2c8b6c4e36e7291f5b5ebb5bddf3f7d6edad6413e0627cb80f006` |
| PS | `WaterChoppy` / `WaterChoppyPS` | 1 | `ba54b5608fa11233bd84a609632607026c40f17b7d1378c15351da9fe77ef6dd` |
| PS | `WaterNormals` / `WaterNormalsPS` | 1 | `422f7989cb6a484166f0caef682be4452b175135579e578e33f89dfdeb1d3fa1` |
