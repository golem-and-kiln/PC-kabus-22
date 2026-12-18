/* Core Acknex runtime extra: WinMain lifecycle, video mode setup, symbol registry, allocators, and main frame loop. */

#include "core/acknex_runtime_extra.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

static s32 fixed_mul_round(s32 lhs, s32 rhs)
{
    s64 product = (s64)lhs * (s64)rhs;
    u32 shifted = (u32)((u64)product >> 10);
    u32 round_bit = (u32)(((u64)product >> 9) & K22_TIME_ROUND_BIT);
    return (s32)(shifted + round_bit);
}

static void apply_screen_dimensions_and_palette(s32 bpp, u32 windowed_flag)
{
    var *screen_size = (var *)(uintptr_t)g_core_state_106;

    g_screen_width_px = (s32)g_ren_state_67;
    g_core_state_70 = g_ren_state_67;
    g_screen_height_px = (s32)g_ren_state_69;
    g_core_state_71 = g_ren_state_69;
    g_ren_state_625 = windowed_flag;
    g_core_state_27 = (u32)bpp;
    screen_size[0] = g_screen_width_px * K22_EXTRA_VAR_ONE;
    screen_size[1] = g_screen_height_px * K22_EXTRA_VAR_ONE;

    if (g_bsp_state_100 != 0U) {
        u32 palette_handle = g_bsp_state_100;
        Acknex_SanitizePaletteBlackEntries(palette_handle);
        CAcknexApp_SetD3DPaletteEntries((const void *)(uintptr_t)palette_handle);
    }
    g_ren_state_624 = 0U;
    g_render_in_portal_view = 1;
}

/* Releases all DirectShow graph stream nodes and clears the shared stream list. */
void Acknex_ReleaseAllSharedIndexBuffers(void)
{
    K22SharedLinkedNode *node = (K22SharedLinkedNode *)(uintptr_t)g_core_state_159;

    while (node != NULL) {
        K22SharedLinkedNode *next_node = node->next;
        Acknex_ReleaseDirectShowGraph(node);
        node = next_node;
    }
    CAcknexApp_FreeLinkedNodeChain((void **)(void *)&g_core_state_159);
}

/* Looks up a symbol by name and verifies its registered type tag when expected_type != 0. */
K22CoreSymbolEntry *Acknex_FindSymbolByType(const char *name, s32 expected_type)
{
    K22CoreSymbolEntry **bucket;
    K22CoreSymbolEntry *entry;

    if (g_core_state_80 == 0U) {
        return NULL;
    }
    bucket = Acknex_GetSymbolHashBucket(name);
    if (bucket == NULL) {
        return NULL;
    }
    entry = Acknex_FindSymbolAndMarkReferenced(name, *bucket);
    if (expected_type != 0 && entry != NULL) {
        if (entry->obj_ptr != NULL) {
            if (entry->sym_type == expected_type) {
                return entry;
            }
            g_ren_state_1 = 1U;
            {
                const char *actual_desc = Acknex_LookupTypeDescriptor(entry->sym_type);
                const char *expected_desc = Acknex_LookupTypeDescriptor(expected_type);
                if (actual_desc != NULL && expected_desc != NULL) {
                    CScriptCompiler_ReportScriptError("Wrong typ", name, 0, actual_desc, "133");
                } else {
                    CScriptCompiler_ReportScriptError("Wrong typ", name, 0, NULL, "133");
                }
            }
        }
        return NULL;
    }
    return entry;
}

/* Clamps video dimensions/bpp, invokes SetVideoMode if requested, and updates screen metrics. */
void Acknex_ApplyVideoModeSettings(
    s32 width,
    s32 height,
    s32 bpp,
    u32 windowed_flag,
    s32 call_set_mode)
{
    if (bpp > K22_VIDEO_MAX_BPP) {
        bpp = K22_VIDEO_MAX_BPP;
    }
    if (width > (s32)g_core_state_22) {
        width = (s32)g_core_state_22;
    }
    if (height > (s32)g_core_state_23) {
        height = (s32)g_core_state_23;
    }
    if (g_d3d_device_ready != 0 && call_set_mode != 0) {
        if (CAcknexApp_SetVideoMode(width, height, (u32)bpp, windowed_flag) == 0U) {
            return;
        }
    }
    apply_screen_dimensions_and_palette(bpp, windowed_flag);
}

