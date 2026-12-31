#ifndef SC2013_RW_GUEST_LAYOUTS_ASSETS_H
#define SC2013_RW_GUEST_LAYOUTS_ASSETS_H

/*
 * Pure C11 on-disk binary format & x86 guest memory layout definitions for
 * SimCity 2013 asset containers, RenderWare 4.5 (RW4w32) textures/meshes,
 * RASTER v2 / terrain rasters, ShaderSystem tables, and cTextureManager
 * lifecycle structures.
 *
 * Baselines:
 *   - On-disk packages: 7 non-audio DBPF 3.0 .package files under
 *     SimCityData (48,081 entries, 0 decode errors).
 *   - Cache archive: DBBF 2.0 GraphicsCache.package (SimCityUserData).
 *   - Target binary: SimCity (2013) Windows x86 EA App retail 10.3.6.0
 *     (ImageBase 0x00400000, SizeOfImage 0x00C6E000, TimeDateStamp 0x69EBFE4D).
 *   - Live verification: 3 retail city saves across 720p and 4K captures.
 *
 * Conventions:
 *   - Pure layout header: zero logic, depends only on <stddef.h> and <stdint.h>.
 *   - All guest pointers are 32-bit virtual addresses (uint32_t).
 *   - All identifier prefixes avoid colliding with scene_buckets.h so both
 *     headers can be included in the same translation unit.
 *   - Multi-byte endianness is explicitly noted per struct:
 *       * DBPF 3.0, DBBF 2.0, RW4w32 (0x2f4e681b): little-endian (LE).
 *       * RASTER v2 (0x2f4e681c), Terrain rasters (0x03e421ec/ed/f0),
 *         ShaderSystem (0x0469a3f7), PROP (0x00b1b104), 16B TGI keys:
 *         big-endian (BE) on disk; `_be` suffixes mark wire-order fields.
 *   - Must compile cleanly under:
 *       gcc -std=c11 -Wall -Wextra -Werror -fsyntax-only
 */

#include <stddef.h>
#include <stdint.h>

/* =========================================================================
 * 1. Guest global addresses, vtables, and function VAs (base 0x00400000)
 * ========================================================================= */
enum {
    SC_ASSET_GVA_TEXTURE_MGR        = 0x00e4ff64u, /* cTextureManager* (LA-03) */
    SC_ASSET_GVA_MODEL_MGR          = 0x00e4ff6cu, /* cModelManager* (LA-04) */
    SC_ASSET_GVA_APP_CONFIG         = 0x00e4ffc4u, /* property/config singleton */
    SC_ASSET_GVA_MAIN_THREAD_ID     = 0x00e596f8u, /* checked in 0x0050062d */
    SC_ASSET_GVA_PROXY_D3D9_DEVICE  = 0x00e738a8u, /* RCQ proxy IDirect3DDevice9* */
    SC_ASSET_GVA_TEX_EVICT_FREELIST = 0x00e78ac8u, /* sc_asset_tex_entry_t* freelist */
    SC_ASSET_GVA_TEX_SCAN_BUDGET    = 0x00dea614u, /* uint32_t = 256 nodes/frame */
    SC_ASSET_GVA_GRAPHICS_CACHE_STR = 0x00cf8adcu, /* L"GraphicsCache" */
    SC_ASSET_DBID_GRAPHICS_CACHE    = 0x011ac1acu, /* ResourceDB ID for GraphicsCache */
    SC_ASSET_PROP_TEX_DEFAULT_TTL   = 0x0101de7du, /* overrides mDefaultTTL (+0xd0) */
    SC_ASSET_PROP_TEX_QUALITY       = 0x02840048u  /* overrides mQuality (+0xd4) */
};

enum {
    SC_ASSET_VTBL_TEXTURE_MGR       = 0x00d058c8u, /* cTextureManager */
    SC_ASSET_VTBL_MODEL_MGR         = 0x00d052a0u, /* cModelManager */
    SC_ASSET_VTBL_RASTER_SERIALIZER = 0x00d05b40u  /* cRasterResourceSerializer */
};

