#ifndef K22_ENTITY_ACKNEX_ENTITY_API_OPS_H
#define K22_ENTITY_ACKNEX_ENTITY_API_OPS_H

/* =========================================================================
 * Acknex Entity Operations: Movement, Creation, Animation, Input & Symbols
 * ========================================================================= */

#include "engine_globals.h"
#include "entity/acknex_entity_api_core.h"

/* Entity collision and movement constants */
#define K22_ENT_MOVE_ERR_FAILED           (-1024)
#define K22_ENT_CONTENTS_PASSABLE         (-0x7E)
#define K22_ENT_CONTENTS_SOLID            (-0x80)
#define K22_ENT_EFLAG_MOVED               0x00000400
#define K22_ENT_EVENT_SURFACE             0x0400
#define K22_ENT_EVENT_ENTITY              0x0800
#define K22_ENT_EVENT_IMPACT              0x1400

/* Entity creation & networking constants */
#define K22_ENT_CREATE_LOCAL_MODE         2
#define K22_ENT_CREATE_CLIENT_MODE        2
#define K22_ENT_CREATE_NET_LOCAL_FLAGS    0x0CU
#define K22_ENT_CREATE_NET_CLIENT_FLAGS   0x18U
#define K22_ENT_CREATE_NET_SERVER_BASE    0x08U
#define K22_ENT_CREATE_NET_SEND_READY     0x10U
#define K22_ENT_CREATE_FLUSH_MASK         0x08U
#define K22_ENT_NET_PKT_CREATE_CLIENT     0x03
#define K22_ENT_NET_PKT_CREATE_SERVER     0x13
#define K22_ENT_HANDLE_INDEX_MASK         0x000FFFFFU
#define K22_ENT_POS24_PRE_SHIFT           3
#define K22_ENT_POS24_POST_SHIFT          10
#define K22_ENT_MORPH_SKIN_FLAG           0x02
#define K22_ENT_MORPH_LOD_FLAG            0x01
#define K22_ENT_MORPH_LOD_SHIFT           4
#define K22_ENT_SKILL_FLUSH_ALL_FLAG      0x02U
#define K22_ENT_SKILL_UNRELIABLE_BIT      0x08U

/* Entity animation & bone matrix constants */
#define K22_ANIM_SCENE_NAME_MAX           16U
#define K22_ANIM_PERCENT_MAX_VAR          0x19000
#define K22_ANIM_MODE_CYCLE_BIT           0x01U
#define K22_ANIM_MODE_ADD_BIT             0x02U
#define K22_ANIM_BONE_MODE_ALLOC          1
#define K22_ANIM_BONE_MATRIX_FLOATS       16
#define K22_ANIM_BONE_DIAG_STRIDE         5
#define K22_ANIM_BONE_IDENTITY_VAL        1.0f

/* Keyboard, joystick & scheduler constants */
#define K22_INPUT_KEY_ARRAY_BYTES         0x80U
#define K22_INPUT_KEY_COUNT               128
#define K22_INPUT_SCAN_LCTRL              0x1D
#define K22_INPUT_SCAN_LSHIFT             0x2A
#define K22_INPUT_SCAN_RSHIFT             0x36
#define K22_INPUT_SCAN_LALT               0x38
#define K22_INPUT_SCAN_UP                 0x48
#define K22_INPUT_SCAN_PGUP               0x49
#define K22_INPUT_SCAN_LEFT               0x4B
#define K22_INPUT_SCAN_RIGHT              0x4D
#define K22_INPUT_SCAN_DOWN               0x50
#define K22_INPUT_SCAN_PGDN               0x51
#define K22_INPUT_SCAN_DELETE             0x53
#define K22_INPUT_AXIS_STEP_PAN           0xCC
#define K22_INPUT_AXIS_STEP_MOVE          0x100
#define K22_INPUT_SHIFT_ACTIVE_VAR        0x0400

#define K22_SCHED_FREEZE_ALL_THRESHOLD    0x0800
#define K22_SCHED_SCR_FLAG_CLEAR_BIT      0xFFFFFFFDU
#define K22_SCHED_APP_EVENT_FLAG_BIT      0x00000200U
#define K22_SCHED_APP_EVENT_CLEAR_MASK    0xFFFFFDFFU
#define K22_SCHED_JOY_BASE_CODE           0x40000
#define K22_SCHED_JOY_END_CODE            0x43000
#define K22_SCHED_JOY_CODE_STEP           0x0400
#define K22_SCHED_JOY2_CODE_OFFSET        0x3000
#define K22_SCHED_MOUSE_BTN_LEFT_BIT      0x01U
#define K22_SCHED_MOUSE_BTN_RIGHT_BIT     0x02U
#define K22_SCHED_MOUSE_BTN_MID_BIT       0x04U
#define K22_SCHED_MOUSE_LEFT_CODE         0x46000
#define K22_SCHED_MOUSE_RIGHT_CODE        0x46400
#define K22_SCHED_MOUSE_MID_CODE          0x46800
#define K22_SCHED_SEC_ACCUM_THRESHOLD     0x4000

