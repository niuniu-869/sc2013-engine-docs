# SimCity (2013) Road Networks, Scene Buckets & Frustum Culling

Target binary: SimCity (2013) Windows x86 EA App retail `10.3.6.0` (`ImageBase = 0x00400000`, `SizeOfImage = 0x00C6E000`, `TimeDateStamp = 0x69EBFE4D`).

Companion headers:
- [`include/sc2013/roads.h`](../include/sc2013/roads.h)
- [`include/sc2013/scene_buckets.h`](../include/sc2013/scene_buckets.h)

---

## 1. Procedural Road Networks (`SC::cGraphicsPathNetwork`)

`SC::cGraphicsPathNetwork` (`sizeof = 0x2e0`, ctor `0x00809fa0`, primary vtable `0x00d2a90c`, `+0x04 IRenderable` vtable `0x00d2a8f8`) has **only two** constructor call sites in the entire binary:

1. **Active city road network** (`0x0068e475`): `[[0x00fe13f0] + 0x1b4]` (`SC::cGraphicsGame*` -> active roads/bridges/tunnels/rail/maglev; participates in G-Buffer, CSM C0/C1/C2, HDR, selection, and data views).
2. **Neighboring-city impostor road networks** (`0x00847165`): `[[0x00fe13cc] + 0x28..+0x2c][i] + 0x16f4` (embedded inside `SC::cGraphicsGameImpostor`, `sizeof = 0x230c`; rendered only in G-Buffer and HDR sub-layer `0x5825640c` via `"regionCityPaths"` `0x006bb400 -> 0x006baff0 -> 0x00843d80`, never in CSM).

Companion procedural roots:
- `[0x00fe13f0] + 0x7f0`: Post-tonemap city border dashed strip (`0x00817350` / `0x008174e0`, layer `0x0bb29132`, `24 B` stride, `4,095` VB cap / `9,830` IB cap).
- `[0x00e7b2d0]`: Lazily initialized (`0x00523640`) global shared 2,046-quad `INDEX16` buffer (`12,276` indices = `24,552 B`).

### 1.1 Layout & the `eastl::hash_map` `mpNext`-at-Node-End Gotcha

```text
SC::cGraphicsPathNetwork (sizeof = 0x2e0, vtbl = 0x00d2a90c)
  +0x000  vtbl (0x00d2a90c)
  +0x004  IRenderable subobject (vtbl = 0x00d2a8f8; Render = 0x007fc220)
  +0x008  eastl::hash_map<uint64_t, SC::cGraphicsPath>     (value at +0x08 size 0x3f4, mpNext at +0x3fc!)
  +0x028  eastl::hash_map<uint64_t, SC::cPathIntersection> (value at +0x08 size 0x2adc, mpNext at +0x2ae4!)
  +0x048  sc_road_xform_t (world transform -> [0x00e68240], 0x004df630 transforms local AABBs)
  +0x080  cSimBox* (vf[0x208](0) @ 0x005e49f0 provides live ToD in [0, 1) when [0x00fd9208]->vf[0xc4]() < 0)
  +0x08c  light_mgr* (non-null + cfg[0x0de08224] >= 1 enables sub-range lighting split)
  +0x094  uint32 layer_mask_a (restored to alt_1e8 ? (alt_20a ? 0x40 : 0x3c) : 0x7c; impostors set 0x18)
  +0x098  uint32 layer_mask_b (restored to 0x03; impostors set 0x01)
  +0x09c  uint8  topology_dirty (-> 0x0080b090 -> sets buckets_dirty = 1)
  +0x09d  uint8  buckets_dirty  (-> 0x007fd1c0 RebuildDirtyBuckets)
  +0x0a0  uint8  highlight_enabled (gates layer 0x0ec3349e)
  +0x1e8  uint8  alt_mask_mode (1 in city play)
  +0x20a  uint8  underground_alt_view (0 -> mask_a = 0x3c; 1 -> mask_a = 0x40 underground/data view)
  +0x238  eastl::multimap<sc_road_bucket_key_t, uint32_t> RB-tree (leftmost +0x23c, size +0x248, node 0x64 B)
  +0x250  eastl::vector<sc_road_bucket_entry_t> buckets (stride 0x258 B)
```

> **Critical Hash-Node Gotcha:** In both `eastl::hash_map` containers at `+0x008` and `+0x028`, EASTL places `mpNext` at the **very end** of each node — **`+0x3fc`** for `cGraphicsPath` and **`+0x2ae4`** for `cPathIntersection` — while `+0x00` holds the 64-bit key. Reading `+0x00` as `mpNext` immediately dereferences the key and crashes traversal.

### 1.2 Road Bucket Lifecycle & Growth Formulas