enum {
    SC_ASSET_FN_GET_TEXTURE_MGR     = 0x00405cf0u,
    SC_ASSET_FN_GET_MODEL_MGR       = 0x00405d10u,
    SC_ASSET_FN_RESMAN_WRITE_DB     = 0x004314b0u, /* persists resource to DBBF */
    SC_ASSET_FN_RASTER_CREATE       = 0x0047c1e0u, /* creates rw::Raster + D3D9 tex */
    SC_ASSET_FN_RASTER_LOCK         = 0x004854a0u,
    SC_ASSET_FN_RASTER_ROW_BYTES    = 0x00485db0u,
    SC_ASSET_FN_RASTER_LEVEL_BYTES  = 0x00485ff0u, /* BUG: ignores volume_depth (+0x06)! */
    SC_ASSET_FN_RASTER_WRITE_LEVEL  = 0x00486280u, /* uploads mip (honors 0x2000 volume) */
    SC_ASSET_FN_RASTER_READ_LEVEL   = 0x00486430u, /* readback used by 0x00500610 */
    SC_ASSET_FN_RASTER_UPLOAD_ALT   = 0x00486790u,
    SC_ASSET_FN_MODEL_LOAD_RW4      = 0x004d4cf0u, /* loads RW4 model arena */
    SC_ASSET_FN_SHADER_LOAD_G4_WRAP = 0x004f678au, /* entry loading G=0x40212004 */
    SC_ASSET_FN_SHADER_LOAD_G0_WRAP = 0x004f8589u, /* entry loading G=0x40212000 */
    SC_ASSET_FN_TEXMGR_CREATE_VOL   = 0x004f8d10u, /* cTextureManager::vf[14] */
    SC_ASSET_FN_TEXMGR_SAVE_DB      = 0x004f90b0u, /* cTextureManager::vf[17] */
    SC_ASSET_FN_TEXMGR_EVICT        = 0x004fac10u, /* EvictEntry(out_it*, entry*, it) */
    SC_ASSET_FN_TEXMGR_FLUSH_REF1   = 0x004fad00u, /* calls 0x004fac10 at 0x004fad15 */
    SC_ASSET_FN_TEXMGR_DRAIN_RING   = 0x004fb0f0u, /* drains 4-slot async ring */
    SC_ASSET_FN_TEXMGR_UPDATE       = 0x004fb4a0u, /* calls 0x004fac10 at 0x004fb5ad */
    SC_ASSET_FN_TEXMGR_CTOR         = 0x004fb8f0u,
    SC_ASSET_FN_TEXMGR_QUEUE_LOAD   = 0x004fbf80u, /* QueueAsyncLoad(entry**) */
    SC_ASSET_FN_TEXMGR_TOUCH_FIND   = 0x004fc360u, /* TTL renew & optional enqueue */
    SC_ASSET_FN_RASTER_SER_SUPPORTS = 0x004fceb0u, /* 0x2f4e681b/1c, 0x2f7d0002/04 */
    SC_ASSET_FN_RV2_UPLOAD_MIPS     = 0x004fd860u, /* creates raster & calls 0x00486280 */
    SC_ASSET_FN_RW4_RASTER_READ     = 0x004fe780u,
    SC_ASSET_FN_RV2_READ_HDR_MIPS   = 0x00500140u, /* BUG: no volume_depth*slice check */
    SC_ASSET_FN_RV2_LOAD_RESOURCE   = 0x00500330u, /* 0x00500140 -> 0x004fd860 */
    SC_ASSET_FN_RV2_WRITE_RESOURCE  = 0x00500610u, /* BUG: 0x00500780 writes z=0 only */
    SC_ASSET_FN_RASTER_SER_READ_STR = 0x005024f0u,
    SC_ASSET_FN_RASTER_SER_READ     = 0x00502970u,
    SC_ASSET_FN_RASTER_SER_CREATE   = 0x00503080u,
    SC_ASSET_FN_SHADER_READ_COND    = 0x00546090u, /* 24B BE FragmentCond reader */
    SC_ASSET_FN_SHADER_PARSE_G4     = 0x00546670u, /* G=0x40212004 ver=8 parser */
    SC_ASSET_FN_AO_UPLOAD_TEX       = 0x006f6740u,
    SC_ASSET_FN_AO_BAKE_OUTER       = 0x006f8d70u, /* CPU 3D AO volume request/bake */
    SC_ASSET_FN_AO_BAKE_INNER       = 0x006f8e40u, /* CPU 3D AO volume job worker */
    SC_ASSET_FN_AO_JOB_CB0          = 0x006f8fb0u,
    SC_ASSET_FN_AO_JOB_CB1          = 0x006f8fc0u,
    SC_ASSET_FN_MUTEX_LOCK          = 0x008ee110u, /* tag 0x00d0580c for texmgr */
    SC_ASSET_FN_MUTEX_UNLOCK        = 0x008ee1d0u,
    SC_ASSET_FN_REFPACK_DECOMP      = 0x0094bef0u, /* EA RefPack decompressor (0x10FB / 0x50FB) */
    SC_ASSET_FN_REFPACK_DECOMP_ALT  = 0x0094c610u
};

/* =========================================================================
 * 2. All 24 DBPF 3.0 resource type IDs observed across the 7 non-audio pkgs
 * ========================================================================= */
enum {
    SC_RES_PROP                 = 0x00b1b104u, /* 13,615 entries: BE property list */
    SC_RES_CURSOR_ICON          = 0x02393756u, /*     32 entries: CUR/ICO/ANI */
    SC_RES_TEXT_CONFIG          = 0x024a0e52u, /*      3 entries: text rules (####) */
    SC_RES_TERRAIN_RASTER_U8    = 0x03e421ecu, /*     26 entries: 20B BE hdr, fmt=1 */
    SC_RES_TERRAIN_RASTER_U32   = 0x03e421edu, /*  5,134 entries: 20B BE hdr, fmt=2 */
    SC_RES_TERRAIN_RASTER_U16   = 0x03e421f0u, /*  5,390 entries: 20B BE hdr, fmt=7 */
    SC_RES_SHADER_SYSTEM        = 0x0469a3f7u, /*     32 entries: G=0x40212000/04 */
    SC_RES_GZIP_REGION_DATA     = 0x08068aedu, /*    145 entries: gzip 1f 8b 08 00 */
    SC_RES_REGION_GRID_HDR      = 0x08068aeeu, /*     15 entries: grid header */
    SC_RES_WWISE_SOUNDBANK      = 0x0a4d8d09u, /*     38 entries: BKHD bank */
    SC_RES_JSON_LOCALE          = 0x0a98eaf0u, /*     24 entries: UTF-8 JSON */
    SC_RES_RIFF_WAVE            = 0x0d9e5710u, /*    171 entries: RIFF WAVE */
    SC_RES_TTF_FONT             = 0x276ca4b9u, /*     14 entries: TrueType font */
    SC_RES_UI_CSS               = 0x2c978db6u, /*     12 entries: CSS stylesheet */
    SC_RES_DBBF_LRU_CATALOG     = 0x2e5a9763u, /* GraphicsCache.package LRU1 index */
    SC_RES_RW4_ARENA            = 0x2f4e681bu, /* 12,671 entries: RW4w32 arena */
    SC_RES_RASTER_V2            = 0x2f4e681cu, /*  2,244 entries: RASTER v2 mip tex */
    SC_RES_DDS_SUPPORTED        = 0x2f7d0002u, /* accepted by 0x004fceb0 (0 in 7 pkgs) */
    SC_RES_PNG_IMAGE            = 0x2f7d0004u, /*  6,837 entries: 6,836 PNG + 1 JPEG */
    SC_RES_TGA_IMAGE            = 0x2f7d0006u, /*     28 entries: uncompressed TGA */
    SC_RES_GIF_IMAGE            = 0x2f7d0007u, /*     12 entries: GIF89a */
    SC_RES_VP6_MOVIE            = 0x376840d7u, /*      2 entries: EA VP6 (MVhd/vp60) */
    SC_RES_JPEG_IMAGE           = 0x3f8662eau, /*    689 entries: EXIF/JFIF JPEG */
    SC_RES_UI_JS_JSON           = 0x67771f5cu  /*    848 entries: JS / JSON */
};
/* Values > INT32_MAX kept as macros for strict ISO C11 -Wpedantic */
#define SC_RES_UI_HTML             0xdd6233d6u /*     18 entries: HTML markup */
#define SC_RES_EFFDIR_SWARM        0xea5118b0u /*     81 entries: Swarm EFFDIR */

