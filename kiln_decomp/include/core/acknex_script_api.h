#ifndef K22_CORE_ACKNEX_SCRIPT_API_H
#define K22_CORE_ACKNEX_SCRIPT_API_H

/* =========================================================================
 * C-Script Builtin API Helpers (Math, Sonar Trace, Number Format, Audio)
 * ========================================================================= */

#include "engine_globals.h"

#define ACKNEX_SONAR_TRACE_MODE       0x2839U
#define K22_FIXED_FRAC_MASK           0x3FF
#define K22_STR_FLAG_MODIFIED_NUM     0x09
#define K22_STR_FLAG_ALLOC            0x10

#define K22_SND_STOP_GLOBAL_MASK      0x0400U
#define K22_SND_STOP_ENT_MASK         0x0800U
#define K22_SND_STOP_ALL_MASK         0x1000U
#define K22_GLOBAL_SOUND_SLOT_COUNT   4
#define K22_ENTITY_SOUND_SLOT_COUNT   16

#pragma pack(push, 4)

typedef struct K22SonarEntity {
    AcknexTypesENTITY  base;
    u8      pad_0x258[0x230];
    void   *asset;
} K22SonarEntity;

typedef struct K22AudioSlot {
    u32   reserved_00[9];
    s32   channel_handle;
    u32   sound_obj;
    void *owner_slot;
} K22AudioSlot;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22SonarEntity, asset) == 0x488, "K22SonarEntity.asset mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22AudioSlot) == 0x30, "K22AudioSlot must be 0x30 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22AudioSlot, channel_handle) == 0x24, "K22AudioSlot.channel_handle mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AudioSlot, sound_obj) == 0x28, "K22AudioSlot.sound_obj mismatch");

/* Cross-module engine prototypes (verified in symbol_addrs.txt) */
void Acknex_DrawDispatch_DrawLine(const AcknexTypesVECTOR *src_vec, K22Vec3f *dst_vec);
u32  CCollisionBsp_ExecuteTraceOrSonarQuery(const K22Vec3f *start_pos, const K22Vec3f *end_pos);
void Acknex_StrCatImpl(AcknexTypesSTRING *dst, const char *src, s32 length, s32 flags);
void CAudioMgr_SndStopallImpl(void);
s32  CAudioMgr_PlayOrUpdateSoundChannel(
    AcknexTypesSOUND *sound,
    s32 channel_handle,
    var volume,
    const K22Vec3f *pos,
    const K22Vec3f *vel,
    f32 max_distance,
    u32 sound_flags
);

/* Module functions (core/acknex_script_api) */
f32     AcknexApi_CalculateSquareRootFloat(f32 value);
var     AcknexApi_Sonar(AcknexTypesENTITY *entity, var height);
AcknexTypesSTRING *AcknexApi_StrForNum(AcknexTypesSTRING *str_obj, var value);
u32     AcknexApi_SndStopall(u32 mode_flags);

#endif /* K22_CORE_ACKNEX_SCRIPT_API_H */
