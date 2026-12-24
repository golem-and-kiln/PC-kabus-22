#ifndef K22_COLLISION_BSP_TREE_CORE_H
#define K22_COLLISION_BSP_TREE_CORE_H

/* =========================================================================
 * BSP Collision Hull Queries, Triangle Ray Intersection, KD-Tree & Gamma LUT
 * ========================================================================= */

#include "collision/bsp_tree_ops.h"
#include "types/collision.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_STDCALL __stdcall
#else
#define K22_STDCALL
#endif

#define K22_BSP_SECTOR_NODE_COUNT       64
#define K22_BSP_KDTREE_MAX_DEPTH        5
#define K22_BSP_PLANE_EPSILON           0.03125f
#define K22_BSP_TRI_MIN_DENOM           (-0.001)
#define K22_BSP_TRI_BARY_MIN            (-0.01)
#define K22_BSP_TRI_BARY_MAX            1.01
#define K22_BSP_HIT_FRACTION_SCALE      0.999
#define K22_BSP_TERRAIN_INF_Z           99999.0f
#define K22_BSP_SOLID_MASK_BASE         0xFFFFFFFDU

#define K22_BSP_TRACE_MODE_ENTITY_OFFS  0x00002000U
#define K22_BSP_TRACE_MODE_BITS_MASK    0x00000003U
#define K22_BSP_TRACE_PASSABLE_BIT      0x00000004U

#define K22_BSP_HIT_ALL_SOLID_BIT       0x00000001U
#define K22_BSP_HIT_START_SOLID_BIT     0x00000002U
#define K22_BSP_HIT_SOLID_BIT           0x00000004U
#define K22_BSP_HIT_START_PASSABLE_BIT  0x00000010U
#define K22_BSP_HIT_ENTITY_BIT          0x00000020U
#define K22_BSP_HIT_EXTRA_PASSABLE_BIT  0x00000040U
#define K22_BSP_HIT_PASSABLE_EX_BIT     0x00000080U
#define K22_BSP_HIT_ANY_SOLID_MASK      0x00000006U
#define K22_BSP_HIT_INIT_PASSABLE_MASK  0x00000012U
#define K22_BSP_HIT_CLEAR_SOLID_MASK    0xFFFFFFFAU

#define K22_BSP_ASSET_TERRAIN_FLAG      0x80U
#define K22_BSP_ASSET_BOX_HULL_MASK     0x60U
#define K22_BSP_ASSET_WMB_FLAG          0x10U
#define K22_BSP_ENTITY_PASSABLE_FLAG    0x0200U
#define K22_BSP_ENTITY_SURFACE_FLAG     0x0090U
#define K22_BSP_SURF_SKY_OR_NODRAW      0x0100U
#define K22_BSP_LEAF_MASK_ALL           (-1)
#define K22_BSP_CONTENTS_EMPTY_NODE     (-256)
#define K22_BSP_CONTENTS_SOLID_NODE     (-128)
#define K22_BSP_CONTENTS_PASSABLE_NODE  (-126)

#define K22_BSP_BONE_TYPE_ATTACHED      3
#define K22_BSP_GAMMA_RAMP_LEN          256
#define K22_BSP_PALETTE_BYTES           0x0300U
#define K22_BSP_D3D_GAMMA_ENABLE_BIT    0x00000001U
#define K22_BSP_D3D_GAMMA_HW_BIT        0x00000020U
#define K22_BSP_D3D_GAMMA_ALT_BIT       0x00000008U

#define K22_RGB565_RED_STEPS            32
#define K22_RGB565_GREEN_STEPS          64
#define K22_RGB565_BLUE_STEPS           32
#define K22_RGB555_CHANNEL_STEPS        32
#define K22_RGB565_GREEN_SHIFT_MASK     0xFCU
#define K22_RGB565_RED_SHIFT_MASK       0xFFF8U
#define K22_RGB565_LOW3_MASK            0x07U
#define K22_RGB565_GREEN_EXTRACT_MASK   0xF8U
#define K22_BSP_PAL_HIGH3_MASK          0xE0U
#define K22_BSP_PAL_HIGH6_MASK          0xFCU
#define K22_BSP_SHIFT_MASK_5BIT         0x1FU

#pragma pack(push, 4)

typedef struct K22BspAssetHeader {
    char  name[32];
    u32   flags;
    u32   pad_0x24[3];
    void *model_data;
    s32   num_frames;
} K22BspAssetHeader;