/* ShaderSystem group IDs (SimCity_App.package, quality instance I=3) */
enum {
    SC_SHADER_GRP_MATERIAL_INDEX    = 0x40212000u, /* T=0x0469a3f7: 387 materials */
    SC_SHADER_GRP_COMPILED_STATES   = 0x40212001u, /* T=0x2f4e681b: 671 0x0002000b */
    SC_SHADER_GRP_COMPILED_SHADERS  = 0x40212004u  /* T=0x0469a3f7: 307 defs, VS/PS DXSO */
};

/* =========================================================================
 * 3. Resource key (TGI) & DBPF 3.0 / DBBF 2.0 archive formats
 * ========================================================================= */

/* In-memory guest 12-byte resource key (instance_lo, type_id, group_id) */
typedef struct sc_asset_key12_t {
    uint32_t instance_id; /* +0x00 */
    uint32_t type_id;     /* +0x04 */
    uint32_t group_id;    /* +0x08 */
} sc_asset_key12_t;
_Static_assert(sizeof(sc_asset_key12_t) == 12u, "sc_asset_key12_t size");

/* Wire-format 16-byte big-endian TGI key (SimCity 2013 canonical key) */
typedef struct sc_asset_tgi16_be_t {
    uint32_t type_id_be;  /* +0x00 */
    uint32_t group_id_be; /* +0x04 */
    uint32_t inst_hi_be;  /* +0x08 (0 across all 48,081 entries of 7 pkgs) */
    uint32_t inst_lo_be;  /* +0x0c */
} sc_asset_tgi16_be_t;
_Static_assert(sizeof(sc_asset_tgi16_be_t) == 16u, "sc_asset_tgi16_be_t size");

/* DBPF compression codes (low u16 of comp_word) */
enum {
    SC_DBPF_MAGIC_LE            = 0x46504244u, /* "DBPF" */
    SC_DBBF_MAGIC_LE            = 0x46424244u, /* "DBBF" */
    SC_DBPF_COMP_NONE           = 0x0000u,     /*  9,517 entries in 7 pkgs */
    SC_DBPF_COMP_REFPACK        = 0xffffu,     /* 38,564 entries (0x10FB / 0x50FB) */
    SC_DBPF_IDX_FLAG_CONST_TYPE = 0x0001u,
    SC_DBPF_IDX_FLAG_CONST_GRP  = 0x0002u,
    SC_DBPF_IDX_FLAG_CONST_IHI  = 0x0004u,     /* all 7 SimCityData pkgs use 0x4 */
    SC_DBPF_FILESIZE_MASK       = 0x7fffffffu, /* bit 31 is always set on disk */
    SC_REFPACK_HDR_STD          = 0x10fbu,     /* 35,694 entries (3B uncomp size) */
    SC_REFPACK_HDR_CMP          = 0x50fbu      /*  2,870 entries (compressed+size) */
};

/* DBPF 3.0 96-byte little-endian archive header */
typedef struct sc_dbpf3_header_t {
    uint32_t magic;            /* +0x00: "DBPF" (0x46504244) */
    uint32_t major_version;    /* +0x04: 3 */
    uint32_t minor_version;    /* +0x08: 0 */
    uint32_t _pad_000c[3];     /* +0x0c..+0x17 */
    uint32_t date_created;     /* +0x18 */
    uint32_t date_modified;    /* +0x1c */
    uint32_t idx_major;        /* +0x20: 0 */
    uint32_t idx_count;        /* +0x24: number of index entries */
    uint32_t idx_offset32;     /* +0x28: 0 in DBPF 3.0 (use idx_offset64) */
    uint32_t idx_size;         /* +0x2c: index byte size */
    uint32_t hole_count;       /* +0x30 */
    uint32_t hole_offset;      /* +0x34 */
    uint32_t hole_size;        /* +0x38 */
    uint32_t idx_minor;        /* +0x3c: 3 */
    uint64_t idx_offset64;     /* +0x40: 64-bit byte offset of index table */
    uint32_t _pad_0048[6];     /* +0x48..+0x5f */
} sc_dbpf3_header_t;
_Static_assert(sizeof(sc_dbpf3_header_t) == 96u, "sc_dbpf3_header_t size");
_Static_assert(offsetof(sc_dbpf3_header_t, idx_count)    == 0x24u, "idx_count off");
_Static_assert(offsetof(sc_dbpf3_header_t, idx_size)     == 0x2cu, "idx_size off");
_Static_assert(offsetof(sc_dbpf3_header_t, idx_offset64) == 0x40u, "idx_offset64 off");

