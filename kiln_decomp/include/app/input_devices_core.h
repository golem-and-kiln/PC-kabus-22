#ifndef K22_APP_INPUT_DEVICES_CORE_H
#define K22_APP_INPUT_DEVICES_CORE_H

/* =========================================================================
 * DirectInput Mouse, WinMM Joystick & System Cursor Core Device Layer
 * ========================================================================= */

#include "engine_globals.h"

#define WIN32_LEAN_AND_MEAN
#define NOGDI
#include "types/win32_compat.h"
#if defined(__i386__) || defined(_M_IX86)
#define K22_COM_CALL __stdcall
#else
#define K22_COM_CALL
#endif

#define K22_DI8_VERSION                  0x0800U
#define K22_DIERR_INPUTLOST              ((s32)0x8007001EU)

#define K22_DISCL_EXCLUSIVE              0x00000001U
#define K22_DISCL_NONEXCLUSIVE           0x00000002U
#define K22_DISCL_FOREGROUND             0x00000004U
#define K22_DISCL_BACKGROUND             0x00000008U
#define K22_DISCL_FULLSCREEN_MOUSE       (K22_DISCL_EXCLUSIVE | K22_DISCL_FOREGROUND)
#define K22_DISCL_WINDOWED_MOUSE         (K22_DISCL_NONEXCLUSIVE | K22_DISCL_BACKGROUND)

#define K22_DIDF_RELAXIS                 0x00000002U
#define K22_DIDFT_RELAXIS                0x00000003U
#define K22_DIDFT_BUTTON                 0x0000000CU
#define K22_DIDFT_ANYINSTANCE            0x00FFFF00U
#define K22_DIDFT_OPTIONAL               0x80000000U

#define K22_ERR_DI_NO_INTERFACE          0x9AU
#define K22_ERR_DI_INIT_FAILED           0x9BU
#define K22_ERR_DI_MOUSE_FAILED          0x9CU

#define K22_MOUSE_BTN_BIT0               0x01U
#define K22_MOUSE_BTN_BIT1               0x02U
#define K22_MOUSE_BTN_BIT2               0x04U
#define K22_MOUSE_BTN_BIT3               0x08U
#define K22_MOUSE_EDGE_WARP_PX           25

#ifndef K22_D3DFMT_A8R8G8B8
#define K22_D3DFMT_A8R8G8B8              0x15U
#endif
#ifndef K22_D3DFMT_A1R5G5B5
#define K22_D3DFMT_A1R5G5B5              0x19U
#endif
#ifndef K22_D3DFMT_A4R4G4B4
#define K22_D3DFMT_A4R4G4B4              0x1AU
#endif

#define K22_A1R5G5B5_RGB_MASK            0x7FFFU
#define K22_A1R5G5B5_ALPHA_BIT           0x8000U
#define K22_A4R4G4B4_RGB_MASK            0x0FFFU
#define K22_A4R4G4B4_ALPHA_MASK          0xF000U
#define K22_A8R8G8B8_RGB_MASK            0x00FFFFFFU
#define K22_A8R8G8B8_ALPHA_MASK          0xFF000000U

#define K22_CURSOR_VAR_HAND              0x0400
#define K22_CURSOR_VAR_ARROW             0x0800
#define K22_CURSOR_VAR_CROSS             0x0C00
#define K22_CURSOR_VAR_WAIT              0x1000

#define K22_IDC_ARROW_ID                 0x7F00U
#define K22_IDC_WAIT_ID                  0x7F02U
#define K22_IDC_CROSS_ID                 0x7F03U
#define K22_IDC_HAND_ID                  0x7F89U

#define K22_JOYSTICK_STATE_DWORDS        19
#define K22_JOYSTICK_BUTTON_COUNT        12
#define K22_JOY_RETURNALL_FLAGS          0x000000FFU
#define K22_MIP_SHIFT_MASK               0x1FU

#pragma pack(push, 4)

typedef struct K22DiMouseState {
    s32 lx;
    s32 ly;
    s32 lz;
    u8  buttons[4];
} K22DiMouseState;

typedef struct K22DiObjectDataFormat {
    const GUID *guid;
    u32         offset;
    u32         type;
    u32         flags;
} K22DiObjectDataFormat;

typedef struct K22DiDataFormat {
    u32                         size;
    u32                         obj_size;
    u32                         flags;
    u32                         data_size;
    u32                         num_objs;
    const K22DiObjectDataFormat *objs;
} K22DiDataFormat;

typedef struct K22JoystickDevice {
    u32  joy_id;
    u32  present;
    u32  updated;
    u32  active;
    u32  last_error;
    u32  center_x;
    u32  center_y;
    u32  center_z;
    u32  center_r;
    u32  center_u;
    u32  center_v;
    u32 *out_x;
    u32 *out_y;
    u32 *out_z;
    u32 *out_r;
    u32 *out_u;
    u32 *out_v;
    u32 *out_pov;
    u8  *out_buttons;
} K22JoystickDevice;

