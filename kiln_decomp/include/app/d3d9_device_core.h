#ifndef K22_APP_D3D9_DEVICE_CORE_H
#define K22_APP_D3D9_DEVICE_CORE_H

/* =========================================================================
 * Direct3D 9 Device Lifecycle, Enumeration Core, Error Reporting & Surfaces
 * ========================================================================= */

#include "engine_globals.h"

#define WIN32_LEAN_AND_MEAN
#define NOGDI
#include "types/win32_compat.h"
#if defined(__i386__) || defined(_M_IX86)
#define K22_COM_CALL __stdcall
#define K22_THISCALL __thiscall
#else
#define K22_COM_CALL
#define K22_THISCALL
#endif

/* Direct3D 9 error codes & constants */
#define K22_D3D_OK                         ((s32)0x00000000)
#define K22_E_FAIL                         ((s32)0x80004005)
#define K22_E_OUTOFMEMORY                  ((s32)0x8007000E)
#define K22_D3DAPPERR_NODIRECT3D           ((s32)0x82000001)
#define K22_D3DAPPERR_NOCOMPATIBLEDEVICES  ((s32)0x82000003)
#define K22_D3DAPPERR_RESETFAILED          ((s32)0x8200000C)
#define K22_D3DERR_DEVICELOST              ((s32)0x88760868)
#define K22_D3DERR_DEVICENOTRESET          ((s32)0x88760869)

/* Direct3D 9 formats */
#define K22_D3DFMT_R8G8B8                  0x14U
#define K22_D3DFMT_A8R8G8B8                0x15U
#define K22_D3DFMT_X8R8G8B8                0x16U
#define K22_D3DFMT_R5G6B5                  0x17U
#define K22_D3DFMT_X1R5G5B5                0x18U
#define K22_D3DFMT_A1R5G5B5                0x19U
#define K22_D3DFMT_A4R4G4B4                0x1AU
#define K22_D3DFMT_A8R3G3B2                0x1BU
#define K22_D3DFMT_A2W10V10U10             0x1DU
#define K22_D3DFMT_A16B16G16R16            0x1EU
#define K22_D3DFMT_A2R10G10B10             0x1FU
#define K22_D3DFMT_A2B10G10R10             0x23U
#define K22_D3DFMT_P8                      0x29U
#define K22_D3DFMT_V8U8                    0x3CU
#define K22_D3DFMT_D32                     0x47U
#define K22_D3DFMT_D15S1                   0x49U
#define K22_D3DFMT_D24S8                   0x4BU
#define K22_D3DFMT_D24X8                   0x4DU
#define K22_D3DFMT_D24X4S4                 0x4FU
#define K22_D3DFMT_D16                     0x50U

/* Direct3D 9 device / enumeration constants */
#define K22_D3DDEVTYPE_HAL                 1U
#define K22_D3DDEVTYPE_REF                 2U
#define K22_D3DDEVTYPE_SW                  3U

#define K22_D3DUSAGE_RENDERTARGET          1U
#define K22_D3DUSAGE_DEPTHSTENCIL          2U
#define K22_D3DRTYPE_SURFACE               1U
#define K22_D3DPOOL_DEFAULT                0U
#define K22_D3DPOOL_MANAGED                1U

#define K22_D3DDEVCAPS_HWTRANSFORMANDLIGHT 0x00010000U
#define K22_D3DDEVCAPS_PUREDEVICE          0x00100000U

#define K22_D3DPRESENT_INTERVAL_DEFAULT    0x00000000U
#define K22_D3DPRESENT_INTERVAL_ONE        0x00000001U
#define K22_D3DPRESENT_INTERVAL_TWO        0x00000002U
#define K22_D3DPRESENT_INTERVAL_THREE      0x00000004U
#define K22_D3DPRESENT_INTERVAL_FOUR       0x00000008U
#define K22_D3DPRESENT_INTERVAL_IMMEDIATE  0x80000000U

#define K22_VP_SOFTWARE                    0U
#define K22_VP_MIXED                       1U
#define K22_VP_HARDWARE                    2U
#define K22_VP_PURE_HARDWARE               3U