/* DBPF 3.0 index entry when index_flags == 0x4 (const inst_hi = 0): 28 bytes LE */
typedef struct sc_dbpf3_entry_f4_t {
    uint32_t type_id;          /* +0x00 */
    uint32_t group_id;         /* +0x04 */
    uint32_t inst_lo;          /* +0x08 */
    uint32_t data_offset;      /* +0x0c */
    uint32_t file_size_tagged; /* +0x10: file_size | 0x80000000 */
    uint32_t mem_size;         /* +0x14: uncompressed byte size */
    uint16_t comp_type;        /* +0x18: 0x0000 none, 0xffff RefPack */
    uint16_t comp_flags;       /* +0x1a: 0x0001 committed */
} sc_dbpf3_entry_f4_t;
_Static_assert(sizeof(sc_dbpf3_entry_f4_t) == 28u, "sc_dbpf3_entry_f4_t size");

/* DBBF 2.0 header prefix (GraphicsCache.package; LE; 64-bit entry offsets) */
typedef struct sc_dbbf2_header_t {
    uint32_t magic;            /* +0x00: "DBBF" (0x46424244) */
    uint32_t major_version;    /* +0x04: 2 */
    uint32_t minor_version;    /* +0x08: 0 */
    uint32_t _pad_000c[6];     /* +0x0c..+0x23 */
    uint32_t idx_count;        /* +0x24 */
    uint32_t idx_size;         /* +0x28 */
    uint32_t _pad_002c[3];     /* +0x2c..+0x37 */
    uint64_t idx_offset64;     /* +0x38: note entries can reside past idx_offset64 */
    uint32_t _pad_0040[8];     /* +0x40..+0x5f */
} sc_dbbf2_header_t;
_Static_assert(sizeof(sc_dbbf2_header_t) == 96u, "sc_dbbf2_header_t size");
_Static_assert(offsetof(sc_dbbf2_header_t, idx_count)    == 0x24u, "dbbf idx_count off");
_Static_assert(offsetof(sc_dbbf2_header_t, idx_offset64) == 0x38u, "dbbf idx_offset64 off");

/* DBBF 2.0 index entry when index_flags == 0x4: 32 bytes LE */
typedef struct sc_dbbf2_entry_f4_t {
    uint32_t type_id;          /* +0x00 */
    uint32_t group_id;         /* +0x04 */
    uint32_t inst_lo;          /* +0x08 */
    uint32_t offset_lo;        /* +0x0c */
    uint32_t offset_hi;        /* +0x10 */
    uint32_t file_size_tagged; /* +0x14: mask with 0x7fffffff */
    uint32_t mem_size;         /* +0x18 */
    uint16_t comp_type;        /* +0x1c: 0x0000 or 0xffff */
    uint16_t comp_flags;       /* +0x1e */
} sc_dbbf2_entry_f4_t;
_Static_assert(sizeof(sc_dbbf2_entry_f4_t) == 32u, "sc_dbbf2_entry_f4_t size");

/* =========================================================================
 * 4. RenderWare 4.5 (RW4w32, DBPF type 0x2f4e681b, little-endian)
 * ========================================================================= */
enum {
    SC_RW4_FILE_MODEL           = 0x00000001u, /* 8,587 entries in 7 pkgs */
    SC_RW4_FILE_TEXTURE         = 0x04000000u  /* 4,076 entries in 7 pkgs */
};
#define SC_RW4_FILE_SPECIAL_CSTATE 0xcafed00du /*     8 entries (CompiledState bank) */

/* All 18 RW4 section type codes observed across 12,671 arenas */
enum {
    SC_RW4_SEC_BASE_RESOURCE    = 0x00010030u, /* offsets relative to buffers_offset! */
    SC_RW4_SEC_RASTER           = 0x00020003u, /* 32B sc_rw4_raster_t */
    SC_RW4_SEC_VERTEX_DESC      = 0x00020004u, /* 24B hdr + N*12B elems */
    SC_RW4_SEC_VERTEX_BUFFER    = 0x00020005u, /* 28B sc_rw4_vb_t */
    SC_RW4_SEC_INDEX_BUFFER     = 0x00020007u, /* 28B sc_rw4_ib_t */
    SC_RW4_SEC_MESH             = 0x00020009u, /* 40B sc_rw4_mesh_t */
    SC_RW4_SEC_COMPILED_STATE   = 0x0002000bu, /* header + optional VDesc + TLV/RS */
    SC_RW4_SEC_SIMPLE_MESH      = 0x0002001au, /* 12B sc_rw4_simple_mesh_t */
    SC_RW4_SEC_SKIN_MATRIX_BUF  = 0x00070001u,
    SC_RW4_SEC_SKELETON         = 0x00070002u,
    SC_RW4_SEC_SKIN_ANIM        = 0x00070003u,
    SC_RW4_SEC_MORPH_HANDLE     = 0x0007000bu,
    SC_RW4_SEC_SKIN_INVERSE     = 0x0007000cu,
    SC_RW4_SEC_ANIM_SKIN        = 0x0007000fu,
    SC_RW4_SEC_COLLISION_KDTREE = 0x00080003u,
    SC_RW4_SEC_BBOX             = 0x00080005u,
    SC_RW4_SEC_TEX_OVERRIDE     = 0x00ff0000u,
    SC_RW4_SEC_MODEL_EXT        = 0x00ff0001u
};

/* rw::Raster low-16 flags (shared by RW4 0x00020003 and RASTER v2 0x2f4e681c) */
enum {
    SC_RASTER_FLAG_MANAGED_OK   = 0x0001u,
    SC_RASTER_FLAG_TEXTURE      = 0x0008u,
    SC_RASTER_FLAG_DYNAMIC      = 0x0010u,
    SC_RASTER_FLAG_CUBE         = 0x1000u,
    SC_RASTER_FLAG_VOLUME       = 0x2000u /* high u16 of flags word = volume_depth */
};

