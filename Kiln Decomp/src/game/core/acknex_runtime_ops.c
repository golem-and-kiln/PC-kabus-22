/* Core Acknex runtime operations: synchronization, GDI blitting, mixer detection, 3x3 matrix math, and angle conversion. */

#include "core/acknex_runtime_ops.h"
#include <math.h>
#include <string.h>

static char *ops_cstr_storage(void *storage)
{
    return (char *)storage;
}

static u32 *ops_u32_storage(void *storage)
{
    return (u32 *)storage;
}

/* Initializes a Win32 critical section and returns 0. */
u32 Acknex_InitCriticalSection(K22CriticalSection *crit_sec)
{
    InitializeCriticalSection((LPCRITICAL_SECTION)crit_sec);
    return 0U;
}

/* Polls the DirectPlay8 client normal send queue until at most one message remains pending. */
u32 Acknex_WaitForAsyncOperationCompletion(K22DPlayClientMgr *client)
{
    HRESULT queue_hr;

    if (client->dp8_client == NULL) {
        return K22_HR_E_FAIL;
    }

    queue_hr = client->dp8_client->lpVtbl->GetSendQueueInfo(
        client->dp8_client,
        &client->queue_norm_msgs,
        &client->queue_norm_bytes,
        1U);
    while (client->queue_norm_msgs > 1U) {
        Sleep(1U);
        queue_hr = client->dp8_client->lpVtbl->GetSendQueueInfo(
            client->dp8_client,
            &client->queue_norm_msgs,
            &client->queue_norm_bytes,
            1U);
    }
    return (u32)queue_hr;
}

/* Updates the active physics group mask and enables/disables each registered physics body. */
void Acknex_PhSelectgroupImpl(u32 group_mask)
{
    K22PhysBodyObj **body_list = (K22PhysBodyObj **)(uintptr_t)g_phys_state_42;
    s32 body_count = 0;
    s32 idx;

    g_phys_state_5 = group_mask;
    if (body_list != NULL) {
        body_count = ((s32)g_phys_state_43 - (s32)g_phys_state_42) >> 2;
    }

    for (idx = 0; idx < body_count; idx += 1) {
        K22PhysBodyObj *body = body_list[idx];
        s32 is_active = body->lpVtbl->IsActive(body);
        u8 enable_flag = (u8)(((is_active > 0) ? 1U : 0U) & (group_mask & K22_BYTE_LOW_MASK));

        body->lpVtbl->SetEnabled(body, enable_flag);
    }
}

/* Copies pixels from a GDI bitmap object into the destination device context. */
void Acknex_BlitBitmapToHDC(HDC dst_dc, HGDIOBJ bitmap, s32 dst_x, s32 dst_y, s32 width, s32 height)
{
    HDC mem_dc = CreateCompatibleDC(dst_dc);
    s32 map_mode;

    SelectObject(mem_dc, bitmap);
    map_mode = GetMapMode(dst_dc);
    SetMapMode(mem_dc, map_mode);
    BitBlt(dst_dc, dst_x, dst_y, width, height, mem_dc, 0, 0, SRCCOPY);
    DeleteDC(mem_dc);
}

/* Copies pixels from the source device context into a GDI bitmap object. */
void Acknex_BlitHDCToBitmap(HDC src_dc, HGDIOBJ bitmap, s32 dst_x, s32 dst_y, s32 width, s32 height)
{
    HDC mem_dc = CreateCompatibleDC(src_dc);
    s32 map_mode;

    SelectObject(mem_dc, bitmap);
    map_mode = GetMapMode(src_dc);
    SetMapMode(mem_dc, map_mode);
    BitBlt(mem_dc, dst_x, dst_y, width, height, src_dc, 0, 0, SRCCOPY);
    DeleteDC(mem_dc);
}

