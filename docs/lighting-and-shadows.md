# SimCity (2013) Lighting, Cascaded Shadows & Preetham Sky

Target binary: SimCity (2013) Windows x86 EA App retail `10.3.6.0` (`ImageBase = 0x00400000`, `SizeOfImage = 0x00C6E000`, `TimeDateStamp = 0x69EBFE4D`).

Companion header: [`include/sc2013/lighting_shadow.h`](../include/sc2013/lighting_shadow.h)

---

## 1. Core Singletons & Object Chain

- `SC::cGraphicsGame*` = `[0x00fe13f0]`
- `SC::cLightRenderer*` = `[gfx + 0x28]` (`vtbl 0x00d23758`, `sizeof = 0x270`, ctor `0x00664b40`)
  - `+0x04`: intrusive linked list of all `SC::cLight*`
  - `+0x08..+0x107`: `non_shadow_buckets[16]` (`eastl::vector<cLight*>`)
  - `+0x108..+0x207`: `shadow_buckets[16]`
  - `+0x208..+0x213`: up to 3 global directional lights (populates `0x00fe2870` `parallel[4]`, slot `0x02ab`)
  - `+0x21c`: `SC::cGlobalShadowRenderer*` (`vtbl 0x00d290dc`, `sizeof = 0x1d4`, base `SC::cShadowRenderer` `0x00d2906c`)
  - `+0x224`: `cLightSpatialIndex*` (flat SoA culler, `0x60 B`)
  - `+0x234`: `fade_range` (`100.0f`)
  - `+0x238`: `cInstancedLightBatcher*` (dynamic 128B-stride hardware-instancing ring VB)
- `SC::cSunSkyLightingWorld*` = `[gfx + 0x2c]` (`vtbl 0x00da45dc`), embedding two `cPreethamSky` (`0x728 B`) sub-objects at `+0x614` (`day_sky`) and `+0xd3c` (`night_sky`), outputting `shader_info` (`+0x1464`, `176 B` -> slot `0x028b sunSky`) and `rad_scales` (`+0x1514`, `64 B` -> slot `0x02d7 sunSkyRadianceScales`).

---

## 2. Cascaded Shadow Maps (CSM)

### 2.1 `SC::cGlobalShadowRenderer` Layout (`0x1d4 B`)

- `+0x44, +0x48`: `sm_width`, `sm_height` (`4096.0f, 4096.0f`)
- `+0x4c`: orthogonal light `cViewer*` (`sizeof = 0x2b4`)
- `+0x54`: `extra_back_offset` (optional override `[0x00e72050]+0x48`, default `0.0f`)
- `+0x5c`: `z_bias_offset` (optional override `[0x00e72050]+0x30`, default `[0x00fe2854] = 0.0f`)
- `+0x124 / +0x134`: `cur_split` / `prev_split` `(0, 0, z_split, z_split)` -> slot `0x02c3 shadowFrustumInfo`
- `+0x144`: `prev_anchor` (far ray-sphere intersection point of previous cascade corner ray)
- `+0x19c`: `sun_dir` (**light travel direction: sun -> ground**, negated from `cPreethamSky::sun_dir` by `0x00682740 -> 0x0079ea50`; skips all global shadows when `sun_dir.z >= 0.0f`)
- Global `0x00fe27f0`: transposed `worldToLight` (`float[16]`, slot `0x02ac`).

### 2.2 Cascade Splitting, Stabilization & Projection (`0x00664100` + `0x0079eb40`)

1. **Cascade radii (`0x006643c9`):** Static 4-entry table `{128.0f, 256.0f, 512.0f, 2048.0f}`. Config hash `0x0dd9de09` specifies `N <= 4`, taking the last `N` entries; retail default `N = 3` yields **`{256.0f, 512.0f, 2048.0f}`**.
2. **Orthonormal light basis** (`world_up = (0, 0, 1)` at `0x00e05edc`; all normalizations use `inv = 1 / sqrt(dot(v, v) + 1e-8f)` where `1e-8f = 0x322bcc77` @ `0x00cf8cd0`):
   - `ld = norm_eps(sun_dir)`
   - `right = norm_eps((ld.y, -ld.x, 0))`
   - `up = norm_eps(cross(right, ld))`
3. **TAA jitter distinction (critical for `< 1e-5` accuracy):**
   - `cam_pos` and `cam_fwd` come from **unjittered** `cViewer+0x30` / `cViewer+0x10` (`0x00438540`).
   - Top-left corner ray `corner_dir` comes from `cViewer::GetScreenRay(0, 0)` (`0x004392b0`), which unprojects NDC `(-1, +1, +1, +1)` using **TAA-jittered** `cViewer+0x100` (`inv_view_proj`).
