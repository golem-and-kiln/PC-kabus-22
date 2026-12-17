#ifndef K22_APP_D3D9_DEVICE_OPS_H
#define K22_APP_D3D9_DEVICE_OPS_H

/* =========================================================================
 * Direct3D 9 Enumeration Helpers, Device Selection, Render Targets & Modes
 * ========================================================================= */

#include "app/d3d9_device_core.h"

/* D3D9 / D3DX9 operational constants */
#define K22_ARRAYLIST_VALUE_MODE            0
#define K22_ARRAYLIST_PTR_MODE              1
#define K22_D3D_MULTISAMPLE_COUNT           17U
#define K22_D3D_CANDIDATE_BACKBUF_COUNT     6U
#define K22_D3D_CANDIDATE_DEPTH_COUNT       6U
#define K22_D3D_DEVTYPE_CANDIDATE_COUNT     3U
#define K22_D3DX_FILTER_DEFAULT             ((u32)0xFFFFFFFFU)
#define K22_SHIFT_MASK_31                   0x1FU
#define K22_TEX_MIPS_RESET_LEVEL            4
#define K22_D3D_DEFAULT_WIDTH               640
#define K22_D3D_DEFAULT_HEIGHT              480

/* Cross-module engine and middleware helpers from symbol_addrs.txt */
s32  CAcknexApp_RoundUpPowerOfTwo(s32 value);
void CRenderEngine_InitRenderTargetSize640x480(K22D3DEnumeration *enumeration);
void CAcknexApp_FreeLinkedNodeChain(K22LinkedNode **head_ptr);
s32  CAcknexApp_ToggleFullscreen(CAcknexApp *self);
s32  CAcknexApp_ResizeWindow(CAcknexApp *self, s32 width, s32 height);
s32  CAcknexApp_OnWindowResize(CAcknexApp *self);
void CAcknexApp_ApplyColorKeyMask(s32 mip_level, K22D3dTexDesc *tex_desc);
u32  CAcknexApp_ToggleWindowedMenu(CAcknexApp *self);
s32  CRenderEngine_OnD3DDeviceLost(CAcknexApp *self);
s32  Acknex_HandleDirect3DDeviceLost(CAcknexApp *self);

/* D3DX9 / DXErr9 middleware helpers */
s32 K22_COM_CALL mw_proc_00481a91(
    K22IDirect3DDevice9 *device,
    u32 width,
    u32 height,
    u32 levels,
    u32 usage,
    u32 format,
    u32 pool,
    K22IDirect3DTexture9 **out_tex);

s32 K22_COM_CALL mw_proc_004813d1(
    K22IDirect3DSurface9 *dst_surface,
    const void *dst_palette,
    const K22Rect *dst_rect,
    const void *src_mem,
    u32 src_format,
    s32 src_pitch,
    const void *src_palette,
    const K22Rect *src_rect,
    u32 filter,
    u32 color_key);

s32 K22_COM_CALL mw_proc_0048284f(
    K22IDirect3DTexture9 *tex,
    const void *palette,
    u32 src_level,
    u32 filter);

const char *K22_COM_CALL mw_proc_0055c152(s32 error_code);

/* Module functions */
void        CAcknexApp_EnumMultisampleTypes(K22D3DEnumeration *self, K22D3DDeviceCombo *device_combo);
CAcknexApp *CAcknexApp_InitVideoDisplayConfig(CAcknexApp *self);
void        CAcknexApp_EnumVertexProcessingTypes(K22D3DEnumeration *self, const K22D3DDeviceInfo *device_info, K22D3DDeviceCombo *device_combo);
void        CAcknexApp_EnumDepthStencilFormats(K22D3DEnumeration *self, K22D3DDeviceCombo *device_combo);
void        CAcknexApp_SetOrCreateD3DRenderTarget(void *tex_desc);
u8          CAcknexApp_FindBestWindowedD3DDeviceCombo(CAcknexApp *self, u8 require_hal, u8 require_ref);
u8          CAcknexApp_FindBestFullscreenD3DDeviceCombo(CAcknexApp *self, u8 require_hal, u8 require_ref);
void        CAcknexApp_CreateAndLoadD3DTexture2D(K22D3dTexDesc *tex_desc, s32 format);
CAcknexApp *CAcknexApp_InitRenderDeviceContext(CAcknexApp *self);
s32         CAcknexApp_ValidateDeviceCaps(CAcknexApp *self);
void        CAcknexApp_ReleaseDeviceTextures(void);
void        CAcknexApp_FreeDeviceInfoList(K22D3DDeviceInfo *device_info);
s32         CAcknexApp_EnumerateD3DDeviceCombos(K22D3DEnumeration *self, K22D3DDeviceInfo *device_info, K22ArrayList *adapter_formats);
void        CAcknexApp_ReleaseD3DBuffers(CAcknexApp *self);
void        CAcknexApp_FreeAdapterInfo(K22D3DAdapterInfo *adapter_info);
s32         CAcknexApp_InitD3D(CAcknexApp *self, s32 width, s32 height, u32 bpp, u32 fullscreen);
s32         CAcknexApp_ResizeD3D(CAcknexApp *self, s32 width, s32 height, s32 bpp, s32 fullscreen);
s32         CAcknexApp_EnumDeviceTypes(K22D3DEnumeration *self, K22D3DAdapterInfo *adapter_info, K22ArrayList *adapter_formats);

#endif /* K22_APP_D3D9_DEVICE_OPS_H */
