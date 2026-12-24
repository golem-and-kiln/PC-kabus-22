#ifndef K22_CORE_UI_PANELS_TEXT_EXT_H
#define K22_CORE_UI_PANELS_TEXT_EXT_H

/* =========================================================================
 * Extended UI Panel Widgets, Bitmap/D3D Font Renderer, Mouse Hit & Lifecycle
 * ========================================================================= */

#include "core/ui_panels_text_ops.h"

/* Text & font rendering flags and thresholds */
#define K22_FONT_D3DX_OPAQUE_ALPHA    0xFF000000U
#define K22_FONT_ALPHA_BYPASS_MASK    0x0410U
#define K22_FONT_SHADOW_FLAG          0x00040000U
#define K22_FONT_OUTLINE_FLAG         0x00080000U
#define K22_FONT_SHADOW_OR_OUTLINE    0x000C0000U
#define K22_FONT_DRAW_FLAG_MASK       0xFF001410U
#define K22_FONT_CHAR_DRAW_FLAG       0x00001000U
#define K22_FONT_TIGHT_SPACE_1        0x02U
#define K22_FONT_TIGHT_SPACE_2        0x2000U
#define K22_FONT_COMPACT_CHAR_LIMIT   0x40
#define K22_FONT_COMPACT_BASE_CHAR    0x30
#define K22_FONT_TRUETYPE_CPL         (-1)
#define K22_TEXT_LINE_HIDDEN_BIT      0x02U
#define K22_TEXT_LINE_DIRTY_BIT       0x08U

/* Panel mouse hit & event constants */
#define K22_PANEL_MOUSE_CLICK_EVT     0x4800
#define K22_PANEL_MOUSE_RCLICK_EVT    0x3C00
#define K22_PANEL_MOUSE_OVER_EVT      0x4000
#define K22_PANEL_MOUSE_LEAVE_EVT     0x4400
#define K22_MOUSE_EVT_LEFT_DOWN       1U
#define K22_MOUSE_EVT_RIGHT_DOWN      2U
#define K22_PANEL_BTN_CLICKED_STATE   2
#define K22_PANEL_BTN_RCLICKED_STATE  (-2)
#define K22_PANEL_BTN_OVER_STATE      (-3)

/* Custom button Win32 control state bits */
#define K22_BTN_STATE_CLICKING        0x01U
#define K22_BTN_STATE_ENABLED_KEEP    0x04U
#define K22_BTN_STATE_CAPTURED        0x08U
#define K22_BTN_STATE_NORMAL          0x10U
#define K22_BTN_STATE_DOWN            0x20U
#define K22_BTN_STATE_OVER            0x40U
#define K22_BTN_STATE_DISABLED        0x80U
#define K22_BTN_STATE_CLEAR_MODE      0xFF0FU
#define K22_BTN_STATE_ENABLE_RESTORE  0x14U
#define K22_BTN_STATE_DISABLED_INIT   0x84U
#define K22_BTN_STATE_LBTN_DOWN       0x29U
#define K22_BTN_STATE_HOVER_CAPTURE   0x48U
#define K22_LOWORD_MASK               0xFFFFU

/* UI layer list, texture cache & window configuration constants */
#define K22_UI_TYPE_SKY               1
#define K22_UI_TYPE_TEXT              4
#define K22_UI_TYPE_PANEL             11
#define K22_PANEL_RENDERED_FLAG       0x01000000U
#define K22_TEX_OWNED_DATA_FLAG       0x01000000U
#define K22_SPLASH_EXT_TYPE_MARKER    0x153U
#define K22_SPLASH_CTRL_ID_DISPLAY    2U
#define K22_LOG_SERVER_FLAG           0x01U
#define K22_LOG_CLIENT_MODE           2U
#define K22_LOG_USERNAME_BUF_LEN      21U
#define K22_LOG_OS_PLATFORM_NT        2U
#define K22_INPUT_ACTIVE_FLAG         0x08U
#define K22_INPUT_NO_AUTO_ACQUIRE     0x0100U
#define K22_INPUT_ALL_DEVICES_MASK    0x1FU
#define K22_WS_SERVER_WINDOW_MASK     0x7FFFFFFFU
#define K22_WS_SERVER_WINDOW_STYLE    0x00CA0000U
#define K22_WS_DISPLAY_WINDOW_STYLE   0x10CC0000U
#define K22_SWP_SERVER_WINDOW_FLAGS   0x0027U
#define K22_SERVER_TITLE_BUF_LEN      40

/* Incomplete opaque types matching existing headers */
typedef struct K22ID3DXFont K22ID3DXFont;
struct K22LinkedNode;

typedef struct K22ComBase K22ComBase;
typedef struct K22ComBaseVtbl {
    void *QueryInterface;
    void *AddRef;
    ULONG (K22_COM_CALL *Release)(K22ComBase *self);
} K22ComBaseVtbl;
struct K22ComBase {
    const K22ComBaseVtbl *lpVtbl;
};

#pragma pack(push, 4)

typedef struct K22TextureObject {
    u32                      reserved_00;
    struct K22TextureObject *next;
    u8                       pad_0x0008[0xE8];
    u32                      flags;
    void                    *pixel_data;
    u8                       pad_0x00F8[0x74];
    K22ComBase              *d3d_tex;
} K22TextureObject;

typedef struct K22SkyLayerEntry {
    AcknexTypesC_LINK link;
    s32    type;
    var    layer;
    var    pos_x;
    var    pos_y;
    s32    flags;
    var    alpha;
    AcknexTypesENTITY entity;
} K22SkyLayerEntry;

