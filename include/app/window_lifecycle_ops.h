#ifndef K22_APP_WINDOW_LIFECYCLE_OPS_H
#define K22_APP_WINDOW_LIFECYCLE_OPS_H

/* =========================================================================
 * CAcknexApp High-Level Window Mode Switching, Sizing, Init & Teardown
 * ========================================================================= */

#include "app/window_lifecycle_core.h"

#define K22_MB_TOPMOST_MODAL_FLAGS      0x00052000U

/* Cross-module CAcknexApp methods */
void CAcknexApp_SetupDisplayFormat(CAcknexApp *self);
s32  CAcknexApp_InitD3D(CAcknexApp *self, s32 width, s32 height, u32 bpp, u32 fullscreen);
void CAcknexApp_QueryVideoMemory(void);
u32  CAcknexApp_InitDirectInputMouse(K22Hwnd hwnd);
void CAcknexApp_CleanupDeviceResources(CAcknexApp *self);

/* Module functions */
void  CAcknexApp_UpdateClientDimensions(void);
s32   CAcknexApp_ToggleFullscreen(CAcknexApp *self);
s32   CAcknexApp_ResizeWindow(CAcknexApp *self, s32 width, s32 height);
s32   CAcknexApp_ShowMessageBox(K22Hwnd hwnd, const char *text, const char *caption, u32 flags);
u32   CAcknexApp_InitGraphics(K22Hwnd hwnd, s32 width, s32 height, u32 bpp, u32 fullscreen);
void *CAcknexApp_ScalarDeletingDtor(CAcknexApp *self, u8 delete_flags);

#endif /* K22_APP_WINDOW_LIFECYCLE_OPS_H */
