/* Extended core Acknex runtime: polygon clipping, COM teardown, error/log dispatch, symbol purging, and skill init. */

#include "core/acknex_runtime_ext.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *ext_cstr_buf(void *storage)
{
    return (char *)storage;
}

static u32 *ext_u32_ptr(u32 *storage)
{
    return storage;
}

/* Clips the active 2D/3D polygon scratch buffer against plane and returns the output vertex count. */
s32 Acknex_ClipPolygonVerticesAgainstPlane(s32 vert_count, const K22Plane *plane)
{
    K22ClipVertex5f *src_verts;
    K22ClipVertex5f *dst_verts;
    f32 *dists = (f32 *)&g_core_state_208;
    f32 plane_dist = plane->dist;
    s32 out_count = 0;
    s32 idx;

    if (g_ren_state_276 == 0U) {
        src_verts = (K22ClipVertex5f *)&g_ren_state_333;
        dst_verts = (K22ClipVertex5f *)&g_core_state_206;
        g_ren_state_276 = 1U;
    } else {
        src_verts = (K22ClipVertex5f *)&g_core_state_206;
        dst_verts = (K22ClipVertex5f *)&g_ren_state_333;
        g_ren_state_276 = 0U;
    }

    for (idx = 0; idx < vert_count; idx += 1) {
        dists[idx] = src_verts[idx].x * plane->normal.x +
                     src_verts[idx].y * plane->normal.y +
                     src_verts[idx].z * plane->normal.z -
                     plane_dist;
    }

    dists[vert_count] = dists[0];
    src_verts[vert_count] = src_verts[0];

    for (idx = 0; idx < vert_count; idx += 1) {
        f32 dist_cur = dists[idx];
        f32 dist_next = dists[idx + 1];

        if (dist_cur >= 0.0f) {
            dst_verts[out_count] = src_verts[idx];
            out_count += 1;
        }
        if (dist_cur != 0.0f &&
            dist_next != 0.0f &&
            ((dist_cur > 0.0f) != (dist_next > 0.0f))) {
            f32 interp = dist_cur / (dist_cur - dist_next);
            const K22ClipVertex5f *vert_a = &src_verts[idx];
            const K22ClipVertex5f *vert_b = &src_verts[idx + 1];

            dst_verts[out_count].x = (vert_b->x - vert_a->x) * interp + vert_a->x;
            dst_verts[out_count].y = (vert_b->y - vert_a->y) * interp + vert_a->y;
            dst_verts[out_count].z = (vert_b->z - vert_a->z) * interp + vert_a->z;
            dst_verts[out_count].u = (vert_b->u - vert_a->u) * interp + vert_a->u;
            dst_verts[out_count].v = (vert_b->v - vert_a->v) * interp + vert_a->v;
            out_count += 1;
        }
    }
    return out_count;
}

/* Destroys a base DirectPlay COM callback object and optionally frees its allocation. */
void *Acknex_ScalarDeletingDtor_BaseComObject(void *self, u8 flags)
{
    Acknex_DestructBaseComObject(self);
    if ((flags & K22_PURGE_SYM_FREE_FLAG) != 0U) {
        free(self);
    }
    return self;
}

/* Closes the active DirectPlay8 server or client networking session. */
void Acknex_CloseActiveSession(void)
{
    K22DPlaySubsystemBlock *dplay_block = (K22DPlaySubsystemBlock *)&g_dplay_net_mgr;

    if (g_net_state_8 != 0U) {
        CDPlayNetMgr_StopDirectPlayServer(&dplay_block->server);
    } else {
        CDPlayNetMgr_CloseSession(&dplay_block->client);
    }
}

/* Waits for pending DirectPlay8 client send operations when idle timeout throttling is inactive. */
void Acknex_YieldCpuWhenIdle(void)
{
    if (g_net_state_8 == 0U && *g_ack_dplay_timeout < 1) {
        K22DPlaySubsystemBlock *dplay_block = (K22DPlaySubsystemBlock *)&g_dplay_net_mgr;

        Acknex_WaitForAsyncOperationCompletion(&dplay_block->client);
    }
}

