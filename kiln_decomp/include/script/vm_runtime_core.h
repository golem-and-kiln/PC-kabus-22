#ifndef K22_SCRIPT_VM_RUNTIME_CORE_H
#define K22_SCRIPT_VM_RUNTIME_CORE_H

/* =========================================================================
 * C-Script VM Entity Runtime Helpers, Callback Resolution & Inkey Loop
 * ========================================================================= */

#include "engine_globals.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#else
#define K22_THISCALL
#endif

#define K22_HANDLE_INDEX_MASK              0x000FFFFFU
#define K22_HANDLE_PREFIX_MASK             0xFFF00000U
#define K22_ENTITY_LOCAL_TAG               0x05000000U
#define K22_LEVEL_ENTITY_TYPE_TAG          0x63000000U

#define K22_EFLAG_NO_RENDER                0x00000040
#define K22_EFLAG_DEFAULT                  0x00001000

#define K22_ASSET_MODEL_OR_TERRAIN_MASK    0x000000A0U
#define K22_ASSET_SPRITE_MASK              0x00000040U

#define K22_ENTITY_DYNLIGHT_ACTIVE         0x00000004U
#define K22_ENTITY_ANGLE_DIRTY             0x00000020U

#define K22_ENTITY_DEFAULT_SCALE           ACK_VAR_FROM_INT(1)
#define K22_ENTITY_DEFAULT_FRAME           ACK_VAR_FROM_INT(1)
#define K22_ENTITY_DEFAULT_SKIN            ACK_VAR_FROM_INT(1)
#define K22_ENTITY_DEFAULT_ALPHA           ACK_VAR_FROM_INT(50)
#define K22_ENTITY_DEFAULT_ALBEDO          ACK_VAR_FROM_INT(50)
#define K22_ENTITY_DEFAULT_COLOR           ACK_VAR_FROM_INT(128)

#define K22_JOY_CALLBACK_MAX               12
#define K22_STR_INKEY_EDITING              0x00000001
#define K22_INKEY_MAX_COPY_LEN             8000
#define K22_INKEY_IDLE_RESULT              ACK_VAR_FROM_INT(1)

/* Extended scan codes returned on second ReadInkeyCharFromBuffer() after 0 */
#define K22_SCAN_F1                        0x3B
#define K22_SCAN_F10                       0x44
#define K22_SCAN_HOME                      0x47
#define K22_SCAN_UP                        0x48
#define K22_SCAN_PGUP                      0x49
#define K22_SCAN_LEFT                      0x4B
#define K22_SCAN_RIGHT                     0x4D
#define K22_SCAN_END                       0x4F
#define K22_SCAN_DOWN                      0x50
#define K22_SCAN_PGDN                      0x51
#define K22_SCAN_DELETE                    0x53
#define K22_SCAN_F11                       0x57
#define K22_SCAN_F12                       0x58

#define K22_KEY_BACKSPACE                  0x08
#define K22_KEY_TAB                        0x09
#define K22_KEY_ENTER                      0x0D
#define K22_KEY_ESCAPE                     0x1B

#pragma pack(push, 4)

typedef struct K22EntitySnapshot {
    char  *type;
    AcknexTypesVECTOR pos;
    AcknexTypesANGLE  angle;
    AcknexTypesVECTOR scale;
    s32    flags;
    var    frame;
    var    nextframe;
    var    skin;
    var    ambient;
    var    albedo;
    var    alpha;
    var    lightrange;
    var    blue;
    var    green;
    var    red;
} K22EntitySnapshot;

typedef struct VmRuntimeCoreK22EntityAssetDesc {
    u8  pad_0x00[0x20];
    u32 flags;
    u8  pad_0x24[0x10];
    s32 num_frames;
} VmRuntimeCoreK22EntityAssetDesc;