Across 334 captured frames (`190,432` road draws), **0** road draws are dynamically rewritten per frame — lane markings and crosswalks are static UVs on 56-byte procedural road meshes (`sc_road_vertex_t`). Buckets rebuild strictly on road build/upgrade/demolish:

1. `Update` (`0x0080bcd0`): if `topology_dirty (+0x9c)`, runs `0x0080b090` and sets `buckets_dirty (+0x9d) = 1`; if `buckets_dirty`, runs `RebuildDirtyBuckets` (`0x007fd1c0`) and notifies terrain baking (`cTerrain + 0x27a51 = 1`, calls `0x00beea90`).
2. `cGraphicsPathPart::Rebuild` (`0x0080ac70`) invokes `cGraphicsPath::GenerateGeometry` (`0x008076d0`) or `cPathIntersection::GenerateGeometry` (`0x00809bb0`), updates street props (`0x00803050`), and assigns pieces via `RegisterPartPieces` (`0x0080a580`, appending `0x34`-byte `sc_road_bucket_piece_t` records — including zero-vertex sentinel placeholders that copy 0 bytes).
3. `RebuildDirtyBuckets` (`0x007fd1c0`) iterates `net+0x08` (`cGraphicsPath`) then `net+0x28` (`cPathIntersection`) in hash-bucket order, writing `[0 .. new_verts * 56)` and rebased `INDEX16` `[0 .. new_indices * 2)` into each dirty `SC::cGraphicsBucket` (`bucket + 0x210`, `is_dirty` at `bucket + 0x228`), then rebuilds the 8 embedded sub-range RB-trees (`0x007fcaf0`).
   - **In-place reuse preserves slack tail:** When `new_n <= old_cap`, existing buffers are reused in place and bytes in `[active_bytes, cap_bytes)` are untouched.
4. **Exact `SC::cGraphicsBucket` (`0x30 B`, vtbl `0x00d25bbc`) growth formulas** (shared by `cGraphicsPathNetwork`, `cGraphicsZone`, `cGraphicsDataView`, and `cGraphicsLotBucket`):
   - **`LockVB` (`0x00856330`):** If `n == 0`, releases VB. If `n > cap`, grows using **16-bit bit-smear on `n` itself (not `n - 1`!)**:
     ```c
     uint32_t v = n;
     v |= v >> 1; v |= v >> 2; v |= v >> 4; v |= v >> 8; /* 2^k - 1, max 65535; e.g. n=16 -> cap=31 */
     ```
   - **`LockIB` (`0x00856290`):** If `n == 0`, releases IB. If `n > cap`, grows via unsigned reciprocal multiply:
     ```c
     uint32_t ib_cap = (uint32_t)((((uint64_t)(n << 4) * 0xcccccccdULL) >> 32) >> 3); /* floor(n * 1.6) */
     ```

### 1.3 Road Submission Order, Filtering & Sub-Range Splits (`0x007faa90`)

`RenderImpl` traverses the `net+0x238` RB-tree in-order (`0x008f0c90`). Comparator `0x007f8d60` orders the `0x50`-byte key lexicographically by:
1. `viewer_0_or_2_only` (`+0x20`, bool: `false < true`)
2. `mat_id` (`+0x10`, `uint32_t`)
3. `bucket_kind` (`+0x14`, `int32_t`: `0` = normal road, `1/2` = `kLayerPathOverlays`)
4. `layer_flags` (`+0x18`, `uint32_t`: `0x20` = shadow caster, `0x40` = underground/alt view)
5. `spatial_cell_key` (`+0x1c`, `int32_t`: `(cell_y << 10) + cell_x` when `part+0x398 & 2`)
6. `tex_keys[0..4]` (`+0x24..+0x5f`, 5 x 12B TGI keys)

Five filters gate each bucket:
1. **Layer/kind filter:** `0x0bdb7eda` / `0xac04e0f1` exclude `kind in {1,2}`; `0x0bdb7edb` keeps only `{1,2}`; `0x0e251395` accepts all; `0x0ec3349e` requires `(flags & 0x10) && !(flags & 2) && net[+0xa0]`.
2. **Frustum cull (`0x007fad61`):** Runs `0x004ac1b0` **only when `cViewer::GetCullFlag()` (`*(*(viewer+0x2a4)+0x6c)`) `== 1`** (G-Buffer / HDR). In CSM cascades, `cull_flag == 2`, so **frustum culling is skipped** and all 3 cascades submit the exact same shadow-casting road set.
3. **Dual mask (`0x007fada6`):** `(net+0x94 & layer_flags) != 0 && (net+0x98 & layer_flags) != 0`.
4. **CSM shadow-caster bit (`0x007fadc0`):** `SCMain` layer `0xbf9e0f67` cmd `[1]` executes `op 8 (arg = 0x0a)`, setting stack-local `cViewer+0x280 = 10`; `RenderImpl` then requires `(layer_flags & 0x20) != 0`.
5. **Viewer-type gates:** `viewer_type == 7` skips `bucket+0x1d4 == 0x230976b2`; `node.viewer_0_or_2_only != 0` draws only when `viewer_type in {0, 2}` (present in HDR, skipped in G-Buffer and CSM).