/* BSP error & builtin symbol kind constants */
#define K22_ERR_BSP_NULL_NODE             0x044D
#define K22_SYM_KIND_ENTITY               1U
#define K22_SYM_KIND_STRING               5U
#define K22_SYM_KIND_FUNC                 6U
#define K22_SYM_KIND_BMAP                 8U
#define K22_SYM_KIND_VIEW                 0x12U
#define K22_SYM_KIND_MATERIAL             0x13U

#pragma pack(push, 4)

typedef struct K22EntCollisionInfo {
    AcknexTypesENTITY  *hit_entity;
    u8       pad_0x04[0x28];
    K22Vec3f normal;
    u8       pad_0x38[0x08];
    u8       has_hit;
    u8       pad_0x41[3];
} K22EntCollisionInfo;

typedef struct K22EntPhysEntity {
    AcknexTypesENTITY base;
    u8     pad_0x258[0x10];
    u32    phys_body_id;
} K22EntPhysEntity;

typedef struct K22EntSpriteSet {
    s32 asset_type;
    s32 frame_width;
    s32 frame_height;
    s32 frame_count;
} K22EntSpriteSet;

typedef struct K22EntAnimFrameHeader {
    s32  next_offset;
    s32  bone_count;
    s32  pose_id;
    f32  bounds[6];
    char name[16];
} K22EntAnimFrameHeader;

typedef struct K22EntAnimFrameTable {
    u32 header;
    u32 first_frame_offset;
    s32 num_frames;
} K22EntAnimFrameTable;

typedef struct K22EntBoneState {
    u32 reserved_00;
    s32 dirty_flag;
    u32 reserved_08[3];
    f32 mat_prev[K22_ANIM_BONE_MATRIX_FLOATS];
    f32 mat_cur[K22_ANIM_BONE_MATRIX_FLOATS];
} K22EntBoneState;

typedef struct K22WmbBspNode {
    s32                   contents;
    u8                    pad_0x04[0x1C];
    void                 *parent;
    void                 *plane;
    struct K22WmbBspNode *children[2];
} K22WmbBspNode;

typedef struct K22BuiltinSymbolSpec {
    const char *name;
    u32         sym_kind;
    void       *target_ptr;
} K22BuiltinSymbolSpec;

#pragma pack(pop)

typedef struct K22EntPhysBodyObj K22EntPhysBodyObj;
typedef struct K22EntPhysBodyVtbl {
    void *reserved_00[29];
    void (K22_THISCALL *SetEnabled)(K22EntPhysBodyObj *self, u8 enabled);
} K22EntPhysBodyVtbl;

struct K22EntPhysBodyObj {
    const K22EntPhysBodyVtbl *lpVtbl;
};

K22_ASSERT_X86_LAYOUT(offsetof(K22EntCollisionInfo, normal) == 0x2C, "K22EntCollisionInfo.normal mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntCollisionInfo, has_hit) == 0x40, "K22EntCollisionInfo.has_hit mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntPhysEntity, phys_body_id) == 0x268, "K22EntPhysEntity.phys_body_id mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntSpriteSet, frame_count) == 0x0C, "K22EntSpriteSet.frame_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntAnimFrameHeader, name) == 0x24, "K22EntAnimFrameHeader.name mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntAnimFrameTable, num_frames) == 0x08, "K22EntAnimFrameTable.num_frames mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22EntBoneState) == 0x94, "K22EntBoneState must be 148 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntBoneState, mat_prev) == 0x14, "K22EntBoneState.mat_prev mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntBoneState, mat_cur) == 0x54, "K22EntBoneState.mat_cur mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbBspNode, parent) == 0x20, "K22WmbBspNode.parent mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbBspNode, children) == 0x28, "K22WmbBspNode.children mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntPhysBodyVtbl, SetEnabled) == 0x74, "K22EntPhysBodyVtbl.SetEnabled mismatch");

/* Shared cross-module globals present in symbol_addrs.txt */
extern s32      g_level_render_ready;
extern AcknexTypesENTITY  *g_mouse_picked_entity;
extern K22View *g_active_view;

