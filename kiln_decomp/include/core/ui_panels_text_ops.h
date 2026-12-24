#ifndef K22_CORE_UI_PANELS_TEXT_OPS_H
#define K22_CORE_UI_PANELS_TEXT_OPS_H

/* =========================================================================
 * Core UI Panels, Fonts, Text Search, Splash GDI & Video Blit Operations
 * ========================================================================= */

#include "engine_globals.h"

#define WIN32_LEAN_AND_MEAN
#include "types/win32_compat.h"
#if defined(__i386__) || defined(_M_IX86)
#define K22_COM_CALL __stdcall
#else
#define K22_COM_CALL
#endif

/* Window, splash, and diagnostic message constants */
#define K22_WM_DIAG_LOG              0x1516U
#define K22_WS_EX_TOPMOST_WIN        0x00000008U
#define K22_MAINWIN_STYLE_EXTRA      0x02000000U
#define K22_CLASS_CS_HREDRAW_VREDRAW 0x0003U
#define K22_IDC_ARROW_ID             0x7F00U
#define K22_CW_USEDEFAULT_VAL        ((s32)0x80000000)
#define K22_SCREEN_METRIC_DEFAULT    0xFFF0
#define K22_SPI_GET_WORK_AREA        0x0030U
#define K22_SWP_HIDE_NO_MOVE_SIZE    0x0087U
#define K22_SWP_RESIZE_NO_MOVE       0x0016U
#define K22_SWP_NO_MOVE_SIZE         0x0013U
#define K22_SWP_MOVE_ONLY            0x0015U
#define K22_SWP_SHOW_NO_MOVE_SIZE    0x0047U
#define K22_HWND_NOTOPMOST_VAL       ((HWND)(intptr_t)(-2))

/* GDI bevel and copy constants */
#define K22_COLOR_BTNFACE            15
#define K22_COLOR_BTNSHADOW          16
#define K22_COLOR_BTNHIGHLIGHT       20
#define K22_BEVEL_DEPTH_COUNT        4

/* Panel layout & rendering constants */
#define K22_PANEL_COORD_SENTINEL     999999
#define K22_PANEL_DRAW_FLAG_MASK     0x1418U
#define K22_PANEL_VISIBLE_FLAG       0x4000U
#define K22_VAR_PTR_INDIRECT_BIT     0x01U
#define K22_VAR_PTR_NESTED_BIT       0x04U

/* Splash resource relocation & lifecycle constants */
#define K22_SPLASH_FLAG_DIB          0x01U
#define K22_SPLASH_FLAG_SHAPE        0x04U
#define K22_SPLASH_FLAG_CTRL4C       0x10U
#define K22_SPLASH_FLAG_BUTTONS      0x20U
#define K22_SPLASH_TYPE_MASK         0x00FFFFFFU
#define K22_SPLASH_GROUP_COUNT       9
#define K22_SPLASH_SHAPE_MAX         3U
#define K22_SPLASH_CTRL_TYPE_BUTTON  1U

/* Video texture sample conversion constants */
#define K22_D3DFMT_R5G6B5            0x17
#define K22_D3DFMT_X1R5G5B5          0x18
#define K22_D3DFMT_A1R5G5B5          0x19
#define K22_ARGB1555_ALPHA_BIT       0x8000U
#define K22_RGB565_BLUE_MASK         0x001FU
#define K22_RGB565_HIGH_MASK         0x7FE0U

/* Digits / text formatting constants */
#define K22_DIGITS_BUF_LEN           128
#define K22_TEXT_BUF_LEN             132
#define K22_DIAG_BUF_LEN             256
#define K22_CASE_LOWER_BIT           0x20U
#define K22_COPY_ALIGN_MASK          3U

/* Shared cross-module globals present in symbol_addrs.txt */
extern s32 g_render_freeze_flag;
extern s32 g_screen_width_px;
extern s32 g_screen_height_px;

/* Forward declarations for COM interfaces used in video texture blit */
typedef struct UiPanelsTextK22IMediaSample K22IMediaSample;
typedef struct UiPanelsTextK22IMediaSampleVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IMediaSample *self, const void *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IMediaSample *self);
    ULONG   (K22_COM_CALL *Release)(K22IMediaSample *self);
    HRESULT (K22_COM_CALL *GetPointer)(K22IMediaSample *self, u8 **out_buffer);
} UiPanelsTextK22IMediaSampleVtbl;
struct UiPanelsTextK22IMediaSample {
    const UiPanelsTextK22IMediaSampleVtbl *lpVtbl;
};

typedef struct UiPanelsTextK22D3dLockedRect {
    s32   pitch;
    void *bits;
} UiPanelsTextK22D3dLockedRect;

