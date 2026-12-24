#ifndef K22_ENTITY_ENTITY_SPATIAL_CORE_H
#define K22_ENTITY_ENTITY_SPATIAL_CORE_H

/* =========================================================================
 * Entity BSP PVS, Bounding Hulls, Frustum/Pass Dispatch & Subview Helpers
 * ========================================================================= */

#include "engine_globals.h"
#include "entity/entity_state_core.h"

#define K22_BSP_REGION_ELEM_A_BYTES       36
#define K22_BSP_REGION_ELEM_B_BYTES       24
#define K22_BSP_COLLISION_HEADER_BYTES    4

#define K22_LEAF_PVS_OVERFLOW             0xFFU
#define K22_LEAF_PVS_MAX                  0x40U
#define K22_BSP_CONTENTS_SOLID            (-128)
#define K22_PLANE_AXIAL_LIMIT             3
#define K22_PLANE_SIGNBIT_X               0x01U
#define K22_PLANE_SIGNBIT_Y               0x02U
#define K22_PLANE_SIGNBIT_Z               0x04U
#define K22_PLANE_SIGNBITS_MAX            7U
#define K22_BOX_PLANE_FRONT               0x01U
#define K22_BOX_PLANE_BACK                0x02U
#define K22_BOX_PLANE_BOTH                0x03U

#define K22_BSP_PVS_DIST_EPSILON          8.0f
#define K22_SWEPT_BOUNDS_PAD              1.0f
#define K22_LEAF_RAY_PLANE_EPSILON        1.0f

#define K22_ASSET_TYPE_WMB                0x10U
#define K22_ASSET_TYPE_MODEL              0x20U
#define K22_ASSET_TYPE_SPRITE             0x40U
#define K22_ASSET_TYPE_TERRAIN            0x80U
#define K22_ASSET_TYPE_MODSPR_MASK        0x60U
#define K22_ASSET_TYPE_MODEL_TERRAIN_MASK 0xA0U
#define K22_ASSET_TYPE_MESH_SCALE_MASK    0xE0U

#define K22_HULL_MODE_MASK                0x03U
#define K22_HULL_MODE_FAT                 0x01U
#define K22_HULL_MODE_NARROW              0x02U
#define K22_HULL_MODE_POLY                0x03U
#define K22_HULL_POLY_THRESHOLD           0x0800
#define K22_HULL_NARROW_SCALE             6.0f
#define K22_HULL_WMB_PAD_XY               32.0f
#define K22_HULL_WMB_PAD_Z                16.0f
#define K22_HULL_MODEL_CLAMP              16.0f

#define K22_EFLAG_ROT_DIRTY               0x00001000
#define K22_FRUSTUM_CULLED                0x10U

#define K22_ENT_IFLAG_IN_BBOX             0x00000080U
#define K22_ENT_IFLAG_SKIP_RENDER         0x00000180U
#define K22_ENT_IFLAG_SHADOW_CAST         0x00040000U
#define K22_ENT_IFLAG_CAST_ONLY           0x00800000U

#define K22_VIEW_FLAG_NOCULL              0x00040000
#define K22_VIEW_FLAG_SKIP_ENTS           0x00080000
#define K22_RENDER_PASS_OPAQUE            1
#define K22_RENDER_PASS_SHADOW            2
#define K22_RENDER_PASS_CAST              3
#define K22_VISENT_PORTAL_INC             0x0400

#pragma pack(push, 4)

typedef struct K22EntityBspRegion {
    u8  pad_0x00[0x18];
    s32 count_a;
    u8  pad_0x1c[0x0C];
    s32 count_b;
    u8  payload[1];
} K22EntityBspRegion;

typedef struct K22EntityBspState {
    u8                  pad_0x00[0x20];
    s32                 region_count;
    K22EntityBspRegion *regions_base;
} K22EntityBspState;

typedef struct K22BspLeafHolder {
    u8             pad_0x00[8];
    K22WmbBspLeaf *leaf;
    u8             pad_0x0c[0x30];
    s32            leaf_index;
} K22BspLeafHolder;

typedef u8 (*K22CompareRecord64Fn)(const K22Record64 *lhs, const K22Record64 *rhs);

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22EntityBspRegion, count_a) == 0x18, "K22EntityBspRegion.count_a mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityBspRegion, count_b) == 0x28, "K22EntityBspRegion.count_b mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityBspRegion, payload) == 0x2C, "K22EntityBspRegion.payload mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityBspState, region_count) == 0x20, "K22EntityBspState.region_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityBspState, regions_base) == 0x24, "K22EntityBspState.regions_base mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspLeafHolder, leaf) == 0x08, "K22BspLeafHolder.leaf mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspLeafHolder, leaf_index) == 0x3C, "K22BspLeafHolder.leaf_index mismatch");

/* Shared globals defined in render/view_render.c (present in symbol_addrs.txt) */
extern K22View *g_active_view;
extern s32      g_level_render_ready;