/* Engine texture descriptor flags & resource handle masks */
#define K22_BSP_HIGH_DEPTH_STENCIL_FLAG    0x00001000U
#define K22_TEX_MIPS_COUNT_MASK            0x00000003U
#define K22_TEX_CLAMP_OR_SQUARE_FLAG       0x00000008U
#define K22_TEX_HAS_ALPHA_MASK             0x00000010U
#define K22_TEX_ARGB4444_16BIT_FLAG        0x00000020U
#define K22_TEX_AUTOMIP_FLAG               0x00000040U
#define K22_TEX_BUMP_MIP_FLAG              0x00000080U
#define K22_TEX_COLORKEY_ALPHA_FLAG        0x00000200U
#define K22_TEX_ALPHA_CHANNEL_FLAG         0x00000400U
#define K22_TEX_RENDERTARGET_FLAG          0x00000800U
#define K22_TEX_CUBEMAP_FLAG               0x00001000U
#define K22_TEX_NORMALMAP_FLAG             0x00002000U
#define K22_TEX_V8U8_BUMPMAP_FLAG          0x00004000U
#define K22_TEX_ANY_BUMPMAP_MASK           0x00006000U

#define K22_TEX_LOAD_DEFAULT_SIZE_FLAG     0x00000001U
#define K22_TEXT_FORMAT_CENTER_X           0x00000001U

#define K22_RES_HANDLE_TYPE_MASK           0xFEF00000U
#define K22_RES_HANDLE_BMAP_TAG            0x08000000U
#define K22_RES_HANDLE_MODEL_TEX_TAG       0x10000000U

#define K22_VIDMEM_MIN_TOTAL_BYTES         0x00080000U
#define K22_VIDMEM_MIN_FREE_BYTES          0x00000400U
#define K22_VIDMEM_MAX_VALID_BYTES         0x10000000U

#define K22_COLORKEY_OPAQUE_ALPHA          0xFF000000U
#define K22_D3DX_FILTER_NONE               0x00000001U
#define K22_D3DX_FILTER_LINEAR             0x00000004U
#define K22_D3DX_CHANNEL_LUMINANCE         0x00000010U
#define K22_D3D_DIAG_ERR_CODE              2000
#define K22_D3D_ERR_BUF_MAX                0xFFU
#define K22_GWL_STYLE_INDEX                (-16)

/* Forward declarations */
typedef struct K22D3DApplication K22D3DApplication;
typedef struct K22D3DAppVtbl K22D3DAppVtbl;
typedef struct K22IDirect3DCubeTexture9 K22IDirect3DCubeTexture9;
typedef struct K22ID3DXFont K22ID3DXFont;
struct K22D3DMaterial9;

typedef struct K22IUnknown K22IUnknown;
typedef struct K22IUnknownVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IUnknown *self, const void *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IUnknown *self);
    ULONG   (K22_COM_CALL *Release)(K22IUnknown *self);
} K22IUnknownVtbl;
struct K22IUnknown {
    const K22IUnknownVtbl *lpVtbl;
};

#pragma pack(push, 4)

typedef struct K22D3DDisplayMode {
    u32 width;
    u32 height;
    u32 refresh_rate;
    u32 format;
} K22D3DDisplayMode;

typedef struct K22D3DSurfaceDesc {
    u32 format;
    u32 resource_type;
    u32 usage;
    u32 pool;
    u32 multisample_type;
    u32 multisample_quality;
    u32 width;
    u32 height;
} K22D3DSurfaceDesc;

typedef struct K22D3DLockedRect {
    s32   pitch;
    void *bits;
} K22D3DLockedRect;

typedef struct K22D3DPresentParams {
    u32     back_buffer_width;
    u32     back_buffer_height;
    u32     back_buffer_format;
    u32     back_buffer_count;
    u32     multisample_type;
    u32     multisample_quality;
    u32     swap_effect;
    K22Hwnd device_window;
    s32     windowed;
    s32     enable_auto_depth_stencil;
    u32     auto_depth_stencil_format;
    u32     flags;
    u32     full_screen_refresh_rate_in_hz;
    u32     presentation_interval;
} K22D3DPresentParams;

typedef struct K22ArrayList {
    s32   type;
    void *data;
    u32   bytes_per_entry;
    u32   count;
    u32   capacity;
} K22ArrayList;

typedef struct K22LinkedNode {
    u32                   handle;
    struct K22LinkedNode *next;
    u32                   pad_0x08;
    K22IUnknown          *resource;
} K22LinkedNode;

typedef struct K22D3DMultisampleConflict {
    u32 ds_format;
    u32 ms_type;
} K22D3DMultisampleConflict;