/* Scans a buffer for the 8-byte Acknex engine license signature block. */
u8 *Acknex_FindLicenseSignatureBlock(u8 *buf, s32 buf_len)
{
    if (buf_len >= K22_LICENSE_MIN_LEN) {
        u8 *end_ptr = buf + (buf_len - K22_LICENSE_TRAIL_LEN);
        u8 *cursor;

        for (cursor = buf; cursor < end_ptr; cursor += 1) {
            if (cursor[0] == K22_LICENSE_SIG_BYTE0 &&
                cursor[1] == K22_LICENSE_SIG_BYTE1 &&
                cursor[2] == K22_LICENSE_SIG_BYTE2 &&
                cursor[3] == (u8)'J' &&
                cursor[4] == (u8)'C' &&
                cursor[5] == K22_LICENSE_SIG_BYTE5 &&
                cursor[6] == 0x00U &&
                (cursor[7] == 0x00U || cursor[7] == K22_LICENSE_SIG_TYPE7)) {
                return cursor;
            }
        }
    }
    return NULL;
}

/* Returns 1 if (point_x, point_y) lies inside the fixed-point scaled rectangle, or 0 otherwise. */
u32 Acknex_HitTestScaledRect(
    s32 point_x,
    s32 point_y,
    s32 rect_x,
    s32 rect_y,
    s32 rect_w,
    s32 rect_h,
    s32 scale_x,
    s32 scale_y)
{
    s32 scaled_x = (rect_x * scale_x) >> K22_SHIFT_FIXED_SCALE;
    s32 scaled_y = (rect_y * scale_y) >> K22_SHIFT_FIXED_SCALE;

    if (point_x < scaled_x ||
        point_x > scaled_x + ((rect_w * scale_x) >> K22_SHIFT_FIXED_SCALE) ||
        point_y < scaled_y ||
        point_y > scaled_y + ((rect_h * scale_y) >> K22_SHIFT_FIXED_SCALE)) {
        return 0U;
    }
    return 1U;
}

/* Multiplies a 3x3 matrix by column vector in_vec and writes the result to out_vec. */
void Acknex_Matrix3x3TransformVector(K22Vec3f *out_vec, const K22Mat3x3 *mat, const K22Vec3f *in_vec)
{
    f32 out_x = mat->m[0][0] * in_vec->x + mat->m[0][1] * in_vec->y + mat->m[0][2] * in_vec->z;
    f32 out_y = mat->m[1][0] * in_vec->x + mat->m[1][1] * in_vec->y + mat->m[1][2] * in_vec->z;
    f32 out_z = mat->m[2][0] * in_vec->x + mat->m[2][1] * in_vec->y + mat->m[2][2] * in_vec->z;

    out_vec->x = out_x;
    out_vec->y = out_y;
    out_vec->z = out_z;
}

/* Computes the elevation (tilt) angle in degrees from vec->z and total vector length. */
f32 Acknex_VecToTiltAngle(const K22Vec3f *vec, f32 length)
{
    if (vec->z == 0.0f || length == 0.0f) {
        return K22_ANGLE_ZERO_DEG;
    }
    return (f32)(asin((f64)(vec->z / length)) * MATH_MAT_RAD_TO_DEG);
}

/* Queries Win32 physical/pagefile memory statistics into any non-NULL output pointers. */
void Acknex_QueryGlobalMemoryStatus(
    SIZE_T *total_phys,
    SIZE_T *avail_phys,
    SIZE_T *total_combined,
    SIZE_T *avail_combined,
    DWORD *mem_load)
{
    MEMORYSTATUS mem_status;

    mem_status.dwLength = (DWORD)sizeof(mem_status);
    GlobalMemoryStatus(&mem_status);

    if (total_phys != NULL) {
        *total_phys = mem_status.dwTotalPhys;
    }
    if (avail_phys != NULL) {
        *avail_phys = mem_status.dwAvailPhys;
    }
    if (total_combined != NULL) {
        *total_combined = mem_status.dwTotalPageFile + mem_status.dwTotalPhys;
    }
    if (avail_combined != NULL) {
        *avail_combined = mem_status.dwAvailPageFile + mem_status.dwAvailPhys;
    }
    if (mem_load != NULL) {
        *mem_load = mem_status.dwMemoryLoad;
    }
}