/* Cross-module prototypes present in symbol_addrs.txt */
void  Acknex_DrawDispatch_DrawLine(const AcknexTypesVECTOR *src_vec, K22Vec3f *dst_vec);
void *Acknex_ResolveActiveEntityLODMesh(void);
void  CWorldEntityMgr_RotateRange64(
    K22Record64 *first,
    K22Record64 *mid,
    K22Record64 *last);
void  CWorldEntityMgr_SetEntityLODState(
    K22EntityRenderState *render_state,
    const WmbLoaderK22WmbBspNode *root_node,
    const K22Vec3f *mins,
    const K22Vec3f *maxs);
void  CWorldEntityMgr_ForwardToPhysicsMgr(K22Vec3f *vec);
void  CWorldEntityMgr_RenderModelEntity(void);
void  CWorldEntityMgr_CalcEntityCameraVector(void);
u32   CWorldEntityMgr_CullEntityFrustum(void);
void  CWorldEntityMgr_UpdateEntityAmbientJitter(void);
void  CRenderEngine_UpdateCollisionBoundingBox(const K22Vec3f *angles_deg);
void  CRenderEngine_TraceEntityFloorHeightAndLight(void);
void  CRenderEngine_OrientClipAndRenderSpriteEntity(void);
u8    CRenderEngine_PrepareModelFrameBoundsAndLOD(void);
void  CRenderEngine_SetupMirrorReflectionClipPlane(void);
void  CRenderEngine_SyncPortalViewPosition(void);
void  CRenderEngine_TransformFrustumPlanesToWorldSpace(void);
s32   CRenderEngine_ComputeEntityAmbientBrightness(void);
void  CRenderEngine_SetupModulatedSingleTexStates(void);
void  CParticlePoolMgr_RenderParticleBatches(void *asset_ptr);
void  CCollisionBsp_SampleBspFaceLightmap(
    K22BspLeafHolder *leaf_holder,
    const void *bsp_data,
    const WmbLoaderK22WmbSurface *surface,
    const K22WmbTexInfo *texinfo,
    s32 u_coord,
    s32 v_coord);

/* Module functions */
s32  CWorldEntityMgr_CalcBspCollisionDataSize(void);
void CWorldEntityMgr_GetEntityBoundingBoxCenter(const K22SpatialEntity *entity, K22Vec3f *out_center);
u32  CWorldEntityMgr_TestEntityLeafVisibility(const u8 *pvs_bitset, const K22EntityRenderState *render_state);
u8  *CWorldEntityMgr_DecompressLeafPvs(const u8 *compressed_pvs, const K22SpatialAssetDesc *level_asset);
void CWorldEntityMgr_ComputeSweptBoxBounds(
    const K22Vec3f *start_pos,
    const K22Vec3f *box_mins,
    const K22Vec3f *box_maxs,
    const K22Vec3f *end_pos,
    K22Vec3f *out_mins,
    K22Vec3f *out_maxs);
u8   CWorldEntityMgr_ClassifyBoxToPlane(
    const K22Vec3f *box_mins,
    const K22Vec3f *box_maxs,
    const K22WmbPlane *plane);
void CWorldEntityMgr_InsertionSort64(K22Record64 *first, K22Record64 *last, K22CompareRecord64Fn cmp);
void CWorldEntityMgr_MergeLeavesPvsForPoint(const K22Vec3f *point, const WmbLoaderK22WmbBspNode *node);
void CWorldEntityMgr_MarkPvsVisibleEntities(void);
void CWorldEntityMgr_FindTouchedBspLeaves(
    K22EntityRenderState *render_state,
    const WmbLoaderK22WmbBspNode *node,
    const K22Vec3f *box_mins,
    const K22Vec3f *box_maxs);
void CWorldEntityMgr_UpdateEntityVisualBoundingBox(K22SpatialEntity *entity);
u8 K22_THISCALL CWorldEntityMgr_TestRayAgainstBspLeafPolygons(
    K22MeshBindingObj *self,
    const K22Vec3f *ray_pos,
    K22BspLeafHolder *leaf_holder);
void CWorldEntityMgr_InitEntityCollisionHullMinMax(K22SpatialEntity *entity);
u8  *CWorldEntityMgr_BuildVisibleLeafBitset(const K22Vec3f *eye_pos);
void CWorldEntityMgr_UpdateEntityCollisionBounds(K22SpatialEntity *entity, K22Vec3f *vec_a, K22Vec3f *vec_b);
void CWorldEntityMgr_UpdateWorldBspTree(K22EntityRenderState *render_state);
void CWorldEntityMgr_RenderVisibleEntitiesByPass(s32 pass_mode);
void CWorldEntityMgr_RenderPortalOrMirrorSubView(void);

#endif /* K22_ENTITY_ENTITY_SPATIAL_CORE_H */
