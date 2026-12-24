#ifndef K22_VFS_WMB_LOADER_H
#define K22_VFS_WMB_LOADER_H

/* =========================================================================
 * Kabus 22 WMB2-6 BSP Level Loader, Lightmaps, Collision Hulls & Palette
 * ========================================================================= */

#include "vfs/model_loader.h"

/* WMB lump / surface / node bitmasks and limits */
#define K22_WMB_LEAF_CLIP_MASK        0xFFFFFFF2U
#define K22_WMB_LEAF_SOLID_TEST       0x00000010U
#define K22_WMB_LEAF_CONTENTS_WATER   0xFFFFFF00U

#define K22_WMB_TEX_FLAG_SKY          0x00000004U
#define K22_WMB_TEX_FLAG_TRANS        0x00000008U
#define K22_WMB_TEX_FLAG_ALPHA        0x00000100U
#define K22_WMB_TEX_FLAG_WARP_OR_SPEC 0x00000002U
#define K22_WMB_TEX_FLAG_MASK_A       0x0000000AU

#define K22_WMB_SURF_MIRROR_OR_FLIP   0x00010000U
#define K22_WMB_SURF_ALPHA_FLAG       0x00000880U
#define K22_WMB_SURF_SKY_FLAGS        0x00000106U
#define K22_WMB_SURF_NOLIGHT_A        0x00000302U
#define K22_WMB_SURF_TRANS_FLAGS      0x00000112U
#define K22_WMB_SURF_NOLIGHT_B        0x00000102U
#define K22_WMB_SURF_LARGE_LMAP       0x00040000U

#define K22_WMB_LMAP_TEX_FLAGS        0x00040000U
#define K22_WMB_LMAP_PAGE_SIZE        256
#define K22_WMB_LMAP_PAGE_BYTES       0x00030000
#define K22_WMB_LMAP_16BIT_PAGE_BYTES 0x00020000
#define K22_WMB_LMAP_MAX_EXTENT       100
#define K22_WMB_BSP_COORD_MAX         30000
#define K22_WMB_BSP_COORD_LARGE       29000
#define K22_WMB_BSP_COORD_LARGE_BIAS  0x01C4AEB8
#define K22_WMB_FOG_MASK_R            0x000000FFU
#define K22_WMB_FOG_MASK_G            0x0000FF00U
#define K22_WMB_FOG_MASK_B_SHIFTED    0x0003FC00
#define K22_WMB_HULL_NEG_FIXED_SCALE  (-1024.0f)

#define K22_WMB_SHADOW_DEPTH_24BIT    0x00006000
#define K22_WMB_PALETTE_DWORDS        192
#define K22_WMB_ANIM_SEQ_MAX          16
#define K22_WMB_SHIFT_MASK            0x1FU
#define K22_WMB_TEXINFO_ALIGN_MASK    0x3FU
#define K22_RGB5_MASK                 0x1FU

#define K22_ERR_BAD_WMB_LUMP          0x044D
#define K22_ERR_BAD_WMB_MAGIC         0x0453

#pragma pack(push, 1)

typedef struct K22WmbLumpRef {
    s32 offset;
    s32 size;
} K22WmbLumpRef;

typedef struct K22WmbFileHdr {
    char          magic[4];
    K22WmbLumpRef palette;
    K22WmbLumpRef planes;
    K22WmbLumpRef textures;
    K22WmbLumpRef vertices;
    K22WmbLumpRef visdata;
    K22WmbLumpRef leaves;
    K22WmbLumpRef texinfo;
    K22WmbLumpRef faces;
    K22WmbLumpRef lightmaps_raw;
    K22WmbLumpRef bsp_verts;
    K22WmbLumpRef nodes;
    K22WmbLumpRef poly_indices;
    K22WmbLumpRef edges;
    K22WmbLumpRef surfedges;
    K22WmbLumpRef hulls;
    K22WmbLumpRef entities;
    K22WmbLumpRef lightmap_pages;
} K22WmbFileHdr;