/* RW4 CompiledState TLV tags & flags */
enum {
    SC_RW4_CS_FLAG_INLINE_VD0   = 0x00000004u, /* inline VertexDescriptor at +0x20 */
    SC_RW4_CS_FLAG_INLINE_VD1   = 0x00000008u, /* TLV-based material state + VDesc */
    SC_RW4_CS_FLAG_MAT_COLOR    = 0x00000010u, /* 16B float4 before TLV/RS stream */
    SC_RW4_CS_FLAG_RENDER_STATE = 0x00008000u,
    SC_RW4_CS_FLAG_TEX_STAGES   = 0x00100000u, /* inline D3D9 stage stream if !(f0&8) */
    SC_RW4_CS_TAG_MATERIAL_ID   = 0x0000002du, /* 4B uint32_t material_id in g0 */
    SC_RW4_CS_TAG_TEX_SLOTS     = 0x0000020du  /* u32 count + N*(24B or 32B) slots */
};

/* RW4w32 arena header prefix (0x50 bytes LE; magic = "\x89RW4w32\0\r\n\x1a\n") */
typedef struct sc_rw4_header_t {
    uint8_t  magic[12];           /* +0x00 */
    uint8_t  _pad_000c[16];       /* +0x0c..+0x1b */
    uint32_t file_type;           /* +0x1c: 0x1, 0x04000000, or 0xcafed00d */
    uint32_t section_count;       /* +0x20 */
    uint32_t _pad_0024[3];        /* +0x24..+0x2f */
    uint32_t section_info_offset; /* +0x30: array of section_count * 24B */
    uint32_t _pad_0034[4];        /* +0x34..+0x43 */
    uint32_t buffers_offset;      /* +0x44: base offset for 0x00010030 blobs */
    uint32_t _pad_0048[2];        /* +0x48..+0x4f */
} sc_rw4_header_t;
_Static_assert(sizeof(sc_rw4_header_t) == 0x50u, "sc_rw4_header_t size");
_Static_assert(offsetof(sc_rw4_header_t, file_type)           == 0x1cu, "file_type off");
_Static_assert(offsetof(sc_rw4_header_t, section_count)       == 0x20u, "section_count off");
_Static_assert(offsetof(sc_rw4_header_t, section_info_offset) == 0x30u, "sio off");
_Static_assert(offsetof(sc_rw4_header_t, buffers_offset)      == 0x44u, "buffers_offset off");

/* RW4 section directory entry (24 bytes LE) */
typedef struct sc_rw4_section_info_t {
    uint32_t ptr;        /* +0x00: file offset (or +buffers_offset if 0x00010030) */
    uint32_t field4;     /* +0x04 */
    uint32_t size;       /* +0x08: byte size */
    uint32_t alignment;  /* +0x0c */
    uint32_t type_index; /* +0x10 */
    uint32_t type_code;  /* +0x14: SC_RW4_SEC_* */
} sc_rw4_section_info_t;
_Static_assert(sizeof(sc_rw4_section_info_t) == 24u, "sc_rw4_section_info_t size");

/* RW4 0x00020003 / in-memory guest rw::Raster header (32 bytes LE) */
typedef struct sc_rw4_raster_t {
    uint32_t d3d_format;     /* +0x00: D3DFORMAT (e.g. 21, 116, 'DXT1', 'DXT5') */
    uint16_t flags;          /* +0x04: SC_RASTER_FLAG_* */
    uint16_t volume_depth;   /* +0x06: Z depth when flags & 0x2000 (else 0/1) */
    uint32_t d3d_tex_va;     /* +0x08: stale on disk; IDirect3DBaseTexture9* live */
    uint16_t width;          /* +0x0c */
    uint16_t height;         /* +0x0e */
    uint8_t  bpp;            /* +0x10: bits/bytes per pixel descriptor */
    uint8_t  levels;         /* +0x11: mip level count */
    uint8_t  active_face;    /* +0x12: active cubemap face during lock (0..5) */
    uint8_t  lock_flag;      /* +0x13: checked at 0x0050061c */
    uint32_t _unk_0014;      /* +0x14 */
    uint32_t _unk_0018;      /* +0x18 */
    uint32_t data_sec_index; /* +0x1c: index of 0x00010030 raw pixel blob */
} sc_rw4_raster_t;
_Static_assert(sizeof(sc_rw4_raster_t) == 32u, "sc_rw4_raster_t size");
_Static_assert(offsetof(sc_rw4_raster_t, volume_depth) == 0x06u, "volume_depth off");
_Static_assert(offsetof(sc_rw4_raster_t, width)        == 0x0cu, "width off");
_Static_assert(offsetof(sc_rw4_raster_t, levels)       == 0x11u, "levels off");

/* RW4 0x00020004 VertexDescriptor header (24B) + element (12B) */
typedef struct sc_rw4_vertex_desc_hdr_t {
    uint32_t _stale[3];      /* +0x00..+0x0b */
    uint16_t element_count;  /* +0x0c */
    uint8_t  _pad_000e;      /* +0x0e */
    uint8_t  stride;         /* +0x0f: vertex byte stride */
    uint32_t usage_mask;     /* +0x10 */
    uint32_t flags;          /* +0x14 */
} sc_rw4_vertex_desc_hdr_t;
_Static_assert(sizeof(sc_rw4_vertex_desc_hdr_t) == 24u, "sc_rw4_vertex_desc_hdr_t size");

