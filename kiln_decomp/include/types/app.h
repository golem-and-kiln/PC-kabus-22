#ifndef K22_TYPES_APP_H
#define K22_TYPES_APP_H

/* =========================================================================
 * CAcknexApp Singleton Layout (VA 0x006C4C60 — CD3DApplication Subclass)
 * ========================================================================= */

#include "types/win32_d3d.h"

#pragma pack(push, 1)

typedef struct CAcknexApp {
    void               **vtable;
    u8                   pad_0x0004[0x4];
    void                *enumeration;
    u8                   fullscreen_toggle;
    u8                   pad_0x000D[0x1B];
    u8                   active_windowed;
    u8                   pad_0x0029[0x7];
    u8                   use_windowed_combo;
    u8                   pad_0x0031[0x4B];
    K22Hwnd              hwnd_init;
    K22IDirect3DDevice9 *d3d_device_init;
    u8                   pad_0x0084[0x1C];
    u8                   windowed;
    u8                   device_initialized;
    u8                   device_lost;
    u8                   pad_0x00A3[0x2];
    u8                   in_mode_switch;
    u8                   device_active;
    u8                   device_objects_restored;
    u8                   pad_0x00A8[0x40];
    s32                  window_style;
    u8                   pad_0x00EC[0xE4];
    s32                  client_width;
    s32                  client_height;
    u8                   pad_0x01D8[0x1];
    u8                   clip_cursor;
    u8                   pad_0x01DA[0x16];
    K22Hwnd              hwnd;
    u8                   pad_0x01F4[0x4];
    K22Hmenu             hmenu;
    K22IDirect3D9       *d3d9;
    K22IDirect3DDevice9 *d3d_device;
    u8                   pad_0x0204[0xA58];
    s32                  render_state_flags;
    void                *render_target_surface;
    void                *depth_stencil_surface;
    u8                   pad_0x0C68[0x4];
    u8                   render_target_bound;
    u8                   depth_stencil_bound;
    u8                   pad_0x0C6E[0x2];
    s32                  surface_format;
} CAcknexApp;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(CAcknexApp, vtable) == 0x0, "CAcknexApp.vtable mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CAcknexApp, enumeration) == 0x8, "CAcknexApp.enumeration mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CAcknexApp, hwnd_init) == 0x7C, "CAcknexApp.hwnd_init mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CAcknexApp, d3d_device_init) == 0x80, "CAcknexApp.d3d_device_init mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CAcknexApp, windowed) == 0xA0, "CAcknexApp.windowed mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CAcknexApp, window_style) == 0xE8, "CAcknexApp.window_style mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CAcknexApp, client_width) == 0x1D0, "CAcknexApp.client_width mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CAcknexApp, hwnd) == 0x1F0, "CAcknexApp.hwnd mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CAcknexApp, d3d_device) == 0x200, "CAcknexApp.d3d_device mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CAcknexApp, render_state_flags) == 0xC5C, "CAcknexApp.render_state_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CAcknexApp, surface_format) == 0xC70, "CAcknexApp.surface_format mismatch");

#endif /* K22_TYPES_APP_H */