/* Tiles a splash DIB bitmap across the rectangle [start_x..end_x, start_y..end_y]. */
void Acknex_TileDibToDevice(
    HDC hdc,
    const K22SplashDibBitmap *dib,
    s32 start_x,
    s32 start_y,
    s32 end_x,
    s32 end_y)
{
    s32 cur_y = start_y;

    do {
        s32 cur_x = start_x;

        do {
            SetStretchBltMode(hdc, COLORONCOLOR);
            SetDIBitsToDevice(
                hdc,
                cur_x,
                cur_y,
                (DWORD)dib->width,
                (DWORD)dib->height,
                0,
                0,
                0U,
                (UINT)dib->height,
                dib->bits,
                dib->bmi,
                DIB_RGB_COLORS);
            cur_x += dib->width;
        } while (cur_x < end_x);
        cur_y += dib->height;
    } while (cur_y < end_y);
}

/* Maps a WinMM MIXERLINEA component type to an engine mixer bucket index (0..4), or returns 0. */
s32 Acknex_GetMixerLineChannelType(const MIXERLINEA *mixer_line, u32 *out_channel_type)
{
    *out_channel_type = K22_MIXER_CHAN_INVALID;
    if ((mixer_line->fdwLine & K22_MIXER_DISCONNECTED_MASK) == 0U && mixer_line->cControls != 0U) {
        switch (mixer_line->dwComponentType) {
        case MIXERLINE_COMPONENTTYPE_DST_SPEAKERS:
            *out_channel_type = K22_MIXER_CHAN_SPEAKERS;
            return 1;
        case MIXERLINE_COMPONENTTYPE_SRC_SYNTHESIZER:
            *out_channel_type = K22_MIXER_CHAN_SYNTH;
            return 1;
        case MIXERLINE_COMPONENTTYPE_SRC_COMPACTDISC:
        case MIXERLINE_COMPONENTTYPE_SRC_AUXILIARY:
            *out_channel_type = K22_MIXER_CHAN_AUX;
            return 1;
        case MIXERLINE_COMPONENTTYPE_SRC_WAVEOUT:
            *out_channel_type = K22_MIXER_CHAN_WAVEOUT;
            return 1;
        default:
            break;
        }
    }
    return 0;
}

/* Queries desktop resolution metrics and initializes the default engine window title buffer. */
u32 Acknex_InitScreenMetricsAndTitle(HWND hwnd)
{
    HDC hdc = GetDC(hwnd);
    s32 screen_height = GetDeviceCaps(hdc, VERTRES);
    s32 screen_width = GetDeviceCaps(hdc, HORZRES);
    u32 *title_dwords = ops_u32_storage(&g_core_state_170);
    s32 idx;

    SetRect((LPRECT)&g_core_state_178, 0, 0, screen_width, screen_height);
    ReleaseDC(hwnd, hdc);

    for (idx = 0; idx < K22_TITLE_BUF_DWORDS; idx += 1) {
        title_dwords[idx] = 0U;
    }
    memcpy(ops_cstr_storage(&g_core_state_170), "3D GameStudio", sizeof("3D GameStudio"));
    return 0U;
}

/* Appends a newline to buf when enabled by flag_a/flag_b and advances the cursor by 1 byte. */
char *Acknex_EnsureTrailingNewline(
    const s32 *flag_a,
    const s32 *flag_b,
    char *buf,
    s32 *remaining_chars,
    s8 mode_flags)
{
    s32 active_count = 0;

    if (flag_a != NULL && *flag_a != 0) {
        active_count = 1;
    }
    if (flag_b != NULL && *flag_b != 0) {
        active_count += 1;
    }
    if (active_count != 0) {
        if (mode_flags < 0) {
            if (flag_b != NULL) {
                if (*flag_b != 0) {
                    size_t text_len = strlen(buf);

                    buf[text_len] = '\n';
                    buf[text_len + 1U] = '\0';
                }
                *remaining_chars -= 1;
                return buf + 1;
            }
        } else if (flag_a != NULL) {
            if (*flag_a != 0) {
                size_t text_len = strlen(buf);

                buf[text_len] = '\n';
                buf[text_len + 1U] = '\0';
            }
            return buf + 1;
        }
    }
    return buf;
}

/* Multiplies 3x3 matrices mat_a * mat_b and stores the result in out_mat. */
void Acknex_MultiplyMatrix3x3(const K22Mat3x3 *mat_a, const K22Mat3x3 *mat_b, K22Mat3x3 *out_mat)
{
    s32 row;
    s32 col;

    for (row = 0; row < 3; row += 1) {
        for (col = 0; col < 3; col += 1) {
            out_mat->m[row][col] = mat_a->m[row][0] * mat_b->m[0][col] +
                                   mat_a->m[row][1] * mat_b->m[1][col] +
                                   mat_a->m[row][2] * mat_b->m[2][col];
        }
    }
}

