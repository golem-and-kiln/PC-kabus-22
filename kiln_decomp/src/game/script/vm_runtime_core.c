/* C-Script VM entity allocation, state/frame synchronization, callback var lookup, and inkey loop. */

#include "script/vm_runtime_core.h"

#define WIN32_LEAN_AND_MEAN
#define NOGDI
#include "types/win32_compat.h"
#include <stdlib.h>
#include <string.h>

#ifdef _MSC_VER
#define k22_stricmp  _stricmp
#define k22_strnicmp _strnicmp
#else
#include <strings.h>
#define k22_stricmp  strcasecmp
#define k22_strnicmp strncasecmp
#endif

static const K22CallbackVarEntry k_callback_var_table[] = {
    { "ON_MOUSE_LEFT",   &g_scr_state_81 },
    { "ON_MOUSE_MIDDLE", &g_scr_state_82 },
    { "ON_MOUSE_RIGHT",  &g_scr_state_83 },
    { "ON_ANYKEY",       &g_scr_state_84 },
    { "ON_CLICK",        &g_scr_state_85 },
    { "ON_MOUSE_STOP",   &g_scr_state_86 },
    { "ON_CLOSE",        &g_scr_state_77 },
    { "ON_LOAD",         &g_scr_state_78 },
    { "ON_SERVER",       &g_ent_state_13 },
    { "ON_CLIENT",       &g_ent_state_14 },
    { "ON_D3D_LOST",     &g_scr_state_80 },
    { "ON_D3D_RESET",    &g_ren_state_22 },
    { "RENDER_SKY",      &g_ent_state_10 },
    { "RENDER_WORLD",    &g_ent_state_11 },
    { "RENDER_ENTITIES", &g_ent_state_12 },
    { "ON_STRING",       &g_scr_state_79 },
    { "ON_JOIN",         &g_ent_state_9  },
    { "ON_LEAVE",        &g_net_state_1  },
};

static s32 clamp_frame_to_asset(s32 frame_idx, s32 max_frame)
{
    if (frame_idx < 0) {
        return 0;
    }
    if (frame_idx > max_frame) {
        return max_frame;
    }
    return frame_idx;
}

static void delete_chars_left_shift(char *chars, s32 pos, s32 max_len)
{
    if (pos < max_len) {
        s32 move_count = max_len - pos;
        memmove(chars + pos, chars + pos + 1, (size_t)move_count);
        pos += move_count;
    }
    chars[pos] = ' ';
}

static void restore_inkey_backup_and_len(K22InkeyString *str_obj)
{
    if (str_obj->base.length < K22_INKEY_MAX_COPY_LEN) {
        const char *backup = (const char *)(uintptr_t)g_ren_state_49;
        strcpy(str_obj->base.chars, backup);
    }
    *g_ack_str_len = ACK_VAR_FROM_INT((s32)strlen(str_obj->base.chars));
}

static void finalize_inkey_session(K22InkeyString *str_obj)
{
    str_obj->cursor_pos = -1;
    Acknex_StrForNumImpl((void *)(uintptr_t)g_ren_state_49);
    g_ren_state_49 = 0U;
    *g_ack_inkey_active = 0;
    CCScriptVM_ClearKeyboardScanStateArrays();
}

/* Marks a script/level entity handle with the 0x63000000 destroyed/level tag. */
void CCScriptVM_SetScriptObjectTypeTag(AcknexTypesENTITY *entity)
{
    u32 handle_index = (u32)entity->link.index & K22_HANDLE_INDEX_MASK;

    entity->link.index = (s32)(handle_index | K22_LEVEL_ENTITY_TYPE_TAG);
}

/* Returns 1 when an entity has a real asset and is neither SKY nor no-render. */
u32 CCScriptVM_IsEntityRenderable(const AcknexTypesENTITY *entity)
{
    const K22VmEntity *ext = (const K22VmEntity *)entity;
    const VmRuntimeCoreK22EntityAssetDesc *sentinel = (const VmRuntimeCoreK22EntityAssetDesc *)&g_ent_state_40;

    if (ext->asset == NULL ||
        ext->asset == sentinel ||
        (entity->flags2 & SKY) != 0 ||
        (entity->eflags & K22_EFLAG_NO_RENDER) != 0) {
        return 0U;
    }
    return 1U;
}

