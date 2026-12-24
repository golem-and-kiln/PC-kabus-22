/* Core Acknex runtime helpers: angle math, slide deflection, mixer/splash UI, CLI, errors, and simulation step. */

#include "core/acknex_runtime_helpers.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void startup_log_child_dispatch(K22StartupGroupDispatchNode *node)
{
    u32 ctrl_id = node->id_flags & K22_STARTUP_CMD_ID_MASK;
    HWND *splash_hwnds = (HWND *)(void *)&g_core_state_193;
    HWND target_hwnd;

    if (ctrl_id < K22_STARTUP_TEXT_MIN_ID || ctrl_id > K22_STARTUP_TEXT_MAX_ID) {
        return;
    }

    target_hwnd = splash_hwnds[ctrl_id + 1U];
    if (target_hwnd != NULL) {
        PostMessageA(target_hwnd, K22_STARTUP_WM_SET_TEXT, (WPARAM)node->wparam, (LPARAM)node->text_buf);
    }
}

/* Adds or differences two Acknex fixed-point Euler angles via 3x3 rotation matrices. */
u32 Acknex_AngAddImpl(AcknexTypesVECTOR *ang1, const AcknexTypesVECTOR *ang2, s32 diff_flag)
{
    K22Vec3f deg1;
    K22Vec3f deg2;
    K22Mat3x3 *scratch_mats = (K22Mat3x3 *)(void *)&g_core_state_205;

    deg1.x = (f32)ang1->x / K22_HELPER_VAR_SCALE;
    deg1.y = (f32)ang1->y / K22_HELPER_VAR_SCALE;
    deg1.z = (f32)ang1->z / K22_HELPER_VAR_SCALE;

    if (ang2->x != 0 || ang2->y != 0 || ang2->z != 0) {
        Acknex_BuildRotationMatrix3x3FromEulerDeg(&deg1, &scratch_mats[2]);
        deg2.x = (f32)ang2->x / K22_HELPER_VAR_SCALE;
        deg2.y = (f32)ang2->y / K22_HELPER_VAR_SCALE;
        deg2.z = (f32)ang2->z / K22_HELPER_VAR_SCALE;
        Acknex_BuildRotationMatrix3x3FromEulerDeg(&deg2, &scratch_mats[1]);

        if (diff_flag != 0) {
            Acknex_MultiplyMatrix3x3(&scratch_mats[1], &scratch_mats[2], &scratch_mats[0]);
        } else {
            Acknex_MultiplyMatrix3x3(&scratch_mats[2], &scratch_mats[1], &scratch_mats[0]);
        }
        Acknex_Matrix3x3ToEulerAngles(&deg1, &scratch_mats[0]);
    }

    ang1->x = (s32)(deg1.x * K22_HELPER_VAR_SCALE);
    ang1->y = (s32)(deg1.y * K22_HELPER_VAR_SCALE);
    ang1->z = (s32)(deg1.z * K22_HELPER_VAR_SCALE);
    return 0U;
}

/* Computes normalized slide deflection vector and length along a surface normal. */
void Acknex_CalculateSlideDeflectionVector(
    const K22Vec3f *v_in,
    const K22Vec3f *normal,
    const K22Vec3f *v_target,
    f32 min_z,
    K22Vec3f *out_dir,
    f32 *out_len)
{
    f32 dot_diff;
    K22Vec3f deflect;

    dot_diff = (normal->y * v_target->y + normal->z * v_target->z + normal->x * v_target->x) -
               (v_in->x * normal->x + normal->z * v_in->z + v_in->y * normal->y);
    deflect.x = (v_target->x - normal->x * K22_HELPER_SLIDE_EPSILON * dot_diff) - v_in->x;
    deflect.y = (v_target->y - normal->y * K22_HELPER_SLIDE_EPSILON * dot_diff) - v_in->y;
    deflect.z = (v_target->z - normal->z * K22_HELPER_SLIDE_EPSILON * dot_diff) - v_in->z;

    if ((s32)((u32)*g_ack_disable_z_glide & K22_HELPER_VAR_INT_MASK) > 0 || normal->z < min_z) {
        deflect.z = 0.0f;
    }

    *out_len = CMath_NormalizeVector3(&deflect);
    *out_dir = deflect;
}