/* Extracts Euler angles [pan, tilt, roll] in degrees from a 3x3 rotation matrix. */
void Acknex_Matrix3x3ToEulerAngles(K22Vec3f *out_angles, const K22Mat3x3 *mat)
{
    f32 horiz_len;

    out_angles->z = (f32)((f64)atan2f(mat->m[1][2], mat->m[2][2]) * MATH_MAT_RAD_TO_DEG);
    horiz_len = sqrtf(mat->m[0][1] * mat->m[0][1] + mat->m[0][0] * mat->m[0][0]);
    out_angles->y = (f32)((f64)atan2f(mat->m[0][2], horiz_len) * MATH_MAT_RAD_TO_DEG);
    out_angles->x = (f32)((f64)atan2f(mat->m[0][1], mat->m[0][0]) * MATH_MAT_RAD_TO_DEG);
}

/* Computes the horizontal azimuth (pan) angle in degrees from vec->x and vec->y. */
f32 Acknex_VecToPanAngle(const K22Vec3f *vec)
{
    f32 raw_deg;
    s16 quantized_bams;

    if (vec->x == 0.0f) {
        return (vec->y > 0.0f) ? K22_ANGLE_90_DEG : K22_ANGLE_270_DEG;
    }
    if (vec->y == 0.0f) {
        return (vec->x > 0.0f) ? K22_ANGLE_ZERO_DEG : K22_ANGLE_180_DEG;
    }

    raw_deg = (f32)((f64)atan2f(vec->y, vec->x) * MATH_MAT_RAD_TO_DEG);
    quantized_bams = (s16)(s32)((f64)raw_deg * K22_DEG_TO_BAMS16);
    return (f32)((f64)quantized_bams * K22_BAMS16_TO_DEG);
}

/* Builds a 3x3 rotation matrix from Euler angles [pan, tilt, roll] in degrees. */
void Acknex_BuildRotationMatrix3x3FromEulerDeg(const K22Vec3f *angles_deg, K22Mat3x3 *out_mat)
{
    f32 sin_pan;
    f32 cos_pan;
    f32 sin_tilt;
    f32 cos_tilt;
    f32 sin_roll;
    f32 cos_roll;

    if (angles_deg->x == 0.0f) {
        sin_pan = 0.0f;
        cos_pan = 1.0f;
    } else {
        f32 pan_rad = angles_deg->x * MATH_MAT_DEG_TO_RAD;

        sin_pan = sinf(pan_rad);
        cos_pan = cosf(pan_rad);
    }

    if (angles_deg->y == 0.0f) {
        sin_tilt = 0.0f;
        cos_tilt = 1.0f;
    } else {
        f32 tilt_rad = angles_deg->y * MATH_MAT_DEG_TO_RAD;

        sin_tilt = sinf(tilt_rad);
        cos_tilt = cosf(tilt_rad);
    }

    if (angles_deg->z == 0.0f) {
        sin_roll = 0.0f;
        cos_roll = 1.0f;
    } else {
        f32 roll_rad = angles_deg->z * MATH_MAT_DEG_TO_RAD;

        sin_roll = sinf(roll_rad);
        cos_roll = cosf(roll_rad);
    }

    out_mat->m[0][0] = cos_tilt * cos_pan;
    out_mat->m[0][1] = cos_tilt * sin_pan;
    out_mat->m[0][2] = sin_tilt;
    out_mat->m[1][0] = -(sin_roll * sin_tilt * cos_pan) - cos_roll * sin_pan;
    out_mat->m[1][1] = cos_roll * cos_pan - sin_roll * sin_tilt * sin_pan;
    out_mat->m[1][2] = sin_roll * cos_tilt;
    out_mat->m[2][0] = sin_roll * sin_pan - cos_roll * sin_tilt * cos_pan;
    out_mat->m[2][1] = -(cos_roll * sin_tilt * sin_pan) - sin_roll * cos_pan;
    out_mat->m[2][2] = cos_roll * cos_tilt;
}
