/* Scripting I/O operations: string/error formatting, WDL tokenizer/source setup, input init, timer, and DLL loading. */

#include "core/acknex_scripting_io_ops.h"
#include <stdio.h>
#include <string.h>

typedef s32 (*K22PluginApiEntry)(void *engine_table);

static void zero_u32_block(u32 *dst, s32 dword_count)
{
    s32 index;

    for (index = 0; index < dword_count; index += 1) {
        dst[index] = 0U;
    }
}

static void clamp_joystick_ranges_nonzero(
    u32 *range_x,
    u32 *range_y,
    u32 *range_z,
    u32 *range_r,
    u32 *range_u,
    u32 *range_v
)
{
    if (*range_x == 0U) {
        *range_x = 1U;
    }
    if (*range_y == 0U) {
        *range_y = 1U;
    }
    if (*range_z == 0U) {
        *range_z = 1U;
    }
    if (*range_r == 0U) {
        *range_r = 1U;
    }
    if (*range_u == 0U) {
        *range_u = 1U;
    }
    if (*range_v == 0U) {
        *range_v = 1U;
    }
}

static f32 timer_fallback_time_get_time(K22QpcTimerState *state, s32 timer_cmd)
{
    f64 current_sec;

    if (state->tgt_stop_time == 0.0 ||
        timer_cmd == K22_TIMER_CMD_START ||
        timer_cmd == K22_TIMER_CMD_GETABSOLUTETIME) {
        u32 millis = (u32)timeGetTime();
        current_sec = (f64)millis * K22_TIMER_MS_TO_SEC;
    } else {
        current_sec = state->tgt_stop_time;
    }

    switch (timer_cmd) {
    case K22_TIMER_CMD_GETELAPSEDTIME: {
        f64 elapsed = current_sec - state->tgt_last_lap_time;
        state->tgt_last_lap_time = current_sec;
        return (f32)elapsed;
    }
    case K22_TIMER_CMD_GETAPPTIME:
        return (f32)(current_sec - state->tgt_base_time);
    case K22_TIMER_CMD_RESET:
        g_core_state_28 = 0U;
        state->tgt_base_time = current_sec;
        state->tgt_last_lap_time = current_sec;
        state->tgt_stop_time = 0.0;
        return 0.0f;
    case K22_TIMER_CMD_START:
        if (g_core_state_28 != 0U) {
            state->tgt_base_time += current_sec - state->tgt_stop_time;
        }
        g_core_state_28 = 0U;
        state->tgt_stop_time = 0.0;
        state->tgt_last_lap_time = current_sec;
        return 0.0f;
    case K22_TIMER_CMD_STOP:
        if (g_core_state_28 == 0U) {
            state->tgt_last_lap_time = current_sec;
            state->tgt_stop_time = current_sec;
            g_core_state_28 = 1U;
        }
        return 0.0f;
    case K22_TIMER_CMD_ADVANCE:
        state->tgt_stop_time += K22_TIMER_ADVANCE_SEC;
        return 0.0f;
    case K22_TIMER_CMD_GETABSOLUTETIME:
        return (f32)current_sec;
    default:
        return -1.0f;
    }
}

/* Copies text into a STRING's preallocated char buffer, clamped to its capacity. */
void Acknex_SetStringValue(AcknexTypesSTRING *str_obj, const char *text)
{
    s32 copy_len;
    s32 max_len;

    if (str_obj == NULL || text == NULL) {
        return;
    }

    copy_len = (s32)strlen(text);
    if (copy_len < 0) {
        strncpy(str_obj->chars, text, 0U);
        str_obj->chars[0] = '\0';
        return;
    }

    max_len = str_obj->length - 1;
    if (max_len < copy_len) {
        copy_len = max_len;
    }
    strncpy(str_obj->chars, text, (size_t)copy_len);
    str_obj->chars[copy_len] = '\0';
}