/* Queries WinMM mixer volume controls for a given audio channel line and snapshots defaults. */
MMRESULT Acknex_QueryWinMMMixerLineControls(const MIXERLINEA *mixer_line, u32 channel_type)
{
    K22MixerControlSlot *slot_array = (K22MixerControlSlot *)(void *)&g_aud_state_31;
    K22MixerControlSlot *slot;
    K22MixerControlSlot *new_slot;
    MIXERCONTROLA *controls;
    MIXERLINECONTROLSA line_controls;
    MMRESULT line_result;
    MMRESULT details_result = MMSYSERR_NOERROR;
    u32 ctrl_idx;

    if (channel_type > K22_MIXER_CHANNEL_MAX) {
        return MMSYSERR_NOERROR;
    }

    slot = &slot_array[channel_type];
    while (slot->next != NULL) {
        K22MixerControlSlot *next_slot = slot->next;
        slot = next_slot;
    }

    if ((slot->flags & K22_MIXER_FLAG_ACTIVE) != 0U) {
        new_slot = (K22MixerControlSlot *)Acknex_GlobalAllocLocked((u32)sizeof(K22MixerControlSlot));
        slot->next = new_slot;
        if (new_slot == NULL) {
            return MMSYSERR_NOERROR;
        }
        memset(new_slot, 0, sizeof(K22MixerControlSlot));
        slot = new_slot;
    }

    slot->line_id = mixer_line->dwLineID;
    slot->flags |= K22_MIXER_FLAG_ACTIVE;

    controls = (MIXERCONTROLA *)Acknex_GlobalAllocLocked((u32)(mixer_line->cControls * sizeof(MIXERCONTROLA)));
    line_controls.cbStruct = (DWORD)sizeof(MIXERLINECONTROLSA);
    line_controls.dwLineID = mixer_line->dwLineID;
    line_controls.dwControlID = 0U;
    line_controls.cControls = mixer_line->cControls;
    line_controls.cbmxctrl = (DWORD)sizeof(MIXERCONTROLA);
    line_controls.pamxctrl = controls;

    line_result = mixerGetLineControlsA((HMIXEROBJ)(uintptr_t)g_aud_state_33, &line_controls, 0U);
    if (line_result == MMSYSERR_NOERROR && line_controls.cControls != 0U) {
        for (ctrl_idx = 0U; ctrl_idx < line_controls.cControls; ctrl_idx += 1U) {
            if (controls[ctrl_idx].dwControlType == K22_MIXER_CTRL_VOLUME_TYPE) {
                u32 buf_bytes;

                slot->min_bound = (s32)controls[ctrl_idx].Bounds.lMinimum;
                slot->max_bound = (s32)controls[ctrl_idx].Bounds.lMaximum;
                if (slot->max_bound == K22_MIXER_MAX_VOL_16BIT) {
                    slot->flags |= K22_MIXER_FLAG_MAX_65535;
                }

                slot->details = (MIXERCONTROLDETAILS *)Acknex_GlobalAllocLocked((u32)sizeof(MIXERCONTROLDETAILS));
                if (slot->details != NULL) {
                    slot->channels = mixer_line->cChannels;
                    if ((controls[ctrl_idx].fdwControl & K22_MIXER_FDW_UNIFORM_BIT) != 0U) {
                        slot->channels = 1U;
                    }
                    slot->item_count = 1U;
                    if ((controls[ctrl_idx].fdwControl & K22_MIXER_FDW_MULTI_BIT) != 0U) {
                        slot->item_count = controls[ctrl_idx].cMultipleItems;
                    }

                    buf_bytes = slot->item_count * slot->channels * (u32)sizeof(u32);
                    slot->cur_values = (u32 *)Acknex_GlobalAllocLocked(buf_bytes);
                    if (slot->cur_values != NULL) {
                        slot->details->cbStruct = (DWORD)sizeof(MIXERCONTROLDETAILS);
                        slot->details->dwControlID = controls[ctrl_idx].dwControlID;
                        slot->details->cChannels = mixer_line->cChannels;
                        slot->details->cMultipleItems = controls[ctrl_idx].cMultipleItems;
                        slot->details->cbDetails = (DWORD)sizeof(u32);
                        slot->details->paDetails = slot->cur_values;

                        details_result = mixerGetControlDetailsA(
                            (HMIXEROBJ)(uintptr_t)g_aud_state_33,
                            slot->details,
                            0U);
                        if (details_result == MMSYSERR_NOERROR) {
                            slot->flags |= K22_MIXER_FLAG_HAS_VALUES;
                            slot->saved_values = (u32 *)Acknex_GlobalAllocLocked(buf_bytes);
                            if (slot->saved_values != NULL) {
                                memcpy(slot->saved_values, slot->cur_values, buf_bytes);
                                slot->details->paDetails = slot->saved_values;
                                slot->flags |= K22_MIXER_FLAG_HAS_SAVED;
                            }
                        }
                    }
                }
                if (controls != NULL) {
                    Acknex_GlobalUnlockAndFree(controls);
                }
                return details_result;
            }
        }
    }

    if (controls != NULL) {
        Acknex_GlobalUnlockAndFree(controls);
    }
    return line_result;
}