/* Registers a new symbol in the global hash table or reports a duplicate/mismatch error. */
s32 Acknex_RegisterSymbol(const char *name, s32 sym_type, void *obj_ptr, s32 flags)
{
    K22CoreSymbolEntry **bucket;
    K22CoreSymbolEntry *existing;
    K22CoreSymbolAlloc *alloc_node;
    size_t name_len;

    g_ren_state_48 = 0U;
    if (g_core_state_80 == 0U) {
        void *table_mem = Acknex_AllocZeroMemory(K22_SYMTAB_INIT_BYTES);
        if (table_mem == NULL) {
            return -2;
        }
        g_core_state_80 = (u32)(uintptr_t)table_mem;
    }

    bucket = Acknex_GetSymbolHashBucket(name);
    if (bucket == NULL) {
        return -1;
    }

    existing = Acknex_FindSymbolAndMarkReferenced(name, *bucket);
    if (existing != NULL) {
        g_ren_state_48 = (u32)(uintptr_t)existing;
        if (sym_type != 0 && existing->obj_ptr != NULL && existing->sym_type != sym_type) {
            const char *existing_desc = Acknex_LookupTypeDescriptor(existing->sym_type);
            const char *new_desc = Acknex_LookupTypeDescriptor(sym_type);
            g_ren_state_1 = 1U;
            if (existing_desc != NULL && new_desc != NULL) {
                CScriptCompiler_ReportScriptError("Double definition", name, 0, existing_desc, "135");
            } else {
                CScriptCompiler_ReportScriptError("Double definition", name, 0, NULL, "135");
            }
            g_ren_state_48 = 0U;
            return -1;
        }
        if (flags == 1) {
            const char *existing_desc = Acknex_LookupTypeDescriptor(existing->sym_type);
            const char *new_desc = Acknex_LookupTypeDescriptor(sym_type);
            if (existing_desc != NULL && new_desc != NULL) {
                CScriptCompiler_ReportScriptError("Double definition", name, 0, existing_desc, "136");
            } else {
                CScriptCompiler_ReportScriptError("Double definition", name, 0, NULL, "136");
            }
        }
        return -1;
    }

    name_len = strlen(name);
    alloc_node = (K22CoreSymbolAlloc *)Acknex_AllocZeroMemory(
        (u32)(sizeof(K22CoreSymbolEntry) + name_len + 2U));
    if (alloc_node == NULL) {
        return -2;
    }

    alloc_node->entry.name = alloc_node->name_buf;
    strcpy(alloc_node->name_buf, name);
    alloc_node->entry.next = *bucket;
    *bucket = &alloc_node->entry;
    alloc_node->entry.sym_type = sym_type;
    alloc_node->entry.obj_ptr = obj_ptr;
    if (*(const u8 *)&g_core_state_78 != 0U) {
        alloc_node->entry.reserved_08 |= K22_SYM_REG_IN_SCRIPT_FLAG;
    }
    g_ren_state_48 = (u32)(uintptr_t)&alloc_node->entry;
    g_core_state_79 += 1U;
    return 0;
}

/* Replicates an entity skill scalar or 3D vector over the server or client network buffer. */
u32 Acknex_SendSkillImpl(var *skill_ptr, u32 flags)
{
    u32 *entity_words = (u32 *)CWorldEntityMgr_ValidateElementAddress(&g_render_engine, skill_ptr);
    u32 is_vec3;
    s32 pkt_tag;
    s32 entity_id;
    s32 skill_offset;

    if (entity_words == NULL) {
        return 0U;
    }
    if ((entity_words[0] & K22_SKILL_ENTITY_TAG_MASK) != K22_SKILL_ENTITY_TAG_VAL) {
        return (u32)K22_EXTRA_VAR_ONE;
    }
    if ((flags & K22_SKILL_FLAG_CHECK_STATE) != 0U &&
        (g_ent_state_56 & K22_SKILL_STATE_READY_MASK) == 0U) {
        return 0U;
    }

    is_vec3 = flags & K22_SKILL_FLAG_VEC3;
    pkt_tag = (is_vec3 != 0U) ? K22_SKILL_PKT_VEC3 : K22_SKILL_PKT_SINGLE;
    entity_id = (s32)(entity_words[0] & K22_SKILL_ENTITY_ID_MASK);
    skill_offset = (s32)(ptrdiff_t)((const u8 *)skill_ptr - (const u8 *)entity_words);

    if (((u32)g_render_freeze_flag & K22_SKILL_SV_MODE_BIT) != 0U) {
        if ((flags & K22_SKILL_FLAG_FORCE_CLIENT) != 0U ||
            (Acknex_IsClientNetworkSendReady(entity_words) != 0 &&
             (entity_words[0x19] & K22_SKILL_ENTITY_BUSY_MASK) == 0U)) {
            if (Acknex_FlushClientSkillBuffer(entity_words, flags & K22_SKILL_CLIENT_FLUSH_MASK) == 0) {
                return 0U;
            }
            CWorldEntityMgr_WriteNetBufferByte(&g_world_entity_mgr, pkt_tag);
            CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, entity_id);
            CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, skill_offset);
            CWorldEntityMgr_WriteNetBufferInt32(&g_world_entity_mgr, skill_ptr[0]);
            if (is_vec3 != 0U) {
                CWorldEntityMgr_WriteNetBufferInt32(&g_world_entity_mgr, skill_ptr[1]);
                CWorldEntityMgr_WriteNetBufferInt32(&g_world_entity_mgr, skill_ptr[2]);
            }
        }
    } else if (g_render_freeze_flag == K22_SKILL_CL_MODE_VAL) {
        CWorldEntityMgr *broadcast_mgr = (CWorldEntityMgr *)(void *)&g_ent_state_61;
        CWorldEntityMgr_CheckFlushBroadcastBuffer(
            ((flags & K22_SKILL_FLAG_UNRELIABLE) == 0U) ? K22_SKILL_FLAG_UNRELIABLE : 0U);
        CWorldEntityMgr_WriteNetBufferByte(broadcast_mgr, pkt_tag);
        CWorldEntityMgr_WriteNetBufferInt16(broadcast_mgr, entity_id);
        CWorldEntityMgr_WriteNetBufferInt16(broadcast_mgr, skill_offset);
        CWorldEntityMgr_WriteNetBufferInt32(broadcast_mgr, skill_ptr[0]);
        if (is_vec3 != 0U) {
            CWorldEntityMgr_WriteNetBufferInt32(broadcast_mgr, skill_ptr[1]);
            CWorldEntityMgr_WriteNetBufferInt32(broadcast_mgr, skill_ptr[2]);
        }
    }

    return (u32)K22_EXTRA_VAR_ONE;
}