/* Records the start of a formatted error segment and advances past it while decrementing remaining capacity. */
char *Acknex_AdvanceStringBuffer(
    char **out_msg_a,
    char **out_msg_b,
    char *buf,
    u32 *remaining,
    u32 flags
)
{
    char **target_slot = ((flags & K22_ERR_FMT_ALT_TARGET) != 0U) ? out_msg_b : out_msg_a;
    size_t segment_len;

    if (target_slot == NULL) {
        return buf;
    }

    if (*target_slot == NULL) {
        *target_slot = buf;
    }
    segment_len = strlen(buf);
    *remaining -= (u32)segment_len;
    return buf + segment_len;
}

/* Checks for a system mouse, caches desktop bounds and cursor position, and returns 1 on success. */
s32 Acknex_InitMouseMetricsAndCursor(void)
{
    u16 *button_state_word = (u16 *)&g_app_state_154;
    u16 *press_counts = (u16 *)&g_app_state_156;

    *button_state_word = 0U;
    press_counts[2] = 0U;
    press_counts[1] = 0U;
    press_counts[0] = 0U;
    g_app_state_161 = 0U;
    g_app_state_160 = 0U;

    if (GetSystemMetrics(SM_MOUSEPRESENT) == 0) {
        g_app_state_87 = 0U;
        return 0;
    }

    g_app_state_174 = (u32)(GetSystemMetrics(SM_CXSCREEN) - 1);
    g_app_state_175 = (u32)(GetSystemMetrics(SM_CYSCREEN) - 1);
    GetCursorPos((LPPOINT)&g_app_state_160);
    g_app_state_87 = 1U;
    return 1;
}

/* Binds a WDL script source buffer to the lexer state and appends a trailing sentinel NUL. */
u32 Acknex_SetScriptSourceBuffer(char *source)
{
    char *cursor;
    char cur_char;

    g_ren_state_1 = 1U;
    *(u8 *)&g_ren_state_55 = 1U;
    g_scr_state_148 = 1U;
    g_scr_state_149 = 1U;
    g_ren_state_56 = 0U;
    g_scr_state_151 = 0U;
    g_script_parser_warn_cb = NULL;
    g_script_parser_err_cb = NULL;
    g_script_parser_diag_cb = NULL;

    if (source == NULL || source[0] == '\0') {
        g_scr_state_147 = 0U;
        return 0xFFFFFFFFU;
    }

    cursor = source;
    do {
        cur_char = *cursor;
        cursor += 1;
    } while (cur_char != '\0');
    *cursor = '\0';

    g_scr_state_147 = (u32)(uintptr_t)cursor;
    g_scr_state_157 = (u32)(uintptr_t)source;
    g_ren_state_53 = 0U;
    g_scr_state_156 = 0U;
    return 0U;
}

/* Updates a bidirectional keyboard axis value from positive/negative scan codes and shift sensitivity. */
s32 Acknex_ComputeKeyboardAxisValue(s32 step, s32 pos_key, s32 cur_val, s32 neg_key)
{
    const s32 *key_states = (const s32 *)&g_scr_state_173;
    s32 axis_val = cur_val;

    if (key_states[pos_key] != 0) {
        s32 max_sense = *g_ack_key_sense;
        if (axis_val < 0) {
            axis_val = 0;
        }
        axis_val += step;
        if (axis_val > max_sense) {
            axis_val = max_sense;
        }
    } else if (key_states[neg_key] != 0) {
        s32 min_sense = -*g_ack_key_sense;
        if (axis_val > 0) {
            axis_val = 0;
        }
        axis_val -= step;
        if (axis_val < min_sense) {
            axis_val = min_sense;
        }
    } else {
        axis_val = 0;
    }

    if (*g_ack_key_shift != 0) {
        s64 scaled = (s64)axis_val * (s64)(*g_ack_shift_sense);
        u32 round_bit = ((u32)scaled >> 9) & 1U;
        axis_val = (s32)(scaled >> ACK_FIXED_SHIFT) + (s32)round_bit;
    }

    return axis_val;
}