/* Configures startup/log window bounds, background brush, child controls, and group callbacks. */
u32 Acknex_CreateStartupAndLogChildControls(
    K22Hinstance hinstance,
    HWND hwnd,
    u32 *out_state,
    K22SplashScreen *screen,
    void *metrics_block)
{
    HINSTANCE win_hinst = (HINSTANCE)(uintptr_t)hinstance;
    LPRECT out_rect = (LPRECT)metrics_block;
    HWND *slot_hwnds = (HWND *)(void *)out_state;
    HDC window_dc;
    RECT client_rect;
    s32 offset_x = 0;
    s32 offset_y = 0;
    K22SplashTextLabel *label_node;
    K22SplashDib *dib_node;
    K22SplashShape *shape_node;
    K22SplashControl48 *text_ctrl;
    K22SplashButton *btn_node;
    K22SplashControl4C *prog_ctrl;
    s32 group_idx;

    if (slot_hwnds != NULL) {
        s32 slot_idx;
        for (slot_idx = 0; slot_idx < K22_STARTUP_SLOT_COUNT; slot_idx += 1) {
            slot_hwnds[slot_idx] = NULL;
        }
    }
    if (screen == NULL) {
        return 0U;
    }

    window_dc = GetWindowDC(hwnd);
    if (screen->bg_brush != NULL) {
        UnrealizeObject(screen->bg_brush);
        SetBrushOrgEx(window_dc, 0, 0, NULL);
        SelectObject(window_dc, screen->bg_brush);
    }
    ReleaseDC(hwnd, window_dc);

    screen->x = 0;
    screen->y = 0;
    memset(&client_rect, 0, sizeof(client_rect));

    if (screen->active == 0U) {
        s32 screen_w;
        s32 screen_h;

        Acknex_ModifyWindowStyleFlags(hwnd, K22_STARTUP_STYLE_CHILD_CLEAR, K22_STARTUP_STYLE_POPUP_DEFAULT);
        Acknex_PositionAndSizeWindow(
            (K22Hwnd)(uintptr_t)hwnd,
            K22_SCREEN_METRIC_DEFAULT,
            K22_SCREEN_METRIC_DEFAULT,
            1,
            2);
        screen_w = GetSystemMetrics(SM_CXSCREEN);
        screen_h = GetSystemMetrics(SM_CYSCREEN);
        if (out_rect != NULL) {
            SetRect(out_rect, 0, 0, screen_w, screen_h);
        }
        offset_x = (s32)((u32)(screen_w - screen->width) >> 1);
        offset_y = (s32)((u32)(screen_h - screen->height) >> 1);
        screen->x = offset_x;
        screen->y = offset_y;
    } else if ((s32)screen->active == K22_STARTUP_MODE_EMBEDDED) {
        Acknex_PositionAndSizeWindow((K22Hwnd)(uintptr_t)hwnd, screen->width, screen->height, 1, 2);
        if (out_rect != NULL) {
            SetRect(out_rect, 0, 0, screen->width, screen->height);
        }
    } else if ((s32)screen->active == K22_STARTUP_MODE_CLIENT) {
        GetClientRect(hwnd, &client_rect);
        if (out_rect != NULL) {
            SetRect(out_rect, 0, 0, client_rect.right, client_rect.bottom);
        }
        offset_x = (s32)((u32)(client_rect.right - screen->width) >> 1);
        offset_y = (s32)((u32)(client_rect.bottom - screen->height) >> 1);
        screen->x = offset_x;
        screen->y = offset_y;
        InvalidateRect(hwnd, &client_rect, TRUE);
    } else {
        Acknex_ModifyWindowStyleFlags(hwnd, K22_STARTUP_STYLE_CHILD_CLEAR, screen->active);
        Acknex_PositionAndSizeWindow((K22Hwnd)(uintptr_t)hwnd, screen->width, screen->height, 1, 2);
        if (out_rect != NULL) {
            SetRect(out_rect, 0, 0, screen->width, screen->height);
        }
    }

    if (screen->name != NULL) {
        SetWindowTextA(hwnd, screen->name);
        strcpy((char *)(void *)&g_core_state_170, screen->name);
    }

    screen->bg_brush = NULL;
    if (screen->reserved_20 != K22_STARTUP_COLOR_NONE) {
        screen->bg_brush = CreateSolidBrush((COLORREF)screen->reserved_20);
    }
    if (screen->bg_brush == NULL) {
        screen->bg_brush = CreateSolidBrush(GetSysColor(COLOR_BTNFACE));
        if (screen->bg_brush == NULL) {
            screen->bg_brush = (HBRUSH)GetStockObject(WHITE_BRUSH);
        }
    }
    if (screen->text_color == K22_STARTUP_COLOR_NONE) {
        screen->text_color = GetSysColor(COLOR_WINDOWTEXT);
    }

    for (label_node = screen->labels; label_node != NULL; label_node = label_node->next) {
        label_node->x += offset_x;
        label_node->y += offset_y;
    }
    for (dib_node = screen->fg_dibs; dib_node != NULL; dib_node = dib_node->next) {
        dib_node->dst_x += offset_x;
        dib_node->dst_y += offset_y;
    }
    for (shape_node = screen->shapes; shape_node != NULL; shape_node = shape_node->next) {
        shape_node->left += offset_x;
        shape_node->right += shape_node->left;
        shape_node->top += offset_y;
        shape_node->bottom += shape_node->top;
    }

    for (text_ctrl = screen->controls_48; text_ctrl != NULL; text_ctrl = text_ctrl->next) {
        K22StartupTextField *text_view = (K22StartupTextField *)(void *)text_ctrl;
        u32 subtype = text_view->flags & K22_STARTUP_CTRL_SUBTYPE_MASK;
        if (subtype <= 3U) {
            HWND child_hwnd = CreateWindowExA(
                0U,
                "class_WrTextF",
                "",
                K22_STARTUP_WS_CHILD_VISIBLE,
                text_view->x + offset_x,
                text_view->y + offset_y,
                text_view->width,
                text_view->height,
                hwnd,
                (HMENU)(uintptr_t)4U,
                win_hinst,
                text_view);
            text_view->hwnd = child_hwnd;
            if (child_hwnd != NULL && slot_hwnds != NULL) {
                slot_hwnds[subtype + 2U] = child_hwnd;
            }
        }
    }

    for (btn_node = screen->buttons; btn_node != NULL; btn_node = btn_node->next) {
        u32 btn_slot = btn_node->flags & K22_STARTUP_CTRL_SUBTYPE_MASK;
        if (btn_slot <= 1U) {
            u32 btn_kind = btn_node->id_and_type & K22_STARTUP_CTRL_SUBTYPE_MASK;
            HMENU menu_id = (HMENU)(uintptr_t)(btn_slot + 2U);
            HWND btn_hwnd = NULL;

            if (btn_kind == 0U) {
                K22StartupStdButton *std_btn = (K22StartupStdButton *)(void *)btn_node;
                btn_hwnd = CreateWindowExA(
                    0U,
                    "BUTTON",
                    std_btn->caption,
                    K22_STARTUP_WS_CHILD_VISIBLE,
                    std_btn->x + offset_x,
                    std_btn->y + offset_y,
                    std_btn->width,
                    std_btn->height,
                    hwnd,
                    menu_id,
                    win_hinst,
                    NULL);
                std_btn->hwnd = btn_hwnd;
            } else if (btn_kind == 1U) {
                K22StartupDibButton *dib_btn = (K22StartupDibButton *)(void *)btn_node;
                btn_hwnd = CreateWindowExA(
                    0U,
                    "class_WrBtn4",
                    "",
                    K22_STARTUP_WS_CHILD_VISIBLE,
                    dib_btn->x + offset_x,
                    dib_btn->y + offset_y,
                    dib_btn->dib_normal->width,
                    dib_btn->dib_normal->height,
                    hwnd,
                    menu_id,
                    win_hinst,
                    dib_btn);
                dib_btn->hwnd = btn_hwnd;
            }

            if (btn_hwnd != NULL && slot_hwnds != NULL) {
                slot_hwnds[btn_slot] = btn_hwnd;
            }
        }
    }

    for (prog_ctrl = screen->controls_4c; prog_ctrl != NULL; prog_ctrl = prog_ctrl->next) {
        K22StartupProgressCtrl *prog_view = (K22StartupProgressCtrl *)(void *)prog_ctrl;
        K22StartupProgressCreateArgs create_args;
        HWND prog_hwnd;

        create_args.range_min = prog_view->range_min;
        create_args.range_max = prog_view->range_max;
        prog_hwnd = CreateWindowExA(
            0U,
            "class_WrProgress",
            "",
            K22_STARTUP_WS_CHILD_VISIBLE,
            prog_view->x + offset_x,
            prog_view->y + offset_y,
            prog_view->width,
            prog_view->height,
            hwnd,
            (HMENU)(uintptr_t)1U,
            win_hinst,
            &create_args);
        prog_view->hwnd = prog_hwnd;
        if (prog_hwnd != NULL && slot_hwnds != NULL) {
            slot_hwnds[6] = prog_hwnd;
        }
    }

    if (screen->group_table != NULL) {
        for (group_idx = 0; group_idx < K22_SPLASH_GROUP_COUNT; group_idx += 1) {
            K22StartupGroupDispatchNode *grp_node =
                (K22StartupGroupDispatchNode *)(void *)screen->group_table[group_idx];
            while (grp_node != NULL) {
                u32 grp_kind = grp_node->id_flags & K22_STARTUP_GRP_HIGH_MASK;
                if (grp_kind == K22_STARTUP_GRP_DISPATCH_TYPE) {
                    union {
                        void (*fn)(K22StartupGroupDispatchNode *);
                        void *obj;
                    } conv;
                    conv.fn = startup_log_child_dispatch;
                    grp_node->callback = conv.obj;
                } else if (grp_kind == K22_STARTUP_GRP_NOOP_TYPE) {
                    union {
                        void (*fn)(f32 *, f32 *);
                        void *obj;
                    } conv;
                    conv.fn = Acknex_NoOpPortalHook;
                    grp_node->callback = conv.obj;
                } else {
                    grp_node->callback = NULL;
                }
                grp_node = (K22StartupGroupDispatchNode *)(void *)grp_node->next;
            }
        }
    }

    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    if (slot_hwnds != NULL && slot_hwnds[0] != NULL) {
        EnableWindow(slot_hwnds[0], FALSE);
    }
    return 1U;
}