typedef struct K22D3dSurfaceDesc {
    s32 format;
    u32 type;
    u32 usage;
    u32 pool;
    u32 multi_sample_type;
    u32 multi_sample_quality;
    u32 width;
    u32 height;
} K22D3dSurfaceDesc;

typedef struct K22D3dLockedRect {
    s32   pitch;
    void *bits;
} K22D3dLockedRect;

typedef struct InputDevicesCoreK22D3dTexDesc {
    K22IDirect3DTexture9 *d3d_tex;
    u8                    pad_0x04[0x10];
    s32                   width;
    s32                   height;
    u8                    pad_0x1C[0x0C];
    s32                   mip_level;
    u8                    pad_0x2C[0x0C];
    s32                   format;
} InputDevicesCoreK22D3dTexDesc;

#pragma pack(pop)

/* COM vtable wrappers for DirectInput8 & Direct3D9 */
typedef struct K22IDirectInputDevice8A K22IDirectInputDevice8A;
typedef struct K22IDirectInputDevice8AVtbl {
    s32 (K22_COM_CALL *QueryInterface)(K22IDirectInputDevice8A *self, const IID *riid, void **ppv);
    u32 (K22_COM_CALL *AddRef)(K22IDirectInputDevice8A *self);
    u32 (K22_COM_CALL *Release)(K22IDirectInputDevice8A *self);
    void *reserved_0c[4];
    s32 (K22_COM_CALL *Acquire)(K22IDirectInputDevice8A *self);
    s32 (K22_COM_CALL *Unacquire)(K22IDirectInputDevice8A *self);
    s32 (K22_COM_CALL *GetDeviceState)(K22IDirectInputDevice8A *self, u32 data_size, void *data_out);
    void *reserved_28;
    s32 (K22_COM_CALL *SetDataFormat)(K22IDirectInputDevice8A *self, const K22DiDataFormat *data_fmt);
    void *reserved_30;
    s32 (K22_COM_CALL *SetCooperativeLevel)(K22IDirectInputDevice8A *self, HWND hwnd, u32 flags);
} K22IDirectInputDevice8AVtbl;
struct K22IDirectInputDevice8A {
    const K22IDirectInputDevice8AVtbl *lpVtbl;
};

typedef struct K22IDirectInput8A K22IDirectInput8A;
typedef struct K22IDirectInput8AVtbl {
    s32 (K22_COM_CALL *QueryInterface)(K22IDirectInput8A *self, const IID *riid, void **ppv);
    u32 (K22_COM_CALL *AddRef)(K22IDirectInput8A *self);
    u32 (K22_COM_CALL *Release)(K22IDirectInput8A *self);
    s32 (K22_COM_CALL *CreateDevice)(K22IDirectInput8A *self, const GUID *guid, K22IDirectInputDevice8A **out_dev, void *unk_outer);
} K22IDirectInput8AVtbl;
struct K22IDirectInput8A {
    const K22IDirectInput8AVtbl *lpVtbl;
};

typedef struct InputDevicesCoreK22IDirect3DSurface9Vtbl {
    s32 (K22_COM_CALL *QueryInterface)(K22IDirect3DSurface9 *self, const IID *riid, void **ppv);
    u32 (K22_COM_CALL *AddRef)(K22IDirect3DSurface9 *self);
    u32 (K22_COM_CALL *Release)(K22IDirect3DSurface9 *self);
} InputDevicesCoreK22IDirect3DSurface9Vtbl;
struct InputDevicesCoreK22IDirect3DSurface9 {
    const InputDevicesCoreK22IDirect3DSurface9Vtbl *lpVtbl;
};

typedef struct InputDevicesCoreK22IDirect3DTexture9Vtbl {
    s32 (K22_COM_CALL *QueryInterface)(K22IDirect3DTexture9 *self, const IID *riid, void **ppv);
    u32 (K22_COM_CALL *AddRef)(K22IDirect3DTexture9 *self);
    u32 (K22_COM_CALL *Release)(K22IDirect3DTexture9 *self);
    void *reserved_0c[14];
    s32 (K22_COM_CALL *GetLevelDesc)(K22IDirect3DTexture9 *self, u32 level, K22D3dSurfaceDesc *desc);
    s32 (K22_COM_CALL *GetSurfaceLevel)(K22IDirect3DTexture9 *self, u32 level, K22IDirect3DSurface9 **out_surface);
    s32 (K22_COM_CALL *LockRect)(K22IDirect3DTexture9 *self, u32 level, K22D3dLockedRect *locked_rect, const RECT *rect, u32 flags);
    s32 (K22_COM_CALL *UnlockRect)(K22IDirect3DTexture9 *self, u32 level);
} InputDevicesCoreK22IDirect3DTexture9Vtbl;
struct InputDevicesCoreK22IDirect3DTexture9 {
    const InputDevicesCoreK22IDirect3DTexture9Vtbl *lpVtbl;
};