typedef struct K22D3DCaps9 {
    u32 device_type;
    u32 adapter_ordinal;
    u32 caps;
    u32 caps2;
    u32 caps3;
    u32 presentation_intervals;
    u32 cursor_caps;
    u32 dev_caps;
    u8  remaining_caps[0x110];
} K22D3DCaps9;

typedef struct K22D3DDeviceCombo {
    u32           adapter_ordinal;
    u32           dev_type;
    u32           adapter_format;
    u32           back_buffer_format;
    u8            is_windowed;
    u8            pad_0x11[3];
    K22ArrayList *depth_stencil_formats;
    K22ArrayList *multisample_types;
    K22ArrayList *multisample_qualities;
    K22ArrayList *ds_ms_conflicts;
    K22ArrayList *vertex_processing_types;
    K22ArrayList *present_intervals;
} K22D3DDeviceCombo;

typedef struct K22D3DDeviceInfo {
    u32           adapter_ordinal;
    u32           dev_type;
    K22D3DCaps9   caps;
    K22ArrayList *device_combo_list;
} K22D3DDeviceInfo;

typedef struct K22D3DAdapterInfo {
    u32           adapter_ordinal;
    char          driver[512];
    char          description[512];
    u8            identifier_tail[0x4C];
    K22ArrayList *display_mode_list;
    K22ArrayList *device_info_list;
} K22D3DAdapterInfo;

typedef u8 (*K22ConfirmDeviceFn)(const K22D3DCaps9 *caps, u32 vp_type, u32 adapter_fmt, u32 back_buf_fmt);

typedef struct K22D3DEnumeration {
    K22IDirect3D9     *d3d9;
    K22ArrayList      *adapter_info_list;
    K22ConfirmDeviceFn confirm_device_cb;
    u32                app_min_fullscreen_width;
    u32                app_min_fullscreen_height;
    u32                app_min_color_channel_bits;
    u32                app_min_alpha_channel_bits;
    u32                app_min_depth_bits;
    u32                app_min_stencil_bits;
    u8                 app_uses_depth_buffer;
    u8                 app_uses_mixed_vp;
    u8                 app_requires_windowed;
    u8                 app_requires_fullscreen;
    K22ArrayList      *allowed_adapter_format_list;
} K22D3DEnumeration;

typedef struct K22D3dTexDesc {
    K22IDirect3DTexture9 *d3d_tex;
    s32                   width;
    s32                   height;
    void                 *src_pixels;
    void                 *palette_ptr;
    s32                   src_width;
    s32                   src_height;
    s32                   src_pitch_pixels;
    s32                   bpp;
    u32                   flags;
    s32                   mip_levels;
    u32                   tex_state_2c;
    u32                   tex_state_30;
    u32                   bytes_per_pixel;
    u32                   d3d_format;
} K22D3dTexDesc;

typedef struct K22D3DXFontDescA {
    s32  height;
    u32  width;
    u32  weight;
    u32  mip_levels;
    s32  italic;
    u8   char_set;
    u8   output_precision;
    u8   quality;
    u8   pitch_and_family;
    char face_name[32];
} K22D3DXFontDescA;

#pragma pack(pop)

/* COM vtable interfaces for D3D9 / D3DX9 */
typedef struct K22IDirect3D9Vtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IDirect3D9 *self, const void *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IDirect3D9 *self);
    ULONG   (K22_COM_CALL *Release)(K22IDirect3D9 *self);
    void   *reserved_0c;
    UINT    (K22_COM_CALL *GetAdapterCount)(K22IDirect3D9 *self);
    HRESULT (K22_COM_CALL *GetAdapterIdentifier)(K22IDirect3D9 *self, UINT adapter, DWORD flags, void *identifier);
    UINT    (K22_COM_CALL *GetAdapterModeCount)(K22IDirect3D9 *self, UINT adapter, u32 format);
    HRESULT (K22_COM_CALL *EnumAdapterModes)(K22IDirect3D9 *self, UINT adapter, u32 format, UINT mode, K22D3DDisplayMode *out_mode);
    HRESULT (K22_COM_CALL *GetAdapterDisplayMode)(K22IDirect3D9 *self, UINT adapter, K22D3DDisplayMode *out_mode);
    HRESULT (K22_COM_CALL *CheckDeviceType)(K22IDirect3D9 *self, UINT adapter, u32 dev_type, u32 adapter_fmt, u32 back_fmt, BOOL windowed);
    HRESULT (K22_COM_CALL *CheckDeviceFormat)(K22IDirect3D9 *self, UINT adapter, u32 dev_type, u32 adapter_fmt, u32 usage, u32 rtype, u32 check_fmt);
    HRESULT (K22_COM_CALL *CheckDeviceMultiSampleType)(K22IDirect3D9 *self, UINT adapter, u32 dev_type, u32 surface_fmt, BOOL windowed, u32 ms_type, u32 *quality_levels);
    HRESULT (K22_COM_CALL *CheckDepthStencilMatch)(K22IDirect3D9 *self, UINT adapter, u32 dev_type, u32 adapter_fmt, u32 rt_fmt, u32 ds_fmt);
    void   *reserved_34;
    HRESULT (K22_COM_CALL *GetDeviceCaps)(K22IDirect3D9 *self, UINT adapter, u32 dev_type, K22D3DCaps9 *out_caps);
} K22IDirect3D9Vtbl;
struct K22IDirect3D9 {
    const K22IDirect3D9Vtbl *lpVtbl;
};