/* Releases physics, video texture caches, and nexus buffers during shutdown. */
void Acknex_CleanupVideoAndNexusBuffers(void)
{
    CPhysicsOde_ShutdownPhysicsWorld();
    Acknex_DiagImpl(",video");
    Acknex_ReleaseTextureCacheBuffers();
    CRenderEngine_FreeDynamicBuffer();
    Acknex_DiagImpl(",nexus");
}

/* Emits a progress dot and triggers a debug log notification on the main window. */
void Acknex_SendDebugLogNotification(void)
{
    if (*(const u8 *)&g_scr_state_10 != 0U) {
        Acknex_SendLogMessage(".");
        SendMessageA((HWND)(uintptr_t)g_ren_state_35, K22_STARTUP_WM_NOTIFY_LOG, 0U, 0);
    }
}

/* Purges symbol hash buckets matching flags and frees the bucket table when empty. */
void Acknex_PurgeSymbolTable(u32 flags)
{
    K22CoreSymbolEntry **buckets = (K22CoreSymbolEntry **)(uintptr_t)g_core_state_80;
    s32 bucket_idx;

    if (buckets == NULL) {
        return;
    }

    for (bucket_idx = 0; bucket_idx < K22_SYMTAB_BUCKET_COUNT; bucket_idx += 1) {
        if (buckets[bucket_idx] != NULL) {
            Acknex_PurgeBucketSymbols(&buckets[bucket_idx], flags);
        }
    }

    g_ren_state_48 = 0U;
    if (g_core_state_79 == 0U) {
        Acknex_StrForNumImpl(buckets);
        g_core_state_80 = 0U;
    }
}

/* Resolves an engine object pointer from a serialized type tag and link handle/ID. */
u32 Acknex_ResolveObjectHandleByType(u32 obj_type, u32 obj_id)
{
    switch (obj_type) {
    case K22_OBJ_TYPE_ENTITY:
        if (obj_id != 0U) {
            return (u32)(uintptr_t)CWorldEntityMgr_ResolveEntityHandle((s32)obj_id);
        }
        return (u32)(uintptr_t)CWorldEntityMgr_FindEntityById((s32)obj_id);
    case K22_OBJ_TYPE_ENTITY_EX:
        return (u32)(uintptr_t)CWorldEntityMgr_FindEntityById((s32)obj_id);
    case K22_OBJ_TYPE_TEXT:
    case K22_OBJ_TYPE_PANEL:
        return (u32)(uintptr_t)CCScriptVM_FindUiObjectByLinkId((s32)obj_id);
    case K22_OBJ_TYPE_STRING:
        return (u32)(uintptr_t)Acknex_FindScriptStringById(obj_id);
    case K22_OBJ_TYPE_BMAP:
        return (u32)(uintptr_t)Acknex_FindBmapById(obj_id);
    case K22_OBJ_TYPE_VIEW:
        return Acknex_FindScriptStructureById(obj_id);
    case K22_OBJ_TYPE_MATERIAL:
        return (u32)(uintptr_t)CCScriptVM_FindMaterialByLinkHandle((s32)obj_id);
    default:
        return 0U;
    }
}