/* Searches the UI link list by masked 20-bit object handle ID. */
AcknexTypesC_LINK *CCScriptVM_FindUiObjectByLinkId(s32 link_id)
{
    AcknexTypesC_LINK *node;
    u32 masked_id;

    if (link_id < 1) {
        return NULL;
    }
    masked_id = (u32)link_id & K22_HANDLE_INDEX_MASK;
    for (node = (AcknexTypesC_LINK *)(uintptr_t)g_ent_state_21; node != NULL; node = node->next) {
        if (((u32)node->index & K22_HANDLE_INDEX_MASK) == masked_id) {
            return node;
        }
    }
    return NULL;
}

/* Searches the general object handle list by masked 20-bit handle ID. */
AcknexTypesC_LINK *CCScriptVM_FindObjectByHandleId(s32 handle_id)
{
    AcknexTypesC_LINK *node;
    u32 masked_id;

    if (handle_id < 1) {
        return NULL;
    }
    masked_id = (u32)handle_id & K22_HANDLE_INDEX_MASK;
    for (node = (AcknexTypesC_LINK *)(uintptr_t)g_ent_state_25; node != NULL; node = node->next) {
        if (((u32)node->index & K22_HANDLE_INDEX_MASK) == masked_id) {
            return node;
        }
    }
    return NULL;
}

/* Nulls out pointer fixup entries and target slots referencing target_obj. */
void CCScriptVM_ClearObjectReferences(void *target_obj)
{
    K22VmPtrFixup *node;

    for (node = (K22VmPtrFixup *)(uintptr_t)g_scr_state_176; node != NULL; node = node->next) {
        if (node->resolved_ptr == target_obj) {
            node->resolved_ptr = NULL;
        }
        if (node->target_slot != NULL && *node->target_slot == target_obj) {
            *node->target_slot = NULL;
        }
    }
}

/* Looks up a DLL export and increments the missing-export counter when tracked. */
void *CCScriptVM_GetPluginProcAddressTracked(void *module_handle, const char *proc_name, s32 track_missing)
{
    FARPROC proc;

    if (module_handle == NULL) {
        return NULL;
    }
    proc = GetProcAddress((HMODULE)module_handle, proc_name);
    if (proc != NULL) {
        return (void *)proc;
    }
    if (track_missing != 0) {
        g_scr_state_111 += 1U;
    }
    return NULL;
}

/* Clamps an entity's current and next integer frame indices against its asset frame count. */
void CCScriptVM_ClampEntityFrameIndex(AcknexTypesENTITY *entity)
{
    K22VmEntity *ext = (K22VmEntity *)entity;
    const VmRuntimeCoreK22EntityAssetDesc *asset = ext->asset;
    s32 max_frame;

    if (asset == NULL) {
        return;
    }
    max_frame = asset->num_frames - 1;
    if ((asset->flags & K22_ASSET_MODEL_OR_TERRAIN_MASK) != 0U) {
        ext->frame_curr = (s16)clamp_frame_to_asset((s32)ext->frame_curr, max_frame);
        ext->frame_next = (s16)clamp_frame_to_asset((s32)ext->frame_next, max_frame);
    } else if ((asset->flags & K22_ASSET_SPRITE_MASK) != 0U) {
        ext->frame_curr = (s16)clamp_frame_to_asset((s32)ext->frame_curr, max_frame);
    }
}

/* Converts fixed-point RGB entity color to 8-bit render channels and updates light slot. */
void CCScriptVM_SyncEntityLightColor(AcknexTypesENTITY *entity)
{
    K22VmEntity *ext = (K22VmEntity *)entity;

    ext->light_blue = (u8)(entity->blue >> ACK_FIXED_SHIFT);
    ext->light_green = (u8)(entity->green >> ACK_FIXED_SHIFT);
    ext->light_red = (u8)(entity->red >> ACK_FIXED_SHIFT);
    if (entity->lightrange > 0) {
        CWorldEntityMgr_FindOrAllocEntityMaterialSlot(entity);
    }
}

/* Registers or releases an entity's dynamic light slot based on lightrange. */
void CCScriptVM_UpdateEntityDynamicLight(AcknexTypesENTITY *entity)
{
    K22VmEntity *ext = (K22VmEntity *)entity;

    if (entity->lightrange <= 0) {
        CWorldEntityMgr_ReleaseEntityRenderSlot(entity);
        ext->internal_flags &= ~K22_ENTITY_DYNLIGHT_ACTIVE;
    } else {
        CWorldEntityMgr_FindOrAllocEntityMaterialSlot(entity);
        ext->internal_flags |= K22_ENTITY_DYNLIGHT_ACTIVE;
    }
}