/* Cross-module engine prototypes present in symbol_addrs.txt */
void               CCollisionBsp_SyncTraceHitAndBounceVectorsToScriptGlobals(K22Vec3f normal, const K22Vec3f *hit_pos);
K22EntPhysBodyObj *CPhysicsOde_LookupRigidBodyProxyByEntity(u32 phys_body_id);
void K22_FASTCALL  CCollisionBsp_ClampMovementBBoxToLevelBounds(AcknexTypesENTITY *entity, K22Vec3f *bmin_out, K22Vec3f *bmax_out);
void               CCollisionBsp_SlideAndCollideMovingEntity(
    K22Vec3f *move_vec,
    K22Vec3f *pos_vec,
    const K22Vec3f *bmin,
    const K22Vec3f *bmax,
    AcknexTypesENTITY *entity);
void               CWorldEntityMgr_LinkEntity(AcknexTypesENTITY *entity);
void               CWorldEntityMgr_CheckFlushClientBuffer(u32 client_id, u32 flags);
void               CWorldEntityMgr_CheckFlushBroadcastBuffer(u32 flags);
void               Acknex_Thunk_WriteNetBufferBytes(void *net_buf, const char *text);
void               CWorldEntityMgr_WriteNetBufferInt24(CWorldEntityMgr *mgr, s32 value);
AcknexTypesENTITY            *CWorldEntityMgr_CreateEntityInstance(
    const char *filename,
    const AcknexTypesVECTOR *pos,
    void *action_fn,
    u32 client_id,
    u32 is_server_owned,
    u32 flags);
void               CAcknexApp_PollKeyboardMouseJoystickAndFocus(void);
s32                Acknex_ComputeKeyboardAxisValue(s32 step, s32 pos_key, s32 cur_val, s32 neg_key);
void               Acknex_InsertStruct20VectorRange(
    K22EntContactVector *vec,
    K22EntContactRecord *pos,
    u32 count,
    const K22EntContactRecord *value);
void               Acknex_ErrorDispatch_Error(s32 error_code, const char *detail_a, s32 detail_b);
void              *CWorldEntityMgr_LoadModelAssetWithLODs(const char *filename, u32 load_flags);
void               CWorldEntityMgr_SetEntityModelAsset(AcknexTypesENTITY *entity, K22EntAssetHeader *asset);
K22EntBoneState   *CWorldEntityMgr_GetOrBuildEntityBoneBuffer(K22EntRuntimeRecord *entity);
void               CCScriptVM_UpdateScheduler(void);
u32                CCScriptVM_ExecuteFunction(u32 func_ptr);
s32                CCScriptVM_DispatchFunctionCall(void *callback);

/* Module functions (entity/acknex_entity_api_ops) */
void               Acknex_DispatchEntityCollisionEvents(const K22EntCollisionInfo *hit_info, AcknexTypesENTITY *entity, const K22Vec3f *hit_pos);
var                Acknex_EntMoveImpl(AcknexTypesENTITY *entity, const AcknexTypesVECTOR *rel_dist, const AcknexTypesVECTOR *abs_dist);
var                Acknex_EntCycleOrEntFrame(AcknexTypesENTITY *entity, const char *scene_name, var percent_var, var blend_percent, u32 mode_flags);
s32                Acknex_FlushClientSkillBuffer(void *entity_ptr, u32 flags);
AcknexTypesENTITY            *Acknex_EntCreateOrEntCreatelocal(const char *filename, const AcknexTypesVECTOR *pos, void *action_fn, s32 local_flag);
u32                Acknex_UpdateKeyboardAndMovementAxes(void);
void K22_THISCALL  Acknex_Vector20InsertElement(
    K22EntContactVector *vec,
    K22EntContactRecord **out_iter,
    K22EntContactRecord *pos,
    const K22EntContactRecord *item);
void               Acknex_LinkBspTreeNodeParents(K22WmbBspNode *node, K22WmbBspNode *parent);
var                Acknex_EntMorphOrEntMorphskin(const char *filename, AcknexTypesENTITY *entity, s32 morph_flag);
var  K22_FASTCALL  Acknex_EntDispatch_EntAnimate(K22EntRuntimeRecord *entity, s32 mode);
void               Acknex_TickScriptSchedulerAndKeyEvents(void);
void               Acknex_RegisterBuiltinEngineMapAndEntitySymbols(void);

#endif /* K22_ENTITY_ACKNEX_ENTITY_API_OPS_H */