4. **Sphere-ray continuous splits (`RaySphereIntersect` `0x0079e770`, initial `prev_anchor = cam_pos`):**
   - Intersect center ray `(cam_pos, cam_fwd)` with sphere `(prev_anchor, R)` -> far root `t_fc`, sphere center `C = cam_pos + t_fc * cam_fwd`.
   - Intersect corner ray `(cam_pos, corner_dir)` with sphere `(C, R)` -> far root `t_fcor`, update `prev_anchor = cam_pos + t_fcor * corner_dir`.
   - `far_split = dot(corner_dir, cam_fwd) * t_fcor`; final cascade clamps to `min(t_fc + R, cam_far - 1.0f)`.
5. **Texel snapping:**
   - `ortho_near = 1.0f`, `ortho_far = 4 * R`, `back_dist = 3 * R + extra_back_offset`, `eye = C - ld * back_dist`.
   - `texel_w = 2*R / sm_w`, `texel_h = 2*R / sm_h`.
   - Uses x87 dot order `dot_x87(a, b) = (a.x*b.x + a.z*b.z) + a.y*b.y` (`0x0079f043`):
     - `off_x = fmod(dot_x87(right, eye), texel_w) + 0.5 * texel_w`
     - `off_y = fmod(dot_x87(up, eye), texel_h) + 0.5 * texel_h`
     - `eye_snapped = eye - right * off_x - up * off_y`
6. **View, Ortho & D3D9 Bias Matrix** (row-vector convention; `cViewer::RebuildMatrices` `0x0043a530` swaps projection rows 1 and 2):
   - `V`: columns `(right, ld, up)` and row 3 `(-dot_sse(right, eye_snapped), -dot_sse(ld, eye_snapped), -dot_sse(up, eye_snapped), 1)` (uses SSE dot order `((a.x*b.x) + (a.y*b.y)) + (a.z*b.z)`).
   - `P`: `P[0,0] = 1/R`, `P[2,1] = 1/R`, `P[1,2] = 1/(ortho_far - 1)`, `P[3,2] = -1/(ortho_far - 1)`, `P[3,3] = 1`.
   - `B` (`0x0079f2e5..0x0079f3c5`): `diag(0.5, -0.5, 1.0, 1.0)` with row 3 `(0.5 + 0.5/sm_w, 0.5 + 0.5/sm_h, z_bias_offset, 1.0)`.
   - `worldToLight = transpose(V * P * B)` -> `0x00fe27f0` (`0x02ac`).

---

## 3. Shadow Depth Bias, Scissor & DXVK / Vulkan Conversion

All non-zero depth-bias draws in SimCity (2013) occur exclusively inside the shadow block and share one static constant pair written by `SC::cShadowRenderer::BeginRender` (`0x0079e3c0`):

- **`D3DRS_DEPTHBIAS (195)`:** `*(float*)0x00e05e70 = 0.001f` (`0x3a83126f`)
- **`D3DRS_SLOPESCALEDEPTHBIAS (175)`:** `*(float*)0x00e05e74 = 2.0f` (`0x40000000`)
- Depth format: `D3DFMT_D24S8 (75)` -> `VK_FORMAT_D24_UNORM_S8_UINT`.

### 3.1 Scissor Inheritance Hazard

- The `4096x4096` CSM depth passes set `D3DRS_SCISSORTESTENABLE = 1`, `RECT = (1, 1, 4095, 4095)` to leave a 1 px border against PCF edge bleed.
- `sim_impostor_shadow_atlas_bake` (`P016`, `2048x1024`) **inherits** that scissor rect. Vulkan/D3D9 backends must clamp it to framebuffer bounds: D3D9 half-open `RECT (1, 1, 2048, 1024)`, corresponding to Vulkan `VkRect2D{ offset = {1, 1}, extent = {2047, 1023} }`.

### 3.2 DXVK 3.2 `VK_EXT_depth_bias_control` & NVIDIA `2^23` Fallback Rule

DXVK 3.2 selects depth-bias representation in priority order `FLOAT_EXT (2)` -> `FORCE_UNORM_EXT (1)` -> `FORMAT_EXT (0)` and binds via `vkCmdSetDepthBias2EXT` (`depthBiasConstantFactor = scale * RS[195]`, `depthBiasSlopeFactor = RS[175]`, `depthBiasClamp = 0.0f`):