/* Destroys an ODE collider's geom, body, and broadphase sphere-tree node. */
void CCScriptVM_DestroyEntityColliderAndBroadphaseNode(K22OdeBodyCollider *collider)
{
    if (collider->geom != NULL) {
        collider->geom->vptr->scalar_dtor(collider->geom, 1);
    }
    collider->geom = NULL;
    if (collider->body != NULL) {
        collider->body->vptr->scalar_dtor(collider->body, 1);
    }
    collider->body = NULL;
    if (collider->broadphase_node != NULL) {
        void *physics_world = CPhysicsOde_GetGlobalPhysicsWorldHandle();
        CPhysicsOde_PurgeSphereTreeNodeHierarchy(physics_world, collider->broadphase_node);
    }
    collider->broadphase_node = NULL;
}

/* Sets integer frame indices and fractional interpolation weight from fixed-point frames. */
void CCScriptVM_SetEntityFrameIndex(AcknexTypesENTITY *entity, var frame_val, var next_frame_val)
{
    K22VmEntity *ext = (K22VmEntity *)entity;
    s32 frame_int = frame_val >> ACK_FIXED_SHIFT;

    ext->frame_curr = (s16)(frame_int - 1);
    ext->frame_next = (s16)(next_frame_val >> ACK_FIXED_SHIFT);
    CCScriptVM_ClampEntityFrameIndex(entity);
    ext->frame_frac = ((f32)frame_val / ACKNEX_FIXED_SCALE_F) - (f32)frame_int;
}

/* Reads a 1-dword or 3-dword entity property update from net_stream and fires EVENT_RECEIVE. */
void CCScriptVM_SetEntityProperty(void *net_stream, AcknexTypesENTITY *entity, s32 is_vector)
{
    s32 field_offset = CCScriptVM_ReadInt16(net_stream);
    s32 first_dword = CCScriptVM_ReadInt32(net_stream);
    s32 second_dword = 0;
    s32 third_dword = 0;

    if (is_vector != 0) {
        second_dword = CCScriptVM_ReadInt32(net_stream);
        third_dword = CCScriptVM_ReadInt32(net_stream);
    }
    if (entity != NULL) {
        u8 *raw_entity = (u8 *)entity;
        s32 *field_slot = (s32 *)(raw_entity + field_offset);

        field_slot[0] = first_dword;
        if (is_vector != 0) {
            field_slot[1] = second_dword;
            field_slot[2] = third_dword;
        }
        if ((entity->emask & ENABLE_RECEIVE) != 0) {
            CCScriptVM_TriggerEntityEventWithContext(
                entity->event,
                (s32)(uintptr_t)entity,
                0,
                ACK_VAR_FROM_INT(EVENT_RECEIVE)
            );
        }
    }
}

/* Initializes default transforms, colors, snapshot copies, and visual state of an entity. */
void CCScriptVM_InitEntityDefaults(AcknexTypesENTITY *entity)
{
    K22VmEntity *ext = (K22VmEntity *)entity;
    const K22EntitySnapshot *src_snapshot;

    memset(&entity->link.name, 0, sizeof(K22VmEntity) - offsetof(AcknexTypesENTITY, link.name));
    entity->scale_z = K22_ENTITY_DEFAULT_SCALE;
    entity->scale_y = K22_ENTITY_DEFAULT_SCALE;
    entity->scale_x = K22_ENTITY_DEFAULT_SCALE;
    entity->frame = K22_ENTITY_DEFAULT_FRAME;
    entity->skin = K22_ENTITY_DEFAULT_SKIN;
    entity->alpha = K22_ENTITY_DEFAULT_ALPHA;
    entity->albedo = K22_ENTITY_DEFAULT_ALBEDO;
    entity->blue = K22_ENTITY_DEFAULT_COLOR;
    entity->green = K22_ENTITY_DEFAULT_COLOR;
    entity->red = K22_ENTITY_DEFAULT_COLOR;

    src_snapshot = (const K22EntitySnapshot *)&entity->type;
    ext->snapshot_a = *src_snapshot;
    ext->snapshot_b = *src_snapshot;
    ext->snapshot_c = *src_snapshot;

    ext->asset = (VmRuntimeCoreK22EntityAssetDesc *)&g_ent_state_40;
    entity->eflags = K22_EFLAG_DEFAULT;
    CRenderEngine_InitEntityVisualProperties(&ext->render_slot);
}