typedef struct K22IDirect3DSurface9Vtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IDirect3DSurface9 *self, const void *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IDirect3DSurface9 *self);
    ULONG   (K22_COM_CALL *Release)(K22IDirect3DSurface9 *self);
    void   *reserved_0c[9];
    HRESULT (K22_COM_CALL *GetDesc)(K22IDirect3DSurface9 *self, K22D3DSurfaceDesc *out_desc);
} K22IDirect3DSurface9Vtbl;
struct K22IDirect3DSurface9 {
    const K22IDirect3DSurface9Vtbl *lpVtbl;
};

typedef struct K22IDirect3DTexture9Vtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IDirect3DTexture9 *self, const void *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IDirect3DTexture9 *self);
    ULONG   (K22_COM_CALL *Release)(K22IDirect3DTexture9 *self);
    void   *reserved_0c[14];
    HRESULT (K22_COM_CALL *GetLevelDesc)(K22IDirect3DTexture9 *self, UINT level, K22D3DSurfaceDesc *out_desc);
    HRESULT (K22_COM_CALL *GetSurfaceLevel)(K22IDirect3DTexture9 *self, UINT level, K22IDirect3DSurface9 **out_surface);
    HRESULT (K22_COM_CALL *LockRect)(K22IDirect3DTexture9 *self, UINT level, K22D3DLockedRect *out_locked, const K22Rect *rect, DWORD flags);
    HRESULT (K22_COM_CALL *UnlockRect)(K22IDirect3DTexture9 *self, UINT level);
} K22IDirect3DTexture9Vtbl;
struct K22IDirect3DTexture9 {
    const K22IDirect3DTexture9Vtbl *lpVtbl;
};

typedef struct K22IDirect3DCubeTexture9Vtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IDirect3DCubeTexture9 *self, const void *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IDirect3DCubeTexture9 *self);
    ULONG   (K22_COM_CALL *Release)(K22IDirect3DCubeTexture9 *self);
    void   *reserved_0c[15];
    HRESULT (K22_COM_CALL *GetCubeMapSurface)(K22IDirect3DCubeTexture9 *self, u32 face_type, UINT level, K22IDirect3DSurface9 **out_surface);
} K22IDirect3DCubeTexture9Vtbl;
struct K22IDirect3DCubeTexture9 {
    const K22IDirect3DCubeTexture9Vtbl *lpVtbl;
};