typedef union K22UiListEntry {
    struct {
        AcknexTypesC_LINK link;
        s32    type;
        var    layer;
        var    pos_x;
        var    pos_y;
        s32    flags;
        var    alpha;
    } header;
    K22Panel         panel;
    K22Text          text;
    K22SkyLayerEntry sky;
} K22UiListEntry;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22TextureObject, flags) == 0xF0, "K22TextureObject.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TextureObject, pixel_data) == 0xF4, "K22TextureObject.pixel_data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TextureObject, d3d_tex) == 0x16C, "K22TextureObject.d3d_tex mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyLayerEntry, entity) == 0x24, "K22SkyLayerEntry.entity mismatch");

/* Cross-module prototypes (verified in symbol_addrs.txt) */
void Acknex_CountTextLines(AcknexTypesSTRING *str_obj);
void Acknex_RenderStringWithCursor(
    K22Font *font,
    AcknexTypesSTRING *str_obj,
    s32 pos_x,
    s32 pos_y,
    u32 flags,
    s32 skip_y,
    s32 *lines_left,
    f32 scale_x,
    f32 scale_y);
void Acknex_TileDibToDevice(
    K22Hdc hdc,
    const K22SplashDib *dib,
    s32 dst_x,
    s32 dst_y,
    s32 end_x,
    s32 end_y);
void Acknex_DrawRectangleBorder(K22Hdc hdc, s32 left, s32 top, s32 right, s32 bottom);
void Acknex_Draw3DBorderRect(K22Hdc hdc, s32 left, s32 top, s32 right, s32 bottom);
HGDIOBJ Acknex_CreateAndSelectGdiFont(K22Hdc hdc, HGDIOBJ *out_font, const char *font_name);
void Acknex_RenderButtonDIBitsToWindow(K22Hwnd hwnd, const K22SplashDib *dib);
void Acknex_DrawTextmodeImpl(const char *face_name, u32 height, u8 style_bits, void **out_font);
void CAcknexApp_RenderD3DText(
    const char *text,
    s32 pos_x,
    s32 pos_y,
    u32 color,
    K22ID3DXFont *font,
    u32 format_flags);
void CCScriptVM_InvokeScriptCallbackWithTwoArgs(void *callback, s32 first_arg, s32 second_arg);
s32  Acknex_HitTestScaledRect(
    s32 mouse_x,
    s32 mouse_y,
    s32 x,
    s32 y,
    s32 w,
    s32 h,
    var scale_x,
    var scale_y);
void CAcknexApp_FreeLinkedNodeChain(struct K22LinkedNode **head_ptr);
u32  Acknex_FindSplashControlById(K22SplashScreen **out_screen, u32 target_id);
void Acknex_PurgeLinkedListByNextOffset(void *head_ptr, s32 next_offset);
u32  Acknex_ModifyWindowStyleFlags(K22Hwnd hwnd, u32 clear_mask, u32 set_mask);
s32  Acknex_FileDispatch_FileCpy(
    const char *base_name,
    var slot_num,
    s32 check_mode,
    const char *default_ext);
void Acknex_FlushKeyboardRingBuffer(void);
u32  CAcknexApp_AcquireInputDevicesByMask(u8 device_mask);
u32  CAcknexApp_ReleaseInputDevicesByMask(u8 device_mask);
void Acknex_Thunk_StrForNumImpl(void *sky_entity);
void Acknex_UpdateMousePositionAndHitTest(void);
void CRenderEngine_RenderSkyEntityLayers(AcknexTypesENTITY *sky_entity, var layer);
void CRenderEngine_RenderFullscreenTexturedQuad(void);

/* Module functions */
void Acknex_RenderPanelSliders(K22Panel *panel);
void Acknex_RenderPanelWindows(K22Panel *panel);
void Acknex_RenderTextObjectLines(K22Text *text);
void Acknex_RenderPanelBarOrWindowElement(K22PanelBar *bar, K22Panel *panel);
u32  Acknex_PaintStartupSplashWindowGdi(
    K22Hdc hdc,
    const PAINTSTRUCT *paint_struct,
    K22SplashScreen *screen);
LRESULT CALLBACK Acknex_CustomButtonControlWndProc(
    HWND hwnd,
    UINT msg,
    WPARAM wparam,
    LPARAM lparam);
void Acknex_RenderFontStringWithShadowAndOutline(
    K22Font *font,
    const char *str,
    s32 pos_x,
    s32 pos_y,
    u32 flags,
    s32 skip_y,
    s32 *lines_left,
    f32 scale_x,
    f32 scale_y);
u32  Acknex_ProcessPanelMouseHitAndCallbacks(K22Panel *panel);
u32  Acknex_ReleaseSplashScreenResource(void);
void Acknex_ReleaseObjectTextures(void);
void Acknex_ConfigureDisplayWindowMetrics(void);
void Acknex_FreePanelElements(K22Panel *panel);
void Acknex_ConfigureDedicatedServerWindow(void);
void Acknex_DrawWordWrappedText(K22Hdc hdc, K22ConsoleState *console, const char *text, s32 length);
void Acknex_DetectWindowsVersionAndUser(void);
u32  Acknex_OnWindowActivationChangeMouse(u32 unused_hwnd, s32 active);
void Acknex_FreePanelsAndTexts(void);
void Acknex_RenderAllViewsPanelsAndTexts(void);

#endif /* K22_CORE_UI_PANELS_TEXT_EXT_H */