typedef struct InputDevicesCoreK22IDirect3DDevice9Vtbl {
    s32 (K22_COM_CALL *QueryInterface)(K22IDirect3DDevice9 *self, const IID *riid, void **ppv);
    u32 (K22_COM_CALL *AddRef)(K22IDirect3DDevice9 *self);
    u32 (K22_COM_CALL *Release)(K22IDirect3DDevice9 *self);
    void *reserved_0c[7];
    s32 (K22_COM_CALL *SetCursorProperties)(K22IDirect3DDevice9 *self, u32 x_hotspot, u32 y_hotspot, K22IDirect3DSurface9 *cursor_bitmap);
    s32 (K22_COM_CALL *SetCursorPosition)(K22IDirect3DDevice9 *self, s32 pos_x, s32 pos_y, u32 flags);
    s32 (K22_COM_CALL *ShowCursor)(K22IDirect3DDevice9 *self, s32 show);
} InputDevicesCoreK22IDirect3DDevice9Vtbl;
struct InputDevicesCoreK22IDirect3DDevice9 {
    const InputDevicesCoreK22IDirect3DDevice9Vtbl *lpVtbl;
};

K22_ASSERT_X86_LAYOUT(sizeof(K22DiMouseState) == 0x10, "K22DiMouseState must be 0x10 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22JoystickDevice) == 0x4C, "K22JoystickDevice must be 0x4C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22D3dSurfaceDesc) == 0x20, "K22D3dSurfaceDesc must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(InputDevicesCoreK22D3dTexDesc) == 0x3C, "K22D3dTexDesc must be 0x3C bytes");
K22_ASSERT_X86_LAYOUT(offsetof(InputDevicesCoreK22D3dTexDesc, width) == 0x14, "K22D3dTexDesc.width mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(InputDevicesCoreK22D3dTexDesc, height) == 0x18, "K22D3dTexDesc.height mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(InputDevicesCoreK22D3dTexDesc, format) == 0x38, "K22D3dTexDesc.format mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IDirectInputDevice8AVtbl, SetCooperativeLevel) == 0x34, "SetCooperativeLevel vtbl offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(InputDevicesCoreK22IDirect3DTexture9Vtbl, UnlockRect) == 0x50, "UnlockRect vtbl offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(InputDevicesCoreK22IDirect3DDevice9Vtbl, ShowCursor) == 0x30, "ShowCursor vtbl offset mismatch");

/* Cross-module engine and DirectInput declarations (verified in config/symbol_addrs.txt) */
s32  K22_COM_CALL DirectInput8Create(HINSTANCE hinst, u32 version, const IID *riid, void **ppv_out, void *unk_outer);
void CAcknexApp_PresentFrame(CAcknexApp *app);

/* Module functions */
u16  CAcknexApp_ConsumeInputAxisDelta(u32 button_index);
u32  CAcknexApp_ReleaseExclusiveMouse(void);
void CAcknexApp_AcquireExclusiveMouse(void);
void CAcknexApp_ReleaseMouseDevice(void);
u32  CAcknexApp_GetJoystickRanges(s32 joy_index, u32 *out_x, u32 *out_y, u32 *out_z, u32 *out_r, u32 *out_u, u32 *out_v);
u32  CAcknexApp_SetJoystickBindings(s32 joy_index, u32 *out_x, u32 *out_y, u32 *out_z, u32 *out_r, u32 *out_u, u32 *out_v, u32 *out_pov, u8 *out_buttons);
u32  CAcknexApp_UpdateSystemCursor(void);
void CAcknexApp_ApplyColorKeyMask(s32 mip_level, InputDevicesCoreK22D3dTexDesc *tex_desc);
u32  CAcknexApp_PollJoystick(K22JoystickDevice *joy);
void CAcknexApp_RestoreAppFocus(void);
void CAcknexApp_ShutdownDirectInputDevice(void);
u32  CAcknexApp_PollJoysticks(void);
u32  CAcknexApp_InitDirectInput(K22Hinstance instance);
u16  CAcknexApp_PollMouse(void);
u32  CAcknexApp_InitDirectInputMouse(K22Hwnd hwnd);
void CAcknexApp_ReadClampedMouseCursorPos(s32 *out_x, s32 *out_y);
u32  CAcknexApp_InitWinMMJoystickDevices(void);
void CAcknexApp_PollDirectInputMouseRelativeDelta(s32 *out_dx, s32 *out_dy, u32 *out_dz);

#endif /* K22_APP_INPUT_DEVICES_CORE_H */