/* Looks up an engine error template, builds severity/display flags, and formats messages. */
u32 Acknex_LookupEngineErrorMessageAndFlags(
    s32 err_code,
    u8 flags_byte,
    s32 detail_val,
    u32 *out_flags,
    char **out_msg,
    char **out_log)
{
    const K22ErrorTableEntry *entries = (const K22ErrorTableEntry *)(const void *)&g_core_state_19;
    char *scratch_buf = (char *)(void *)&g_core_state_164;
    const char *flags_spec = "DIBP";
    const char *msg_fmt = "Unnamed Error No. %d";
    s32 format_arg = err_code;
    u32 parsed_flags = 0U;
    u32 remaining = K22_ERR_SCRATCH_CAP;
    s32 entry_idx;

    memset(scratch_buf, 0, (size_t)K22_ERR_SCRATCH_DWORDS * sizeof(u32));

    if ((out_msg == NULL && out_log == NULL) || err_code == 0) {
        return 0U;
    }

    if (out_msg != NULL) {
        *out_msg = NULL;
    }
    if (out_log != NULL) {
        *out_log = NULL;
    }
    if (out_flags != NULL) {
        *out_flags = 0U;
    }

    for (entry_idx = 0; entries[entry_idx].code != 0; entry_idx += 1) {
        if (entries[entry_idx].code == err_code) {
            flags_spec = entries[entry_idx].flags_str;
            msg_fmt = entries[entry_idx].format_str;
            format_arg = detail_val;
            break;
        }
    }

    if (strstr(flags_spec, "A") != NULL) {
        parsed_flags |= K22_ERR_FLAG_ABORT;
    }
    if (strstr(flags_spec, "I") != NULL) {
        parsed_flags |= K22_ERR_FLAG_INFO;
    }
    if (strstr(flags_spec, "E") != NULL) {
        parsed_flags |= K22_ERR_FLAG_ERROR;
    }
    if (strstr(flags_spec, "B") != NULL) {
        parsed_flags |= K22_ERR_FLAG_BUTTON;
    }
    if (strstr(flags_spec, "P") != NULL) {
        parsed_flags |= K22_ERR_FLAG_PARAM;
    }
    if (strstr(flags_spec, "T") != NULL) {
        parsed_flags |= K22_ERR_FLAG_TEXT;
    }
    if (strstr(flags_spec, "S") != NULL) {
        parsed_flags |= K22_ERR_FLAG_STR;
    }
    if (strstr(flags_spec, "R") != NULL) {
        parsed_flags |= K22_ERR_FLAG_RAW;
    }
    if (strstr(flags_spec, "D") != NULL) {
        parsed_flags |= K22_ERR_FLAG_APPEND;
    }

    Acknex_FormatErrorMessageString(
        msg_fmt,
        out_msg,
        out_log,
        (s32)flags_byte,
        format_arg,
        parsed_flags,
        scratch_buf,
        &remaining);

    if (out_flags != NULL) {
        *out_flags = parsed_flags & K22_ERR_OUT_FLAGS_MASK;
    }
    return 1U;
}

/* Parses WinMain command-line flags, network switches, macros, and startup file paths. */
void Acknex_ParseCommandLineOptions(const char *cmd_line)
{
    char local_buf[K22_CMD_LINE_BUF_LEN];
    char *target_path = (char *)(void *)&g_core_state_190;
    char *stripped_path = (char *)(void *)&g_core_state_191;
    char *dir_path = (char *)(void *)&g_core_state_186;
    char *player_name = (char *)(void *)&g_ent_state_32;
    char *serial_buf = (char *)(void *)&g_ent_state_30;
    char *ip_buf = (char *)(void *)&g_net_state_29;
    char *macro_buf = (char *)(void *)&g_ack_runtime;
    char *token;

    g_aud_state_1 = 1U;
    g_core_state_225 = 0U;
    g_ren_state_86 = 0U;
    g_core_state_92 = 0U;
    g_core_state_93 = 0U;
    g_render_freeze_flag = 0;
    g_ren_state_57 = 0U;
    g_core_state_87 = 0U;
    g_core_state_86 = 0U;
    g_core_state_83 = 0U;

    CAssetLoader_CopyStringBounded(local_buf, cmd_line, K22_CMD_LINE_COPY_MAX);
    token = strtok(local_buf, " ");
    while (token != NULL) {
        if (token[0] == '-') {
            if (_stricmp(token, "-EMU") == 0) {
                g_core_state_162 = 1U;
            } else if (_strnicmp(token, "-E", 2) == 0) {
                const char *num_str = &token[2];
                if (token[2] == '\0') {
                    num_str = strtok(NULL, " ");
                    if (num_str == NULL) {
                        break;
                    }
                }
                g_scr_state_6 = (u32)atol(num_str);
            } else if (_strnicmp(token, "-DIR", 4) == 0) {
                const char *arg_str = &token[4];
                if (token[4] == '\0') {
                    arg_str = strtok(NULL, " ");
                    if (arg_str == NULL) {
                        break;
                    }
                }
                strcpy(dir_path, arg_str);
            } else if (_stricmp(token, "-SV") == 0) {
                g_render_freeze_flag |= 1;
            } else if (_stricmp(token, "-CL") == 0) {
                g_render_freeze_flag |= 2;
            } else if (_strnicmp(token, "-PORT", 5) == 0) {
                const char *num_str = &token[5];
                if (token[5] == '\0') {
                    num_str = strtok(NULL, " ");
                    if (num_str == NULL) {
                        break;
                    }
                }
                g_net_state_7 = (u32)atol(num_str);
            } else if (_strnicmp(token, "-PL", 3) == 0) {
                const char *arg_str = &token[3];
                if (token[3] == '\0') {
                    arg_str = strtok(NULL, " ");
                    if (arg_str == NULL) {
                        break;
                    }
                }
                strncpy(player_name, arg_str, 0x1FU);
            } else if (_stricmp(token, "-SIM") == 0) {
                g_net_state_5 = 1U;
            } else if (_strnicmp(token, "-SN", 3) == 0) {
                const char *arg_str = &token[3];
                if (token[3] == '\0') {
                    arg_str = strtok(NULL, " ");
                    if (arg_str == NULL) {
                        break;
                    }
                }
                strncpy(serial_buf, arg_str, 0x1FU);
            } else if (_strnicmp(token, "-IP", 3) == 0) {
                const char *arg_str = &token[3];
                if (token[3] == '\0') {
                    arg_str = strtok(NULL, " ");
                    if (arg_str == NULL) {
                        break;
                    }
                }
                strncpy(ip_buf, arg_str, 0xFFU);
            } else if (_stricmp(token, "-NC") == 0) {
                g_core_state_85 = 1U;
            } else if (_stricmp(token, "-DIAG") == 0) {
                g_core_state_87 = 1U;
            } else if (_strnicmp(token, "-NX", 3) == 0) {
                const char *num_str = &token[3];
                if (token[3] == '\0') {
                    num_str = strtok(NULL, " ");
                    if (num_str == NULL) {
                        break;
                    }
                }
                g_ent_state_1 = (u32)atol(num_str);
            } else if (_stricmp(token, "-NS") == 0) {
                g_aud_state_1 = 0U;
            } else if (_stricmp(token, "-NJ") == 0) {
                g_app_state_1 &= K22_CMD_NJ_CLEAR_MASK;
            } else if (_stricmp(token, "-NM") == 0) {
                g_app_state_1 &= K22_CMD_NM_CLEAR_MASK;
            } else if (_stricmp(token, "-W3D") == 0) {
                g_bsp_state_3 &= K22_CMD_W3D_CLEAR_MASK;
            } else if (_stricmp(token, "-V3D") == 0) {
                g_ren_state_19 = K22_CMD_V3D_VALUE;
            } else if (_stricmp(token, "-S3D") == 0) {
                g_app_state_100 = 1U;
            } else if (_strnicmp(token, "-CRD", 4) == 0) {
                const char *num_str = &token[4];
                if (token[4] == '\0') {
                    num_str = strtok(NULL, " ");
                    if (num_str == NULL) {
                        break;
                    }
                }
                g_core_state_86 = (u32)atol(num_str);
            } else if (_stricmp(token, "-WND") == 0) {
                g_core_state_225 = 1U;
            } else if (_stricmp(token, "-BLACK") == 0) {
                g_core_state_167 = 1U;
            } else if (_stricmp(token, "-d") == 0) {
                const char *macro_arg = strtok(NULL, " ");
                char *comma;
                if (macro_arg == NULL) {
                    break;
                }
                strcpy(macro_buf, macro_arg);
                comma = strchr(macro_buf, ',');
                if (comma == NULL) {
                    CScriptCompiler_DefineMacro(macro_buf, macro_buf, 3);
                } else {
                    *comma = '\0';
                    CScriptCompiler_DefineMacro(macro_buf, &comma[1], 3);
                }
            } else {
                Acknex_SendLogMessage("\nCommand line option %s unknown!", token);
            }
        } else {
            if (token[0] == '"') {
                size_t tok_len;
                strncpy(target_path, &token[1], 0x80U);
                tok_len = strlen(token);
                if (tok_len > 0U && token[tok_len - 1U] != '"') {
                    char *part = strtok(NULL, " ");
                    while (part != NULL) {
                        size_t part_len;
                        strcat(target_path, " ");
                        strcat(target_path, part);
                        part_len = strlen(part);
                        if (part_len > 0U && part[part_len - 1U] == '"') {
                            break;
                        }
                        part = strtok(NULL, " ");
                    }
                }
                tok_len = strlen(target_path);
                if (tok_len > 0U && target_path[tok_len - 1U] == '"') {
                    target_path[tok_len - 1U] = '\0';
                }
            } else {
                strncpy(target_path, token, 0x7BU);
            }

            crt_proc_005b86da(target_path);
            if (strstr(target_path, ".WDL") != NULL) {
                g_ren_state_86 |= K22_CMD_SRC_WDL_BIT;
            } else if (strstr(target_path, ".WMB") != NULL ||
                       strstr(target_path, ".HMP") != NULL ||
                       strstr(target_path, ".MDL") != NULL) {
                g_ren_state_86 |= K22_CMD_SRC_LEVEL_BIT;
            } else if (strstr(target_path, ".TGA") != NULL ||
                       strstr(target_path, ".BMP") != NULL ||
                       strstr(target_path, ".PCX") != NULL) {
                g_ren_state_86 |= K22_CMD_SRC_LEVEL_BIT;
                if (strstr(target_path, "+6") != NULL) {
                    g_ren_state_86 |= K22_CMD_SRC_CUBE6_BIT;
                } else if (strstr(target_path, "+2") != NULL) {
                    g_ren_state_86 |= K22_CMD_SRC_PANORAMA2_BIT;
                }
            } else if (strstr(target_path, ".WRS") != NULL) {
                strncpy(stripped_path, target_path, 0x7BU);
                Acknex_CopyPathAndStripExtension(target_path, stripped_path);
                strcat(target_path, ".WDL");
                g_ren_state_86 |= K22_CMD_SRC_WDL_BIT;
            }
        }

        token = strtok(NULL, " ");
    }

    if (g_render_freeze_flag == 1) {
        g_aud_state_1 = 0U;
        g_bsp_state_2 = 0U;
    }
}