typedef struct sc_rw4_vertex_elem_t {
    uint16_t stream;         /* +0x00: D3DVERTEXELEMENT9::Stream */
    uint16_t offset;         /* +0x02: D3DVERTEXELEMENT9::Offset */
    uint8_t  decl_type;      /* +0x04: D3DDECLTYPE */
    uint8_t  method;         /* +0x05: D3DDECLMETHOD */
    uint8_t  usage;          /* +0x06: D3DDECLUSAGE */
    uint8_t  usage_index;    /* +0x07: D3DDECLUSAGEINDEX */
    uint32_t rw_type_code;   /* +0x08: RW4 semantic tag */
} sc_rw4_vertex_elem_t;
_Static_assert(sizeof(sc_rw4_vertex_elem_t) == 12u, "sc_rw4_vertex_elem_t size");

/* RW4 0x00020005 VertexBuffer descriptor (28 bytes LE) */
typedef struct sc_rw4_vb_t {
    uint32_t vdesc_sec_index; /* +0x00 */
    uint32_t d3d_vb_va;       /* +0x04: stale on disk */
    uint32_t base_vertex;     /* +0x08 */
    uint32_t vertex_count;    /* +0x0c */
    uint32_t usage;           /* +0x10: D3DUSAGE (8 = WRITEONLY for static meshes) */
    uint32_t stride;          /* +0x14 */
    uint32_t data_sec_index;  /* +0x18: 0x00010030 raw VB (zero-copy D3D9 layout!) */
} sc_rw4_vb_t;
_Static_assert(sizeof(sc_rw4_vb_t) == 28u, "sc_rw4_vb_t size");

/* RW4 0x00020007 IndexBuffer descriptor (28 bytes LE) */
typedef struct sc_rw4_ib_t {
    uint32_t d3d_ib_va;       /* +0x00: stale on disk */
    uint32_t base_index;      /* +0x04 */
    uint32_t index_count;     /* +0x08 */
    uint32_t usage;           /* +0x0c */
    uint32_t d3d_format;      /* +0x10: 101=INDEX16, 102=INDEX32 */
    uint32_t prim_type;       /* +0x14: 4=D3DPT_TRIANGLELIST */
    uint32_t data_sec_index;  /* +0x18: 0x00010030 raw IB (zero-copy D3D9 layout!) */
} sc_rw4_ib_t;
_Static_assert(sizeof(sc_rw4_ib_t) == 28u, "sc_rw4_ib_t size");

/* RW4 0x00020009 Mesh draw range descriptor (40 bytes LE) */
typedef struct sc_rw4_mesh_t {
    uint32_t struct_size;     /* +0x00 */
    uint32_t prim_type;       /* +0x04 */
    uint32_t ib_sec_index;    /* +0x08 */
    uint32_t prim_count;      /* +0x0c */
    uint32_t vb_count;        /* +0x10 */
    uint32_t start_index;     /* +0x14 */
    uint32_t index_count;     /* +0x18 */
    uint32_t base_vertex;     /* +0x1c */
    uint32_t vertex_count;    /* +0x20 */
    uint32_t vb_sec_index;    /* +0x24 */
} sc_rw4_mesh_t;
_Static_assert(sizeof(sc_rw4_mesh_t) == 40u, "sc_rw4_mesh_t size");

/* RW4 0x0002001a SimpleMesh binding header (12 bytes LE) */
typedef struct sc_rw4_simple_mesh_t {
    uint32_t mesh_sec_index;   /* +0x00 -> 0x00020009 */
    uint32_t cstate_count;     /* +0x04 */
    uint32_t cstate_sec_index; /* +0x08 -> 0x0002000b */
} sc_rw4_simple_mesh_t;
_Static_assert(sizeof(sc_rw4_simple_mesh_t) == 12u, "sc_rw4_simple_mesh_t size");

/* RW4 0x0002000b CompiledState header (32 bytes LE, followed by VDesc / TLV / RS) */
typedef struct sc_rw4_compiled_state_hdr_t {
    uint32_t total_size;      /* +0x00 */
    uint32_t prim_type;       /* +0x04: 4 = D3DPT_TRIANGLELIST */
    uint32_t flags0;          /* +0x08: SC_RW4_CS_FLAG_* */
    uint32_t flags1;          /* +0x0c */
    uint16_t state_flags;     /* +0x10 */
    uint16_t state_param;     /* +0x12 */
    uint32_t _pad_0014;       /* +0x14 */
    uint32_t shader_id;       /* +0x18: G=0x40212004 shader_id (e.g. 0x80000002) */
    uint32_t _pad_001c;       /* +0x1c */
} sc_rw4_compiled_state_hdr_t;
_Static_assert(sizeof(sc_rw4_compiled_state_hdr_t) == 32u, "sc_rw4_compiled_state_hdr_t size");
_Static_assert(offsetof(sc_rw4_compiled_state_hdr_t, shader_id) == 0x18u, "shader_id off");

/* RW4 CompiledState tag 0x020d texture slot entry (24B common; 32B variant adds 8B tail) */
typedef struct sc_rw4_tex_slot24_t {
    uint32_t stage;           /* +0x00: D3D9 sampler stage (0..15) */
    uint32_t _unk_0004;       /* +0x04: 0 */
    uint32_t inst_id;         /* +0x08: texture instance_lo */
    uint32_t group_id;        /* +0x0c: texture group_id */
    uint32_t tex_flags;       /* +0x10: bit 0x10 prefers 0x2f4e681c over 0x2f4e681b */
    uint32_t _unk_0014;       /* +0x14 */
} sc_rw4_tex_slot24_t;
_Static_assert(sizeof(sc_rw4_tex_slot24_t) == 24u, "sc_rw4_tex_slot24_t size");

/* =========================================================================
 * 5. RASTER v2 (0x2f4e681c) & Terrain rasters (0x03e421ec/ed/f0) [BIG-ENDIAN]
 * ========================================================================= */