typedef struct K22D3dTexture9 K22D3dTexture9;
typedef struct K22D3dTexture9Vtbl {
    void *reserved_00[19];
    HRESULT (K22_COM_CALL *LockRect)(
        K22D3dTexture9 *self,
        u32 level,
        UiPanelsTextK22D3dLockedRect *locked_rect,
        const RECT *rect,
        u32 flags);
    HRESULT (K22_COM_CALL *UnlockRect)(K22D3dTexture9 *self, u32 level);
} K22D3dTexture9Vtbl;
struct K22D3dTexture9 {
    const K22D3dTexture9Vtbl *lpVtbl;
};

#pragma pack(push, 4)

typedef struct K22VideoTextureRenderer {
    void           *base_vtbl;
    u8              pad_0x0004[0x11C];
    s32             frame_base_time;
    s32             frame_duration;
    u8              pad_0x0128[0x38];
    u32             src_width;
    u32             src_height;
    s32             src_pitch;
    u8              pad_0x016C[0x08];
    u32             is_updating;
    u32             last_frame_tick;
    s32             sample_end_time;
    s32             d3d_format;
    u8              pad_0x0184[0x18];
    u32             tex_width;
    u32             tex_height;
    u8              pad_0x01A4[0x04];
    K22D3dTexture9 *target_texture;
} K22VideoTextureRenderer;

typedef struct K22MainWindowParams {
    u32         reserved_00;
    u32         style;
    u32         reserved_08[2];
    s32         width;
    s32         height;
    const char *title;
} K22MainWindowParams;

typedef struct K22VarDescriptor {
    u32 reserved_00;
    s32 value;
    s32 min_value;
    s32 max_value;
} K22VarDescriptor;

typedef struct K22PanelButton {
    struct K22PanelButton *next;
    s32                    x;
    s32                    y;
    s32                    width;
    s32                    height;
    s32                    id;
    u32                    reserved_18;
    AcknexTypesBMAP                  *bmap_on;
    AcknexTypesBMAP                  *bmap_off;
    AcknexTypesBMAP                  *bmap_over;
    void                  *on_click;
    void                  *on_leave;
    void                  *on_over;
    s32                    state;
} K22PanelButton;

typedef struct K22PanelSlider {
    struct K22PanelSlider *next;
    s32                    x;
    s32                    y;
    s32                    knob_width;
    s32                    knob_height;
    s32                    scale_factor;
    s32                    step_scale;
    s32                    length;
    s32                    max_pixels;
    u32                    reserved_24;
    K22VarDescriptor      *var_desc;
    u32                    struct_offset;
    u32                    field_offset;
    void                  *var_ptr;
    u32                    ptr_flags;
    s32                    min_val;
    s32                    max_val;
    AcknexTypesBMAP                  *knob_bmap;
    s32                    is_vertical;
} K22PanelSlider;

typedef struct K22PanelWindow {
    struct K22PanelWindow *next;
    s32                    x;
    s32                    y;
    s32                    size_x;
    s32                    size_y;
    u32                    x_struct_offset;
    u32                    x_field_offset;
    void                  *x_var_ptr;
    u32                    x_ptr_flags;
    u32                    y_struct_offset;
    u32                    y_field_offset;
    void                  *y_var_ptr;
    u32                    y_ptr_flags;
    u32                    reserved_34[2];
    AcknexTypesBMAP                  *bmap;
} K22PanelWindow;

typedef struct K22PanelDigits {
    struct K22PanelDigits *next;
    s32                    x;
    s32                    y;
    u32                    reserved_0c;
    f64                    factor;
    var                    digits_fmt;
    u32                    struct_offset;
    u32                    field_offset;
    void                  *var_ptr;
    u32                    ptr_flags;
    struct K22Font        *font;
    AcknexTypesSTRING                *format_str;
} K22PanelDigits;

typedef struct K22PanelBar {
    struct K22PanelBar *next;
    s32                 x;
    s32                 y;
    u32                 reserved_0c;
    var                 factor;
    s32                 size;
    u32                 struct_offset;
    u32                 field_offset;
    void               *var_ptr;
    u32                 ptr_flags;
    AcknexTypesBMAP               *bmap;
    s32                 is_vertical;
} K22PanelBar;

/* Extended PANEL layout inside K22.exe (0x78 bytes) */
typedef struct K22Panel {
    AcknexTypesPANEL           base;
    u32             reserved_48;
    var             prev_pos_x;
    var             prev_pos_y;
    K22PanelDigits *digits;
    K22PanelBar    *bars;
    K22PanelButton *buttons;
    K22PanelSlider *sliders;
    void           *unknown_64;
    K22PanelWindow *windows;
    u32             reserved_6c;
    var             offset_x;
    var             offset_y;
} K22Panel;