/* Frees a singly-linked list whose next pointer sits at offset 0 of each node. */
void Acknex_FreeLinkedListNodes(void *head)
{
    void **node = (void **)head;

    while (node != NULL) {
        void **next_node = (void **)(*node);

        Acknex_StrForNumImpl(node);
        node = next_node;
    }
}

/* Writes a NUL-terminated string (or a 1-byte empty header if NULL) into net_buf. */
void Acknex_Thunk_WriteNetBufferBytes(void *net_buf, const char *text)
{
    u32 byte_count = (text == NULL) ? 1U : (u32)(strlen(text) + 1U);

    CWorldEntityMgr_WriteNetBufferBytes(net_buf, text, byte_count);
}

/* Frees every node in a singly-linked list whose next pointer resides at byte offset next_offset. */
void Acknex_PurgeLinkedListByNextOffset(void *head_ptr, s32 next_offset)
{
    void **head_slot = (void **)head_ptr;
    u8 *node = (u8 *)(*head_slot);

    while (node != NULL) {
        void **next_slot = (void **)&node[next_offset];
        u8 *next_node = (u8 *)(*next_slot);

        Acknex_StrForNumImpl(node);
        node = next_node;
    }
    *head_slot = NULL;
}

/* Fills count 20-byte contact records at dst and returns the pointer immediately after them. */
K22ContactRecord20 *Acknex_FillContactArrayCountAndAdvance(
    K22ContactRecord20 *dst,
    u32 count,
    const K22ContactRecord20 *src)
{
    Acknex_FillContactArrayCount(dst, count, src);
    return dst + count;
}

/* Releases the script JIT AST expression buffer and resets its counters. */
void Acknex_FreeExpressionBuffer(void)
{
    if (g_script_jit_ast_nodes != NULL) {
        Acknex_StrForNumImpl(g_script_jit_ast_nodes);
        g_script_jit_ast_nodes = NULL;
        g_scr_state_106 = 0U;
        g_scr_state_107 = 0U;
    }
}

/* Records error details, triggers fatal abort handling, and pumps pending Windows messages. */
void Acknex_ErrorDispatch_Error(s32 error_code, const char *detail_a, s32 detail_b)
{
    if (detail_a != NULL) {
        Acknex_SetLastErrorString(detail_a);
    }
    g_aud_state_25 = (u32)error_code;
    g_aud_state_26 = 0U;
    g_aud_state_27 = (u32)detail_b;
    Acknex_FatalErrorAbort((u32)error_code, 0U, (u32)detail_b);
    Acknex_PumpPendingWindowsMessages();
}

/* Purges matching symbol entries from a hash bucket according to purge_flags. */
void Acknex_PurgeBucketSymbols(K22CoreSymbolEntry **bucket_head, u32 purge_flags)
{
    K22CoreSymbolEntry **cursor = bucket_head;

    while (*cursor != NULL) {
        K22CoreSymbolEntry *entry = *cursor;
        s32 should_free = 0;

        switch (entry->sym_type) {
        case 5:
        case 9:
            break;
        case 7:
        case 8:
        case 10:
            if ((purge_flags & K22_PURGE_EXT_SYMBOLS_MASK) != 0U) {
                should_free = 1;
            }
            break;
        default:
            if ((purge_flags & K22_PURGE_STD_SYMBOLS_MASK) != 0U) {
                should_free = 1;
            }
            break;
        }

        if (should_free != 0) {
            *cursor = entry->next;
            Acknex_StrForNumImpl(entry);
            g_core_state_79 -= 1U;
        } else {
            cursor = &entry->next;
        }
    }
}

/* Notifies renderer subsystems and D3DX surfaces of device loss and invokes any script handler. */
s32 Acknex_HandleDirect3DDeviceLost(CAcknexApp *self)
{
    K22D3dxLostCom *surface;

    self->render_state_flags = 1;
    CRenderEngine_BroadcastDeviceLost();
    CRenderEngine_BroadcastDeviceStateChange(0);

    surface = (K22D3dxLostCom *)self->render_target_surface;
    if (surface != NULL) {
        surface->lpVtbl->OnLostDevice(surface);
    }
    surface = (K22D3dxLostCom *)self->depth_stencil_surface;
    if (surface != NULL) {
        surface->lpVtbl->OnLostDevice(surface);
    }
    if (g_scr_state_80 != 0U) {
        CCScriptVM_ExecuteFunction(g_scr_state_80);
    }
    return 0;
}