/* Executes one engine simulation, rendering, network poll, and interpolation frame. */
void Acknex_UpdateSimulationFrame(void)
{
    CAcknexApp_UpdateHardwareCursor();
    if (g_core_state_89 != 0U) {
        Acknex_DiagImpl(".");
    }
    CWorldEntityMgr_TickEntityEventsAndServerSend();
    Acknex_UpdateAllMaterials();
    if (g_render_freeze_flag == 1) {
        return;
    }
    if (g_core_state_89 != 0U) {
        Acknex_DiagImpl(".");
    }
    Acknex_FinishFrameRenderingPass();
    CAcknexApp_UpdateHardwareCursor();
    if (g_core_state_89 != 0U) {
        Acknex_DiagImpl("ok");
    }
    CRenderEngine_RenderAllActiveViewsFrame();
    CAcknexApp_UpdateHardwareCursor();
    Acknex_RenderAllViewsPanelsAndTexts();
    CRenderEngine_FinishD3DScenePass();
    CDPlayNetMgr_PollDPlayStatistics();
    Acknex_YieldCpuWhenIdle();
    CWorldEntityMgr_InterpolateClientEntitiesAndSendUpdate();
}

/* Stops audio, clears active view genius links, unloads entities/textures, and reloads level. */
void Acknex_PurgeLevelAndResetSubsystems(const char *level_name)
{
    K22View *view;

    Acknex_TimerImpl(K22_TIMER_CMD_RESET);
    AcknexApi_SndStopall(K22_LEVEL_STOP_SOUND_MASK);
    for (view = g_view_list_head; view != NULL; view = (K22View *)view->base.link.next) {
        view->base.genius = NULL;
    }
    CWorldEntityMgr_UnloadAllEntities();
    CRenderEngine_PurgeDeviceTextures(0U);
    CWorldEntityMgr_LoadLevelAndRestartSubsystems(level_name);
}

