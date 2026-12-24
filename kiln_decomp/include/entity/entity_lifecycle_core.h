#ifndef K22_ENTITY_ENTITY_LIFECYCLE_CORE_H
#define K22_ENTITY_ENTITY_LIFECYCLE_CORE_H

/* =========================================================================
 * World Entity Pool, Lifecycle, WMB Level Object/Texture Loading & Lights
 * ========================================================================= */

#include "engine_globals.h"
#include "vfs/wmb_loader.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_COM_CALL __stdcall
#else
#define K22_COM_CALL
#endif

/* Pool & handle bitmasks */
#define K22_HANDLE_INDEX_MASK             0x000FFFFFU
#define K22_HANDLE_PREFIX_MASK            0xFFF00000U
#define K22_LEVEL_ENTITY_TYPE_TAG         0x63000000U
#define K22_MESH_NODE_TAG_PRIMARY         0x10000000U
#define K22_MESH_NODE_TAG_SECONDARY       0x11000000U

/* Entity & asset lifecycle flags */
#define K22_EFLAG_WORLD_ENTITY            0x00000020
#define K22_EFLAG_NO_RENDER               0x00000040
#define K22_EFLAG_LOADED_RESTORE_MASK     0x00000003
#define K22_EFLAG_INIT_LOAD_MASK          0x00001400
#define K22_ENTITY_DYNLIGHT_ACTIVE        0x00000004U
#define K22_ENTITY_INTERNAL_STATIC_FLAG   0x00000001U
#define K22_ENTITY_FLAG_CAST              0x00800000U
#define K22_ASSET_INIT_COLLIDER_MASK      0x000000F0U
#define K22_ASSET_SPRITE_ORIENT_FLAG      0x00000040U
#define K22_ASSET_POLY_COLLISION_MASK     0x00000090U
#define K22_ENTITY_PAN_MODULUS            0x5A000
#define K22_ENTITY_SKILL_INIT_COUNT       20
#define K22_ENTITY_SYNC_FULL_MODE         3

/* Engine & BSP runtime flags */
#define K22_ENGINE_FLAG_ACTION_LOCAL      0x00000003U
#define K22_ENGINE_FLAG_NO_SND_WARN       0x00000004U
#define K22_ENGINE_FLAG_SKY_CUBE          0x00000010U
#define K22_ENGINE_FLAG_SKY_DOME          0x00000020U
#define K22_BSP_STENCIL_SHADOW_FLAG       0x00001000U
#define K22_RENDER_FREEZE_SNAPSHOT_FLAG   0x00000001
#define K22_RENDER_FREEZE_SERVER_MODE     2

/* Dynamic light slot & D3D9 vertex buffer constants */
#define K22_LIGHT_SLOT_CAST_FLAG          0x00000002U
#define K22_LIGHT_TYPE_SUN                3
#define K22_LIGHT_DEFAULT_EVICT_IDX       7
#define K22_QUAD_VB_ALLOC_BYTES           0x00080004U
#define K22_QUAD_VB_BYTE_SIZE             0x50U
#define K22_QUAD_VB_FVF                   0x44U
#define K22_D3DUSAGE_WRITEONLY            8U
#define K22_D3DPOOL_MANAGED               1U

/* WMB object lump types & constants */
#define K22_WMB_OBJ_POSITION              1
#define K22_WMB_OBJ_LIGHT                 2
#define K22_WMB_OBJ_ENTITY_LEGACY         3
#define K22_WMB_OBJ_SOUND                 4
#define K22_WMB_OBJ_SUN_INFO              5
#define K22_WMB_OBJ_PATH                  6
#define K22_WMB_OBJ_ENTITY_V6             7
#define K22_WMB_SUN_VERSION_MIN           6
#define K22_WMB_SUN_HAS_LMAP_FLAG         0x01U
#define K22_WMB_LMAP_UPLOAD_FLAGS         0x02040000U
#define K22_WMB_LMAP_ATLAS_DIM            256
#define K22_WMB_TEX_MIP_HEADER_BYTES      0x60U
#define K22_WMB_TEX_MIP_SCALE_NUM         0x55U
#define K22_WMB_TEX_NAME_LEN              16
#define K22_WMB_PATH_DEFAULT_SCALE        0x400
#define K22_WMB_ENT_DEFAULT_ALBEDO_F      50.0f
#define K22_WMB_ENT_MAX_SCALE_F           256.0f
#define K22_WMB_EYE_Z_OFFSET_F            16.0f
#define K22_WMB_SND_MAX_FALLOFF_F         100.0f
#define K22_WMB_LEVEL_CLEAR_DWORDS        0xC0
#define K22_WMB_COPY_ACTION_MAX_LEN       0x14
#define K22_WMB_COPY_FILENAME_MAX_LEN     0x21
#define K22_WMB_COPY_LEVELNAME_MAX_LEN    0x20
#define K22_LOAD_MODE_LEVEL_WMB           4
#define K22_TIMER_CMD_RESET               5