**Night/Alt Sub-Range Splits:** When `cfg[0x0de08224] >= 1 && net+0x8c != 0`:
- `mat_id == 0x4d206e9e` at night (`tod <= 0.215273f || tod >= 0.875f`) with non-empty `+0x0e0` tree splits into `+0x0e0` (primary) + `+0x118` (override material `0xb673a7cc`).
- `mat_id in {0x63be6b6e, 0x12bddbbe}` with non-empty `+0x150` tree splits into `+0x150` + `+0x188` (`0xb673a7cc`).
- **`NumVertices` difference:** `DrawFull` (`0x00856420`) passes `gb.num_vertices (+0x20)`; `DrawSubRanges` (`0x008564b0 -> 0x00437aa0`) passes **`vb_wrapper.vertex_count (+0x0c) = vb_cap = 2^k - 1`**.

---

## 2. Main Scene Buckets (Buildings, Lots/Zones, Props, Models)

In a full-city G-Buffer pass (`0x89a42b88`), 100% of draws come from these scene containers (buildings + lots + props account for ~84% of G-Buffer draws):

### 2.1 Path A — Buildings (`SC::cGraphicsUnitMeshBatcher`) & Local-Space `s0` Erratum

```text
[0x00fe13f0] SC::cGraphicsGame (+0x1c IRenderable)
  -> +0x14c SC::cGraphicsUnitMeshBatcher (vtbl 0x00d2ad0c, 0x30 B)
       +0x20 intrusive_list<cBatchedModel> (node at +0x08, vtbl 0x00d2acbc)
       +0x10 eastl::vector<cGraphicsMeshBatch*> (vtbl 0x00d2acec, 0x2c B; flags+0x28 & 6 -> [0x00e67de8]=1)
         -> +0x18 eastl::vector<cGraphicsSimpleMesh*> (vtbl 0x00d2ace4, 0x154 B)
              +0x48 sc_simple_mesh_chunk_t* chunks (stride 0x30: float cx, cy, cz, active_radius)
              +0x54 sc_eastl_hash_hdr_t draw_sets[8] (G-Buffer/HDR draw [1] then [0])
                -> sc_simple_mesh_draw_node_t (0x24 B: cell_idx, nv, si, ic, cull_r, vb0, vb1, ib, next)
```

> **Verified Erratum (`0x0081cff6..0x0081d010`):** `SC::cGraphicsUnitMeshBatcher` does **not** pre-transform building vertices into world space on the CPU. Disassembly confirms:
> ```asm
> 0x0081cff6: mov eax, dword ptr [ebp + 0x24]  ; unmodified local-space RW4 0x00020005 VB wrapper
> 0x0081cffb: mov dword ptr [edi - 4], eax     ; stored directly into node.vb0 (stream 0)
> 0x0081cffe: mov eax, dword ptr [eax + 0xc]   ; exact vertex_count
> 0x0081d004: push 0x400008
> 0x0081d009: push eax
> 0x0081d00a: push ecx                         ; 4-byte unit ID vertex declaration
> 0x0081d00b: call 0x47c280                    ; CreateVBWrapper -> synthesizes ONLY stream 1 (4B/vertex)!
> 0x0081d010: mov dword ptr [edi], eax         ; stored into node.vb1
> ```
> The global world matrix `[0x00e68240]` is set to identity (`[0x00e66ff0] = 4`), and the vertex shader uses the 4-byte `stream 1` unit ID to fetch each building's transform from a `1024x{64,8}` `A32B32G32R32F` instance-transform vertex texture atlas.

- **Add / Remove / Upgrade:** Add `0x0081ea10 -> 0x0081e140`; Remove `0x0081b9f0 -> 0x0081b800`; Building upgrade (`0x00681680..0x0068170a`) performs remove-old -> rebuild-graphics -> add-new.
- **Culling (`0x00819e20`):** Skips chunk if `chunks[cell_idx].active_radius == 0.0f`; otherwise tests sphere `(center, node.cull_radius)` via `0x004ac290` against `[0x00e75a08]` (`cViewer + 0x180`).

### 2.2 Path B — Lots & Zones (`SC::cGraphicsZone`)