/* Loads a WDL script file by name and parses its top-level declarations. */
s32 Acknex_UpdateImpl(const char *filename)
{
    u8 *script_buf;
    s32 keep_loaded;
    u32 prev_script_name;
    u32 parse_result;

    g_scr_state_131 = (u32)(uintptr_t)filename;
    script_buf = Acknex_Thunk_FileLoadImpl(filename, NULL);
    keep_loaded = (s32)g_core_state_148;
    prev_script_name = g_scr_state_136;

    if (script_buf == NULL || script_buf[0] == '\0') {
        return -1;
    }

    g_scr_state_136 = (u32)(uintptr_t)filename;
    parse_result = Acknex_ParseWDLScriptBufferDeclarations(script_buf, 0);
    if (keep_loaded == 0) {
        Acknex_StrForNumImpl(script_buf);
    }
    g_scr_state_136 = prev_script_name;
    return (s32)parse_result;
}

/* Formats a log message, dispatches it to the log window if active, and writes it to acklog. */
void Acknex_SendLogMessage(const char *fmt, ...)
{
    char *log_buf = ext_cstr_buf(&g_core_state_169);
    va_list fmt_args;

    va_start(fmt_args, fmt);
    vsprintf(log_buf, fmt, fmt_args);
    va_end(fmt_args);

    if ((g_app_state_173 & K22_APP_FLAG_NO_LOG_WINDOW) == 0U &&
        (g_render_freeze_flag != 1 || g_core_state_88 == 0U)) {
        SendMessageA(
            (HWND)(uintptr_t)g_ren_state_35,
            K22_WM_LOG_MESSAGE,
            (WPARAM)strlen(log_buf),
            (LPARAM)log_buf);
    }
    Acknex_DiagImpl("%s", log_buf);
}

/* Frees either all macro definitions or only non-constant entries when free_all is zero. */
void Acknex_FreeMacroDefinitions(s32 free_all)
{
    K22ExtMacroNode *node = (K22ExtMacroNode *)(uintptr_t)g_scr_state_160;

    if (free_all == 0) {
        K22ExtMacroNode *prev = NULL;

        while (node != NULL) {
            K22ExtMacroNode *next_node = node->next;

            if (node->kind_flag == K22_MACRO_KIND_CONST_BYTE) {
                prev = node;
            } else {
                if (prev == NULL) {
                    g_scr_state_160 = (u32)(uintptr_t)next_node;
                } else {
                    prev->next = next_node;
                }
                if (node->value != NULL) {
                    Acknex_StrForNumImpl(node->value);
                    node->value = NULL;
                }
                Acknex_StrForNumImpl(node);
            }
            node = next_node;
        }
    } else {
        while (node != NULL) {
            K22ExtMacroNode *next_node = node->next;

            g_scr_state_160 = (u32)(uintptr_t)next_node;
            if (node->value != NULL) {
                Acknex_StrForNumImpl(node->value);
                node->value = NULL;
            }
            Acknex_StrForNumImpl(node);
            node = next_node;
        }
    }
}

/* Suspends a C-Script thread onto the active wait queue if capacity remains. */
u32 Acknex_WaitOrWaitt(
    K22ExtVmScriptFunc *func,
    void *resume_ip,
    void *prev_ip,
    s32 wait_ticks,
    AcknexTypesENTITY *my_entity,
    AcknexTypesENTITY *you_entity,
    var param1,
    var param2,
    var param3,
    var param4)
{
    if (func != NULL && (g_scr_state_126 & K22_SKIP_WAIT_QUEUE_FLAG) == 0U) {
        K22ExtVmThread *cur_slot = (K22ExtVmThread *)(uintptr_t)g_scr_state_112;
        u8 *pool_end = (u8 *)(uintptr_t)g_scr_state_117 + g_scr_state_125;
        K22ExtVmThread *next_slot = (K22ExtVmThread *)&cur_slot->locals[func->param_count];

        if ((u8 *)next_slot < pool_end) {
            cur_slot->next = next_slot;
            cur_slot->func = func;
            cur_slot->resume_ip = resume_ip;
            cur_slot->wait_ticks = wait_ticks;
            cur_slot->prev_ip = prev_ip;
            cur_slot->my_entity = my_entity;
            cur_slot->you_entity = you_entity;
            cur_slot->call_param1 = param1;
            cur_slot->call_param2 = param2;
            cur_slot->call_param3 = param3;
            cur_slot->call_param4 = param4;
            Acknex_CopyWaypointVectors(cur_slot->locals, func->param_count);
            g_scr_state_112 = (u32)(uintptr_t)next_slot;
            next_slot->next = NULL;
        }
    }
    return 0U;
}

