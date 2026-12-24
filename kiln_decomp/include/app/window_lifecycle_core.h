#ifndef K22_APP_WINDOW_LIFECYCLE_CORE_H
#define K22_APP_WINDOW_LIFECYCLE_CORE_H

/* =========================================================================
 * CAcknexApp Core Window, COM, Buffer List, Screenshot & D3D9 Environment Lifecycle
 * ========================================================================= */

#include "engine_globals.h"

#define WIN32_LEAN_AND_MEAN
#define NOGDI
#include "types/win32_compat.h"
#include "types/win32_compat.h"
#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#define K22_COM_CALL __stdcall
#else
#define K22_THISCALL
#define K22_COM_CALL
#endif

#define K22_ARRAYLIST_VALUE             0
#define K22_ARRAYLIST_REFERENCE         1
#define K22_ARRAYLIST_INIT_CAP          16U

#define K22_PALETTE_ENTRY_COUNT         256
#define K22_SHIFT_MASK_32               0x1FU
#define K22_SYS_DIR_MAX_CHARS           0x104
#define K22_ERR_BUF_MAX_LEN             0xFFU

#define K22_HRESULT_FAIL                ((s32)0x80004005)
#define K22_HRESULT_OUTOFMEMORY         ((s32)0x8007000E)
#define K22_D3DERR_DEVICELOST           ((s32)0x88760868)
#define K22_COM_INIT_FAILED             0xFFFFFFFFU

#define K22_ES_SYSTEM_REQUIRED          0x00000001U
#define K22_ES_CONTINUOUS               0x80000000U
#define K22_ES_KEEP_AWAKE               (K22_ES_CONTINUOUS | K22_ES_SYSTEM_REQUIRED)

#define K22_WS_FULLSCREEN               ((s32)0x90080000)
#define K22_GWL_STYLE                   (-16)
#define K22_HWND_NOTOPMOST              ((HWND)(s32)(-2))
#define K22_SWP_SHOWWINDOW              0x0040U

#define K22_D3DCLEAR_TARGET             0x00000001U
#define K22_D3DBACKBUFFER_TYPE_MONO     0U
#define K22_D3DCREATE_MULTITHREADED     0x00000004U
#define K22_D3DCREATE_PUREDEVICE        0x00000010U
#define K22_D3DCREATE_SOFTWARE_VP       0x00000020U
#define K22_D3DCREATE_HARDWARE_VP       0x00000040U
#define K22_D3DCREATE_MIXED_VP          0x00000080U
#define K22_D3DCREATE_PURE_HARDWARE_VP  (K22_D3DCREATE_HARDWARE_VP | K22_D3DCREATE_PUREDEVICE)

#define K22_VP_SOFTWARE                 0U
#define K22_VP_MIXED                    1U
#define K22_VP_HARDWARE                 2U
#define K22_VP_PURE_HARDWARE            3U

#define K22_D3DXIFF_BMP                 0U
#define K22_D3DXIFF_JPG                 1U
#define K22_D3DXIFF_PNG                 3U
#define K22_D3DXIFF_DDS                 4U
#define K22_ERR_D3D_GETBACKBUFFER       2000

#define K22_CLEAR_PASS_COUNT            3

typedef struct K22D3d9Com K22D3d9Com;
typedef struct K22D3dDevice9Com K22D3dDevice9Com;
typedef struct K22D3dSurface9Com K22D3dSurface9Com;
typedef struct K22AcknexAppState K22AcknexAppState;

typedef struct WindowLifecycleCoreK22ArrayList {
    s32   type;
    void *data;
    u32   bytes_per_entry;
    u32   count;
    u32   capacity;
} WindowLifecycleCoreK22ArrayList;

typedef struct WindowLifecycleCoreK22LinkedNode {
    void                 *payload;
    struct WindowLifecycleCoreK22LinkedNode *next;
} WindowLifecycleCoreK22LinkedNode;

typedef struct K22D3dDeviceSelection {
    u32 adapter_ordinal;
    u32 dev_type;
} K22D3dDeviceSelection;

typedef struct K22D3dPresentParams {
    u32 back_buffer_width;
    u32 back_buffer_height;
    u8  remaining_fields[0x30];
} K22D3dPresentParams;

typedef struct K22D3d9Vtbl {
    void *reserved_00[16];
    s32  (K22_COM_CALL *CreateDevice)(
        K22D3d9Com *self,
        u32 adapter,
        u32 device_type,
        K22Hwnd focus_window,
        u32 behavior_flags,
        K22D3dPresentParams *present_params,
        K22D3dDevice9Com **out_device);
} K22D3d9Vtbl;

struct K22D3d9Com {
    const K22D3d9Vtbl *lpVtbl;
};