/* Extended FONT layout inside K22.exe (0xBC bytes) */
typedef struct K22Font {
    AcknexTypesC_LINK link;
    AcknexTypesBMAP   bmap;
    u8     pad_0x0034[0x38];
    s32    dx;
    s32    dy;
    s32    num;
    s32    cpl;
    char   face_name[64];
} K22Font;

/* Extended TEXT layout inside K22.exe (0x68 bytes) */
typedef struct K22Text {
    AcknexTypesC_LINK   link;
    s32      type;
    var      layer;
    var      pos_x;
    var      pos_y;
    s32      flags;
    var      alpha;
    var      offset_y;
    var      size_y;
    K22Font *font;
    s32      length;
    AcknexTypesSTRING **strings_array;
    var      scale_x;
    var      scale_y;
    var      blue;
    var      green;
    var      red;
    var      strings;
    AcknexTypesSTRING  *active_string;
    var      index;
    u32      reserved_58[3];
    var      lines;
} K22Text;

typedef struct K22SplashDib {
    u32                  reserved_00;
    u32                  type_flags;
    s32                  dst_x;
    s32                  dst_y;
    s32                  width;
    s32                  height;
    u32                  reserved_18;
    void                *bits;
    const BITMAPINFO    *bmi;
    u32                  reserved_24[2];
    struct K22SplashDib *next;
    s16                  extent_w;
    s16                  extent_h;
} K22SplashDib;

typedef struct K22SplashButton {
    K22Hwnd                 hwnd;
    u32                     flags;
    u32                     id_and_type;
    u32                     reserved_0c[2];
    K22SplashDib           *dib_normal;
    K22SplashDib           *dib_down;
    K22SplashDib           *dib_over;
    K22SplashDib           *dib_disabled;
    u32                     reserved_24[2];
    u32                     btn_state;
    struct K22SplashButton *next;
} K22SplashButton;

typedef struct K22SplashShape {
    u32                    reserved_00;
    u32                    shape_kind;
    s32                    left;
    s32                    top;
    s32                    right;
    s32                    bottom;
    u32                    reserved_18[3];
    struct K22SplashShape *next;
} K22SplashShape;

typedef struct K22SplashTextLabel {
    s32                        x;
    s32                        y;
    const char                *text;
    s32                        length;
    struct K22SplashTextLabel *next;
} K22SplashTextLabel;

typedef struct K22SplashControl48 {
    K22Hwnd                    hwnd;
    u32                        type_flags;
    u32                        reserved_08[9];
    void                      *aux_data;
    struct K22SplashControl48 *next;
} K22SplashControl48;

typedef struct K22SplashControl4C {
    K22Hwnd                    hwnd;
    u32                        type_flags;
    u32                        reserved_08[7];
    struct K22SplashControl4C *next;
} K22SplashControl4C;

typedef struct K22SplashGroupNode {
    u32                        reserved_00;
    struct K22SplashGroupNode *next;
} K22SplashGroupNode;

typedef struct K22SplashScreen {
    u32                     id;
    u32                     active;
    s32                     x;
    s32                     y;
    s32                     width;
    s32                     height;
    char                   *name;
    HBRUSH                  bg_brush;
    u32                     reserved_20;
    K22SplashDib           *bg_dib;
    u32                     reserved_28[2];
    COLORREF                text_color;
    const char             *font_name;
    K22SplashTextLabel     *labels;
    void                   *extra_controls;
    K22SplashButton        *buttons;
    K22SplashShape         *shapes;
    K22SplashControl48     *controls_48;
    K22SplashControl4C     *controls_4c;
    K22SplashDib           *fg_dibs;
    u32                     reserved_54[3];
    K22SplashGroupNode    **group_table;
    struct K22SplashScreen *next;
} K22SplashScreen;

typedef struct K22SplashRoot {
    u32              reserved_00;
    u32              is_packed_block;
    u32              reserved_08[4];
    K22SplashScreen *screens;
    K22SplashScreen  inline_screen;
} K22SplashRoot;

typedef struct K22ConsoleState {
    u32     reserved_00[2];
    s32     width;
    s32     height;
    s32     cursor_x;
    s32     cursor_y;
    u32     reserved_18;
    s32     line_height;
    u32     reserved_20;
    HGDIOBJ bg_bitmap;
    s32     buf_capacity;
    s32     buf_len;
    char   *text_buf;
} K22ConsoleState;