typedef struct K22IDirect3DDevice9Vtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IDirect3DDevice9 *self, const void *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IDirect3DDevice9 *self);
    ULONG   (K22_COM_CALL *Release)(K22IDirect3DDevice9 *self);
    HRESULT (K22_COM_CALL *TestCooperativeLevel)(K22IDirect3DDevice9 *self);
    UINT    (K22_COM_CALL *GetAvailableTextureMem)(K22IDirect3DDevice9 *self);
    void   *reserved_14[5];
    s32     (K22_COM_CALL *SetCursorProperties)(K22IDirect3DDevice9 *self, u32 x_hotspot, u32 y_hotspot, K22IDirect3DSurface9 *cursor_bitmap);
    s32     (K22_COM_CALL *SetCursorPosition)(K22IDirect3DDevice9 *self, s32 pos_x, s32 pos_y, u32 flags);
    s32     (K22_COM_CALL *ShowCursor)(K22IDirect3DDevice9 *self, s32 show);
    void   *reserved_34[3];
    HRESULT (K22_COM_CALL *Reset)(K22IDirect3DDevice9 *self, K22D3DPresentParams *present_params);
    void   *reserved_44;
    HRESULT (K22_COM_CALL *GetBackBuffer)(K22IDirect3DDevice9 *self, UINT swap_chain, UINT back_buffer, u32 type, K22IDirect3DSurface9 **out_surface);
    void   *reserved_4c[18];
    HRESULT (K22_COM_CALL *SetRenderTarget)(K22IDirect3DDevice9 *self, DWORD index, K22IDirect3DSurface9 *target);
    HRESULT (K22_COM_CALL *GetRenderTarget)(K22IDirect3DDevice9 *self, DWORD index, K22IDirect3DSurface9 **out_target);
    void   *reserved_9c[2];
    HRESULT (K22_COM_CALL *BeginScene)(K22IDirect3DDevice9 *self);
    HRESULT (K22_COM_CALL *EndScene)(K22IDirect3DDevice9 *self);
    void   *reserved_ac[6];
    s32     (K22_COM_CALL *SetMaterial)(K22IDirect3DDevice9 *self, const struct K22D3DMaterial9 *material);
    void   *reserved_c8[7];
    s32     (K22_COM_CALL *SetRenderState)(K22IDirect3DDevice9 *self, u32 state, u32 value);
    void   *reserved_e8[7];
    s32     (K22_COM_CALL *SetTexture)(K22IDirect3DDevice9 *self, u32 stage, K22IDirect3DTexture9 *texture);
    void   *reserved_108;
    s32     (K22_COM_CALL *SetTextureStageState)(K22IDirect3DDevice9 *self, u32 stage, u32 type, u32 value);
    void   *reserved_110;
    s32     (K22_COM_CALL *SetSamplerState)(K22IDirect3DDevice9 *self, u32 sampler, u32 type, u32 value);
    s32     (K22_COM_CALL *ValidateDevice)(K22IDirect3DDevice9 *self, u32 *num_passes);
    HRESULT (K22_COM_CALL *SetPaletteEntries)(K22IDirect3DDevice9 *self, UINT palette_number, const void *entries);
} K22IDirect3DDevice9Vtbl;
struct K22IDirect3DDevice9 {
    const K22IDirect3DDevice9Vtbl *lpVtbl;
};

typedef struct K22ID3DXFontVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22ID3DXFont *self, const void *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22ID3DXFont *self);
    ULONG   (K22_COM_CALL *Release)(K22ID3DXFont *self);
    void   *reserved_0c[11];
    s32     (K22_COM_CALL *DrawTextA)(K22ID3DXFont *self, void *sprite, const char *text, s32 count, K22Rect *rect, DWORD format, u32 color);
} K22ID3DXFontVtbl;
struct K22ID3DXFont {
    const K22ID3DXFontVtbl *lpVtbl;
};

struct K22D3DAppVtbl {
    void (K22_THISCALL *build_present_params)(K22D3DApplication *self);
    void (K22_THISCALL *adjust_window_for_change)(K22D3DApplication *self);
    void *reserved_08[4];
    s32  (K22_THISCALL *restore_device_objects)(K22D3DApplication *self);
    void *reserved_1c[2];
    s32  (K22_THISCALL *invalidate_device_objects)(K22D3DApplication *self);
    s32  (K22_THISCALL *delete_device_objects)(K22D3DApplication *self);
    void *reserved_2c;
    s32  (K22_THISCALL *create_app)(K22D3DApplication *self, u32 hinstance);
    void *reserved_34[3];
};

#pragma pack(push, 1)