typedef struct K22D3dSurface9Vtbl {
    void *reserved_00[2];
    u32  (K22_COM_CALL *Release)(K22D3dSurface9Com *self);
    void *reserved_0C[9];
    s32  (K22_COM_CALL *GetDesc)(K22D3dSurface9Com *self, void *out_desc);
} K22D3dSurface9Vtbl;

struct K22D3dSurface9Com {
    const K22D3dSurface9Vtbl *lpVtbl;
};

typedef struct K22D3dDevice9Vtbl {
    void *reserved_00[7];
    s32  (K22_COM_CALL *GetDeviceCaps)(K22D3dDevice9Com *self, void *out_caps);
    void *reserved_20[9];
    s32  (K22_COM_CALL *Present)(
        K22D3dDevice9Com *self,
        const K22Rect *src_rect,
        const K22Rect *dst_rect,
        K22Hwnd dest_window_override,
        const void *dirty_region);
    s32  (K22_COM_CALL *GetBackBuffer)(
        K22D3dDevice9Com *self,
        u32 swap_chain,
        u32 back_buffer,
        u32 buffer_type,
        K22D3dSurface9Com **out_surface);
    void *reserved_4C[22];
    s32  (K22_COM_CALL *BeginScene)(K22D3dDevice9Com *self);
    s32  (K22_COM_CALL *EndScene)(K22D3dDevice9Com *self);
    s32  (K22_COM_CALL *Clear)(
        K22D3dDevice9Com *self,
        u32 count,
        const K22Rect *rects,
        u32 flags,
        K22D3dColor color,
        f32 z_val,
        u32 stencil);
} K22D3dDevice9Vtbl;

struct K22D3dDevice9Com {
    const K22D3dDevice9Vtbl *lpVtbl;
};

typedef struct K22AcknexAppVtbl {
    void (K22_THISCALL *BuildPresentParamsFromSettings)(K22AcknexAppState *self);
    void (K22_THISCALL *AdjustWindowForChange)(K22AcknexAppState *self);
    void *reserved_08[3];
    s32  (K22_THISCALL *InitDeviceObjects)(K22AcknexAppState *self);
    s32  (K22_THISCALL *RestoreDeviceObjects)(K22AcknexAppState *self);
    void *reserved_1C[2];
    s32  (K22_THISCALL *InvalidateDeviceObjects)(K22AcknexAppState *self);
    s32  (K22_THISCALL *DeleteDeviceObjects)(K22AcknexAppState *self);
    void *reserved_2C[4];
    void (K22_THISCALL *Pause)(K22AcknexAppState *self, s32 pause);
} K22AcknexAppVtbl;

#pragma pack(push, 1)