/* Decodes \n, \r, decimal character codes, and control escapes in place inside a string. */
void Acknex_UnescapeStringInPlace(char *text)
{
    s32 idx;

    if (text[0] == '\0') {
        return;
    }

    idx = 2;
    do {
        if (text[idx - 2] == '\\') {
            char next_ch = text[idx - 1];
            char decoded = 0;
            s32 tail_idx = idx - 2;

            if (next_ch == 'n') {
                decoded = '\n';
                tail_idx = idx;
            } else if (next_ch == 'r') {
                decoded = '\r';
                tail_idx = idx;
            } else if (next_ch >= '0' && next_ch <= '9') {
                s32 digit_idx = idx - 1;
                char digit_ch = text[digit_idx];

                while (digit_ch >= '0' && digit_ch <= '9') {
                    decoded = (char)((digit_ch - '0') + (decoded * 10));
                    digit_idx += 1;
                    digit_ch = text[digit_idx];
                }
                tail_idx = digit_idx;
            } else if (next_ch < ' ') {
                decoded = ' ';
                tail_idx = idx;
            }

            if (tail_idx != idx - 2) {
                const char *src = text + tail_idx;
                s32 dst_idx = idx - 1;
                char copy_ch = *src;

                text[idx - 2] = decoded;
                while (copy_ch != '\0') {
                    src += 1;
                    text[dst_idx] = copy_ch;
                    dst_idx += 1;
                    copy_ch = *src;
                }
                text[dst_idx] = '\0';
            }
        }
        idx += 1;
    } while (text[idx - 1] != '\0');
}

/* Initializes the WDL tokenizer character-classification and delimiter lookup tables. */
void Acknex_InitScriptTokenizer(void)
{
    u8 *ws_table = (u8 *)&g_core_state_97;
    u8 *delim_table = (u8 *)&g_core_state_96;
    const char *ws_keys = (const char *)&g_core_state_6;
    const u8 *ws_vals = (const u8 *)&g_core_state_5;
    const char *delim_keys = (const char *)&g_core_state_9;
    const u8 *delim_vals = (const u8 *)&g_core_state_8;
    s32 idx;

    zero_u32_block(&g_core_state_97, K22_TOKENIZER_TABLE_DWORDS);
    idx = 0;
    while (ws_keys[idx] != '\0') {
        ws_table[(s32)(s8)ws_keys[idx]] = ws_vals[idx];
        idx += 1;
    }

    zero_u32_block(&g_core_state_96, K22_TOKENIZER_TABLE_DWORDS);
    idx = 0;
    while (delim_keys[idx] != '\0') {
        delim_table[(s32)(s8)delim_keys[idx]] = delim_vals[idx];
        idx += 1;
    }

    g_core_state_100 = 0U;
    g_core_state_99 = 0U;
    g_core_state_11 = 1U;
    *(u8 *)&g_scr_state_10 = 1U;
    g_scr_state_132 = 0U;
    g_scr_state_135 = 0U;
    g_scr_state_133 = 0U;
    g_ren_state_1 = 1U;
    g_scr_state_149 = 0xFFFFFFFFU;
}

/* Clears all keyboard scan vars, mouse button vars, and joystick button vars. */
void Acknex_ResetInputBuffers(void)
{
    zero_u32_block(&g_scr_state_173, K22_INPUT_VAR_DWORDS);

    g_scr_state_169 = 0U;
    g_scr_state_174 = 0U;
    g_core_state_109 = 0U;
    g_core_state_122 = 0U;
    g_core_state_110 = 0U;
    g_core_state_123 = 0U;
    g_core_state_111 = 0U;
    g_core_state_124 = 0U;
    g_core_state_112 = 0U;
    g_core_state_125 = 0U;
    g_core_state_113 = 0U;
    g_core_state_126 = 0U;
    g_core_state_114 = 0U;
    g_core_state_127 = 0U;
    g_core_state_115 = 0U;
    g_core_state_128 = 0U;
    g_core_state_116 = 0U;
    g_core_state_129 = 0U;
    g_core_state_117 = 0U;
    g_core_state_118 = 0U;
    g_core_state_130 = 0U;
    g_core_state_131 = 0U;
    g_core_state_119 = 0U;
    g_core_state_132 = 0U;
    g_core_state_120 = 0U;
    g_scr_state_172 = 0U;
    g_scr_state_171 = 0U;
    g_scr_state_170 = 0U;
}

