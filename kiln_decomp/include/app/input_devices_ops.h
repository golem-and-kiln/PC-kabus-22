#ifndef K22_APP_INPUT_DEVICES_OPS_H
#define K22_APP_INPUT_DEVICES_OPS_H

/* =========================================================================
 * High-Level Input Polling, Focus Tracking, Joystick Scaling & HW Cursor
 * ========================================================================= */

#include "engine_globals.h"
#include "app/input_devices_core.h"

#ifndef K22_FASTCALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_FASTCALL __fastcall
#else
#define K22_FASTCALL
#endif
#endif

#define K22_DEV_MASK_MOUSE               0x02U
#define K22_DEV_MASK_CDAUDIO             0x10U

#define K22_INPUT_SUBSYS_MOUSE           0x01U
#define K22_INPUT_SUBSYS_JOYSTICK        0x02U

#define K22_MOUSE_BTN_LEFT_MASK          0x01U
#define K22_MOUSE_BTN_RIGHT_MASK         0x02U
#define K22_MOUSE_BTN_MIDDLE_MASK        0x04U

#define K22_KEY_CODE_MOUSE_LEFT          0x46000
#define K22_KEY_CODE_MOUSE_RIGHT         0x46400
#define K22_KEY_CODE_MOUSE_MIDDLE        0x46800
#define K22_KEY_CODE_JOY1_BASE           0x40000
#define K22_KEY_CODE_JOY2_BASE           0x43000
#define K22_KEY_CODE_JOY2_END            0x46000

#define K22_MOUSE_HISTORY_MASK           0x1FU
#define K22_KEYBOARD_SCAN_COUNT          127
#define K22_JOY_AXIS_SCALE_MAX           255
#define K22_JOY_FORCE_DEADZONE           32
#define K22_JOY_HAT_DIVISOR              100
#define K22_JOY_HAT_CENTERED             (-1)
#define K22_JOY_SENSE_FACTOR             0.02f
#define K22_MOUSE_FRAME_MIN_MS           50.0f
#define K22_MOUSE_FORCE_SCALE            10.0f
#define K22_MOUSE_MODE_DISABLE_FORCE     0x0800

/* Cross-module declarations (verified in config/symbol_addrs.txt) */
void  CAudioMgr_ResumeCdAudioPlayback(void);
void  CAudioMgr_PauseCdAudioPlayback(void);
void  CAcknexApp_CreateAndLoadD3DTexture2D(InputDevicesCoreK22D3dTexDesc *tex_desc, s32 format);
void *K22_FASTCALL Acknex_BmapDispatch_BmapPreload(AcknexTypesBMAP *bmap, s32 unused_flags);

/* Module functions */
u32  CAcknexApp_AcquireInputDevicesByMask(u8 device_mask);
u32  CAcknexApp_ReleaseInputDevicesByMask(u8 device_mask);
void CAcknexApp_UpdateMousePosition(void);
u32  CAcknexApp_UpdateJoystickButtons(void);
void CAcknexApp_PollMouseDeltasButtonsAndMovingState(void);
void CAcknexApp_PollKeyboardMouseJoystickAndFocus(void);
void CAcknexApp_UpdateHardwareCursor(void);

#endif /* K22_APP_INPUT_DEVICES_OPS_H */