/* Engine WinMain entry point: initializes subsystems, creates main window, and pumps message loop. */
u32 WINAPI Acknex_EngineOpenMain(
    K22Hinstance hinstance,
    K22Hinstance prev_inst,
    const char *cmd_line,
    s32 cmd_show)
{
    char *exe_path = (char *)(void *)&g_core_state_182;
    char *exe_dir = (char *)(void *)&g_core_state_183;
    char *exe_name = (char *)(void *)&g_bsp_state_12;
    char *self_path = (char *)(void *)&g_core_state_181;
    char *cur_dir = (char *)(void *)&g_core_state_185;
    MSG *msg_slot = (MSG *)(void *)&g_core_state_195;
    u32 *engine_state_words = &g_aud_state_53;
    s32 word_idx;
    char *last_slash;
    size_t cur_len;
    HWND main_hwnd;

    (void)prev_inst;

    for (word_idx = 0; word_idx < K22_OPEN_MAIN_ZERO_DWORDS; word_idx += 1) {
        engine_state_words[word_idx] = 0U;
    }
    g_aud_state_53 = (u32)(uintptr_t)hinstance;
    g_core_state_177 = (u32)(uintptr_t)cmd_line;
    g_core_state_175 = (u32)cmd_show;
    g_app_state_172 = 0U;
    g_core_state_176 = K22_STARTUP_STYLE_POPUP_DEFAULT;
    g_app_state_174 = (u32)(GetSystemMetrics(SM_CXSCREEN) - 1);
    g_app_state_175 = (u32)(GetSystemMetrics(SM_CYSCREEN) - 1);

    GetModuleFileNameA(NULL, exe_path, 0xFFU);
    strcpy(exe_dir, exe_path);
    last_slash = strrchr(exe_dir, '\\');
    if (last_slash != NULL) {
        strncpy(exe_name, &last_slash[1], 0x1FU);
        last_slash[1] = '\0';
    }
    strcpy(self_path, exe_path);

    GetCurrentDirectoryA(0xFFU, cur_dir);
    cur_len = strlen(cur_dir);
    if (cur_len > 0U && cur_dir[cur_len - 1U] != '\\') {
        strcat(cur_dir, "\\");
    }

    Acknex_InitEngineGlobalPointers();
    Acknex_ParseCommandLineOptions(cmd_line);
    Acknex_DetectWindowsVersionAndUser();
    Acknex_DiagImpl("\nApp %s%s in %s", exe_dir, exe_name, cur_dir);
    Acknex_InitOverlayRenderCallbacks();
    Acknex_InitSplashAndDefaultFont("acknex.wdf", hinstance);

    main_hwnd = (HWND)(uintptr_t)Acknex_CreateMainWindow(
        (const K22MainWindowParams *)(uintptr_t)g_core_state_197,
        hinstance,
        (void *)(uintptr_t)Acknex_MainEngineWindowProc);
    g_ren_state_35 = (u32)(uintptr_t)main_hwnd;
    if (main_hwnd == NULL) {
        Acknex_FatalErrorAbort(2U, 0U, 0U);
        Acknex_ReleaseSplashScreenResource();
        return 0U;
    }

    CAudioMgr_InitAudioAndInputSubsystems(g_aud_state_53, g_ren_state_35);
    PostMessageA(main_hwnd, K22_WM_SPLASH_STARTUP_MSG, 0U, 0);

    while ((g_app_state_173 & K22_APP_FLAG_RUNNING_MASK) == 0U) {
        GetMessageA(msg_slot, NULL, 0U, 0U);
        TranslateMessage(msg_slot);
        DispatchMessageA(msg_slot);
    }

    SetFocus((HWND)(uintptr_t)g_ren_state_35);
    while (Acknex_PumpWindowMessagesPeek() != 0U) {
    }
    Acknex_PumpWindowMessagesWait();
    return g_core_state_196;
}