/* Synchronizes video_screen, d3d_mode, d3d_mipmapping, and screen_size from display state. */
void Acknex_UpdateVideoModeEngineVars(void)
{
    const K22VideoModeDims *mode_table = (const K22VideoModeDims *)&g_diag_first_frame_pending;
    var *screen_size = (var *)(uintptr_t)g_core_state_106;
    s32 mode_idx;

    if (g_core_state_225 != 0U) {
        *g_ack_video_screen = ACK_VAR_FROM_INT(2);
    }

    if (g_bsp_state_2 == 0U || g_ren_state_623 == 0U) {
        *g_ack_d3d_mode = K22_D3D_MODE_NONE;
    } else if ((g_bsp_state_3 & K22_D3D_CAPS_HW_BIT) != 0U) {
        *g_ack_d3d_mode = ACK_VAR_FROM_INT(K22_D3D_MODE_TNL);
    } else if (g_bsp_state_3 != 0U) {
        *g_ack_d3d_mode = ACK_VAR_FROM_INT(K22_D3D_MODE_HARDWARE);
    } else {
        *g_ack_d3d_mode = ACK_VAR_FROM_INT(K22_D3D_MODE_SOFTWARE);
    }

    if ((g_bsp_state_3 & K22_D3D_CAPS_MIPMAP_BIT) == 0U &&
        *g_ack_d3d_mipmapping > ACK_VAR_FROM_INT(1)) {
        *g_ack_d3d_mipmapping = ACK_VAR_FROM_INT(1);
    }

    mode_idx = ACK_INT_FROM_VAR(*g_ack_video_mode);
    screen_size[0] = ACK_VAR_FROM_INT(mode_table[mode_idx].width);
    screen_size[1] = ACK_VAR_FROM_INT(mode_table[mode_idx].height);
}

/* Loads an Acknex plugin DLL and validates its A6_DLLAPI or A5_DLLAPI version export. */
u32 Acknex_DllOpenImpl(const char *dll_path)
{
    HMODULE module_handle = LoadLibraryA(dll_path);
    FARPROC api_proc;

    if (module_handle == NULL) {
        return 0U;
    }

    api_proc = GetProcAddress(module_handle, "A6_DLLAPI");
    if (api_proc != NULL) {
        K22PluginApiEntry a6_entry = (K22PluginApiEntry)(uintptr_t)api_proc;
        if (a6_entry(&g_core_state_32) < K22_DLL_API_A6_MAX_VER) {
            return (u32)(uintptr_t)module_handle;
        }
        FreeLibrary(module_handle);
        return 0U;
    }

    api_proc = GetProcAddress(module_handle, "A5_DLLAPI");
    if (api_proc != NULL) {
        K22PluginApiEntry a5_entry = (K22PluginApiEntry)(uintptr_t)api_proc;
        if (a5_entry(&g_core_state_65) < K22_DLL_API_A5_MAX_VER) {
            return (u32)(uintptr_t)module_handle;
        }
    }

    FreeLibrary(module_handle);
    return 0U;
}

/* Extracts scaled, origin-centered double-precision vertices from a physics mesh source. */
void Acknex_BuildPhysicsTriMeshVerticesDouble(
    K22PhysicsTriMeshSource *source,
    K22DoubleTriMeshBuffer *dst_mesh
)
{
    K22Vec3f scale_vec;
    s32 vertex_count;
    const K22Vec3f *origin;
    f32 neg_origin_x;
    f32 neg_origin_y;
    f32 neg_origin_z;
    s32 vert_idx;

    source->lpVtbl->get_scale(source, &scale_vec);
    vertex_count = source->lpVtbl->get_vertex_count(source);
    origin = source->lpVtbl->get_origin(source);

    neg_origin_x = -origin->x;
    neg_origin_y = -origin->y;
    neg_origin_z = -origin->z;

    for (vert_idx = 0; vert_idx < vertex_count; vert_idx += 1) {
        K22Vec3f vert_pos;
        f64 *dst_vert = dst_mesh->vertices + (vert_idx * 3);

        source->lpVtbl->get_vertex(source, vert_idx, &vert_pos);
        vert_pos.x = neg_origin_x + (vert_pos.x * scale_vec.x);
        vert_pos.y = neg_origin_y + (vert_pos.y * scale_vec.y);
        vert_pos.z = neg_origin_z + (vert_pos.z * scale_vec.z);

        dst_vert[0] = (f64)vert_pos.x;
        dst_vert[1] = (f64)vert_pos.y;
        dst_vert[2] = (f64)vert_pos.z;
    }
}