- Singleton `[0x00fe1404]` (`vtbl 0x00d25c8c`, `+0x14 IRenderable` `0x00d25c70`, `Render 0x006d4ab0`).
- Contains `buckets` at `+0x3c` (`stride 0x1b4`, inherits `SC::cGraphicsBucket` `0x00d25bbc`, static `60 B` world-space vertex format `sc_road_zone_vertex_t`).
- Filtered solely by `bucket_kind (+0x34)` and three visibility bytes (`vis_kind2 +0x4c`, `vis_kind1_3 +0x4d`, `vis_kind0 +0x4e`) — **zero frustum culling**.
- Note: `SC::cGraphicsLotBucket` (`0x00d2e108`) is used for `unit_impostor_atlas_bake` (`P002`), not city G-Buffer/HDR lots.

### 2.3 Path C — Props & Instanced Models (`cEffectsRenderer`)

- Singleton `[0x00e4ff90]` (`sizeof = 0x344`, `vtbl 0x00d047d8`, `+0x18 IRenderable` `0x00d047a0`, dispatcher `0x004c2aa0`).
- **Single models (`+0x18c`, stride `0x84`, `0x004c0900`):** Rotated AABB cull (`0x004bbae0`), per-draw world matrix `[0x00e68240]` (`mode = 2`), draws all submeshes (`0x004b9760`).
- **Model sets (`+0x164` `uint16_t` `mset_active_idx` -> `+0x154` `sc_prop_mset_desc_t` stride `0x70`, `0x004c21d0`):**
  - Lazy compaction: `0x004c1d00` sets `desc.active (+0x18) = 0`; `0x004c21d0` compacts `+0x164` and clears `in_active_list (+0x19)` during traversal.
  - Group AABB cull (`0x004c229b`, expanded by `max_scale * bound_radius`, skipped if `flags & 0x10`), then `inst_container->vf[0]` (standard flat `0x38`-byte `sc_prop_xform_t` vector at `vtbl 0x00da6028` -> `0x00c13330`, plus secondary Swarm instancer `vtbl 0x00d6792c` -> `0x00a791e0` observed in Shadow Cascade 2).
  - **Hardware instancing vs single fallback (`0x004bc960`):**
    - If `staged_count >= hwinst_threshold (+0x13c, live = 3)` and `hwinst_enabled && desc.hwinst_vdecl`: packs 52-byte records (`sc_prop_hwinst_vtx_t`: transposed `float4x3` + `D3DCOLOR` BGRA8) into the shared **2,500-slot (`130,000 B`)** dynamic ring VB at `[0x00e771b4] + 0x30d74` (`0x004bad60`). **Cursor quirk:** ring cursor `[+0x30d78]` advances by sphere-culled `staged_count` *before* alpha filtering (`color.a > 0.05f`, or `-1.0f` if `flags & 0x80`). Draws **submesh 0 only**.
    - Otherwise falls back to `0x004bb0e0` (per-instance symmetric AABB cull + per-draw matrix + all submeshes).

### 2.4 Path D — `cModelManager` / `cModelWorld`

Singleton `[0x00e4ff6c]` (`vtbl 0x00d052a0`) holds a hash table of `cModelWorld*` (`+0x190` intrusive list of `0x140`-byte `sc_model_t`). Handles unique/skinned meshes, LOD hysteresis (`+0x12c`), and visibility frame stamping (`last_vis_frame +0x134 = *(uint32_t*)0x00e73ef4`, read by `cModelWorld::Update` `0x004ec630` for fade-in `clamp((age - 4) / 30, 0, 1)`).

---

## 3. Frustum Culling, Material Pass Selection & Cross-Pass Visibility

- **Frustum extraction (`0x004ac710`):** Extracts 6 outward-facing unit planes (`sc_frustum_t`, `0xf0 B`) from row-major `ViewProj` (`cViewer + 0xc0`), using D3D9 near plane **`P[4] = -T2`** (`z >= 0`, **not** OpenGL `-(T2 + T3)`). Tested in static order `[0x00de7be8] = {0, 1, 2, 4, 5, 3}` (left, right, top, near, far, bottom).
  - Sphere test (`0x004ac290`): `((c*cz + b*cy) + a*cx) + d >= radius` -> `0x40` (outside), else `0x180` (inside/intersect).
  - Fast AABB test (`0x004ac1b0`): evaluates plane at n-vertex; `>= +0.0f` -> `0x40` (outside).
- **Material pass selection (`0x00437890` / `0x004ab940`):** Reads pass selector index from shader slot `0x201` (`*(uint32_t*)(slot + 4)`), indexes `sc_material_hdr_t::slots[16]` (`{first_idx, count}`), and checks override slot `0x2d` and fallback slot `0x258`.
- **No cross-pass visibility caching:** G-Buffer, CSM cascades 0/1/2, and Forward HDR each re-run culling independently against their active `cViewer`. The 2,500-slot hardware-instancing ring cursor `[0x00e771b4] + 0x30d78` advances continuously across `G-Buffer -> CSM Cascades -> Forward HDR` within the same frame.