/* Switches display resolution, bit depth, and fullscreen/windowed state via C-Script video_* calls. */
s32 Acknex_VideoSetOrVideoSwitch(
    var mode,
    var depth,
    var screen,
    var custom_width,
    var custom_height)
{
    const K22VideoModeEntry *modes = (const K22VideoModeEntry *)(const void *)&g_core_state_20;
    s32 target_w;
    s32 target_h;
    s32 target_bpp;
    u32 windowed_flag;

    if (g_render_freeze_flag == 1) {
        return 1;
    }

    Acknex_SwitchVideoModeWithFallback();
    if (mode == 0) {
        if (custom_width == 0) {
            target_w = g_screen_width_px;
            target_h = g_screen_height_px;
        } else {
            target_w = custom_width >> 10;
            target_h = custom_height >> 10;
        }
    } else {
        u32 mode_idx = (u32)((mode >> 10) - 1);
        if (mode_idx > K22_VIDEO_MODE_MAX_IDX) {
            *g_ack_result = 0;
            return 0;
        }
        target_w = modes[mode_idx].width;
        target_h = modes[mode_idx].height;
    }

    if (depth == 0) {
        target_bpp = (s32)g_core_state_27;
    } else {
        target_bpp = depth >> 10;
    }

    if (target_bpp != K22_VIDEO_BPP_8 &&
        target_bpp != K22_VIDEO_BPP_16 &&
        target_bpp != K22_VIDEO_BPP_24 &&
        target_bpp != K22_VIDEO_BPP_32) {
        *g_ack_result = 0;
        return 0;
    }

    if (screen == 0) {
        windowed_flag = g_ren_state_625;
    } else {
        windowed_flag = (screen < K22_EXTRA_VAR_HALF_PLUS_ONE) ? 1U : 0U;
    }

    if (target_w == g_screen_width_px &&
        target_h == g_screen_height_px &&
        target_bpp == (s32)g_core_state_27 &&
        windowed_flag == g_ren_state_625) {
        *g_ack_video_depth = (s32)g_core_state_27 * K22_EXTRA_VAR_ONE;
        *g_ack_video_screen = (g_ren_state_625 != 0U) ? K22_EXTRA_VAR_ONE : (K22_EXTRA_VAR_ONE * 2);
    } else {
        if (target_bpp > K22_VIDEO_MAX_BPP) {
            target_bpp = K22_VIDEO_MAX_BPP;
        }
        if (target_w > (s32)g_core_state_22) {
            target_w = (s32)g_core_state_22;
        }
        if (target_h > (s32)g_core_state_23) {
            target_h = (s32)g_core_state_23;
        }
        if (g_d3d_device_ready != 0 &&
            CAcknexApp_SetVideoMode(target_w, target_h, (u32)target_bpp, windowed_flag) == 0U) {
            *g_ack_result = 0;
            return 0;
        }

        apply_screen_dimensions_and_palette(target_bpp, windowed_flag);
        if (mode != 0) {
            *g_ack_video_mode = mode;
        }
        *g_ack_video_depth = (s32)g_core_state_27 * K22_EXTRA_VAR_ONE;
        *g_ack_video_screen = (g_ren_state_625 != 0U) ? K22_EXTRA_VAR_ONE : (K22_EXTRA_VAR_ONE * 2);
    }

    if (mode == 0) {
        mode = K22_EXTRA_VAR_ONE;
    }
    *g_ack_result = mode;
    return mode;
}

/* Removes registered skill entries whose lifetime flags match mask and clears skill tail state. */
void Acknex_PurgeSkillSymbolsByMask(u8 mask)
{
    K22CoreScriptSymbol **cursor = (K22CoreScriptSymbol **)(void *)&g_core_state_136;

    while (*cursor != NULL) {
        K22CoreScriptSymbol *node = *cursor;
        u32 sym_flags = node->flags;
        u32 remove_node = 0U;

        if (((sym_flags & K22_SKILL_PURGE_LOCAL_FLAG) != 0U && (mask & K22_SKILL_MASK_LOCAL) != 0U) ||
            ((sym_flags & K22_SKILL_PURGE_STATIC_FLAG) != 0U && (mask & K22_SKILL_MASK_STATIC) != 0U) ||
            ((sym_flags & K22_SKILL_PURGE_VAR_FLAG) != 0U && (mask & K22_SKILL_MASK_GLOBAL) != 0U) ||
            ((sym_flags & K22_SKILL_PURGE_NONZERO_MASK) == 0U && (mask & K22_SKILL_MASK_GLOBAL) != 0U)) {
            remove_node = 1U;
        }

        if (remove_node != 0U) {
            *cursor = node->next;
            Acknex_RemoveSymbol(node->name, 0);
            Acknex_StrForNumImpl(node);
        } else {
            cursor = &node->next;
        }
    }

    g_app_state_31 = 0U;
}