typedef struct K22VmEntity {
    AcknexTypesENTITY              base;
    u8                  pad_0x258[0xEC];
    K22EntitySnapshot   snapshot_a;
    u8                  pad_0x398[0x18];
    K22EntitySnapshot   snapshot_b;
    K22EntitySnapshot   snapshot_c;
    u8                  pad_0x458[0x30];
    VmRuntimeCoreK22EntityAssetDesc *asset;
    u32                 render_slot[2];
    K22Vec3f            world_pos_f;
    K22Vec3f            world_angles_f;
    K22Vec3f            world_scale_f;
    u8                  pad_0x4B8[0x8C];
    u8                  light_blue;
    u8                  light_green;
    u8                  light_red;
    u8                  pad_0x547;
    u8                  pad_0x548[8];
    s16                 frame_curr;
    s16                 frame_next;
    u32                 pad_0x554;
    f32                 frame_frac;
    u8                  pad_0x55C[0x28];
    u32                 internal_flags;
    u8                  pad_0x588[0x98];
} K22VmEntity;

typedef struct K22VmPtrFixup {
    struct K22VmPtrFixup *next;
    u32                   obj_type;
    u32                   reserved_08;
    void                 *resolved_ptr;
    void                **target_slot;
} K22VmPtrFixup;

typedef struct K22OdeObject K22OdeObject;
typedef struct K22OdeObjectVtbl {
    void (K22_THISCALL *scalar_dtor)(K22OdeObject *self, s32 delete_flags);
} K22OdeObjectVtbl;
struct K22OdeObject {
    const K22OdeObjectVtbl *vptr;
};

typedef struct K22OdeBodyCollider {
    u32           reserved_00;
    K22OdeObject *geom;
    K22OdeObject *body;
    u8            pad_0x0C[0x14];
    void         *broadphase_node;
} K22OdeBodyCollider;

typedef struct K22EntityPoolMgr {
    void   *free_list_head;
    AcknexTypesENTITY *active_list_head;
    void   *pool_base;
    void   *pool_end;
    s32     active_count;
    s32     capacity;
    s32     stride;
    void   *handle_table;
    u32     reserved_20;
    s32     alloc_exhausted;
} K22EntityPoolMgr;

typedef struct K22InkeyString {
    AcknexTypesSTRING base;
    s32    line_count;
    s32    cursor_pos;
} K22InkeyString;

typedef struct K22CallbackVarEntry {
    const char *name;
    u32        *target_var;
} K22CallbackVarEntry;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22EntitySnapshot) == 0x54, "K22EntitySnapshot must be 0x54 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(VmRuntimeCoreK22EntityAssetDesc, flags) == 0x20, "K22EntityAssetDesc.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(VmRuntimeCoreK22EntityAssetDesc, num_frames) == 0x34, "K22EntityAssetDesc.num_frames mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntity, snapshot_a) == 0x344, "K22VmEntity.snapshot_a mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntity, snapshot_b) == 0x3B0, "K22VmEntity.snapshot_b mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntity, snapshot_c) == 0x404, "K22VmEntity.snapshot_c mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntity, asset) == 0x488, "K22VmEntity.asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntity, render_slot) == 0x48C, "K22VmEntity.render_slot mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntity, world_pos_f) == 0x494, "K22VmEntity.world_pos_f mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntity, world_angles_f) == 0x4A0, "K22VmEntity.world_angles_f mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntity, world_scale_f) == 0x4AC, "K22VmEntity.world_scale_f mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntity, light_blue) == 0x544, "K22VmEntity.light_blue mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntity, light_green) == 0x545, "K22VmEntity.light_green mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntity, light_red) == 0x546, "K22VmEntity.light_red mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntity, frame_curr) == 0x550, "K22VmEntity.frame_curr mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntity, frame_next) == 0x552, "K22VmEntity.frame_next mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntity, frame_frac) == 0x558, "K22VmEntity.frame_frac mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmEntity, internal_flags) == 0x584, "K22VmEntity.internal_flags mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22VmEntity) == 0x620, "K22VmEntity must be 0x620 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmPtrFixup, resolved_ptr) == 0x0C, "K22VmPtrFixup.resolved_ptr mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VmPtrFixup, target_slot) == 0x10, "K22VmPtrFixup.target_slot mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22OdeBodyCollider, broadphase_node) == 0x20, "K22OdeBodyCollider.broadphase_node mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityPoolMgr, alloc_exhausted) == 0x24, "K22EntityPoolMgr.alloc_exhausted mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22InkeyString, line_count) == 0x18, "K22InkeyString.line_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22InkeyString, cursor_pos) == 0x1C, "K22InkeyString.cursor_pos mismatch");