#define K22_ERR_LEVEL_LOAD_FAIL           0x044C
#define K22_ERR_ACTION_NOT_FOUND          0x0528
#define K22_ERR_SOUND_LOAD_FAIL           0x0547

#pragma pack(push, 4)

typedef struct K22PoolNode {
    s32                 index;
    struct K22PoolNode *next;
} K22PoolNode;

typedef struct K22ObjectPoolMgr {
    K22PoolNode *free_list_head;
    K22PoolNode *active_list_head;
    u8          *pool_base;
    u8          *pool_end;
    s32          active_count;
    s32          capacity;
    s32          stride;
    void       **handle_table;
} K22ObjectPoolMgr;

typedef struct K22MediaStreamNode {
    u32                        handle;
    struct K22MediaStreamNode *next;
    u32                        reserved_08;
    u32                        reserved_0c;
    void                      *sound_sample;
} K22MediaStreamNode;

typedef struct K22MeshBufferNode {
    u32                       handle;
    struct K22MeshBufferNode *next;
    u32                       reserved_08;
    void                     *resource;
} K22MeshBufferNode;

typedef struct EntityLifecycleCoreK22SilhouetteEdge {
    s16 v0;
    s16 v1;
} EntityLifecycleCoreK22SilhouetteEdge;

typedef struct K22LightSlot {
    AcknexTypesENTITY *entity;
    u8      pad_0x04[8];
    f32     timestamp;
    u8      pad_0x10[16];
    u32     flags;
    s32     light_type;
    f32     diffuse_r;
    f32     diffuse_g;
    f32     diffuse_b;
    f32     diffuse_a;
    f32     specular_r;
    f32     specular_g;
    f32     specular_b;
    f32     specular_a;
    u8      pad_0x48[0x54];
} K22LightSlot;

typedef struct K22EntityD3dDevice9 K22EntityD3dDevice9;
typedef struct K22EntityD3dDevice9Vtbl {
    void *reserved_00[26];
    s32  (K22_COM_CALL *CreateVertexBuffer)(
        K22EntityD3dDevice9 *self,
        u32 length,
        u32 usage,
        u32 fvf,
        u32 pool,
        void **out_vb,
        void *shared_handle
    );
    void *reserved_6c[26];
    s32  (K22_COM_CALL *LightEnable)(
        K22EntityD3dDevice9 *self,
        u32 index,
        s32 enable
    );
} K22EntityD3dDevice9Vtbl;

struct K22EntityD3dDevice9 {
    const K22EntityD3dDevice9Vtbl *lpVtbl;
};

typedef struct K22EntityState {
    AcknexTypesENTITY        base;
    u8            pad_0x258[0x18];
    s32           path_offset;
    AcknexTypesENTITY       *parent;
    u8            pad_0x278[0x18C];
    u8            snapshot_c_body[0x54];
    u8            pad_0x458[0x18];
    AcknexTypesMATERIAL     *snapshot_c_material;
    var           snapshot_c_intern1[3];
    s32           snapshot_c_flags2;
    char         *snapshot_c_attachname;
    K22AssetDesc *asset;
    u32           render_slot[2];
    u8            pad_0x494[0xF0];
    u32           internal_flags;
    u8            pad_0x588[0x98];
} K22EntityState;

typedef struct K22WmbPosition {
    s32 type;
    f32 x;
    f32 y;
    f32 z;
    f32 pan;
    f32 tilt;
    f32 roll;
    u8  pad_0x1c[0x1C];
} K22WmbPosition;

