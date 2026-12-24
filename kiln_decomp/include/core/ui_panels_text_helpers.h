#ifndef K22_CORE_UI_PANELS_TEXT_HELPERS_H
#define K22_CORE_UI_PANELS_TEXT_HELPERS_H

/* =========================================================================
 * Splash Initialization, Font Lifecycle, Panel Input & Main Engine WndProc
 * ========================================================================= */

#include "engine_globals.h"
#include "core/ui_panels_text_ops.h"
#include "vfs/acknex_save_io_ext.h"

#define K22_FONT_HANDLE_BASE          0x0B000001
#define K22_FONT_TEX_SLOT_COUNT       8
#define K22_FONT_MAX_CHARS            256
#define K22_FONT_TT_CPL               (-1)
#define K22_FONT_FACE_BUF_LEN         64
#define K22_FONT_BMAP_PURGE_MASK      0xFFFF6FFFU
#define K22_FONT_BMAP_PIXELS_OWNED    0x00002000U
#define K22_FONT_MIN_TT_DX            4

#define K22_UI_TYPE_TEXT_OBJ          4
#define K22_UI_TYPE_PANEL_OBJ         11
#define K22_PANEL_HANDLE_TAG          0x09000000U
#define K22_TEXT_HANDLE_TAG           0x0A000000U
#define K22_PANEL_ALLOC_BYTES         0x78U
#define K22_TEXT_ALLOC_BYTES          0x70U
#define K22_PANEL_ACTIVE_MASK         0x01004000

#define K22_SYM_REDEFINE_ALLOW_MASK   0x00000100U
#define K22_SYM_SKIP_INIT_MASK        0x00000008U

#define K22_MOUSE_BTN_LEFT            0x01U
#define K22_MOUSE_BTN_RIGHT           0x02U
#define K22_MOUSE_BTN_MID             0x04U
#define K22_MOUSE_EVENT_LEAVE         0x00020000
#define K22_MOUSE_EVENT_ENTER         0x00010000
#define K22_MOUSE_EVENT_CLICK         0x00040000
#define K22_MOUSE_EVENT_RCLICK        0x00080000

#define K22_WND_FLAG_INITIALIZED      0x00000002U
#define K22_WND_FLAG_RUNNING          0x00000008U
#define K22_WND_FLAG_SERVER           0x00000010U
#define K22_WND_FLAG_SPLASH_OPEN      0x00000100U
#define K22_WND_FLAG_CLOSE_REQ        0x00000200U
#define K22_WND_FLAG_SHUTDOWN         0x00000400U
#define K22_WND_FLAG_FATAL_ERR        0x00002000U

#define K22_WM_TIMER_ACTIVATE         0x03B9U
#define K22_WM_SPLASH_STEP            0x1404U
#define K22_WM_SPLASH_PROGRESS_VAL    0x1405U
#define K22_WM_SPLASH_GRP1            0x1406U
#define K22_WM_SPLASH_GRP2            0x1407U
#define K22_WM_SPLASH_GRP3            0x1408U
#define K22_WM_PROGRESS_TICK          0x1501U
#define K22_WM_ENGINE_INIT            0x1502U
#define K22_WM_NOOP_1506              0x1506U
#define K22_WM_ENGINE_CLOSE           0x1509U
#define K22_WM_NOOP_150B              0x150BU
#define K22_WM_SPLASH_STARTUP         0x150EU
#define K22_WM_SPLASH_LOG             0x150FU
#define K22_WM_ENGINE_ABORT           0x1511U
#define K22_WM_CTRL_MSG_BASE          0x1514U
#define K22_WM_CTRL_SLOT_2            0x1516U
#define K22_WM_CTRL_SLOT_3            0x1517U
#define K22_WM_CTRL_SLOT_4            0x1518U
#define K22_WM_CTRL_SLOT_5            0x1519U
#define K22_WM_SPLASH_SHOW            0x151AU
#define K22_WM_SPLASH_GRP4            0x151EU
#define K22_WM_SPLASH_READY           0x151FU
#define K22_WM_SPLASH_CLOSE_NOTIFY    0x1520U
#define K22_WM_SPLASH_FAIL_NOTIFY     0x1521U
#define K22_WM_SPLASH_ABORT_NOTIFY    0x1522U
#define K22_WM_DSHOW_NOTIFY           0x1528U

#define K22_SPLASH_CMD_START          2U
#define K22_SPLASH_CMD_CANCEL         3U
#define K22_SPLASH_DEFAULT_W          480
#define K22_SPLASH_DEFAULT_H          320
#define K22_SPLASH_LOGBOX_X           10
#define K22_SPLASH_LOGBOX_Y           10
#define K22_SPLASH_LOGBOX_W           460
#define K22_SPLASH_LOGBOX_H           280
#define K22_SPLASH_COLOR_WHITE        0x00FFFFFFU
#define K22_SPLASH_COLOR_BYTE_MASK    0x000000FFU
#define K22_SPLASH_FONT_HEIGHT        8

#define K22_KEY_SCANCODE_MASK         0x7FU
#define K22_KEY_RING_MASK             0x0FU
#define K22_VK_SCANCODE_TABLE_LEN     256U
#define K22_ERR_INIT_SCRIPTS_FAIL     0x0164U
#define K22_ERR_INIT_ABORTED          0x0001U

typedef s32 (*K22WndProcHookFn)(u32 msg, u32 wparam, s32 lparam);
typedef void (*K22SplashGroupCbFn)(K22SplashGroupNode *node);

#pragma pack(push, 4)

typedef struct K22SplashLogFontInfo {
    u32 reserved_00[6];
    s32 height_a;
    s32 height_b;
    u32 reserved_20[5];
} K22SplashLogFontInfo;