/* Resolves a named symbol's backing object pointer and optionally reports type-specific missing errors. */
void *Acknex_ResolveSymbolObject(const char *name, u32 symbol_type, s32 report_missing)
{
    K22CoreSymbolEntry *entry;

    if (name == NULL || name[0] == '\0') {
        return NULL;
    }

    entry = Acknex_FindSymbolByType(name, (s32)symbol_type);
    if (entry != NULL) {
        return entry->obj_ptr;
    }

    if (report_missing != 0) {
        const char *err_prefix = NULL;
        switch (symbol_type) {
        case K22_OBJ_TYPE_ENTITY:
            err_prefix = "Object unknown";
            break;
        case 3U:
        case K22_OBJ_TYPE_VIEW:
        case K22_OBJ_TYPE_MATERIAL:
            err_prefix = "Not found - ";
            break;
        case K22_OBJ_TYPE_TEXT:
            err_prefix = "Text unknown";
            break;
        case K22_OBJ_TYPE_STRING:
            err_prefix = "String -";
            break;
        case 7U:
            err_prefix = "Font unknown";
            break;
        case K22_OBJ_TYPE_BMAP:
            err_prefix = "Bitmap unknown";
            break;
        case 9U:
            err_prefix = "Skill unknown";
            break;
        case 10U:
            err_prefix = "Sound/Music";
            break;
        case K22_OBJ_TYPE_PANEL:
            err_prefix = "Panel unknown";
            break;
        default:
            return NULL;
        }
        if (strcmp(err_prefix, "[Esc] hit") != 0) {
            CScriptCompiler_ReportScriptError(err_prefix, name, 0, NULL, "137");
        }
    }
    return NULL;
}

/* Initializes the Direct3D display mode with downward/upward fallback across standard resolutions. */
void Acknex_SwitchVideoModeWithFallback(void)
{
    const K22VideoModeEntry *modes = (const K22VideoModeEntry *)(const void *)&g_core_state_20;
    s32 mode_var;
    s32 mode_idx;

    if (g_core_state_226 != 0U) {
        return;
    }

    g_core_state_27 = (u32)(*g_ack_video_depth >> 10);
    mode_var = *g_ack_video_mode >> 10;
    mode_idx = mode_var - 1;
    g_ren_state_625 = (*g_ack_video_screen < K22_EXTRA_VAR_HALF_PLUS_ONE) ? 1U : 0U;
    g_core_state_226 = 1U;

    Acknex_ConfigureDisplayWindowMetrics();
    if (CAcknexApp_InitGraphics(
            (K22Hwnd)(uintptr_t)g_ren_state_35,
            modes[mode_idx].width,
            modes[mode_idx].height,
            g_core_state_27,
            g_ren_state_625) == 0U) {
        s32 found = 0;
        s32 fixed_mode = mode_var * K22_EXTRA_VAR_ONE;

        for (;;) {
            mode_idx -= 1;
            fixed_mode -= K22_EXTRA_VAR_ONE;
            if (mode_idx < K22_VIDEO_FALLBACK_MIN_IDX) {
                if (mode_var < K22_VIDEO_FALLBACK_UP_LIMIT) {
                    *g_ack_video_mode = (mode_var + 1) * K22_EXTRA_VAR_ONE;
                    if (CAcknexApp_InitGraphics(
                            (K22Hwnd)(uintptr_t)g_ren_state_35,
                            modes[mode_var].width,
                            modes[mode_var].height,
                            g_core_state_27,
                            g_ren_state_625) != 0U) {
                        found = 1;
                    }
                }
                break;
            }
            *g_ack_video_mode = fixed_mode;
            if (CAcknexApp_InitGraphics(
                    (K22Hwnd)(uintptr_t)g_ren_state_35,
                    modes[mode_idx].width,
                    modes[mode_idx].height,
                    g_core_state_27,
                    g_ren_state_625) != 0U) {
                found = 1;
                break;
            }
        }

        if (found == 0) {
            Acknex_ErrorDispatch_Error(K22_ERR_VIDEO_INIT_FAILED, NULL, 0);
            return;
        }
    }

    Acknex_DiagImpl("\nBuild video tables");
    Acknex_ApplyVideoModeSettings(g_screen_width_px, g_screen_height_px, (s32)g_core_state_27, g_ren_state_625, 0);
    CBspCollisionTree_RebuildGammaAndRgb565LookupTables();
}