/* Releases all loaded BMAP structures, D3D textures, pixel buffers, and bitmap handle list. */
void Acknex_PurgeAllBitmaps(void)
{
    AcknexTypesBMAP *bmap = (AcknexTypesBMAP *)(uintptr_t)g_ren_state_46;

    while (bmap != NULL) {
        g_ren_state_46 = (u32)(uintptr_t)bmap->link.next;
        if ((g_ren_state_57 & K22_BMAP_PURGE_MODE_BIT) == 0U) {
            void **tex_slots = &bmap->d3dtex;
            s32 tex_idx;
            for (tex_idx = 0; tex_idx < K22_BMAP_D3D_TEX_SLOTS; tex_idx += 1) {
                if (tex_slots[tex_idx] == NULL) {
                    break;
                }
                CRenderEngine_PurgeDeviceTextures((u32)(uintptr_t)tex_slots[tex_idx]);
                tex_slots[tex_idx] = NULL;
            }
            bmap->flags &= (s32)K22_BMAP_KEEP_FLAGS_MASK;
            if (((u32)bmap->flags & K22_BMAP_OWNED_PIXELS_BIT) != 0U && bmap->pixels != NULL) {
                Acknex_StrForNumImpl(bmap->pixels);
                bmap->pixels = NULL;
            }
        }
        Acknex_StrForNumImpl(bmap);
        bmap = (AcknexTypesBMAP *)(uintptr_t)g_ren_state_46;
    }

    g_ren_state_44 = 0U;
    g_ren_state_46 = 0U;
    Acknex_StrForNumImpl((void *)(uintptr_t)g_ren_state_45);
    g_ren_state_45 = 0U;
}

/* Parses a numeric script token into fixed-point and integer parser globals. */
s32 Acknex_ParseIntegerParameter(void)
{
    const char *token = (const char *)CScriptCompiler_GetNextScriptToken();
    f64 *parsed_double = (f64 *)(void *)&g_scr_state_152;

    g_ren_state_56 = (u32)(uintptr_t)token;
    if (token == NULL) {
        if (*(const u8 *)&g_ren_state_55 == 1U) {
            CScriptCompiler_ReportScriptError("Bad or missing parameter", NULL, 0, NULL, "10");
        }
        *(u8 *)&g_ren_state_55 = 1U;
    } else {
        *(u8 *)&g_ren_state_55 = 1U;
        if (CScriptCompiler_ValidateNumericString(token, 0x49) >= 0) {
            f64 numeric_val = atof(token);
            s32 fixed_val;
            *parsed_double = numeric_val;
            fixed_val = (s32)(numeric_val * (f64)K22_HELPER_VAR_SCALE);
            g_scr_state_150 = (u32)fixed_val;
            g_ren_state_54 = (u32)(fixed_val >> 10);
            return 0;
        }
        CScriptCompiler_ReportScriptError("Number syntax", NULL, 0, token, "11");
        g_ren_state_56 = 0U;
    }

    *parsed_double = 0.0;
    g_ren_state_54 = 0U;
    g_scr_state_150 = 0U;
    return -1;
}

/* Validates the engine executable checksum against the embedded license signature block. */
s32 Acknex_ValidateEngineLicenseSignature(void)
{
    const char *exe_path = (const char *)(const void *)&g_core_state_181;
    FILE *stream = fopen(exe_path, "rb");

    if (stream != NULL) {
        s32 file_len = CSaveSystem_GetStreamFileLength(stream);
        if (file_len > 0) {
            u8 *file_buf = (u8 *)Acknex_EngineAllocAligned((u32)file_len);
            size_t read_len = fread(file_buf, 1U, (size_t)file_len, stream);
            if ((size_t)file_len == read_len) {
                u8 *sig_block;
                fclose(stream);
                sig_block = Acknex_FindLicenseSignatureBlock(file_buf, file_len);
                if (sig_block != NULL) {
                    const u8 *head_end = &sig_block[8];
                    const u8 *tail_cur = &sig_block[12];
                    const u8 *buf_end = &file_buf[file_len];
                    const u8 *scan;
                    s32 checksum = 0;

                    for (scan = file_buf; scan != head_end; scan += 1) {
                        checksum += (s32)(*scan);
                    }
                    for (scan = tail_cur; scan < buf_end; scan += 1) {
                        checksum += (s32)(*scan);
                    }

                    Acknex_StrForNumImpl(file_buf);
                    if (checksum == (s32)g_core_state_14) {
                        return (s32)g_core_state_14;
                    }
                }
                CScriptCompiler_ReportScriptError("Can't open", "engine damaged", 0, exe_path, "148");
                g_scr_state_133 += 1U;
                return -1;
            }
            Acknex_StrForNumImpl(file_buf);
        }
        fclose(stream);
    }

    CScriptCompiler_ReportScriptError("Can't open", "engine damaged", 0, exe_path, "148");
    g_scr_state_133 += 1U;
    return -1;
}

/* Validates identifier syntax and computes the symbol hash table bucket pointer. */
K22CoreSymbolEntry **Acknex_GetSymbolHashBucket(const char *name)
{
    const u8 *char_table = (const u8 *)(const void *)&g_core_state_1;
    K22CoreSymbolEntry **buckets = (K22CoreSymbolEntry **)(uintptr_t)g_core_state_80;
    const u8 *cursor = (const u8 *)name;
    s32 len = 0;
    s32 hash_sum = 0;

    if (cursor == NULL || cursor[0] == 0U) {
        g_ren_state_1 = 1U;
        CScriptCompiler_ReportScriptError("Syntax error -", NULL, 0, "zero Info name/string", "130");
        return NULL;
    }

    while (cursor[0] != 0U) {
        u8 sym_char = cursor[0];
        if (char_table[sym_char] == 0U) {
            g_ren_state_1 = 1U;
            *(u8 *)&g_core_state_3 = sym_char;
            CScriptCompiler_ReportScriptError(
                "Syntax error -",
                name,
                0,
                "invalid character",
                (const char *)(const void *)&g_core_state_2);
            return NULL;
        }
        if (len < K22_SYMTAB_NAME_HASH_CAP) {
            hash_sum += (s32)(s8)char_table[sym_char];
        }
        cursor += 1;
        len += 1;
    }

    if (len > K22_SYMTAB_NAME_MAX_LEN) {
        g_ren_state_1 = 1U;
        CScriptCompiler_ReportScriptError("String length", name, 0, NULL, "134");
        return NULL;
    }

    if (hash_sum > K22_SYMTAB_BUCKET_COUNT) {
        hash_sum -= K22_SYMTAB_BUCKET_COUNT;
    }
    if (hash_sum < 0) {
        return buckets;
    }
    if (hash_sum >= K22_SYMTAB_BUCKET_COUNT) {
        hash_sum = K22_SYMTAB_BUCKET_COUNT - 1;
    }
    return &buckets[hash_sum];
}