typedef struct K22TextureNode {
    u32                    reserved_00;
    struct K22TextureNode *next;
} K22TextureNode;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22VideoTextureRenderer, d3d_format) == 0x180, "K22VideoTextureRenderer.d3d_format mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoTextureRenderer, target_texture) == 0x1A8, "K22VideoTextureRenderer.target_texture mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22Panel) == 0x78, "K22Panel must be 0x78 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22Panel, digits) == 0x54, "K22Panel.digits mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22Panel, bars) == 0x58, "K22Panel.bars mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22Panel, buttons) == 0x5C, "K22Panel.buttons mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22Panel, sliders) == 0x60, "K22Panel.sliders mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22Panel, windows) == 0x68, "K22Panel.windows mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22Panel, offset_x) == 0x70, "K22Panel.offset_x mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22Font) == 0xBC, "K22Font must be 0xBC bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22Font, dx) == 0x6C, "K22Font.dx mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22Font, cpl) == 0x78, "K22Font.cpl mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22Text) == 0x68, "K22Text must be 0x68 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22Text, active_string) == 0x50, "K22Text.active_string mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22Text, index) == 0x54, "K22Text.index mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22Text, lines) == 0x64, "K22Text.lines mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22SplashScreen) == 0x68, "K22SplashScreen must be 0x68 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22SplashRoot, inline_screen) == 0x1C, "K22SplashRoot.inline_screen mismatch");

/* Cross-module prototypes (verified in symbol_addrs.txt) */
u32  Acknex_ComputePanelAlphaMask(var alpha, const AcknexTypesCOLOR *color);
void CRenderEngine_Draw2DPanelBitmapElement(
    s32 dst_x,
    s32 dst_y,
    AcknexTypesBMAP *bmap,
    s32 src_x,
    s32 src_y,
    s32 src_w,
    s32 src_h,
    u32 flags_and_alpha,
    f32 scale_x,
    f32 scale_y);
void Acknex_SelectTextStringByIndex(K22Text *text, var index);
void Acknex_HideWindowNoResize(K22Hwnd hwnd);
void Acknex_BlitBitmapToHDC(K22Hdc hdc, HGDIOBJ bitmap, s32 x, s32 y, s32 width, s32 height);
void CAssetLoader_CopyStringBounded(char *dst, const char *src, s32 max_len);
u32  Acknex_GlobalUnlockAndFree(void *block);

/* Module functions (also declared in ext when called across modules) */
s32     Acknex_DiagImpl(const char *fmt, ...);
K22Hwnd Acknex_CreateMainWindow(const K22MainWindowParams *params, K22Hinstance hinstance, void *wnd_proc);
void    Acknex_CalculatePanelSize(K22Panel *panel);
u32     Acknex_PositionAndSizeWindow(K22Hwnd hwnd, s32 width, s32 height, s32 center_flag, s32 show_mode);
u32     Acknex_BlitDecodedVideoFrameToTexture(K22VideoTextureRenderer *self, K22IMediaSample *sample);
void    Acknex_DrawSunken3DBevelRectGdi(K22Hdc hdc, s32 left, s32 top, s32 right, s32 bottom);
void    Acknex_DrawRaised3DBevelRectGdi(K22Hdc hdc, s32 left, s32 top, s32 right, s32 bottom);
u32     Acknex_RelocateSplashResourcePointers(K22SplashRoot *root);
void    Acknex_ReleaseTextureCacheBuffers(void);
void    Acknex_RemoveTextureDescriptor(void *node, void **list_head);
void    Acknex_RenderPanel(K22Panel *panel);
void    Acknex_RenderPanelButtons(K22Panel *panel);
u32     Acknex_DestroySplashWindowHandles(
    K22Hwnd hwnd,
    u32 *out_state,
    K22SplashScreen *screen,
    s32 hide_window,
    s32 keep_bg_resources);
void    Acknex_RenderPanelDigitsAndStrings(K22Panel *panel);
void    Acknex_FreeSplashDialogControls(K22SplashRoot *root);
void    Acknex_RenderPanelDigits(
    K22Font *font,
    f32 value,
    var digits_fmt,
    s32 pos_x,
    s32 pos_y,
    u32 flags,
    const char *fmt_str,
    f32 scale_x,
    f32 scale_y);
u32     Acknex_WriteConsoleWindowText(K22Hdc hdc, K22ConsoleState *console, const char *text, u32 length);
void    Acknex_SearchTextObjectString(K22Text *text, const AcknexTypesSTRING *pattern);

/* Prototypes for functions in ui_panels_text_ext called by ui_panels_text_ops */
void Acknex_RenderPanelSliders(K22Panel *panel);
void Acknex_RenderPanelWindows(K22Panel *panel);
void Acknex_RenderPanelBarOrWindowElement(K22PanelBar *bar, K22Panel *panel);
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

#endif /* K22_CORE_UI_PANELS_TEXT_OPS_H */