/* Starts main/starter functions on first tick, updates clocks/timers, and runs one complete frame. */
void Acknex_RunEngineFrameAndStarterLoop(void)
{
    const char *exit_msg = NULL;
    time_t cur_time;
    struct tm *local_tm;
    s32 fps_cap;
    s32 min_frame_var;
    s32 frame_ticks;
    s32 prev_time;
    s32 max_frame_var;
    s32 time_denom;
    f32 *prev_timer_sec = (f32 *)(void *)&g_core_state_81;
    f32 *cur_timer_sec = (f32 *)(void *)&g_core_state_82;
    f32 *frame_sec_f = (f32 *)(void *)&g_core_state_84;
    f64 *elapsed_sec_d = (f64 *)(void *)&g_ent_state_53;

    if (*(const u8 *)&g_core_state_91 == 0U) {
        K22RuntimeScriptFunc *main_func = (K22RuntimeScriptFunc *)(uintptr_t)g_scr_state_75;
        K22RuntimeScriptFunc *func_iter;

        Sleep(K22_LOOP_STARTUP_SLEEP_MS);
        if (g_render_freeze_flag != 1) {
            Acknex_SwitchVideoModeWithFallback();
        }
        if ((g_ren_state_86 & K22_CMD_SRC_LEVEL_BIT) != 0U) {
            CWorldEntityMgr_LoadLevelAndRestartSubsystems((const char *)(const void *)&g_core_state_190);
        }

        CCScriptVM_WaitTicks(main_func);
        Acknex_DiagImpl("\nMain started");
        for (func_iter = (K22RuntimeScriptFunc *)(uintptr_t)g_ent_state_8;
             func_iter != NULL;
             func_iter = (K22RuntimeScriptFunc *)func_iter->link.next) {
            if (func_iter != main_func && (func_iter->flags & K22_STARTER_FUNC_BIT) != 0U) {
                Acknex_DiagImpl("\n%s started", func_iter->link.name);
                CCScriptVM_WaitTicks(func_iter);
            }
        }

        *(u8 *)&g_core_state_91 = 1U;
        g_core_state_89 = 1U;
        Acknex_DiagImpl("\nMain loop..");
    } else if (g_core_state_89 != 0U) {
        Acknex_DiagImpl("\nMain loop..");
    }

    if (Acknex_UpdateKeyboardAndMovementAxes() != 0U) {
        exit_msg = "\nForced exit";
    } else {
        cur_time = time(NULL);
        local_tm = localtime(&cur_time);
        *g_ack_sys_seconds = local_tm->tm_sec * K22_EXTRA_VAR_ONE;
        *g_ack_sys_minutes = local_tm->tm_min * K22_EXTRA_VAR_ONE;
        *g_ack_sys_hours = local_tm->tm_hour * K22_EXTRA_VAR_ONE;
        *g_ack_sys_day = local_tm->tm_mday * K22_EXTRA_VAR_ONE;
        *g_ack_sys_month = (local_tm->tm_mon + 1) * K22_EXTRA_VAR_ONE;
        *g_ack_sys_year = (local_tm->tm_year + 1900) * K22_EXTRA_VAR_ONE;
        *g_ack_sys_dow = ((local_tm->tm_wday + 6) % 7 + 1) * K22_EXTRA_VAR_ONE;
        *g_ack_sys_doy = (local_tm->tm_yday + 1) * K22_EXTRA_VAR_ONE;

        fps_cap = K22_EXTRA_VAR_ONE;
        if (*(const s32 *)(uintptr_t)g_core_state_121 >= K22_EXTRA_VAR_ONE) {
            fps_cap = *(const s32 *)(uintptr_t)g_core_state_121;
        }
        min_frame_var = (s32)((K22_EXTRA_MIN_SLEEP_NUM << 10) / (s64)fps_cap);

        *g_ack_time_total = 0;
        *cur_timer_sec = Acknex_TimerImpl(K22_TIMER_CMD_RESET);
        *elapsed_sec_d = (f64)(*cur_timer_sec - *prev_timer_sec);
        *g_ack_time_total = (s32)((f32)(*elapsed_sec_d * 1000.0) * K22_EXTRA_VAR_SCALE_F);

        while (*g_ack_time_total < min_frame_var) {
            Sleep((DWORD)((min_frame_var - *g_ack_time_total) >> 10));
            *cur_timer_sec = Acknex_TimerImpl(K22_TIMER_CMD_RESET);
            *elapsed_sec_d = (f64)(*cur_timer_sec - *prev_timer_sec);
            *g_ack_time_total = (s32)((f32)(*elapsed_sec_d * 1000.0) * K22_EXTRA_VAR_SCALE_F);
        }

        *prev_timer_sec = *cur_timer_sec;
        frame_ticks = (s32)(((s64)*g_ack_time_total * 1024LL) / K22_EXTRA_FRAME_MS_SCALE);
        if (frame_ticks < 1) {
            frame_ticks = 1;
        }
        *g_ack_time_frame = frame_ticks;
        *g_ack_total_ticks += *g_ack_time_frame;
        *g_ack_total_frames += K22_EXTRA_VAR_ONE;

        prev_time = *g_ack_time;
        if (*g_ack_fps_lock == 0) {
            *g_ack_time = *g_ack_time_frame;
        } else {
            s32 lock_fps = K22_EXTRA_VAR_ONE;
            if (*(const s32 *)(uintptr_t)g_core_state_121 >= K22_EXTRA_VAR_ONE) {
                lock_fps = *(const s32 *)(uintptr_t)g_core_state_121;
            }
            *g_ack_time = (s32)(K22_EXTRA_FPS_DIV_NUM / (s64)lock_fps);
        }

        fps_cap = K22_EXTRA_VAR_ONE;
        if (*g_ack_fps_min >= K22_EXTRA_VAR_ONE) {
            fps_cap = *g_ack_fps_min;
        }
        max_frame_var = (s32)(K22_EXTRA_FPS_DIV_NUM / (s64)fps_cap);
        if (*g_ack_time < K22_EXTRA_MIN_FRAME_TICKS) {
            *g_ack_time = K22_EXTRA_MIN_FRAME_TICKS;
        } else if (*g_ack_time > max_frame_var) {
            *g_ack_time = max_frame_var;
        }

        *g_ack_time = fixed_mul_round(*g_ack_time, *g_ack_time_factor);
        *g_ack_time += fixed_mul_round(prev_time - *g_ack_time, *g_ack_time_smooth);

        *frame_sec_f = (f32)*g_ack_time / K22_EXTRA_VAR_SCALE_F;
        time_denom = K22_EXTRA_MIN_FRAME_TICKS;
        if (*g_ack_time >= K22_EXTRA_MIN_FRAME_TICKS) {
            time_denom = *g_ack_time;
        }
        *g_ack_time_fac = (s32)(K22_EXTRA_TIME_FAC_NUM / (s64)time_denom);

        if (g_core_state_89 != 0U) {
            Acknex_DiagImpl(".");
        }
        Acknex_TickScriptSchedulerAndKeyEvents();
        if (g_core_state_89 != 0U) {
            Acknex_DiagImpl(".");
        }
        if (*g_ack_freeze_mode < 1) {
            CParticlePoolMgr_TickAllParticlesAndEvents();
        }
        if (g_core_state_89 != 0U) {
            Acknex_DiagImpl(".");
        }
        Acknex_UpdateDirectShowStreams();
        CAudioMgr_UpdateAudioStreamsAndVolume();
        if (g_core_state_89 != 0U) {
            Acknex_DiagImpl(".");
        }
        if (Acknex_ProcessPendingLevelAndSaveCommands() != 0) {
            exit_msg = "\nNormal exit";
        } else {
            if (g_core_state_89 != 0U) {
                Acknex_DiagImpl(".");
            }
            CWorldEntityMgr_ProcessServerAndClientNetPackets();
            if (g_core_state_89 != 0U) {
                Acknex_DiagImpl(".");
            }
            Acknex_UpdateSimulationFrame();
            CPhysicsOde_ProcessSphereTreeUpdatesWrapper();
            if (*g_ack_freeze_mode < 1) {
                Acknex_DiagImpl("");
                CPhysicsOde_TickPhysicsAndWaterSimulation(
                    ((f32)*g_ack_time / K22_EXTRA_VAR_SCALE_F) / K22_EXTRA_PHYSICS_DIVISOR);
            }
            g_core_state_89 = 0U;
            return;
        }
    }

    if (exit_msg != NULL) {
        Acknex_DiagImpl(exit_msg);
        g_app_state_173 &= K22_APP_FLAG_CLEAR_RUN_MASK;
    }
}

