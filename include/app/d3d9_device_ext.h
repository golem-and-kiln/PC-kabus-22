#ifndef K22_APP_D3D9_DEVICE_EXT_H
#define K22_APP_D3D9_DEVICE_EXT_H

/* =========================================================================
 * Direct3D 9 Adapter Enumeration, Mode Switching, Screen Capture & Text/Bump
 * ========================================================================= */

#include "app/d3d9_device_ops.h"

/* Text, font, texture mode, and format constants */
#define K22_D3D_ALLOWED_ADAPTER_FMT_COUNT   4U
#define K22_D3D_CUBEMAP_FACE_COUNT          6
#define K22_D3D_DEFAULT_FONT_HEIGHT         20
#define K22_D3D_DEFAULT_FONT_WEIGHT         700U
#define K22_D3DX_IMAGE_INFO_BYTES           28
#define K22_TEXMODE_NORMALMAP               0
#define K22_TEXMODE_V8U8                    1
#define K22_TEXMODE_BUMP_MIPS               2
#define K22_TEXMODE_CUBEMAP                 3

/* Cross-module engine helpers from symbol_addrs.txt */
u32  CAcknexApp_UpdateSystemCursor(void);
void CRenderEngine_ReleaseDefaultPoolTextures(void);
void CAcknexApp_ReleaseMouseDevice(void);
u32  CAcknexApp_InitDirectInputMouse(K22Hwnd hwnd);

/* D3DX9 middleware helpers */
s32 K22_COM_CALL mw_proc_00481b01(
    K22IDirect3DDevice9 *device,
    u32 edge_len,
    u32 levels,
    u32 usage,
    u32 format,
    u32 pool,
    K22IDirect3DCubeTexture9 **out_cube);

s32 K22_COM_CALL mw_proc_00481be1(
    K22IDirect3DTexture9 *dst_normal_map,
    K22IDirect3DTexture9 *src_height_map,
    const void *palette,
    u32 flags,
    u32 channel,
    u32 amplitude);

s32 K22_COM_CALL mw_proc_004825b3(
    K22IDirect3DSurface9 *dst_surface,
    const void *dst_palette,
    const K22Rect *dst_rect,
    K22IDirect3DSurface9 *src_surface,
    const void *src_palette,
    const K22Rect *src_rect,
    u32 filter,
    u32 color_key);

s32 K22_COM_CALL mw_proc_004833f5(
    K22IDirect3DDevice9 *device,
    const char *src_file,
    s32 width,
    s32 height,
    u32 mip_levels,
    u32 usage,
    u32 format,
    u32 pool,
    u32 filter,
    u32 mip_filter,
    u32 color_key,
    void *src_info,
    void *palette,
    K22IDirect3DTexture9 **out_tex);

s32 K22_COM_CALL mw_proc_0048355d(
    K22IDirect3DDevice9 *device,
    const K22D3DXFontDescA *desc,
    K22ID3DXFont **out_font);

/* Module functions */
void CAcknexApp_ResetRenderPipeline(void);
void CAcknexApp_FreeAllAdapters(K22D3DEnumeration *self);
u8   CAcknexApp_SetVideoMode(s32 width, s32 height, u32 bpp, u32 fullscreen);
s32  CAcknexApp_EnumerateAllD3DAdaptersAndModes(K22D3DEnumeration *self);
void CAcknexApp_CleanupDeviceResources(CAcknexApp *self);
void CAcknexApp_SetBumpMapTextureParams(const char *context_label);
u32  CAcknexApp_BeginScene(CAcknexApp *self);
void CAcknexApp_LoadTextureFromFile(K22D3dTexDesc *tex_desc, const char *filename, u32 load_flags);
void CAcknexApp_CaptureScreenToTexture(K22D3dTexDesc *tex_desc, const K22Rect *src_rect);
void CAcknexApp_RenderD3DText(const char *text, s32 pos_x, s32 pos_y, u32 color, K22ID3DXFont *font, u32 format_flags);
s32  CAcknexApp_CreateD3DBumpOrCubeTexture(K22D3dTexDesc *tex_desc, s32 tex_mode, u32 amplitude);

#endif /* K22_APP_D3D9_DEVICE_EXT_H */