/* Spawns particles locally or broadcasts an effect packet over the server network buffer. */
u32 Acknex_EffectOrEffectLocal(
    void *effect_fn,
    s32 count,
    const AcknexTypesVECTOR *pos,
    const AcknexTypesVECTOR *vel,
    s32 local_flag)
{
    K22Vec3f world_pos;

    if (pos == NULL) {
        *g_ack_result = 0;
        return 0U;
    }
    if (vel == NULL) {
        vel = (const AcknexTypesVECTOR *)(const void *)g_ack_nullvector;
    }

    if (local_flag != 0 || g_render_freeze_flag != 1) {
        Acknex_DrawDispatch_DrawLine(pos, &world_pos);
        CParticlePoolMgr_SpawnParticles(effect_fn, count, &world_pos, vel, (void *)(uintptr_t)g_bsp_state_4);
    }

    if (local_flag == 0 && ((u32)g_render_freeze_flag & K22_HELPER_SERVER_MODE_BIT) != 0U) {
        CWorldEntityMgr_CheckFlushClientBuffer(0U, 0U);
        CWorldEntityMgr_WriteNetBufferByte(&g_world_entity_mgr, K22_HELPER_EFFECT_PKT_TAG);
        CWorldEntityMgr_WriteNetBufferInt16(
            &g_world_entity_mgr,
            (s32)(((const u32 *)effect_fn)[0] & K22_HELPER_EFFECT_HANDLE_MASK));
        CWorldEntityMgr_WriteNetBufferInt16(&g_world_entity_mgr, count);
        CWorldEntityMgr_WriteNetBufferInt24(&g_world_entity_mgr, (s32)((u32)pos->x << 3) >> 10);
        CWorldEntityMgr_WriteNetBufferInt24(&g_world_entity_mgr, (s32)((u32)pos->y << 3) >> 10);
        CWorldEntityMgr_WriteNetBufferInt24(&g_world_entity_mgr, (s32)((u32)pos->z << 3) >> 10);
        CWorldEntityMgr_WriteNetBufferInt32(&g_world_entity_mgr, vel->x);
        CWorldEntityMgr_WriteNetBufferInt32(&g_world_entity_mgr, vel->y);
        CWorldEntityMgr_WriteNetBufferInt32(&g_world_entity_mgr, vel->z);
    }

    *g_ack_result = K22_HELPER_VAR_ONE;
    return (u32)K22_HELPER_VAR_ONE;
}

/* Displays a formatted fatal/malfunction dialog and tears down the engine when aborting. */
void Acknex_FatalErrorAbort(u32 err_code, u32 err_subcode, u32 err_extra)
{
    u32 err_flags = 0U;
    char *msg_text = NULL;
    char *log_text = NULL;
    char *caption_buf = (char *)(void *)&g_core_state_170;
    MSG *peek_msg = (MSG *)(void *)&g_core_state_204;
    s32 mb_choice = 0;

    if (err_code == 0U) {
        return;
    }

    Acknex_LookupEngineErrorMessageAndFlags(
        (s32)err_code,
        (u8)err_subcode,
        (s32)err_extra,
        &err_flags,
        &msg_text,
        &log_text);

    if (log_text != NULL) {
        Acknex_UnescapeStringInPlace(log_text);
        Acknex_SendLogMessage("%s", log_text);
    }

    if (msg_text != NULL) {
        u32 mb_style = 0U;
        s32 peek_count;

        Acknex_UnescapeStringInPlace(msg_text);
        if ((err_flags & K22_ERR_ABORT_MODAL_MASK) != 0U) {
            sprintf(caption_buf, "Error E%d", (s32)err_code);
            mb_style = MB_ICONHAND;
        } else if ((err_flags & K22_ERR_FLAG_INFO) != 0U) {
            sprintf(caption_buf, "Malfunction W%d", (s32)err_code);
            mb_style = MB_ICONASTERISK;
        }

        if ((err_flags & K22_ERR_FLAG_BUTTON) != 0U && (err_flags & K22_ERR_FLAG_ABORT) == 0U) {
            mb_style |= MB_OKCANCEL;
        }

        Acknex_DiagImpl("\n%s: %s", caption_buf, msg_text);
        for (peek_count = 0; peek_count < K22_ERR_PEEK_MSG_LIMIT; peek_count += 1) {
            if (PeekMessageA(peek_msg, NULL, 0U, 0U, PM_REMOVE) == 0) {
                break;
            }
        }
        mb_choice = CAcknexApp_ShowMessageBox(
            (HWND)(uintptr_t)g_ren_state_35,
            msg_text,
            caption_buf,
            mb_style);
    }

    if ((err_flags & K22_ERR_FLAG_ABORT) != 0U || mb_choice == K22_ERR_MB_ID_ABORT) {
        MessageBeep(MB_ICONEXCLAMATION);
        Acknex_DiagImpl("\nProgram aborted");
        g_app_state_173 &= K22_APP_FLAG_CLEAR_RUNNING_MASK;
        Acknex_ShutdownEngine();
        CAudioMgr_ShutdownAudioAndInputSubsystems();
        if (g_core_state_197 != 0U) {
            Acknex_DestroySplashWindowHandles(
                (K22Hwnd)(uintptr_t)g_ren_state_35,
                &g_core_state_193,
                (K22SplashScreen *)(uintptr_t)g_core_state_197,
                1,
                0);
        }
        Acknex_ReleaseSplashScreenResource();
        crt_proc_005ba4d4();
        ExitProcess(1U);
    }
}