/* 24-byte BE header followed by `levels` * (uint32_t mip_size_be + raw bytes) */
typedef struct sc_raster_v2_hdr_be_t {
    uint32_t version_be;      /* +0x00: 2 (v1 uses LE fields in 0x00500187) */
    uint32_t width_be;        /* +0x04 */
    uint32_t height_be;       /* +0x08 */
    uint32_t levels_be;       /* +0x0c */
    uint32_t flags_word_be;   /* +0x10: low u16 = SC_RASTER_FLAG_*, hi u16 = vdepth */
    uint32_t d3d_format_be;   /* +0x14: D3DFORMAT */
} sc_raster_v2_hdr_be_t;
_Static_assert(sizeof(sc_raster_v2_hdr_be_t) == 24u, "sc_raster_v2_hdr_be_t size");

/* 20-byte BE header followed by `byte_len_be` raw bytes */
enum {
    SC_TERRAIN_FMT_U8  = 1u,  /* type 0x03e421ec */
    SC_TERRAIN_FMT_U32 = 2u,  /* type 0x03e421ed */
    SC_TERRAIN_FMT_U16 = 7u   /* type 0x03e421f0 */
};

typedef struct sc_terrain_raster_hdr_be_t {
    uint32_t version_be;      /* +0x00: 0 */
    uint32_t width_be;        /* +0x04 */
    uint32_t height_be;       /* +0x08 */
    uint32_t format_code_be;  /* +0x0c: SC_TERRAIN_FMT_* */
    uint32_t byte_len_be;     /* +0x10 */
} sc_terrain_raster_hdr_be_t;
_Static_assert(sizeof(sc_terrain_raster_hdr_be_t) == 20u, "sc_terrain_raster_hdr_be_t size");

/* =========================================================================
 * 6. ShaderSystem on-disk binary records (T=0x0469a3f7, SimCity_App.package)
 *    All multi-byte fields are big-endian (BE). Packed to exact wire sizes.
 * ========================================================================= */

/* G=0x40212000 default texture entry (12 bytes BE) */
typedef struct sc_shader_g0_tex_be_t {
    uint32_t inst_id_be;       /* +0x00 */
    uint32_t group_id_be;      /* +0x04 */
    uint16_t variant_index_be; /* +0x08 */
    uint16_t stage_be;         /* +0x0a */
} sc_shader_g0_tex_be_t;
_Static_assert(sizeof(sc_shader_g0_tex_be_t) == 12u, "sc_shader_g0_tex_be_t size");

/* G=0x40212004 file header (12 bytes BE) */
typedef struct sc_shader_g4_hdr_be_t {
    uint32_t version_be;       /* +0x00: 8 */
    uint32_t count0_be;        /* +0x04: 0 */
    uint32_t shader_count_be;  /* +0x08: 307 (for quality I=3) */
} sc_shader_g4_hdr_be_t;
_Static_assert(sizeof(sc_shader_g4_hdr_be_t) == 12u, "sc_shader_g4_hdr_be_t size");

/* G=0x40212004 per-shader definition prefix (20 bytes BE, followed by ASCII name) */
typedef struct sc_shader_g4_def_be_t {
    uint32_t shader_id_be;     /* +0x00: e.g. 0x700000ae (building5Shader) */
    uint32_t vs_model_be;      /* +0x04: 0xfffe0300 (vs_3_0) */
    uint32_t ps_model_be;      /* +0x08: 0xffff0300 (ps_3_0) */
    uint32_t flags_be;         /* +0x0c: bit 31 = uint16_t fragment IDs */
    uint32_t name_len_be;      /* +0x10 */
} sc_shader_g4_def_be_t;
_Static_assert(sizeof(sc_shader_g4_def_be_t) == 20u, "sc_shader_g4_def_be_t size");

/* G=0x40212004 FragmentCond wire record (24 bytes BE, >BHHHIIIIB; followed by u16/u8 frag_id) */
#define SC_SHADER_G4_FRAG_COND_WIRE_BYTES 24u
/* G=0x40212004 ShaderDataRef wire record (13 bytes BE, >HHHIHB) + 4B reg_base */
#define SC_SHADER_G4_DATA_REF_WIRE_BYTES  13u
#define SC_SHADER_G4_DXSO_KEY_SLOTS       32u /* uint16_t[32] BE, 0-terminated */

/* =========================================================================
 * 7. Guest in-memory cTextureManager & CacheEntry layouts (LA-03 verified)
 * ========================================================================= */

/* Intrusive node + cache record owned by cTextureManager ([0x00e4ff64]).
 * Verified from 0x004fac10 (EvictEntry), 0x004fb4a0 (Update), 0x004fc360 (TouchOrFind).
 */
typedef struct sc_asset_tex_entry_t {
    uint32_t         next_va;     /* +0x00: intrusive_list mpNext (also freelist link) */
    uint32_t         prev_va;     /* +0x04: intrusive_list mpPrev */
    uint32_t         _unk_0008;   /* +0x08 */
    uint32_t         flags;       /* +0x0c: bit 0 = 1 (loaded/resident) */
    int32_t          ref_count;   /* +0x10: evictable when == 1 */
    int32_t          ttl;         /* +0x14: decremented per scan cycle; evict if <= 0 */
    sc_asset_key12_t key;         /* +0x18..+0x23: (instance_id, type_id, group_id) */
    uint32_t         tex_obj_va;  /* +0x24: released via vf+0x04 in 0x004facc9 */
    uint32_t         _unk_0028;   /* +0x28 */
    uint32_t         aux_res_va;  /* +0x2c: released via 0x0046eff0 in 0x004facb8 */
} sc_asset_tex_entry_t;
_Static_assert(sizeof(sc_asset_tex_entry_t) == 0x30u, "sc_asset_tex_entry_t size");
_Static_assert(offsetof(sc_asset_tex_entry_t, flags)      == 0x0cu, "flags off");
_Static_assert(offsetof(sc_asset_tex_entry_t, ref_count)  == 0x10u, "ref_count off");
_Static_assert(offsetof(sc_asset_tex_entry_t, ttl)        == 0x14u, "ttl off");
_Static_assert(offsetof(sc_asset_tex_entry_t, key)        == 0x18u, "key off");
_Static_assert(offsetof(sc_asset_tex_entry_t, tex_obj_va) == 0x24u, "tex_obj_va off");
_Static_assert(offsetof(sc_asset_tex_entry_t, aux_res_va) == 0x2cu, "aux_res_va off");