struct K22D3DApplication {
    const K22D3DAppVtbl *vtable;
    K22D3DEnumeration     enumeration;
    u8                    settings_is_windowed;
    u8                    pad_0x031[3];
    K22D3DAdapterInfo    *windowed_adapter_info;
    K22D3DDeviceInfo     *windowed_device_info;
    K22D3DDeviceCombo    *windowed_device_combo;
    K22D3DDisplayMode     windowed_display_mode;
    u32                   windowed_depth_stencil_fmt;
    u32                   windowed_multisample_type;
    u32                   windowed_multisample_quality;
    u32                   windowed_vertex_processing;
    u32                   windowed_present_interval;
    u32                   windowed_mode_pad;
    s32                   windowed_width;
    s32                   windowed_height;
    K22D3DAdapterInfo    *fullscreen_adapter_info;
    K22D3DDeviceInfo     *fullscreen_device_info;
    K22D3DDeviceCombo    *fullscreen_device_combo;
    K22D3DDisplayMode     fullscreen_display_mode;
    u32                   fullscreen_depth_stencil_fmt;
    u32                   fullscreen_multisample_type;
    u32                   fullscreen_multisample_quality;
    u32                   fullscreen_vertex_processing;
    u32                   fullscreen_present_interval;
    u8                    windowed;
    u8                    device_initialized;
    u8                    device_lost;
    u8                    minimized;
    u8                    maximized;
    u8                    in_mode_switch;
    u8                    device_active;
    u8                    device_objects_restored;
    u8                    frame_moving;
    u8                    show_cursor_when_fullscreen;
    u8                    pad_0x0AA[2];
    K22D3DPresentParams   present_params;
    u32                   create_flags;
    s32                   window_style;
    K22Rect               rc_window_bounds;
    K22Rect               rc_window_client;
    u32                   stats_timer_0;
    u32                   stats_timer_1;
    u32                   stats_timer_2;
    u8                    stats_active;
    u8                    pad_0x119[0x59];
    u8                    device_stats_str[0x5A];
    const char           *window_title;
    s32                   client_width;
    s32                   client_height;
    u8                    show_cursor_fullscreen;
    u8                    clip_cursor;
    u8                    start_fullscreen;
    u8                    show_cursor_option;
    u8                    triple_buffer_enable;
    u8                    pad_0x1DD[7];
    u32                   triple_buffer_mode;
    u32                   extra_create_flags;
    u32                   force_software_vp;
    K22Hwnd               hwnd;
    K22Hwnd               hwnd_focus;
    K22Hmenu              hmenu;
    K22IDirect3D9        *d3d9;
    K22IDirect3DDevice9  *d3d_device;
    K22D3DCaps9           device_caps;
    K22D3DSurfaceDesc     backbuffer_desc;
    const char           *adapter_description;
    u8                    pad_0x358[0x904];
    s32                   render_state_flags;
    void                 *render_target_surface;
    void                 *depth_stencil_surface;
    u8                    pad_0xC68[4];
    u8                    render_target_bound;
    u8                    depth_stencil_bound;
    u8                    pad_0xC6E[2];
    s32                   surface_format;
};

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22D3DDisplayMode) == 0x10, "K22D3DDisplayMode must be 0x10 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22D3DSurfaceDesc) == 0x20, "K22D3DSurfaceDesc must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22D3DPresentParams) == 0x38, "K22D3DPresentParams must be 0x38 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22ArrayList) == 0x14, "K22ArrayList must be 0x14 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22D3DCaps9) == 0x130, "K22D3DCaps9 must be 0x130 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22D3DDeviceCombo) == 0x2C, "K22D3DDeviceCombo must be 0x2C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22D3DDeviceInfo) == 0x13C, "K22D3DDeviceInfo must be 0x13C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22D3DAdapterInfo) == 0x458, "K22D3DAdapterInfo must be 0x458 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22D3DEnumeration) == 0x2C, "K22D3DEnumeration must be 0x2C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22D3dTexDesc) == 0x3C, "K22D3dTexDesc must be 0x3C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22D3DXFontDescA) == 0x38, "K22D3DXFontDescA must be 0x38 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3DAdapterInfo, description) == 0x204, "K22D3DAdapterInfo.description mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3DAdapterInfo, display_mode_list) == 0x450, "K22D3DAdapterInfo.display_mode_list mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3DAdapterInfo, device_info_list) == 0x454, "K22D3DAdapterInfo.device_info_list mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3DApplication, enumeration) == 0x04, "K22D3DApplication.enumeration mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3DApplication, windowed_adapter_info) == 0x34, "K22D3DApplication.windowed_adapter_info mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3DApplication, fullscreen_adapter_info) == 0x70, "K22D3DApplication.fullscreen_adapter_info mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3DApplication, windowed) == 0xA0, "K22D3DApplication.windowed mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3DApplication, present_params) == 0xAC, "K22D3DApplication.present_params mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3DApplication, rc_window_client) == 0xFC, "K22D3DApplication.rc_window_client mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3DApplication, client_width) == 0x1D0, "K22D3DApplication.client_width mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3DApplication, hwnd) == 0x1F0, "K22D3DApplication.hwnd mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3DApplication, d3d9) == 0x1FC, "K22D3DApplication.d3d9 mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3DApplication, d3d_device) == 0x200, "K22D3DApplication.d3d_device mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3DApplication, backbuffer_desc) == 0x334, "K22D3DApplication.backbuffer_desc mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3DApplication, adapter_description) == 0x354, "K22D3DApplication.adapter_description mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3DApplication, render_state_flags) == 0xC5C, "K22D3DApplication.render_state_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3DApplication, surface_format) == 0xC70, "K22D3DApplication.surface_format mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IDirect3D9Vtbl, GetDeviceCaps) == 0x38, "IDirect3D9.GetDeviceCaps mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IDirect3DDevice9Vtbl, Reset) == 0x40, "IDirect3DDevice9.Reset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IDirect3DDevice9Vtbl, GetBackBuffer) == 0x48, "IDirect3DDevice9.GetBackBuffer mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IDirect3DDevice9Vtbl, SetRenderTarget) == 0x94, "IDirect3DDevice9.SetRenderTarget mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IDirect3DDevice9Vtbl, GetRenderTarget) == 0x98, "IDirect3DDevice9.GetRenderTarget mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IDirect3DDevice9Vtbl, BeginScene) == 0xA4, "IDirect3DDevice9.BeginScene mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IDirect3DDevice9Vtbl, EndScene) == 0xA8, "IDirect3DDevice9.EndScene mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IDirect3DDevice9Vtbl, SetPaletteEntries) == 0x11C, "IDirect3DDevice9.SetPaletteEntries mismatch");