typedef struct K22WmbEmptyLevelBuf {
    char          magic[4];
    K22WmbLumpRef palette;
    K22WmbLumpRef planes;
    K22WmbLumpRef textures;
    K22WmbLumpRef vertices;
    K22WmbLumpRef visdata;
    K22WmbLumpRef leaves;
    K22WmbLumpRef texinfo;
    K22WmbLumpRef faces;
    K22WmbLumpRef lightmaps_raw;
    K22WmbLumpRef bsp_verts;
    K22WmbLumpRef nodes;
    K22WmbLumpRef poly_indices;
    K22WmbLumpRef edges;
    K22WmbLumpRef surfedges;
    K22WmbLumpRef hulls;
    K22WmbLumpRef entities;
    s32           entity_count;
    s32           entity_offsets[2];
    s32           sky_type;
    u8            pad_0x0094[0x18];
    f32           sky_scale[3];
    char          sky_name1[33];
    char          sky_name2[33];
    u8            pad_0x00fa[0x7A];
    f32           sky_ambient;
    u8            pad_0x0178[0x8C];
    s32           start_type;
    f32           start_pos_x;
    u8            pad_0x020c[4];
    f32           start_unused;
    f32           start_pan;
    u8            pad_0x0218[0x24];
} K22WmbEmptyLevelBuf;

typedef struct K22WmbPaletteLump {
    u32 pad_0x0000[2];
    u32 version;
    u32 pad_0x000c;
    u32 palette[192];
    u8  pad_0x0310[0x2C000];
    u32 fog_colors[4];
} K22WmbPaletteLump;

typedef struct K22WmbFilePlane {
    f32 normal[3];
    f32 dist;
    s32 type;
} K22WmbFilePlane;

typedef struct K22WmbPlane {
    f32 normal[3];
    f32 dist;
    u8  type;
    u8  signbits;
    u8  pad_0x0012[0x16];
} K22WmbPlane;

typedef struct K22WmbFileEdgeV2 {
    u16 v[2];
} K22WmbFileEdgeV2;

typedef struct WmbLoaderK22WmbEdge {
    u32 v[2];
} WmbLoaderK22WmbEdge;

typedef struct K22WmbTexture {
    char                  name[16];
    s32                   width;
    s32                   height;
    s32                   type_or_mip;
    u32                   flags;
    u8                    pad_0x0020[0x24];
    s32                   anim_total;
    s32                   anim_min;
    s32                   anim_max;
    s32                   pad_0x0050;
    struct K22WmbTexture *anim_next;
} K22WmbTexture;

typedef struct K22WmbFileTexInfo {
    f32 vecs[2][4];
    s32 miptex;
    u32 flags;
    u8  pad_0x0028[2];
    s8  anim_a;
    s8  anim_b;
    u8  pad_0x002c[0x14];
} K22WmbFileTexInfo;

typedef struct K22WmbTexInfo {
    f32            vecs[2][4];
    f32            mip_scale;
    K22WmbTexture *texture;
    u32            flags;
    f32            anim_a;
    f32            anim_b;
} K22WmbTexInfo;

typedef struct K22WmbFileFaceV2 {
    s16 planenum;
    s16 side;
    s32 firstedge;
    s16 numedges;
    s16 texinfo;
    u8  styles[4];
    s32 lightofs;
} K22WmbFileFaceV2;

typedef struct K22WmbFileFaceV3 {
    u8  pad_0x0000[2];
    s16 side;
    s32 firstedge;
    s16 numedges;
    s16 texinfo;
    u8  lmap_shift_flag;
    u8  lmap_page;
    u8  lmap_x;
    u8  lmap_y;
    s32 lightofs;
    s32 planenum;
} K22WmbFileFaceV3;

typedef struct WmbLoaderK22WmbSurface {
    K22WmbTexInfo *texinfo;
    u32            pad_0x0004[3];
    u32            flags;
    K22WmbPlane   *plane;
    s32            firstedge;
    s32            numedges;
    s32            tex_mins[2];
    s32            extents[2];
    u32            lightmap_x;
    u32            lightmap_y;
    u8            *samples;
    u8            *lightmap_pixels;
    u8             lightmap_shift;
    u8             pad_0x0041[3];
    void          *lightmap_d3dtex;
    u32            pad_0x0048;
} WmbLoaderK22WmbSurface;

typedef struct K22WmbFileLeafV2 {
    s32 contents;
    s32 visofs;
    s16 mins[3];
    s16 maxs[3];
    u16 firstmarksurface;
    u16 nummarksurfaces;
    u8  ambient_level[4];
} K22WmbFileLeafV2;