typedef struct K22WmbLight {
    u32 words[9];
} K22WmbLight;

typedef struct K22WmbSound {
    f32   x;
    f32   y;
    f32   z;
    f32   range;
    f32   volume;
    u32   unused_14;
    f32   inv_range_pct;
    f32   flags_f;
    u32   flags_raw;
    u32   unused_24;
    void *sound;
    u32   unused_2c;
} K22WmbSound;

typedef struct K22WmbPathPoint {
    var x;
    var y;
    var z;
} K22WmbPathPoint;

typedef struct K22WmbPathNode {
    var skill[6];
} K22WmbPathNode;

typedef struct K22WmbPathEdge {
    s32 from_node;
    s32 to_node;
    var length;
    var weight;
    var scale;
    var skill;
} K22WmbPathEdge;

typedef struct K22WmbPath {
    u32              pad_0x00;
    char             name[20];
    s32              num_points;
    K22WmbPathPoint *points;
    K22WmbPathNode  *nodes;
    K22WmbPathEdge  *edges;
    s32              num_edges;
} K22WmbPath;

typedef struct K22PathNodeRef {
    K22WmbPathPoint *point_ptr;
    u32              reserved_04;
    K22WmbPath      *path;
    s32              point_index;
} K22PathNodeRef;

typedef struct K22WmbTexHeader {
    char                    name[16];
    s32                     width;
    s32                     height;
    s32                     bytespp;
    u32                     flags;
    s32                     mip_start;
    s32                     mip_offsets[4];
    void                   *mip_d3dtex[4];
    s32                     anim_total;
    s32                     anim_min;
    s32                     anim_max;
    s32                     reserved_0x50;
    struct K22WmbTexHeader *anim_next;
    s32                     reserved_0x58;
    AcknexTypesMATERIAL               *material;
} K22WmbTexHeader;

typedef struct K22WmbFileTexEntry {
    char name[16];
    s32  width;
    s32  height;
    s32  mip_offsets[4];
} K22WmbFileTexEntry;

typedef struct K22WmbWorldHeader {
    s32                  num_positions;
    K22WmbPosition      *positions;
    s32                  num_entities;
    void                *entities;
    s32                  num_lights;
    K22WmbLight         *lights;
    s32                  num_sounds;
    K22WmbSound         *sounds;
    s32                  num_paths;
    K22WmbPath          *paths;
    u8                   pad_0x028[0x104];
    s32                  num_textures;
    K22WmbTexHeader    **textures;
    u8                   pad_0x134[0x14];
    s32                  lightmap_bytespp;
} K22WmbWorldHeader;

#pragma pack(pop)

#pragma pack(push, 1)

typedef struct K22WmbEntityRecord {
    AcknexTypesENTITY  *entity;
    K22Vec3f pos;
    K22Vec3f ang;
    K22Vec3f scale;
    char     name[20];
    u8       pad_0x3c[13];
    char     filename[33];
    char     action[20];
    u8       pad_0x7e[14];
    f32      skills[20];
    s32      flags;
    f32      ambient;
    f32      albedo;
    s32      path_idx;
    s32      parent_idx;
    u8       pad_0xf0[0x84];
} K22WmbEntityRecord;

typedef struct K22WmbFileEntityV3 {
    u32  header_words[10];
    char name[20];
    char legacy_file_head[12];
    char legacy_file_nul;
    char legacy_action[20];
    u8   pad_0x5d[3];
    f32  legacy_skills[8];
    s32  flags;
    f32  ambient;
} K22WmbFileEntityV3;

typedef struct K22WmbFileSound {
    u32 obj_type;
    f32 pos[3];
    f32 range;
    f32 volume;
    u32 unused_18;
    s32 flags_int;
    u32 flags_raw;
    char filename[1];
} K22WmbFileSound;

typedef struct K22WmbFileSunInfo {
    u32 obj_type;
    u32 pad_0x04[3];
    f32 sun_azimuth;
    f32 sun_elevation;
    u8  sun_flags;
    u8  pad_0x19[7];
    u8  lightmap_bytespp;
} K22WmbFileSunInfo;