| Vulkan Path (`D24S8`, `RS[195] = 0.001f`) | `scale` | `depthBiasConstantFactor` | Float Hex | `slopeFactor` |
|---|---:|---:|---|---:|
| `VK_DEPTH_BIAS_REPRESENTATION_FLOAT_EXT (2)` | `1.0` | `0.001` | `0x3a83126f` | `2.0` |
| `LEAST_REPRESENTABLE_VALUE_FORCE_UNORM_EXT (1)` (or `!nvidia_inexact`) | `2^24` (`16777216.0`) | `16777.216796875` | `0x4683126f` | `2.0` |
| `LEAST_REPRESENTABLE_VALUE_FORMAT_EXT (0)` on **NVIDIA (`0x10de`) without `depthBiasExact`** | **`2^23` (`8388608.0`)** | `8388.6083984375` | `0x4603126f` | `2.0` |

> **NVIDIA Fallback Rule:** On NVIDIA GPUs without `depthBiasExact` (or when falling back to core `vkCmdSetDepthBias`), hardware uses `r = 2 / 2^n`, so `scale` **must be halved to `2^23`** for `D24S8` (and `32768.0` for `D16`) to avoid 2x over-biasing and peter-panning.

---

## 4. Screen-Space Shadow, Cloud & AO Compositing (`lightScalar`)

`lightScalar` (`RT[19]`, `A8R8G8B8`) is cleared to `0xffffffff` (`1.0` in all channels) at `P014`:

| Sub-Stage | PS SHA-256 Prefix | Write Mask | Blend | Operation |
|---|---|---|---|---|
| CSM C0/C1/C2 projection | `c91b4c7a46b2c53d` | `0x1` (`R`) | `ZERO + SRCALPHA * DST` | **Sole hardware depth-compare PS in engine** (`s13` `4096x4096 D24S8`, `LESS_OR_EQUAL`, no anisotropy); 4-tap `(±0.5, ±0.5)/4096` `texldp` 2x2 hardware PCF -> multiplies `shadow^2` into `R` |
| 3-layer cloud shadows | `06f9e6a6ad65cb42` | `0x1` (`R`) | Multiplicative | `RenderCloudShadows` (`0x006645a0`), 3 scrolling DXT1 cloud layers -> `R` |
| Building 3D volume AO | `70bb2795` | `0x2` (`G`) | Multiplicative | Instanced unit-cube proxy volumes sampling CPU-baked 3D `voltex` (`s0`, no depth compare) -> `G` |
| Terrain heightmap AO | `36216bb7` | `0x2` (`G`) | Multiplicative | Fullscreen quad reading terrain height/normal + `cameraToWorld` -> `G` |

---

## 5. Local Lights & Hardware Instancing

- Legacy `0x02aa deferredLight` is unused in normal retail cities (0 writes). Active city local lights (`P013`) use **hardware instancing** with a **128-byte** (`LsLocalLightInstance`, `8 x float4`) stream-1 ring VB (`SetStreamSourceFreq(0, INDEXEDDATA | count)`, `SetStreamSourceFreq(1, INSTANCEDATA | 1)`).
- **SoA Culler (`cLightSpatialIndex` @ `[lr+0x224]`, `0x006657c0` + `0x0079e070`):**
  - Flat arrays: `spheres (+0x04)` `float4(x,y,z,r)`, `light_ptrs (+0x14)`, `meta (+0x54)` packed as `u16 flags | (u8 type << 16) | (u8 tier << 24)`.
  - `type`: `1 = point`, `2 = spot`, `3 = capsule`. `flags & 0x0004` = shadow-casting; `flags & 0x0020` = volumetric (enables MRT1 `lightingFog`).
  - Linear scan `0..count-1` (**no distance sorting**): Gribb-Hartmann frustum cull (unless config `0x58`), `d2 = |center - cam_pos|^2 - r^2 < tier_max_dist_sq[tier]`, `lod in {0, 1}` from `lod_dist_sq[2]`.
  - Bucket index: **`bucket = light_type * 4 + lod * 2 + is_vol`** (`4..15`), submitted by `0x0079d7c0` in order `is_vol` -> `light_type` -> `lod`.
- **`PackLight` (`0x0079d2d0`, 128 B record):**
  - **Squared-vs-linear fade quirk:** `cInstancedLightBatcher+0x22c` (`tier_max_dist[4]`) stores **squared** thresholds `[160000.0f, 1000000.0f, 4000000.0f, FLT_MAX]` (`400^2, 1000^2, 2000^2`), yet `0x0079d336` subtracts `tier_max_dist[tier]` from **linear** `sqrt(d^2)`. For any normal camera distance (`< 160 km`), fade factor `t` clamps to `0.0f`.
  - Unused type-specific fields in `cLight` may hold `NaN` bit patterns copied verbatim into the 128 B instance record.
  - Type specialization (`alt = (cLight[+0x52] & 0x40) ? 1.0f : 0.0f`, `extra = *(float*)(cLight+0xc4)`):
    - Point (`1`): `endPosition.xy = (extra, alt)`.
    - Spot (`2`): `a = params.w`, `b = position.w`, `c = end_position.w`; `position.w = a / sqrt(b^2 + a^2)`, `endPosition.w = a / sqrt(c^2 + a^2)`, plus Point's `endPosition.xy`.
    - Capsule (`3`): `params.zw = (extra, alt)`.