typedef struct K22WmbFileLeafV3 {
    s32 contents;
    s32 visofs;
    s16 mins[3];
    s16 maxs[3];
    u8  pad_0x0014[8];
    u32 firstmarksurface;
    u32 nummarksurfaces;
} K22WmbFileLeafV3;

typedef struct K22WmbBspLeaf {
    s32   contents;
    u32   pad_0x0004;
    f32   mins[3];
    f32   maxs[3];
    void *parent;
    u8   *vis_ptr;
    void *first_marksurface;
    u32   num_marksurfaces;
    u32   pad_0x0030;
} K22WmbBspLeaf;

typedef struct K22WmbFileNodeV2 {
    s32 planenum;
    s16 children[2];
    s16 mins[3];
    s16 maxs[3];
    u16 firstface;
    u16 numfaces;
} K22WmbFileNodeV2;

typedef struct K22WmbFileNodeV3 {
    s32 planenum;
    u32 pad_0x0004;
    s16 mins[3];
    s16 maxs[3];
    u32 pad_0x0014;
    s32 children[2];
    u32 firstface;
    u32 numfaces;
} K22WmbFileNodeV3;

typedef struct WmbLoaderK22WmbBspNode {
    s32                   contents;
    u32                   pad_0x0004;
    f32                   mins[3];
    f32                   maxs[3];
    void                 *parent;
    K22WmbPlane          *plane;
    struct WmbLoaderK22WmbBspNode *children[2];
    u32                   firstface;
    u32                   numfaces;
} WmbLoaderK22WmbBspNode;

typedef struct K22RuntimeBspNode {
    s32            plane_index;
    WmbLoaderK22WmbBspNode *node_ptr;
    s32            child_index[2];
} K22RuntimeBspNode;

typedef struct K22WmbFileModelHdr {
    u8  pad_0x0000[0x24];
    s32 hull0_headnode;
    s32 headnode[3];
    u8  pad_0x0034[0x0C];
    s32 hull_mins[3][3];
    u8  pad_0x0064[0x0C];
    s32 hull_maxs[3][3];
    s32 visleafs;
    u8  pad_0x0098[8];
} K22WmbFileModelHdr;

typedef struct K22WmbHull {
    s32 first_clipnode;
    s32 last_clipnode;
    f32 mins[3];
    f32 maxs[3];
    u8  is_point_hull;
    u8  pad_0x0021[11];
} K22WmbHull;

typedef struct K22WmbLevelData {
    u8                  pad_0x0000[8];
    s32                 num_entities;
    u8                  pad_0x000c[0x1C];
    s32                 num_planes;
    K22WmbPlane        *planes;
    s32                 num_nodes;
    K22WmbBspLeaf      *leaves_as_nodes;
    s32                 num_vertices;
    K22Vec3f           *vertices;
    u32                 pad_0x0040;
    s32                 num_edges;
    WmbLoaderK22WmbEdge         *edges;
    s32                 num_bsp_nodes;
    WmbLoaderK22WmbBspNode      *bsp_nodes;
    s32                 num_texinfo;
    K22WmbTexInfo      *texinfo;
    s32                 num_surfaces;
    WmbLoaderK22WmbSurface      *surfaces;
    s32                 num_surfedges;
    s32                *surfedges;
    s32                 num_clip_hulls;
    u32                 pad_0x0070[2];
    void               *marksurfaces;
    K22RuntimeBspNode  *runtime_nodes;
    K22WmbPlane        *runtime_planes;
    s32                 hull0_headnode;
    s32                 last_bsp_node_index;
    u32                 runtime_reserved[6];
    u32                 pad_0x00a4[3];
    union {
        K22WmbHull      hulls[3];
        struct {
            u8              pad_0x0000[0x7C];
            s32             num_textures;
            K22WmbTexture **textures;
        } tex;
    } hull_tex;
    u8                 *visdata;
    u8                 *lightdata_v3;
    u8                 *lightmap_atlas_pixels;
    void              **lightmap_d3d_textures;
    s32                 lightmap_bytespp;
    u32                 pad_0x0148;
} K22WmbLevelData;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22WmbFileHdr) == 0x8C, "K22WmbFileHdr must be 0x8C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbEmptyLevelBuf) == 0x23C, "K22WmbEmptyLevelBuf must be 0x23C bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbEmptyLevelBuf, sky_ambient) == 0x174, "K22WmbEmptyLevelBuf.sky_ambient mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbEmptyLevelBuf, start_pan) == 0x214, "K22WmbEmptyLevelBuf.start_pan mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbPaletteLump, fog_colors) == 0x2C310, "K22WmbPaletteLump.fog_colors mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbPlane) == 0x28, "K22WmbPlane must be 0x28 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbTexInfo) == 0x34, "K22WmbTexInfo must be 0x34 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(WmbLoaderK22WmbSurface) == 0x4C, "K22WmbSurface must be 0x4C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbBspLeaf) == 0x34, "K22WmbBspLeaf must be 0x34 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(WmbLoaderK22WmbBspNode) == 0x38, "K22WmbBspNode must be 0x38 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22RuntimeBspNode) == 0x10, "K22RuntimeBspNode must be 0x10 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbFileModelHdr) == 0xA0, "K22WmbFileModelHdr must be 0xA0 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbHull) == 0x2C, "K22WmbHull must be 0x2C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbLevelData) == 0x14C, "K22WmbLevelData must be 0x14C bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbLevelData, hull_tex) == 0xB0, "K22WmbLevelData.hull_tex mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbLevelData, visdata) == 0x134, "K22WmbLevelData.visdata mismatch");