typedef struct K22WmbFilePath {
    u32  obj_type;
    char name[20];
    f32  point_count_f;
    u8   pad_0x1c[12];
    s32  raw_count;
    f32  values[1];
} K22WmbFilePath;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22ObjectPoolMgr) == 0x20, "K22ObjectPoolMgr must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22MeshBufferNode) == 0x10, "K22MeshBufferNode must be 0x10 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(EntityLifecycleCoreK22SilhouetteEdge) == 4, "K22SilhouetteEdge must be 4 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22LightSlot) == 0x9C, "K22LightSlot must be 0x9C bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityD3dDevice9Vtbl, CreateVertexBuffer) == 0x68, "CreateVertexBuffer offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityD3dDevice9Vtbl, LightEnable) == 0xD4, "LightEnable offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityState, path_offset) == 0x270, "K22EntityState.path_offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityState, parent) == 0x274, "K22EntityState.parent mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityState, snapshot_c_body) == 0x404, "K22EntityState.snapshot_c_body mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityState, snapshot_c_material) == 0x470, "K22EntityState.snapshot_c_material mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityState, asset) == 0x488, "K22EntityState.asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityState, render_slot) == 0x48C, "K22EntityState.render_slot mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityState, internal_flags) == 0x584, "K22EntityState.internal_flags mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22EntityState) == 0x620, "K22EntityState must be 0x620 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbPosition) == 0x38, "K22WmbPosition must be 0x38 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbLight) == 0x24, "K22WmbLight must be 0x24 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbSound) == 0x30, "K22WmbSound must be 0x30 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbPath) == 0x2C, "K22WmbPath must be 0x2C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22PathNodeRef) == 0x10, "K22PathNodeRef must be 0x10 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbTexHeader) == 0x60, "K22WmbTexHeader must be 0x60 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbFileTexEntry) == 0x28, "K22WmbFileTexEntry must be 0x28 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbWorldHeader) == 0x14C, "K22WmbWorldHeader must be 0x14C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbEntityRecord) == 0x174, "K22WmbEntityRecord must be 0x174 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbEntityRecord, filename) == 0x49, "K22WmbEntityRecord.filename mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbEntityRecord, action) == 0x6A, "K22WmbEntityRecord.action mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbEntityRecord, skills) == 0x8C, "K22WmbEntityRecord.skills mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbEntityRecord, path_idx) == 0xE8, "K22WmbEntityRecord.path_idx mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbEntityRecord, parent_idx) == 0xEC, "K22WmbEntityRecord.parent_idx mismatch");

/* Shared engine globals defined in render/view_render.c */
extern K22View *g_view_list_head;
extern s32      g_render_freeze_flag;
extern s32      g_level_render_ready;
extern s32      g_audio_devices_active;
extern f64      g_sim_clock_seconds;
extern K22Vec3f g_view_eye_pos;
extern K22Vec3f g_view_eye_dir;

/* Module functions */
AcknexTypesENTITY            *CWorldEntityMgr_AllocatePoolNode(void *pool_mgr);
AcknexTypesENTITY            *CWorldEntityMgr_AllocateEntityById(void *pool_mgr, u32 entity_id);
void               CWorldEntityMgr_PurgeMarkedEntities(CRenderEngine *engine);
void               CWorldEntityMgr_AddOrRemoveSilhouetteEdge(EntityLifecycleCoreK22SilhouetteEdge *edges, u32 *edge_count, s16 vert_a, s16 vert_b);
K22LightSlot      *CWorldEntityMgr_FindOrAllocEntityMaterialSlot(AcknexTypesENTITY *entity);
void               CWorldEntityMgr_ResetParticlePoolAndCount(void);
K22MeshBufferNode *CWorldEntityMgr_CreateMeshBufferLinkNode(void *resource, s32 is_secondary);
void               CWorldEntityMgr_LoadWmbTexturesAndLightmaps(const K22WmbLumpRef *lump);
void               CWorldEntityMgr_LoadWmbObjectListEntitiesLightsPaths(const K22WmbLumpRef *lump);
void               CWorldEntityMgr_LoadLevelAndRestartSubsystems(const char *level_name);
void               CWorldEntityMgr_RemoveEntity(K22MediaStreamNode *node);
AcknexTypesENTITY            *CWorldEntityMgr_CreateEntityInstance(
    const char *model_name,
    const AcknexTypesVECTOR *pos,
    void *action_fn,
    s32 client_id,
    s32 is_local,
    s32 eflags
);
void               CWorldEntityMgr_InitLoadedEntity(AcknexTypesENTITY *entity);
AcknexTypesENTITY            *CWorldEntityMgr_CreateWorldOrSkyEntity(
    K22WmbEntityRecord *wmb_ent,
    AcknexTypesENTITY *parent_ent,
    u32 client_id
);
void               CWorldEntityMgr_Thunk_RemoveEntity(void);
void               CWorldEntityMgr_UnloadAllEntities(void);
void               CWorldEntityMgr_CreateQuadVertexBuffer(void *d3d_device_ptr);
void               CWorldEntityMgr_UploadLightmapTextures(void);