/* 4-slot async texture streaming ring embedded at cTextureManager + 0xdc */
typedef struct sc_asset_tex_load_slot_t {
    uint32_t entry_va;            /* +0x00: sc_asset_tex_entry_t* (0 = empty) */
    uint32_t _unk[3];             /* +0x04..+0x0f */
} sc_asset_tex_load_slot_t;
_Static_assert(sizeof(sc_asset_tex_load_slot_t) == 0x10u, "sc_asset_tex_load_slot_t size");

typedef struct sc_asset_tex_load_ring_t {
    uint32_t                 _hdr_0000; /* +0x00 (mgr+0xdc) */
    sc_asset_tex_load_slot_t slots[4];  /* +0x04..+0x43 (mgr+0xe0..+0x11f) */
    uint8_t                  _pad_0044[0x2c]; /* +0x44..+0x6f */
    uint32_t                 write_idx; /* +0x70 (mgr+0x14c) */
} sc_asset_tex_load_ring_t;
_Static_assert(offsetof(sc_asset_tex_load_ring_t, slots)     == 0x04u, "ring slots off");
_Static_assert(offsetof(sc_asset_tex_load_ring_t, write_idx) == 0x70u, "ring write_idx off");

/* cTextureManager singleton layout ([0x00e4ff64], vtbl 0x00d058c8) */
typedef struct sc_asset_tex_mgr_t {
    uint32_t                 vtbl_va;      /* +0x00: 0x00d058c8 */
    uint8_t                  _pad_0004[0x34];
    uint8_t                  mutex_raw[0x28]; /* +0x38..+0x5f: lock via 0x008ee110 */
    uint32_t                 list_next_va; /* +0x60: intrusive_list sentinel next */
    uint32_t                 list_prev_va; /* +0x64: intrusive_list sentinel prev */
    uint32_t                 map_unk_0068; /* +0x68: eastl::hash_map base */
    uint32_t                 map_buckets_va; /* +0x6c: mpBucketArray */
    uint32_t                 map_bucket_cnt; /* +0x70: mnBucketCount */
    uint32_t                 map_elem_cnt; /* +0x74: mnElementCount */
    uint8_t                  _pad_0078[0x58];
    int32_t                  default_ttl;  /* +0xd0: default 10 (0x0a) */
    int32_t                  quality;      /* +0xd4: 0 on high/4K preset */
    uint32_t                 scan_cursor_va; /* +0xd8: sc_asset_tex_entry_t* */
    sc_asset_tex_load_ring_t load_ring;    /* +0xdc..+0x14f */
} sc_asset_tex_mgr_t;
_Static_assert(offsetof(sc_asset_tex_mgr_t, mutex_raw)      == 0x038u, "mutex_raw off");
_Static_assert(offsetof(sc_asset_tex_mgr_t, list_next_va)   == 0x060u, "list_next_va off");
_Static_assert(offsetof(sc_asset_tex_mgr_t, map_buckets_va) == 0x06cu, "map_buckets_va off");
_Static_assert(offsetof(sc_asset_tex_mgr_t, map_bucket_cnt) == 0x070u, "map_bucket_cnt off");
_Static_assert(offsetof(sc_asset_tex_mgr_t, map_elem_cnt)   == 0x074u, "map_elem_cnt off");
_Static_assert(offsetof(sc_asset_tex_mgr_t, default_ttl)    == 0x0d0u, "default_ttl off");
_Static_assert(offsetof(sc_asset_tex_mgr_t, quality)        == 0x0d4u, "quality off");
_Static_assert(offsetof(sc_asset_tex_mgr_t, scan_cursor_va) == 0x0d8u, "scan_cursor_va off");
_Static_assert(offsetof(sc_asset_tex_mgr_t, load_ring)      == 0x0dcu, "load_ring off");
_Static_assert(offsetof(sc_asset_tex_mgr_t, load_ring) +
               offsetof(sc_asset_tex_load_ring_t, write_idx) == 0x14cu, "ring write_idx abs off");

/* Guest cRasterResource wrapper passed to cRasterV2::WriteResource (0x00500610) */
typedef struct sc_asset_raster_res_t {
    uint32_t         vtbl_va;   /* +0x00 */
    int32_t          ref_count; /* +0x04 */
    sc_asset_key12_t key;       /* +0x08..+0x13: written by 0x005029a4/0x005003ee */
    uint32_t         _unk_0014; /* +0x14 */
    uint32_t         raster_va; /* +0x18: sc_rw4_raster_t* */
} sc_asset_raster_res_t;
_Static_assert(sizeof(sc_asset_raster_res_t) == 0x1cu, "sc_asset_raster_res_t size");
_Static_assert(offsetof(sc_asset_raster_res_t, key)       == 0x08u, "raster_res key off");
_Static_assert(offsetof(sc_asset_raster_res_t, raster_va) == 0x18u, "raster_res raster_va off");

#endif /* SC2013_RW_GUEST_LAYOUTS_ASSETS_H */