/* High-resolution stopwatch supporting reset, start, stop, advance, absolute, app, and elapsed modes. */
f32 Acknex_TimerImpl(s32 timer_cmd)
{
    K22QpcTimerState *state = (K22QpcTimerState *)&g_core_state_227;
    LARGE_INTEGER counter;
    s64 current_ticks;

    if (state->qpc_initialized == 0) {
        LARGE_INTEGER freq;
        state->qpc_initialized = 1;
        state->qpc_supported = QueryPerformanceFrequency(&freq);
        if (state->qpc_supported != 0) {
            state->qpc_freq = freq.QuadPart;
        }
    }

    if (state->qpc_supported == 0) {
        return timer_fallback_time_get_time(state, timer_cmd);
    }

    if (state->qpc_stop_time == 0 ||
        timer_cmd == K22_TIMER_CMD_START ||
        timer_cmd == K22_TIMER_CMD_GETABSOLUTETIME) {
        QueryPerformanceCounter(&counter);
        current_ticks = counter.QuadPart;
    } else {
        current_ticks = state->qpc_stop_time;
    }

    switch (timer_cmd) {
    case K22_TIMER_CMD_GETELAPSEDTIME: {
        s64 delta_ticks = current_ticks - state->qpc_last_lap_time;
        state->qpc_last_lap_time = current_ticks;
        return (f32)((f64)delta_ticks / (f64)state->qpc_freq);
    }
    case K22_TIMER_CMD_GETAPPTIME: {
        s64 elapsed_ticks = current_ticks - state->qpc_base_time;
        return (f32)((f64)elapsed_ticks / (f64)state->qpc_freq);
    }
    case K22_TIMER_CMD_RESET:
        state->qpc_base_time = current_ticks;
        state->qpc_last_lap_time = current_ticks;
        state->qpc_stop_time = 0;
        g_core_state_28 = 0U;
        return 0.0f;
    case K22_TIMER_CMD_START:
        if (g_core_state_28 != 0U) {
            state->qpc_base_time += current_ticks - state->qpc_stop_time;
        }
        state->qpc_stop_time = 0;
        state->qpc_last_lap_time = current_ticks;
        g_core_state_28 = 0U;
        return 0.0f;
    case K22_TIMER_CMD_STOP:
        if (g_core_state_28 == 0U) {
            state->qpc_last_lap_time = current_ticks;
            state->qpc_stop_time = current_ticks;
            g_core_state_28 = 1U;
        }
        return 0.0f;
    case K22_TIMER_CMD_ADVANCE:
        state->qpc_stop_time += state->qpc_freq / K22_TIMER_QPC_ADVANCE_DIV;
        return 0.0f;
    case K22_TIMER_CMD_GETABSOLUTETIME:
        return (f32)((f64)current_ticks / (f64)state->qpc_freq);
    default:
        return -1.0f;
    }
}

/* Disables the inkey ring buffer and clears both primary and secondary keyboard scan arrays. */
void Acknex_ClearAllKeyStates(void)
{
    Acknex_SetKeyboardRingBufferEnabled(0);
    zero_u32_block(&g_scr_state_181, K22_INPUT_SCAN_DWORDS);
    zero_u32_block(&g_scr_state_180, K22_INPUT_SCAN_DWORDS);
}