/* Appends a 20-byte contact record to a K22ContactVector20 container, growing capacity if full. */
void K22_THISCALL Acknex_Vector20PushBack(K22ContactVector20 *vec, const K22ContactRecord20 *item)
{
    s32 count = 0;

    if (vec->first != NULL) {
        count = (s32)(vec->last - vec->first);
    }

    if (vec->first != NULL && count < (s32)(vec->end - vec->first)) {
        Acknex_FillContactArrayCount(vec->last, 1U, item);
        vec->last += 1;
        return;
    }

    {
        K22ContactRecord20 *out_iter = NULL;
        Acknex_Vector20InsertElement(vec, &out_iter, vec->last, item);
    }
}

/* Releases input, script, asset, skill, symbol table, and WRS archive resources by mask. */
void Acknex_FreeEngineResources(u32 flags)
{
    CAudioMgr_SndStopallImpl();
    Acknex_FreeExpressionBuffer();

    if ((flags & K22_FREE_RES_INPUT_BIT) != 0U) {
        Acknex_DiagImpl("\nFree input");
        Acknex_ClearInputCaptureState();
        if ((flags & K22_FREE_RES_INKEY_BIT) != 0U) {
            Acknex_ReadInkeyCharFromBuffer();
        }
    }

    if ((flags & K22_FREE_RES_OBJECTS_BIT) != 0U) {
        Acknex_DiagImpl(",path");
        Acknex_FreeSearchPaths();
        Acknex_DiagImpl(",funcs");
        CScriptCompiler_PurgeCompiledScriptFunctions();
        Acknex_DiagImpl(",panels");
        Acknex_FreePanelsAndTexts();
        Acknex_DiagImpl(",defs");
        Acknex_FreeMacroDefinitions(0);
        Acknex_DiagImpl(",syns");
        Acknex_FreeSavegamePointerFixupsList();
        Acknex_DiagImpl(",views");
        Acknex_FreeScriptStructureList();
        Acknex_DiagImpl(",strings");
        Acknex_PurgeAllStringSymbols();
        Acknex_DiagImpl(",vars..ok");
        Acknex_PurgeAllVarSymbols();
    }

    if ((flags & K22_FREE_RES_ASSETS_BIT) != 0U) {
        Acknex_DiagImpl("\nFree sounds");
        CWorldEntityMgr_Thunk_RemoveEntity();
        Acknex_DiagImpl(",bmaps");
        Acknex_PurgeAllBitmaps();
        Acknex_DiagImpl(",fonts");
        Acknex_PurgeAllFonts();
        Acknex_ReleaseObjectTextures();
    }

    Acknex_PurgeSkillSymbolsByMask((u8)(flags & K22_FREE_RES_SKILL_MASK));
    Acknex_DiagImpl(",hash");
    Acknex_PurgeSymbolTable(flags);
    Acknex_PurgeSymbolTable(K22_FREE_RES_EXT_SYM_MASK);

    if ((flags & K22_FREE_RES_INPUT_BIT) != 0U) {
        Acknex_DiagImpl(",defs1");
        Acknex_FreeMacroDefinitions(1);
        Acknex_DiagImpl(",script");
        Acknex_NoOpPortalHook(NULL, NULL);
        CWrsVfs_CloseAllResourceArchives();
    }

    Acknex_DiagImpl("..ok");
}