typedef struct K22BspBoneEntry {
    u32      pad_0x00;
    s32      type;
    u32      pad_0x08[3];
    K22Mat4x4 world_mat;
    u8       pad_0x54[0x40];
} K22BspBoneEntry;

typedef struct K22BspEntityBoneHolder {
    u8              pad_0x000[0x590];
    K22BspBoneEntry *bones;
} K22BspEntityBoneHolder;

typedef struct K22BspNodeTransformPair {
    K22Vec3f pos;
    K22Vec3f normal;
    s32      bone_index;
} K22BspNodeTransformPair;

typedef struct K22BspSampledRgb {
    u8 red;
    u8 green;
    u8 blue;
    u8 pad_0x03;
} K22BspSampledRgb;

typedef struct K22BspHullTree {
    K22BspClipNode  *nodes;
    K22BspClipPlane *planes;
    s32              first_clipnode;
    s32              last_clipnode;
    u8               pad_0x10[0x18];
    s32              is_box_hull;
} K22BspHullTree;

typedef struct K22BspTraceGlobalBlock {
    f32                   fraction;
    K22Vec3f              hit_pos;
    K22Vec3f              end_pos;
    K22Plane              hit_plane;
    K22BspColliderEntity *hit_entity;
    WmbLoaderK22WmbBspNode        *hit_node;
    u32                   hit_flags;
    f32                   hull_mins[3];
    f32                   hull_maxs[3];
    s32                   solid_mask;
    K22BspHullTree        box_hull_tree;
} K22BspTraceGlobalBlock;

typedef struct K22BspTerrainVertex {
    K22Vec3f pos;
    f32      pad_0x0c[5];
} K22BspTerrainVertex;

typedef struct K22BspTerrainGridInfo {
    u8  pad_0x00[0x3C];
    s32 row_vertex_count;
    s32 max_row_offset;
} K22BspTerrainGridInfo;

typedef struct K22BspTerrainTri {
    u16 indices[3];
    u8  pad_0x06[0x1A];
} K22BspTerrainTri;

typedef struct K22BspTerrainHeader {
    s32 grid_info_offset;
    s32 verts_offset;
    u32 pad_0x08;
    s32 frame_stride;
    u32 pad_0x10[6];
    s32 cols;
    s32 rows;
    u32 pad_0x30;
    s32 tris_offset;
} K22BspTerrainHeader;

typedef struct K22BspOffsetStateEnt {
    u8  pad_0x00[0x64];
    u32 mode_flags;
    u8  pad_0x68[0x08];
    s32 offset_z_fixed;
} K22BspOffsetStateEnt;

typedef struct K22BspVarVectorPtr {
    s32 x;
    s32 y;
    s32 z;
} K22BspVarVectorPtr;

typedef struct K22BspLevelBoundsHolder {
    u8       pad_0x00[0x38];
    K22Vec3f mins;
    K22Vec3f maxs;
} K22BspLevelBoundsHolder;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22BspAssetHeader) == 0x38, "K22BspAssetHeader must be 0x38 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspAssetHeader, model_data) == 0x30, "K22BspAssetHeader.model_data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspAssetHeader, num_frames) == 0x34, "K22BspAssetHeader.num_frames mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22BspBoneEntry) == 0x94, "K22BspBoneEntry must be 0x94 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspBoneEntry, world_mat) == 0x14, "K22BspBoneEntry.world_mat mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspEntityBoneHolder, bones) == 0x590, "K22BspEntityBoneHolder.bones mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspNodeTransformPair, bone_index) == 0x18, "K22BspNodeTransformPair.bone_index mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22BspHullTree) == 0x2C, "K22BspHullTree must be 0x2C bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspHullTree, first_clipnode) == 0x08, "K22BspHullTree.first_clipnode mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspHullTree, last_clipnode) == 0x0C, "K22BspHullTree.last_clipnode mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspHullTree, is_box_hull) == 0x28, "K22BspHullTree.is_box_hull mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22BspTraceGlobalBlock) == 0x80, "K22BspTraceGlobalBlock must be 0x80 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTraceGlobalBlock, hit_flags) == 0x34, "K22BspTraceGlobalBlock.hit_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTraceGlobalBlock, solid_mask) == 0x50, "K22BspTraceGlobalBlock.solid_mask mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTraceGlobalBlock, box_hull_tree) == 0x54, "K22BspTraceGlobalBlock.box_hull_tree mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22BspTerrainVertex) == 0x20, "K22BspTerrainVertex must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22BspTerrainTri) == 0x20, "K22BspTerrainTri must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTerrainGridInfo, max_row_offset) == 0x40, "K22BspTerrainGridInfo.max_row_offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspTerrainHeader, tris_offset) == 0x34, "K22BspTerrainHeader.tris_offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspOffsetStateEnt, offset_z_fixed) == 0x70, "K22BspOffsetStateEnt.offset_z_fixed mismatch");