/* Cross-module engine prototypes */
void   *Acknex_EngineAllocAligned(u32 size_bytes);
void    Acknex_InsertTextureDescriptor(void *node, void **list_head, u32 type_tag);
AcknexTypesMATERIAL *Acknex_FindMaterialByName(const char *name);
u32     Acknex_SndCreateImpl(const char *filename);
f32     Acknex_TimerImpl(s32 timer_cmd);
var     AcknexApi_VecDist(const AcknexTypesVECTOR *vec_a, const AcknexTypesVECTOR *vec_b);
void    CAudioMgr_ReleaseLoadedSoundSampleIfValid(void *sample);
void   *CAudioMgr_ValidateAndResolveSoundHandle(void *sample);
void    CBspCollisionTree_InitLevelCollisionTree(void);
void    CBspCollisionTree_InitializeBoundingBoxCollisionTree(void);
void    CCScriptVM_DestroyEntity(AcknexTypesENTITY *entity, s32 skip_unlink);
u32     CCScriptVM_IsEntityRenderable(const AcknexTypesENTITY *entity);
u32     CCScriptVM_TriggerEntityEventWithContext(void *callback, s32 first_arg, s32 second_arg, s32 event_type);
u32     CCScriptVM_WaitTicksWithContext(void *func, AcknexTypesENTITY *my_entity, AcknexTypesENTITY *you_entity);
void    CMath_GenerateRandomVector(const K22Vec3f *src_vec, AcknexTypesVECTOR *dst_vec);
void    CParticlePoolMgr_AllocAndInitParticlePool(void);
void    CParticlePoolMgr_ResetParticlePoolSlots(CParticlePoolMgr *pool);
void    CPhysicsOde_InitializePhysicsWorld(void);
void    CPhysicsOde_RegisterEntityCollider(AcknexTypesENTITY *entity);
void    CPhysicsOde_ShutdownPhysicsWorld(void);
void    CRenderEngine_ClearAllDynamicLights(void);
void    CRenderEngine_ResetDynamicBufferPosition(s32 buffer_pos);
void    CRenderEngine_ResetRenderCounters(void);
void   *CScriptCompiler_FindScriptFunctionByName(const char *name);
void    CWorldEntityMgr_AllocNetSyncBuffers(s32 max_entities);
void    CWorldEntityMgr_AttachEntityToParent(AcknexTypesENTITY *entity, AcknexTypesENTITY *parent);
void    CWorldEntityMgr_ClearDynamicTextures(void);
void    CWorldEntityMgr_LinkEntity(AcknexTypesENTITY *entity);
void   *CWorldEntityMgr_LinkEntityToBsp(AcknexTypesENTITY *entity);
K22AssetDesc *CWorldEntityMgr_LoadModelAssetWithLODs(const char *filename, u32 load_flags);
void    CWorldEntityMgr_ReleaseAttachedResource(void *node);
void    CWorldEntityMgr_ReleaseLevelMediaInterface(void);
void    CWorldEntityMgr_ResetAllEntityPhysics(void);
void    CWorldEntityMgr_ResetEntityLookupTable(void);
void    CWorldEntityMgr_ResetPhysicsState(void);
void    CWorldEntityMgr_SyncEntityAssetAndStateChanges(AcknexTypesENTITY *entity, s32 sync_mode);
void    crt_proc_005b86da(char *str);

#endif /* K22_ENTITY_ENTITY_LIFECYCLE_CORE_H */