/* Module functions */
void    CCScriptVM_SetScriptObjectTypeTag(AcknexTypesENTITY *entity);
u32     CCScriptVM_IsEntityRenderable(const AcknexTypesENTITY *entity);
AcknexTypesC_LINK *CCScriptVM_FindUiObjectByLinkId(s32 link_id);
AcknexTypesC_LINK *CCScriptVM_FindObjectByHandleId(s32 handle_id);
void    CCScriptVM_ClearObjectReferences(void *target_obj);
void   *CCScriptVM_GetPluginProcAddressTracked(void *module_handle, const char *proc_name, s32 track_missing);
void    CCScriptVM_ClampEntityFrameIndex(AcknexTypesENTITY *entity);
void    CCScriptVM_SyncEntityLightColor(AcknexTypesENTITY *entity);
void    CCScriptVM_UpdateEntityDynamicLight(AcknexTypesENTITY *entity);
void    CCScriptVM_DestroyEntityColliderAndBroadphaseNode(K22OdeBodyCollider *collider);
void    CCScriptVM_SetEntityFrameIndex(AcknexTypesENTITY *entity, var frame_val, var next_frame_val);
void    CCScriptVM_SetEntityProperty(void *net_stream, AcknexTypesENTITY *entity, s32 is_vector);
void    CCScriptVM_InitEntityDefaults(AcknexTypesENTITY *entity);
u32    *CCScriptVM_ResolveEngineCallbackVarByName(const char *callback_name);
AcknexTypesENTITY *CCScriptVM_AllocateAndInitSavedEntity(u32 entity_id);
AcknexTypesENTITY *CCScriptVM_AllocateEntity(s32 entity_id);
void    CCScriptVM_UpdateEntitySpatialTransform(AcknexTypesENTITY *entity);
u32     CCScriptVM_RunInkeyTextInputLoop(K22InkeyString *str_obj);

/* Cross-module engine prototypes */
s32     CScriptCompiler_FindInputKeyBindingByName(const char *key_name);
AcknexTypesENTITY *CWorldEntityMgr_AllocatePoolNode(void *pool_mgr);
void    CWorldEntityMgr_RegisterObjectHandle(void *handle_table, void *object, u32 handle_id);
AcknexTypesENTITY *CWorldEntityMgr_AllocateEntityById(void *pool_mgr, u32 entity_id);
void    CCScriptVM_ClearKeyboardScanStateArrays(void);
s32     Acknex_PumpWindowMessages(void);
s32     Acknex_ReadInkeyCharFromBuffer(void);
s32     CCScriptVM_ReadInt16(void *net_stream);
s32     CCScriptVM_ReadInt32(void *net_stream);
void    CRenderEngine_InitEntityVisualProperties(void *render_slot);
void    Acknex_DrawDispatch_DrawLine(const AcknexTypesVECTOR *src_vec, K22Vec3f *dst_vec);
void    CWorldEntityMgr_FindOrAllocEntityMaterialSlot(AcknexTypesENTITY *entity);
void    CWorldEntityMgr_ReleaseEntityRenderSlot(AcknexTypesENTITY *entity);
void   *CPhysicsOde_GetGlobalPhysicsWorldHandle(void);
void    CPhysicsOde_PurgeSphereTreeNodeHierarchy(void *physics_world, void *broadphase_node);
u32     CCScriptVM_TriggerEntityEventWithContext(void *callback, s32 first_arg, s32 second_arg, s32 event_type);

#endif /* K22_SCRIPT_VM_RUNTIME_CORE_H */