/* Resolves an engine event/render callback variable pointer by its WDL identifier name. */
u32 *CCScriptVM_ResolveEngineCallbackVarByName(const char *callback_name)
{
    size_t idx;

    if (k22_strnicmp(callback_name, "ON_", 3) == 0) {
        s32 key_index = CScriptCompiler_FindInputKeyBindingByName(callback_name + 3);
        if (key_index >= 0) {
            return &g_scr_state_60 + key_index;
        }
    }
    if (k22_strnicmp(callback_name, "ON_JOY2_", 8) == 0) {
        s32 joy_btn = atoi(callback_name + 8);
        if (joy_btn > 0 && joy_btn <= K22_JOY_CALLBACK_MAX) {
            return &g_scr_state_61 + joy_btn;
        }
    }
    if (k22_strnicmp(callback_name, "ON_JOY", 6) == 0) {
        s32 joy_btn = atoi(callback_name + 6);
        if (joy_btn > 0 && joy_btn <= K22_JOY_CALLBACK_MAX) {
            return &g_scr_state_21 + joy_btn;
        }
    }
    for (idx = 0U; idx < ARRAY_COUNT(k_callback_var_table); ++idx) {
        if (k22_stricmp(callback_name, k_callback_var_table[idx].name) == 0) {
            return k_callback_var_table[idx].target_var;
        }
    }
    return NULL;
}

/* Allocates a specific entity slot by saved ID, registers its local handle, and initializes defaults. */
AcknexTypesENTITY *CCScriptVM_AllocateAndInitSavedEntity(u32 entity_id)
{
    AcknexTypesENTITY *entity = CWorldEntityMgr_AllocateEntityById(&g_render_engine, entity_id);
    u32 handle_id = (entity_id & K22_HANDLE_INDEX_MASK) | K22_ENTITY_LOCAL_TAG;

    CWorldEntityMgr_RegisterObjectHandle((void *)(uintptr_t)g_ent_state_86, entity, handle_id);
    CCScriptVM_InitEntityDefaults(entity);
    return entity;
}

/* Allocates an entity from the pool, optionally registers a local handle, and initializes defaults. */
AcknexTypesENTITY *CCScriptVM_AllocateEntity(s32 entity_id)
{
    AcknexTypesENTITY *entity = CWorldEntityMgr_AllocatePoolNode(&g_render_engine);

    if (entity == NULL) {
        K22EntityPoolMgr *pool = (K22EntityPoolMgr *)&g_render_engine;
        pool->alloc_exhausted = 1;
        return NULL;
    }
    if (entity_id >= 0) {
        u32 handle_id = (u32)entity_id | K22_ENTITY_LOCAL_TAG;
        CWorldEntityMgr_RegisterObjectHandle((void *)(uintptr_t)g_ent_state_86, entity, handle_id);
    }
    CCScriptVM_InitEntityDefaults(entity);
    return entity;
}

/* Updates an entity's frame blend and float transform vectors, flagging angle changes. */
void CCScriptVM_UpdateEntitySpatialTransform(AcknexTypesENTITY *entity)
{
    K22VmEntity *ext = (K22VmEntity *)entity;
    AcknexTypesVECTOR vec_pos;
    AcknexTypesVECTOR vec_scale;
    AcknexTypesVECTOR vec_angles;

    CCScriptVM_SetEntityFrameIndex(entity, entity->frame, entity->nextframe);

    vec_pos.x = entity->x;
    vec_pos.y = entity->y;
    vec_pos.z = entity->z;
    Acknex_DrawDispatch_DrawLine(&vec_pos, &ext->world_pos_f);

    vec_scale.x = entity->scale_x;
    vec_scale.y = entity->scale_y;
    vec_scale.z = entity->scale_z;
    Acknex_DrawDispatch_DrawLine(&vec_scale, &ext->world_scale_f);

    vec_angles.x = entity->pan;
    vec_angles.y = entity->tilt;
    vec_angles.z = entity->roll;
    Acknex_DrawDispatch_DrawLine(&vec_angles, &ext->world_angles_f);

    if (entity->pan != ext->snapshot_a.angle.pan ||
        entity->tilt != ext->snapshot_a.angle.tilt ||
        entity->roll != ext->snapshot_a.angle.roll) {
        ext->internal_flags |= K22_ENTITY_ANGLE_DIRTY;
    }
}

