#ifndef K22_CORE_ACKNEX_RUNTIME_OPS_H
#define K22_CORE_ACKNEX_RUNTIME_OPS_H

/* =========================================================================
 * Core Acknex Runtime Operations: Win32/GDI Helpers, Matrix Math & Angles
 * ========================================================================= */

#include "engine_globals.h"

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <mmsystem.h>

#include "network/dplay_packets_core.h"
#include "math/matrix_transform.h"

#ifndef K22_THISCALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#else
#define K22_THISCALL
#endif
#endif

#define K22_BYTE_LOW_MASK            0xFFU
#define K22_SHIFT_FIXED_SCALE        10
#define K22_MIXER_DISCONNECTED_MASK  0x00008000U
#define K22_MIXER_CHAN_SPEAKERS      0U
#define K22_MIXER_CHAN_WAVEOUT       1U
#define K22_MIXER_CHAN_SYNTH         2U
#define K22_MIXER_CHAN_AUX           4U
#define K22_MIXER_CHAN_INVALID       0xFFFFFFFFU

#define K22_TITLE_BUF_DWORDS         0x1E
#define K22_ERR_APPEND_FLAG_BIT      0x80
#define K22_LICENSE_MIN_LEN          (-0xB4)
#define K22_LICENSE_TRAIL_LEN        0xB1
#define K22_LICENSE_SIG_BYTE0        0xAAU
#define K22_LICENSE_SIG_BYTE1        0x55U
#define K22_LICENSE_SIG_BYTE2        0x01U
#define K22_LICENSE_SIG_BYTE5        0x02U
#define K22_LICENSE_SIG_TYPE7        0x07U

#define K22_DEG_TO_BAMS16            182.0444444444444
#define K22_BAMS16_TO_DEG            0.0054931640625
#define K22_ANGLE_ZERO_DEG           0.0f
#define K22_ANGLE_90_DEG             90.0f
#define K22_ANGLE_180_DEG            180.0f
#define K22_ANGLE_270_DEG            270.0f

#pragma pack(push, 4)

typedef struct K22SplashDibBitmap {
    u32               obj_flags;
    s32               pos_x;
    s32               pos_y;
    s32               reserved_0c;
    s32               width;
    s32               height;
    s32               reserved_18;
    const BITMAPINFO *bmi;
    const void       *bits;
} K22SplashDibBitmap;

#pragma pack(pop)

typedef struct K22PhysBodyObj K22PhysBodyObj;
typedef struct K22PhysBodyObjVtbl {
    void *reserved_00[21];
    s32  (K22_THISCALL *IsActive)(K22PhysBodyObj *self);
    void *reserved_58[7];
    void (K22_THISCALL *SetEnabled)(K22PhysBodyObj *self, u8 enabled);
} K22PhysBodyObjVtbl;

struct K22PhysBodyObj {
    const K22PhysBodyObjVtbl *lpVtbl;
};

K22_ASSERT_X86_LAYOUT(offsetof(K22SplashDibBitmap, width) == 0x10, "K22SplashDibBitmap.width mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SplashDibBitmap, height) == 0x14, "K22SplashDibBitmap.height mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SplashDibBitmap, bmi) == 0x1C, "K22SplashDibBitmap.bmi mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SplashDibBitmap, bits) == 0x20, "K22SplashDibBitmap.bits mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysBodyObjVtbl, IsActive) == 0x54, "K22PhysBodyObj.IsActive mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PhysBodyObjVtbl, SetEnabled) == 0x74, "K22PhysBodyObj.SetEnabled mismatch");

/* Module functions */
u32  Acknex_InitCriticalSection(K22CriticalSection *crit_sec);
u32  Acknex_WaitForAsyncOperationCompletion(K22DPlayClientMgr *client);
void Acknex_PhSelectgroupImpl(u32 group_mask);
void Acknex_BlitBitmapToHDC(HDC dst_dc, HGDIOBJ bitmap, s32 dst_x, s32 dst_y, s32 width, s32 height);
void Acknex_BlitHDCToBitmap(HDC src_dc, HGDIOBJ bitmap, s32 dst_x, s32 dst_y, s32 width, s32 height);
u8  *Acknex_FindLicenseSignatureBlock(u8 *buf, s32 buf_len);
u32  Acknex_HitTestScaledRect(s32 point_x, s32 point_y, s32 rect_x, s32 rect_y, s32 rect_w, s32 rect_h, s32 scale_x, s32 scale_y);
void Acknex_Matrix3x3TransformVector(K22Vec3f *out_vec, const K22Mat3x3 *mat, const K22Vec3f *in_vec);
f32  Acknex_VecToTiltAngle(const K22Vec3f *vec, f32 length);
void Acknex_QueryGlobalMemoryStatus(SIZE_T *total_phys, SIZE_T *avail_phys, SIZE_T *total_combined, SIZE_T *avail_combined, DWORD *mem_load);
void Acknex_TileDibToDevice(HDC hdc, const K22SplashDibBitmap *dib, s32 start_x, s32 start_y, s32 end_x, s32 end_y);
s32  Acknex_GetMixerLineChannelType(const MIXERLINEA *mixer_line, u32 *out_channel_type);
u32  Acknex_InitScreenMetricsAndTitle(HWND hwnd);
char *Acknex_EnsureTrailingNewline(const s32 *flag_a, const s32 *flag_b, char *buf, s32 *remaining_chars, s8 mode_flags);
void Acknex_MultiplyMatrix3x3(const K22Mat3x3 *mat_a, const K22Mat3x3 *mat_b, K22Mat3x3 *out_mat);
void Acknex_Matrix3x3ToEulerAngles(K22Vec3f *out_angles, const K22Mat3x3 *mat);
f32  Acknex_VecToPanAngle(const K22Vec3f *vec);
void Acknex_BuildRotationMatrix3x3FromEulerDeg(const K22Vec3f *angles_deg, K22Mat3x3 *out_mat);

#endif /* K22_CORE_ACKNEX_RUNTIME_OPS_H */