/* Releases the four heap-allocated auxiliary string/pointer slots owned by an entity. */
void Acknex_Thunk_StrForNumImpl(AcknexTypesENTITY *entity)
{
    K22EntityThunkSlots *ext = (K22EntityThunkSlots *)entity;
    s32 slot_idx;

    for (slot_idx = 0; slot_idx < 4; slot_idx += 1) {
        if (ext->owned_ptrs[slot_idx] != NULL) {
            Acknex_StrForNumImpl(ext->owned_ptrs[slot_idx]);
            ext->owned_ptrs[slot_idx] = NULL;
        }
    }
}

/* Frees every node in the global VIEW list and resets the structure count. */
void Acknex_FreeScriptStructureList(void)
{
    while (g_view_list_head != NULL) {
        K22View *current_view = g_view_list_head;
        g_view_list_head = (K22View *)current_view->base.link.next;
        Acknex_StrForNumImpl(current_view);
    }
    g_core_state_156 = 0U;
}

/* Formats an engine error message fragment into buf and updates output message pointers. */
char *Acknex_FormatErrorMessageString(
    const char *fmt,
    char **out_msg_a,
    char **out_msg_b,
    s32 unused_param,
    s32 detail_val,
    u32 flags,
    char *buf,
    u32 *remaining
)
{
    char *cursor;

    (void)unused_param;

    if (*remaining < 2U) {
        return NULL;
    }
    if ((flags & K22_ERR_FMT_ENABLED) == 0U) {
        return buf;
    }

    cursor = Acknex_EnsureTrailingNewline(out_msg_a, out_msg_b, buf, remaining, flags);
    *cursor = '\0';

    if ((flags & K22_ERR_FMT_INT_FLAG) == 0U && (flags & K22_ERR_FMT_STR_FLAG) == 0U) {
        strcpy(cursor, fmt);
        *remaining = (u32)strlen(fmt);
    } else if ((flags & K22_ERR_FMT_INT_FLAG) != 0U) {
        snprintf(cursor, *remaining, fmt, detail_val);
    } else if ((flags & K22_ERR_FMT_STR_FLAG) != 0U) {
        const char *err_detail = (const char *)&g_core_state_165;
        if (*err_detail != '\0') {
            snprintf(cursor, *remaining, fmt, err_detail);
            *(char *)&g_core_state_165 = '\0';
        }
    }

    if (*cursor != '\0') {
        cursor = Acknex_AdvanceStringBuffer(out_msg_a, out_msg_b, cursor, remaining, flags);
    }
    if (*remaining < 2U) {
        return NULL;
    }
    return cursor;
}

/* Validates the WDF/data file license key against the expected runtime key. */
u32 Acknex_VerifyGameDataLicenseKey(const char *filepath)
{
    g_wrs_filename_xor_key = *(const u8 *)&g_app_state_2;

    if (filepath == NULL || filepath[0] == '\0' || Acknex_GetFileLengthByPath(filepath) < 1) {
        return 0U;
    }

    g_app_state_98 = 0U;
    Acknex_ValidateFileHeaderAndComputeKey(filepath);
    if (g_app_state_98 != 0U) {
        if (g_app_state_3 == g_app_state_98) {
            return 0U;
        }
        g_scr_state_133 += 1U;
    }
    return 0xFFFFFFFFU;
}