/* Logs an error message and frees engine resources when script compilation errors occurred. */
u32 Acknex_ShutdownEngineOnError(const char *msg)
{
    if (g_scr_state_133 == 0U) {
        return 0U;
    }
    Acknex_SendLogMessage("%s", msg);
    Acknex_SendLogMessage("\nEngine shutdown");
    Sleep(K22_SHUTDOWN_SLEEP_MS);
    Acknex_FreeEngineResources(K22_FREE_RES_ALL_MASK);
    return 1U;
}

/* Performs full engine shutdown across plugins, entities, D3D, audio, network, and version footer. */
void Acknex_ShutdownEngine(void)
{
    if (*(const u8 *)&g_core_state_90 != 0U) {
        return;
    }

    *(u8 *)&g_core_state_90 = 1U;
    if (g_scr_state_132 != 0U) {
        Acknex_SendLogMessage("\n%s", (const char *)(uintptr_t)g_scr_state_132);
    }
    g_scr_state_132 = 0U;
    *(u8 *)&g_scr_state_10 = 1U;

    Acknex_DiagImpl("\nClose level");
    Acknex_UnloadAllPluginLibraries();
    CWorldEntityMgr_UnloadAllEntities();
    Acknex_DiagImpl(",objects");
    Acknex_FreeEngineResources(K22_FREE_RES_ALL_MASK);
    Acknex_DiagImpl("\nClose dx");
    Acknex_ReleaseAllSharedIndexBuffers();
    CRenderEngine_ReleaseDynamicBuffers();
    Acknex_ResetRenderPipelineAndFlags();
    Acknex_DiagImpl(",multimedia");
    Acknex_CdPauseImpl();
    CAudioMgr_CloseCdAudioDevice();

    if (g_net_state_6 != 0U) {
        Acknex_CloseActiveSession();
        g_net_state_6 = 0U;
        Acknex_DiagImpl(",connection");
    }

    Acknex_CoUninitializeRefCounted();
    Acknex_DiagImpl(",engine");
    Acknex_CleanupVideoAndNexusBuffers();
    Acknex_DiagImpl("..ok");
    Acknex_SendLogMessage(
        "\n%s - %s release V%s%s / %s\n",
        "A6 engine",
        "professional",
        "6.31.4",
        "",
        "Nov 18 2004");
    Acknex_SendLogMessage("3D GameStudio \xA9 Conitec . Dieburg . San Diego . www.3dgamestudio.com");
    Acknex_SendLogMessage("\n");
}

/* Allocates 4-byte aligned memory via CRT malloc, raises out-of-memory error on failure. */
void *Acknex_EngineAllocAligned(u32 size_bytes)
{
    void *block = malloc((size_bytes + 3U) & K22_ALLOC_ALIGN_MASK);

    if (block == NULL) {
        Acknex_ErrorDispatch_Error(K22_ERR_OUT_OF_MEMORY, NULL, 0);
    }
    g_ack_alloc_count += 1U;
    return block;
}

/* Converts an integer constant to decimal ASCII and defines it as a WDL script macro. */
void K22_FASTCALL Acknex_LogIntegerWarning(const char *name, s32 value)
{
    char decimal_buf[16];

    _itoa(value, decimal_buf, 10);
    CScriptCompiler_DefineMacro(name, decimal_buf, 3);
}

/* Allocates 4-byte aligned zero-initialized memory via CRT malloc, raising error on failure. */
void *Acknex_AllocZeroMemory(u32 size_bytes)
{
    u32 aligned_size = (size_bytes + 3U) & K22_ALLOC_ALIGN_MASK;
    void *block = malloc(aligned_size);

    if (block == NULL) {
        Acknex_ErrorDispatch_Error(K22_ERR_OUT_OF_MEMORY, NULL, 0);
    } else {
        memset(block, 0, aligned_size);
    }
    g_ack_alloc_count += 1U;
    return block;
}