typedef struct K22SplashTextBoxCtrl {
    K22Hwnd               hwnd;
    u32                   flags;
    s32                   left;
    s32                   top;
    s32                   width;
    s32                   height;
    u32                   text_color;
    char                  font_name[16];
    K22SplashLogFontInfo *font_info;
    u32                   reserved_30;
} K22SplashTextBoxCtrl;

typedef struct K22FontRuntime {
    AcknexTypesC_LINK link;
    AcknexTypesBMAP   bmap;
    u32    tex_slots[K22_FONT_TEX_SLOT_COUNT - 1];
    u32    reserved_50[7];
    s32    dx;
    s32    dy;
    s32    num;
    s32    cpl;
    char   face_name[K22_FONT_FACE_BUF_LEN];
} K22FontRuntime;

typedef struct K22SymEntry {
    struct K22SymEntry *next;
    char               *name;
    u32                 flags;
    s32                 sym_type;
    void               *obj_ptr;
} K22SymEntry;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22SplashLogFontInfo) == 0x34, "K22SplashLogFontInfo must be 0x34 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22SplashTextBoxCtrl) == 0x34, "K22SplashTextBoxCtrl must be 0x34 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22SplashTextBoxCtrl, font_info) == 0x2C, "K22SplashTextBoxCtrl.font_info mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22FontRuntime) == 0xBC, "K22FontRuntime must be 0xBC bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22FontRuntime, dx) == 0x6C, "K22FontRuntime.dx mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22FontRuntime, cpl) == 0x78, "K22FontRuntime.cpl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22FontRuntime, face_name) == 0x7C, "K22FontRuntime.face_name mismatch");

/* Shared cross-module globals present in symbol_addrs.txt */
extern AcknexTypesENTITY *g_mouse_picked_entity;

/* Cross-module engine prototypes present in symbol_addrs.txt */
void *Acknex_GlobalAllocLocked(u32 size_bytes);
void  Acknex_RegisterTextFieldWindowClass(K22Hinstance hinstance, s32 mode);
void  Acknex_RegisterProgressWindowClass(K22Hinstance hinstance, s32 mode);
void  Acknex_RegisterButtonWindowClass(K22Hinstance hinstance, s32 mode);
void  CRenderEngine_PurgeDeviceTextures(u32 texture_handle);
void  Acknex_SetKeyboardRingBufferEnabled(s32 enabled);
s32   CAcknexApp_ShowMessageBox(K22Hwnd hwnd, const char *text, const char *caption, u32 flags);
u32   CAudioMgr_ShutdownAudioAndInputSubsystems(void);
void  Acknex_ReleaseSplashScreenResource(void);
void  crt_proc_005ba4d4(void);
s32   Acknex_RegisterSymbol(const char *name, s32 sym_type, void *obj_ptr, s32 flags);
const char *Acknex_LookupTypeDescriptor(s32 type_id);
void  CAssetLoader_LoadBmapRegionFromImageFile(
    AcknexTypesBMAP *bmap,
    const char *filename,
    s32 src_x,
    s32 src_y,
    s32 width,
    s32 height);
u32   Acknex_ProcessPanelMouseHitAndCallbacks(K22Panel *panel);
void  CCScriptVM_InvokeScriptCallbackWithOneArg(void *callback, s32 first_arg);
u32   CCScriptVM_TriggerEntityEventWithContext(void *callback, s32 first_arg, s32 second_arg, s32 event_type);
void  Acknex_UpdateWindowActivationFlags(void);
void  Acknex_InitScreenMetricsAndTitle(HWND hwnd);
void  CAcknexApp_SetDeviceGamma(u32 hwnd_val);
void  Acknex_PaintStartupSplashWindowGdi(HDC hdc, PAINTSTRUCT *paint_struct, K22SplashScreen *screen);
s32   Acknex_OnWindowActivationChangeMouse(HWND hwnd, u32 active_state);
u32   CAcknexApp_UpdateSystemCursor(void);
void  Acknex_ConfigureDedicatedServerWindow(void);
void  Acknex_PumpPendingWindowsMessages(void);
void  CAcknexApp_UpdateHardwareCursor(void);
void  Acknex_FindSplashControlById(K22SplashScreen **out_screen, u32 screen_id);
void  Acknex_CreateStartupAndLogChildControls(
    K22Hinstance hinstance,
    HWND hwnd,
    u32 *out_state,
    K22SplashScreen *screen,
    void *metrics_block);
void  Acknex_FlushKeyboardRingBuffer(void);
void  Acknex_ShutdownEngine(void);
s32   Acknex_PumpWindowMessages(void);
s32   Acknex_InitializeEngineAndCompileScripts(void);
void  Acknex_FatalErrorAbort(u32 err_code, u32 err_subcode, u32 err_extra);
void  Acknex_ProcessDirectShowEvents(void);
void  Acknex_RunEngineFrameAndStarterLoop(void);

/* Module functions */
u32              Acknex_InitSplashAndDefaultFont(const char *wdf_path, K22Hinstance hinstance);
void             Acknex_PurgeAllFonts(void);
void             Acknex_PumpWindowMessagesWait(void);
u32              Acknex_DefinePanelOrText(const char *name, s32 obj_type, void **out_obj, void **out_alias);
K22FontRuntime  *Acknex_CreateBitmapFontAsset(const char *source_name, const char *symbol_name, s32 char_width, s32 char_height);
LRESULT CALLBACK Acknex_MainEngineWindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
u32              Acknex_PumpWindowMessagesPeek(void);
void             Acknex_UpdateMouseButtonsAndDispatchEvents(void);

#endif /* K22_CORE_UI_PANELS_TEXT_HELPERS_H */