/* Clears keyboard/joystick state tables, binds up to two joysticks, and probes mouse/joystick presence. */
u32 Acknex_InitMouseKeyboardAndJoystickInput(u32 *device_flags)
{
    if (device_flags == NULL) {
        return 0xFFFFFFFFU;
    }

    zero_u32_block(&g_scr_state_181, K22_INPUT_SCAN_DWORDS);
    zero_u32_block(&g_scr_state_180, K22_INPUT_SCAN_DWORDS);
    zero_u32_block(&g_app_state_57, K22_INPUT_SCAN_DWORDS);
    zero_u32_block(&g_app_state_51, K22_INPUT_SCAN_DWORDS);

    g_app_state_76 = 0U;
    g_app_state_70 = 0U;
    g_app_state_46 = 0U;
    g_app_state_77 = 0U;
    g_app_state_71 = 0U;
    g_app_state_47 = 0U;
    g_app_state_78 = 0U;
    g_app_state_72 = 0U;
    g_app_state_48 = 0U;
    g_app_state_59 = 0U;
    g_app_state_62 = 0U;
    g_app_state_69 = 0U;
    g_app_state_53 = 0U;
    g_app_state_32 = 0U;
    g_app_state_74 = 0U;
    g_app_state_43 = 0U;
    g_app_state_75 = 0U;
    g_app_state_49 = 0U;
    g_app_state_45 = 0U;
    g_app_state_67 = 0U;
    g_app_state_65 = 0U;
    g_app_state_82 = 0U;
    g_app_state_33 = 0U;
    g_app_state_73 = 0U;
    g_app_state_61 = 0U;
    g_app_state_68 = 0U;
    g_app_state_83 = 0U;
    g_app_state_81 = 0U;
    g_app_state_55 = 0U;
    g_app_state_66 = 0U;
    g_app_state_60 = 0U;
    g_app_state_54 = 0U;
    g_app_state_44 = 0U;
    g_app_state_50 = 0U;
    g_app_state_52 = 0U;
    g_app_state_58 = 0U;

    if (CAcknexApp_InitWinMMJoystickDevices() == 0U) {
        if (CAcknexApp_SetJoystickBindings(
                0,
                &g_app_state_45,
                &g_app_state_49,
                &g_app_state_75,
                &g_app_state_82,
                &g_app_state_65,
                &g_app_state_67,
                &g_app_state_58,
                (u8 *)&g_app_state_46) != 0U) {
            g_app_state_59 = 1U;
            CAcknexApp_GetJoystickRanges(
                0,
                &g_app_state_53,
                &g_app_state_69,
                &g_app_state_62,
                &g_app_state_43,
                &g_app_state_74,
                &g_app_state_32
            );
            clamp_joystick_ranges_nonzero(
                &g_app_state_53,
                &g_app_state_69,
                &g_app_state_62,
                &g_app_state_43,
                &g_app_state_74,
                &g_app_state_32
            );

            if (CAcknexApp_SetJoystickBindings(
                    1,
                    &g_app_state_60,
                    &g_app_state_66,
                    &g_app_state_55,
                    &g_app_state_50,
                    &g_app_state_44,
                    &g_app_state_54,
                    &g_app_state_52,
                    (u8 *)&g_app_state_79) != 0U) {
                g_app_state_59 = 2U;
                CAcknexApp_GetJoystickRanges(
                    1,
                    &g_app_state_61,
                    &g_app_state_73,
                    &g_app_state_33,
                    &g_app_state_81,
                    &g_app_state_83,
                    &g_app_state_68
                );
                clamp_joystick_ranges_nonzero(
                    &g_app_state_61,
                    &g_app_state_73,
                    &g_app_state_33,
                    &g_app_state_81,
                    &g_app_state_83,
                    &g_app_state_68
                );
            }
        } else if (CAcknexApp_SetJoystickBindings(
                       1,
                       &g_app_state_45,
                       &g_app_state_49,
                       &g_app_state_75,
                       &g_app_state_82,
                       &g_app_state_65,
                       &g_app_state_67,
                       &g_app_state_58,
                       (u8 *)&g_app_state_46) != 0U) {
            g_app_state_59 = 1U;
            CAcknexApp_GetJoystickRanges(
                1,
                &g_app_state_53,
                &g_app_state_69,
                &g_app_state_62,
                &g_app_state_43,
                &g_app_state_74,
                &g_app_state_32
            );
            clamp_joystick_ranges_nonzero(
                &g_app_state_53,
                &g_app_state_69,
                &g_app_state_62,
                &g_app_state_43,
                &g_app_state_74,
                &g_app_state_32
            );
        }
    }

    if ((*device_flags & K22_DEV_MASK_MOUSE) != 0U && Acknex_InitMouseMetricsAndCursor() == 0) {
        *device_flags &= ~K22_DEV_MASK_MOUSE;
    }
    if ((*device_flags & K22_DEV_MASK_JOYSTICK) != 0U && CAcknexApp_UpdateJoystickButtons() == 0U) {
        *device_flags &= ~K22_DEV_MASK_JOYSTICK;
    }

    return 0U;
}