/* Rotates fixed-point vector vec in-place by fixed-point Euler angles ang. */
u32 Acknex_VecRotateImpl(AcknexTypesVECTOR *vec, const AcknexTypesANGLE *ang)
{
    K22Vec3f vec_f;
    K22Vec3f ang_f;
    K22Mat3x3 rot_mat;

    vec_f.x = (f32)vec->x / ACKNEX_FIXED_SCALE_F;
    vec_f.y = (f32)vec->y / ACKNEX_FIXED_SCALE_F;
    vec_f.z = (f32)vec->z / ACKNEX_FIXED_SCALE_F;

    ang_f.x = (f32)ang->pan / ACKNEX_FIXED_SCALE_F;
    ang_f.y = (f32)ang->tilt / ACKNEX_FIXED_SCALE_F;
    ang_f.z = (f32)ang->roll / ACKNEX_FIXED_SCALE_F;

    Acknex_BuildRotationMatrix3x3FromEulerDeg(&ang_f, &rot_mat);
    CBspCollisionTree_TransformVectorByMatrix3x3(&vec_f, &rot_mat, &vec_f);

    vec->x = (s32)(vec_f.x * ACKNEX_FIXED_SCALE_F);
    vec->y = (s32)(vec_f.y * ACKNEX_FIXED_SCALE_F);
    vec->z = (s32)(vec_f.z * ACKNEX_FIXED_SCALE_F);

    *g_ack_result = ACK_VAR_FROM_INT(1);
    return (u32)ACK_VAR_FROM_INT(1);
}

/* Registers built-in engine variable/skill symbols and exports subsystem variable tables. */
s32 Acknex_RegisterBuiltinEngineSkillSymbols(void)
{
    const K22BuiltinSkillDesc *table =
        (const K22BuiltinSkillDesc *)(ext_u32_ptr(&g_core_state_12) - K22_BUILTIN_SKILL_ANCHOR_OFF);
    const K22BuiltinSkillDesc *desc;
    u32 *export_slot;

    if (table[0].name != NULL) {
        for (desc = table; desc->name != NULL; desc += 1) {
            s32 reg_status = Acknex_RegisterSkillSymbol(desc->name);
            K22CoreSymbolEntry *sym_entry;
            K22CoreScriptSymbol *skill_sym;

            if (reg_status < 0) {
                return reg_status;
            }
            sym_entry = (K22CoreSymbolEntry *)(uintptr_t)g_ren_state_48;
            if (sym_entry != NULL) {
                sym_entry->reserved_08 |= K22_SYM_REF_FLAG;
            }
            skill_sym = (K22CoreScriptSymbol *)(uintptr_t)g_core_state_107;
            skill_sym->vec[0] = (var)desc->init_x;
            skill_sym->vec[1] = (var)desc->init_y;
            skill_sym->vec[2] = (var)desc->init_z;
            *desc->target_ptr = (u32 *)&skill_sym->vec[0];
            skill_sym->flags |= desc->flags;
        }
    }

    export_slot = &g_core_state_32;
    desc = table;
    while (desc->name[0] != '_') {
        *export_slot = (u32)(uintptr_t)(*desc->target_ptr);
        export_slot += 1;
        desc += 1;
    }

    CScriptCompiler_ExportEngineVariablePointers((u32 **)&g_core_state_33);
    CScriptCompiler_ExportCompilerVariablePointers((u32 **)&g_core_state_34);
    g_app_state_31 = 1U;
    g_core_state_55 = (u32)(uintptr_t)&g_bsp_state_46;
    g_core_state_54 = (u32)(uintptr_t)&g_bsp_state_44;
    g_core_state_53 = (u32)(uintptr_t)&g_scr_state_183;
    g_core_state_52 = (u32)(uintptr_t)&g_ren_state_522;
    return 0;
}