/* Cross-module globals & prototypes present in config/symbol_addrs.txt */
extern s32              g_level_render_ready;

void             Acknex_DrawDispatch_DrawLine(const AcknexTypesVECTOR *src_vec, K22Vec3f *dst_vec);
void            *Acknex_FileLoadImpl(const char *filename, u32 *size_out, void *dst_buf, s32 report_errors);
void            *Acknex_EngineAllocAligned(u32 size_bytes);
void             CMath_VecCrossProduct(const K22Vec3f *vec_a, const K22Vec3f *vec_b, K22Vec3f *out_cross);
void             CMath_VecNormalize(K22Vec3f *vec);
void             CWorldEntityMgr_UpdateEntityCollisionBounds(K22BspColliderEntity *entity, K22Vec3f *vec_a, K22Vec3f *vec_b);
K22Vec3f *K22_STDCALL mw_proc_0047ca34(K22Vec3f *out_vec, const K22Vec3f *in_vec, const K22Mat4x4 *mat);
K22Vec3f *K22_STDCALL mw_proc_0047cb47(K22Vec3f *out_vec, const K22Vec3f *in_vec, const K22Mat4x4 *mat);

/* Module functions (17) */
s32               CBspCollisionTree_ClampEntityFrameIndex(const K22BspColliderEntity *entity);
void K22_THISCALL CBspCollisionTree_TransformNodeByEntity(K22BspNodeTransformPair *node_pair);
void              CBspCollisionTree_TransformVectorByMatrix3x3(const K22Vec3f *in_vec, const K22Mat3x3 *mat, K22Vec3f *out_vec);
void K22_FASTCALL CBspCollisionTree_CalcBoundingRadius(K22Vec3f *vec);
f32               CBspCollisionTree_ComputePlaneBoxOffset(const K22BspClipPlane *plane);
s32 K22_FASTCALL  CBspCollisionTree_TestPointContents(CBspCollisionTree *tree, s32 node_idx, const K22Vec3f *point);
s32 K22_FASTCALL  CBspCollisionTree_TestBoxContents(CBspCollisionTree *tree, s32 node_idx, const K22Vec3f *point);
u8 K22_FASTCALL   CBspCollisionTree_TraceSegmentAgainstBspHull(s32 node_idx, const K22Vec3f *start_pos, f32 start_frac, f32 end_frac, const K22Vec3f *end_pos);
f32 K22_FASTCALL  CBspCollisionTree_IntersectRayCollisionTriangle(const K22Vec3f *tri_verts, const K22Vec3f *ray_origin, const K22Vec3f *ray_dir);
K22BspSectorNode *CBspCollisionTree_BuildKdTreeRecursive(s32 depth, const K22Vec3f *mins, const K22Vec3f *maxs);
void              CBspCollisionTree_InitLevelCollisionTree(void);
u32 K22_FASTCALL  CBspCollisionTree_SampleHitSurfaceTextureAndPixel(K22WmbLevelData *bsp_data, WmbLoaderK22WmbBspNode *leaf_node, const K22Vec3f *hit_pos);
K22BspTraceResult *CBspCollisionTree_TraceBoxAgainstSingleEntity(
    K22BspTraceResult *out_result,
    const K22BspColliderEntity *entity,
    const K22Vec3f *start_pos,
    const K22Vec3f *end_pos,
    const K22Vec3f *box_mins,
    const K22Vec3f *box_maxs);
void K22_FASTCALL CBspCollisionTree_TraceVerticalSectorTreeEntities(K22BspSectorNode *sector, K22BspTraceBoxContext *context);
void              CBspCollisionTree_GenerateGammaCorrectionRamp(u8 *out_ramp, f32 gamma);
void              CBspCollisionTree_LoadPaletteRawAndBuildGammaTables(void);
void              CBspCollisionTree_RebuildGammaAndRgb565LookupTables(void);

#endif /* K22_COLLISION_BSP_TREE_CORE_H */