/* Cross-module globals & helpers from symbol_addrs.txt */
extern s32 g_d3d_device_ready;
extern s32 g_diag_first_frame_pending;
extern s32 g_video_total_mem_kb;
extern s32 g_video_free_mem_kb;

void  *crt_operator_new(u32 size_bytes);
void   CAcknexApp_ConvertPalette24To32(u8 *dst_rgba, const u8 *src_rgb);
char  *CAcknexApp_GetDriverErrorString(s32 error_code);
void   CAcknexApp_CalculateWindowScale(K22Hwnd hwnd, s32 width, s32 height);
void   CAcknexApp_FreeBufferDescriptorData(K22ArrayList *self);
s32    CAcknexApp_VectorPushBack(K22ArrayList *self, const void *entry_data);
void  *CAcknexApp_GetBufferElementAddress(K22ArrayList *self, s32 index);
void   CAcknexApp_InitBufferDescriptor(K22ArrayList *self, s32 type, u32 entry_bytes);
u8     CAcknexApp_VectorContains(K22ArrayList *self, const void *entry_data);

/* Module functions */
void CAcknexApp_EndD3DScene(void);
u32  CAcknexApp_GetD3DFormatBytesPerPixel(u32 d3d_format);
u32  CAcknexApp_GetD3DFormatChannelBits(u32 d3d_format);
u32  CAcknexApp_ReleaseRenderSurfaces(CAcknexApp *self);
void CAcknexApp_ReleaseD3DDevice(CAcknexApp *self);
s32  CAcknexApp_ResetD3DDevice(CAcknexApp *self);
s32  CAcknexApp_ReportD3DCreateError(CAcknexApp *self, s32 error_code, s32 error_type);
void CAcknexApp_SetDeviceGamma(u32 hwnd_val);
u32  CAcknexApp_SetD3DPaletteEntries(const void *palette_rgb);
u32  CAcknexApp_QueryTextureSurfaceInfo(K22D3dTexDesc *tex_desc);
s32  CAcknexApp_ReportD3DError(const char *context_label, s32 error_code, s32 status_hr);
void CAcknexApp_LogDisplayMode(void);
void CAcknexApp_QueryVideoMemory(void);
void CAcknexApp_FreeAdapterModeLists(K22D3DDeviceCombo *device_combo);
void CAcknexApp_EnumPresentIntervals(K22D3DEnumeration *self, const K22D3DDeviceInfo *device_info, K22D3DDeviceCombo *device_combo);
s32  CAcknexApp_HandleDeviceLost(CAcknexApp *self);
void CAcknexApp_SetupDisplayFormat(CAcknexApp *self);
void CAcknexApp_EnumMultisampleConflicts(K22D3DEnumeration *self, K22D3DDeviceCombo *device_combo);

#endif /* K22_APP_D3D9_DEVICE_CORE_H */