/* Runs the non-blocking inkey text-editing loop for a target STRING, returning 1 when finished. */
u32 CCScriptVM_RunInkeyTextInputLoop(K22InkeyString *str_obj)
{
    char *chars = str_obj->base.chars;
    s32 max_len = str_obj->base.length - 2;

    str_obj->base.flags |= K22_STR_INKEY_EDITING;
    if (str_obj->cursor_pos == -1) {
        str_obj->cursor_pos = (s32)strlen(chars);
        while (str_obj->cursor_pos > 0 && chars[str_obj->cursor_pos - 1] == ' ') {
            str_obj->cursor_pos -= 1;
        }
    }

    while (Acknex_PumpWindowMessages() != 0) {
        s32 key_code = Acknex_ReadInkeyCharFromBuffer();

        if (key_code == 0) {
            s32 scan_code = Acknex_ReadInkeyCharFromBuffer();

            switch (scan_code) {
            case K22_SCAN_F1:
            case K22_SCAN_F1 + 1:
            case K22_SCAN_F1 + 2:
            case K22_SCAN_F1 + 3:
            case K22_SCAN_F1 + 4:
            case K22_SCAN_F1 + 5:
            case K22_SCAN_F1 + 6:
            case K22_SCAN_F1 + 7:
            case K22_SCAN_F1 + 8:
            case K22_SCAN_F10:
            case K22_SCAN_UP:
            case K22_SCAN_PGUP:
            case K22_SCAN_DOWN:
            case K22_SCAN_PGDN:
            case K22_SCAN_F11:
            case K22_SCAN_F12:
                *g_ack_result = ACK_VAR_FROM_INT(scan_code);
                restore_inkey_backup_and_len(str_obj);
                finalize_inkey_session(str_obj);
                return 1U;
            case K22_SCAN_HOME:
                str_obj->cursor_pos = 0;
                break;
            case K22_SCAN_LEFT:
                str_obj->cursor_pos -= 1;
                if (str_obj->cursor_pos < 0) {
                    str_obj->cursor_pos = 0;
                }
                break;
            case K22_SCAN_RIGHT: {
                s32 cur_len;
                str_obj->cursor_pos += 1;
                cur_len = (s32)strlen(chars);
                if (str_obj->cursor_pos > cur_len) {
                    str_obj->cursor_pos = cur_len;
                }
                break;
            }
            case K22_SCAN_END:
                str_obj->cursor_pos = (s32)strlen(chars);
                break;
            case K22_SCAN_DELETE:
                delete_chars_left_shift(chars, str_obj->cursor_pos, max_len);
                break;
            default:
                break;
            }
        } else {
            switch (key_code) {
            case K22_KEY_BACKSPACE:
                if (str_obj->cursor_pos > 0) {
                    str_obj->cursor_pos -= 1;
                    delete_chars_left_shift(chars, str_obj->cursor_pos, max_len);
                }
                break;
            case K22_KEY_TAB:
            case K22_KEY_ESCAPE:
                *g_ack_result = ACK_VAR_FROM_INT(key_code);
                restore_inkey_backup_and_len(str_obj);
                finalize_inkey_session(str_obj);
                return 1U;
            case K22_KEY_ENTER: {
                s32 trim_idx;
                const char *scan_ptr;

                *g_ack_result = ACK_VAR_FROM_INT(key_code);
                str_obj->line_count = 1;
                for (trim_idx = (s32)strlen(chars); trim_idx > 0; --trim_idx) {
                    if (chars[trim_idx] != '\0') {
                        if (chars[trim_idx] == ' ') {
                            chars[trim_idx] = '\0';
                        } else {
                            trim_idx = 0;
                        }
                    }
                }
                *g_ack_str_len = ACK_VAR_FROM_INT((s32)strlen(chars));
                for (scan_ptr = chars; *scan_ptr != '\0'; ++scan_ptr) {
                    if (*scan_ptr == '\n') {
                        str_obj->line_count += 1;
                    }
                }
                finalize_inkey_session(str_obj);
                return 1U;
            }
            default: {
                s32 shift_idx;

                if (str_obj->cursor_pos > max_len) {
                    str_obj->cursor_pos = max_len;
                }
                for (shift_idx = max_len; shift_idx >= str_obj->cursor_pos; --shift_idx) {
                    chars[shift_idx] = chars[shift_idx - 1];
                }
                chars[str_obj->cursor_pos] = (char)key_code;
                str_obj->cursor_pos += 1;
                if (str_obj->cursor_pos > max_len) {
                    str_obj->cursor_pos = max_len;
                }
                break;
            }
            }
        }
    }

    if (*g_ack_inkey_active != 0) {
        return 0U;
    }
    *g_ack_result = K22_INKEY_IDLE_RESULT;
    finalize_inkey_session(str_obj);
    return 1U;
}