---

## 6. Time-of-Day & `cPreethamSky` (`SC::cSunSkyLightingWorld`)

`SC::cSunSkyLightingWorld` implements the **Preetham-Shirley-Smits (1999)** analytic Perez sky model with two embedded `0x728`-byte `LsPreethamSkyGuest` instances: `day_sky (+0x614)` (active/target hourly preset) and `night_sky (+0xd3c)` (previous hourly preset during transitions).

1. **Solar Direction & Hourly Presets (`0x00682740 -> 0x00bea9c0 -> 0x00be66f0`):**
   - `use_simple_orbit (+0xe5) == 1`: Preetham Appendix A.2 analytic solar orbit with moonlight mirror (`sun_z < -0.3f` flips `sun_z = -sun_z`, sets `is_night = 1`).
   - `use_simple_orbit == 0` (**retail city default**): game clock advances at `1 sim_tick = 1 game minute` (`1,440 ticks/day`; integer hour `0..23` at `gm + 0x4c`). Hourly lighting presets supply `sun_dir` (`[world+0x10]+0x18`), blended from `world+0x444` across `transition_t (+0x604)`. When `sun_z < 0` (`22:00..23:59`), CSM is skipped (`0` cascades); past `00:00` moonrise (`sun_z > 0`), CSM automatically re-engages (`is_night = 1`, 3 moonlight shadow cascades).
2. **Zenith & Perez Coefficients (`0x00be62b0`, `0x00be9b20`):**
   - `chi = (4/9 - T/120) * (pi - 2*theta_s)`, `Y_z = ((4.0453*T - 4.971)*tan(chi) - 0.2155*T + 2.4192) * 1000.0`; night uses `th = 0.1 * theta_s`, scales `D *= night_d_scale (+0xd0)`, sets `E = 0`, `A_Y = -1`, and applies `norm_mode = 4` constant `1/30720` (`0x38088889`, times `0.3f` at night).
   - **Air pollution turbidity (`0x00bea240`):** `delta_T = pollution * 10.0f` (`0x00d29da0`), updated when `|old - delta_T| >= 0.01f`: sets `turbidity = base_turbidity (+0xd4) + delta_T` and `weather_a_scale (+0x724) = lerp(+0x71c, +0x720, pollution)`. Does not flush `world+0x1464` until the next `cSunSkyLightingWorld::Update` (`0x00bebc90`).
3. **Solar Irradiance LUT (`0x00be8af0`):**
   - Static `16 x 16 x 3` float LUT at `0x00e47478` (`3,072 B`), bilinearly sampled at `u = clamp((is_night ? 1 : sun_z)*15, 0, 14.999999)`, `v = clamp((T-2)*1.5, 0, 14.999999)`; returns `(0,0,0)` below horizon (`sun_z < 0`).
   - Optional RGB->HSV hue/saturation shift (`+0xcc > 0`), multiplied by `(1 - overcast) * norm_scale * sun_intensity * 683.0 * 2*pi * 4.2974949e-5` in `FillShaderInfo` (`0x00bea310`).
4. **Dual-Sky Transition (`0x00beaab0`, when `transition_t > 0`):**
   - Trapezoid ease weight `w = EaseTrapezoid(t, world+0x1570, world+0x1574)` (`0x00791d80`).
   - Blends `shader_info` rows `0..5` and `7..9`; copies row `6` (`mSunDir`) from `night_info[6]`; **leaves row `10` (`mDynamicWeather` @ `+0x1504`) untouched** during the transition.
5. **Camera Height/Pitch Coupling (`ApplyToViewer` `0x00be7940`):**
   - `dist = max(0, cam_pos.z) / max(0.1, -cam_fwd.z)`, `ratio = max(1, dist / d_min)`, `t_c = (dist - d_min) / (d_max - d_min)`.
   - Evaluates piecewise linear LUTs `curve_b (+0x1580)` and `curve_c (+0x1588)` (`0x00be4540`) to dynamically overwrite **`mPerezB.w`** and **`mPerezC.w`** inside slot **`0x028b sunSky`** before uploading `0x028b` (`176 B`) and `0x02d7` (`64 B`). Thus `0x028b` is partially camera-derived, not purely Time-of-Day.
6. **`0x02d4 mGammaAndFogInfo` (`48 B`):** Loaded from config hashes `0x0e65b757`, `0x0e9cccdb`, `0x0e9ccdce`, `0x0e9cf389`, `0x0eba1e9e`, `0x0e9cf3cf` (`0x0067f980 -> 0x0067e850`).