struct K22AcknexAppState {
    const K22AcknexAppVtbl *vtable;
    u8                      pad_0x0004[0x4];
    void                   *enumeration;
    u8                      fullscreen_toggle;
    u8                      pad_0x000D[0x1B];
    u8                      active_windowed;
    u8                      pad_0x0029[0x7];
    u8                      use_windowed_combo;
    u8                      pad_0x0031[0x7];
    K22D3dDeviceSelection  *windowed_device_info;
    K22D3dDeviceSelection  *windowed_device_combo;
    u8                      pad_0x0040[0x1C];
    u32                     windowed_vertex_processing;
    u8                      pad_0x0060[0x8];
    s32                     windowed_back_buffer_width;
    s32                     windowed_back_buffer_height;
    u8                      pad_0x0070[0x4];
    K22D3dDeviceSelection  *fullscreen_device_info;
    K22D3dDeviceSelection  *fullscreen_device_combo;
    K22Hwnd                 hwnd_init;
    K22IDirect3DDevice9    *d3d_device_init;
    u8                      pad_0x0084[0x14];
    u32                     fullscreen_vertex_processing;
    u8                      pad_0x009C[0x4];
    u8                      windowed;
    u8                      device_initialized;
    u8                      device_lost;
    u8                      pad_0x00A3[0x2];
    u8                      in_mode_switch;
    u8                      device_active;
    u8                      device_objects_restored;
    u8                      pad_0x00A8[0x4];
    K22D3dPresentParams     present_params;
    u32                     create_flags;
    s32                     window_style;
    K22Rect                 window_bounds_rect;
    K22Rect                 client_bounds_rect;
    u8                      pad_0x010C[0xC4];
    s32                     client_width;
    s32                     client_height;
    u8                      pad_0x01D8[0x1];
    u8                      clip_cursor;
    u8                      pad_0x01DA[0x1];
    u8                      multithreaded_device;
    u8                      pad_0x01DC[0x14];
    K22Hwnd                 hwnd;
    K22Hwnd                 hwnd_focus;
    K22Hmenu                hmenu;
    K22D3d9Com             *d3d9;
    K22D3dDevice9Com       *d3d_device;
    u8                      d3d_caps[0x130];
    u8                      back_buffer_desc[0x20];
    u8                      pad_0x0354[0x908];
    s32                     render_state_flags;
    void                   *render_target_surface;
    void                   *depth_stencil_surface;
    u8                      pad_0x0C68[0x4];
    u8                      render_target_bound;
    u8                      depth_stencil_bound;
    u8                      pad_0x0C6E[0x2];
    s32                     surface_format;
};

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(WindowLifecycleCoreK22ArrayList) == 0x14, "K22ArrayList must be 20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22D3dPresentParams) == 0x38, "K22D3dPresentParams must be 56 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3d9Vtbl, CreateDevice) == 0x40, "IDirect3D9.CreateDevice mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dSurface9Vtbl, Release) == 0x08, "IDirect3DSurface9.Release mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dSurface9Vtbl, GetDesc) == 0x30, "IDirect3DSurface9.GetDesc mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dDevice9Vtbl, GetDeviceCaps) == 0x1C, "IDirect3DDevice9.GetDeviceCaps mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dDevice9Vtbl, Present) == 0x44, "IDirect3DDevice9.Present mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dDevice9Vtbl, GetBackBuffer) == 0x48, "IDirect3DDevice9.GetBackBuffer mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dDevice9Vtbl, BeginScene) == 0xA4, "IDirect3DDevice9.BeginScene mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dDevice9Vtbl, EndScene) == 0xA8, "IDirect3DDevice9.EndScene mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dDevice9Vtbl, Clear) == 0xAC, "IDirect3DDevice9.Clear mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AcknexAppVtbl, Pause) == 0x3C, "CAcknexAppVtbl.Pause mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AcknexAppState, windowed_vertex_processing) == 0x5C, "windowed_vertex_processing mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AcknexAppState, fullscreen_vertex_processing) == 0x98, "fullscreen_vertex_processing mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AcknexAppState, present_params) == 0xAC, "present_params mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AcknexAppState, window_bounds_rect) == 0xEC, "window_bounds_rect mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AcknexAppState, client_bounds_rect) == 0xFC, "client_bounds_rect mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AcknexAppState, multithreaded_device) == 0x1DB, "multithreaded_device mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AcknexAppState, d3d_device) == 0x200, "d3d_device mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AcknexAppState, back_buffer_desc) == 0x334, "back_buffer_desc mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AcknexAppState, surface_format) == 0xC70, "surface_format mismatch");

/* Cross-module engine and middleware helpers */
void       *crt_operator_new(u32 size_bytes);
const char *Acknex_Thunk_strrchr(const char *str);
const char *K22_COM_CALL mw_proc_0055c152(s32 error_code);
s32         K22_COM_CALL mw_proc_00481593(
    const char *dest_file,
    u32 dest_format,
    K22D3dSurface9Com *src_surface,
    const void *src_palette,
    const K22Rect *src_rect);

s32  CAcknexApp_ReportD3DError(const char *op_name, s32 err_code, s32 hr);
s32  CAcknexApp_ResetD3DDevice(CAcknexApp *self);
void CAcknexApp_ReleaseD3DDevice(CAcknexApp *self);

/* Module functions */
void  CAcknexApp_FreeBufferDescriptorData(WindowLifecycleCoreK22ArrayList *self);
void *CAcknexApp_GetBufferElementAddress(WindowLifecycleCoreK22ArrayList *self, s32 index);
void  CAcknexApp_InitBufferDescriptor(WindowLifecycleCoreK22ArrayList *self, s32 type, u32 entry_bytes);
s32   CAcknexApp_RoundUpPowerOfTwo(s32 value);
void  CAcknexApp_ConvertPalette24To32(u8 *dst_rgba, const u8 *src_rgb);
u32   CAcknexApp_InitializeCOM(void);
char *CAcknexApp_GetDriverErrorString(s32 error_code);
u8    CAcknexApp_VectorContains(WindowLifecycleCoreK22ArrayList *self, const void *entry_data);
void  CAcknexApp_PresentFrame(CAcknexApp *self);
void  CAcknexApp_PreventSystemSleep(void);
u32   CAcknexApp_ToggleWindowedMenu(CAcknexApp *self);
void  CAcknexApp_CalculateWindowScale(K22Hwnd hwnd, s32 width, s32 height);
s32   CAcknexApp_VectorPushBack(WindowLifecycleCoreK22ArrayList *self, const void *entry_data);
void  CAcknexApp_FreeLinkedNodeChain(WindowLifecycleCoreK22LinkedNode **head_ptr);
void  CAcknexApp_ClearAndFlipBuffers(void);
void  CAcknexApp_CaptureScreenshotToFile(const char *filename);
s32   CAcknexApp_OnWindowResize(CAcknexApp *self);
s32   CAcknexApp_Initialize3DEnvironment(CAcknexApp *self);

#endif /* K22_APP_WINDOW_LIFECYCLE_CORE_H */