extern u32 g_render_fog_packed[4];

/* Module functions */
void CAssetLoader_ConvertBspNodePointersToIndices(WmbLoaderK22WmbBspNode *node, K22RuntimeBspNode *out_entry);
void CAssetLoader_LinkAnimatedWmbTextureSequences(void);
void CAssetLoader_BuildBspRuntimeNodeTable(void);
void CAssetLoader_ConstructEmptyWmbLevel(char *level_name_out, const char *sky_name);
u32  CAssetLoader_CalcSurfaceLightmapExtents(WmbLoaderK22WmbSurface *surface);
void CAssetLoader_LoadWmbFacesAndBuildSurfaces(const K22WmbLumpRef *lump);
void CAssetLoader_LoadWmbLightingAndSunColors(const K22WmbLumpRef *lump);
void CAssetLoader_LoadWmbLevelBspFile(K22AssetDesc *asset, const void *file_data);
void CAssetLoader_LoadWmbVisDataLump(const K22WmbLumpRef *lump);
void CAssetLoader_LoadWmbSurfedgesLump(const K22WmbLumpRef *lump);
void CAssetLoader_LoadWmbEdgesLump(const K22WmbLumpRef *lump);
void CAssetLoader_LoadWmbPlanesLump(const K22WmbLumpRef *lump);
void CAssetLoader_LoadWmbCollisionHullsHeader(const K22WmbLumpRef *lump);
void CAssetLoader_LoadWmbLightmapPages(const K22WmbLumpRef *lump);
void CAssetLoader_LoadWmbTexInfoVectors(const K22WmbLumpRef *lump);
void CAssetLoader_LoadWmbBspLeaves(const K22WmbLumpRef *lump);
void CAssetLoader_LoadWmbBspNodes(const K22WmbLumpRef *lump);
void CAssetLoader_LoadWmbVertexArrayAndBounds(const K22WmbLumpRef *lump);

/* Cross-module engine functions */
f32  CAssetLoader_ProjectVertexOntoTexVector(const K22Vec3f *vert, const f32 *texvec);
void Acknex_LinkBspTreeNodeParents(WmbLoaderK22WmbBspNode *node, WmbLoaderK22WmbBspNode *parent);
void Acknex_SetEngineColorPalette(void *palette);
void Acknex_LoadWmbVertexLump(const K22WmbLumpRef *lump);
void Acknex_LoadWmbPolyIndexLump(const K22WmbLumpRef *lump);
void CWorldEntityMgr_LoadWmbObjectListEntitiesLightsPaths(const K22WmbLumpRef *lump);
void CWorldEntityMgr_LoadWmbTexturesAndLightmaps(const K22WmbLumpRef *lump);
void CBspCollisionTree_UnpackPalettedTexturePixels(const K22WmbLumpRef *lump);
void CWorldEntityMgr_InitSurfaceLightmaps(void);
void CWorldEntityMgr_BuildLightmapAtlases(void);
void CWorldEntityMgr_UploadLightmapTextures(void);

#endif /* K22_VFS_WMB_LOADER_H */
