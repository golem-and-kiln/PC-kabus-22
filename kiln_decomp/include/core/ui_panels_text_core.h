#ifndef K22_CORE_UI_PANELS_TEXT_CORE_H
#define K22_CORE_UI_PANELS_TEXT_CORE_H

/* =========================================================================
 * Core UI Panels, Window Classes, Fonts, Splash Controls & Video Filter Init
 * ========================================================================= */

#include "engine_globals.h"
#include "core/ui_panels_text_ops.h"
#include "script/wdl_parser_core.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#else
#define K22_THISCALL
#endif

/* Window class, activation, and GDI/D3DX font constants */
#define K22_INPUT_ACTIVE_BIT          0x00000008U
#define K22_INPUT_NO_AUTO_ACQUIRE_BIT 0x00000100U
#define K22_INPUT_DEFER_CLEAR_BIT     0x00000200U

#define K22_WNDCLASS_STYLE_CONTROL    0x1003U
#define K22_WND_EXTRA_PTR_BYTES       4
#define K22_GDI_SYSTEM_FONT_ID        13
#define K22_GDI_FONT_PT_SIZE          8
#define K22_GDI_FONT_DPI_DIV          72

#define K22_D3DX_FONT_BOLD_WEIGHT     700U
#define K22_D3DX_FONT_DEFAULT_CHARSET 1U
#define K22_D3DX_FONT_DEFAULT_PITCH   4U

#define K22_TEX_HANDLE_INDEX_MASK     0x000FFFFFU
#define K22_ALPHA_SCALE_FIXED         0x0A33
#define K22_ALPHA_BYTE_MAX            0xFFU
#define K22_ALPHA_SHIFT_BITS          24
#define K22_PIXFMT_888_VAR            0x000DE000
#define K22_SPLASH_CTRL_NOT_FOUND     8U

/* Shared cross-module globals present in symbol_addrs.txt */
extern AcknexTypesENTITY *g_mouse_picked_entity;

typedef struct K22D3dxFontCom K22D3dxFontCom;
typedef struct K22D3dxFontComVtbl {
    void *QueryInterface;
    void *AddRef;
    ULONG (K22_COM_CALL *Release)(K22D3dxFontCom *self);
} K22D3dxFontComVtbl;

struct K22D3dxFontCom {
    const K22D3dxFontComVtbl *lpVtbl;
};

#pragma pack(push, 4)

typedef struct K22D3dxFontDescA {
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
} K22D3dxFontDescA;

/* Exact binary layout of DIB descriptor (+0x1C = bmi, +0x20 = bits) */
typedef struct K22ButtonDibDesc {
    u32               reserved_00;
    u32               type_flags;
    s32               dst_x;
    s32               dst_y;
    s32               width;
    s32               height;
    u32               reserved_18;
    const BITMAPINFO *bmi;
    const void       *bits;
} K22ButtonDibDesc;

typedef struct K22TextureRendererInit {
    const void *const *vtable_base;
    u8                 pad_0x0004[0x08];
    const void *const *vtable_filter;
    const void *const *vtable_pin_setup;
    u8                 pad_0x0014[0xCC];
    const void *const *vtable_qual_prop;
    const void *const *vtable_quality_ctrl;
    u8                 pad_0x00E8[0x8C];
    u32                last_frame_tick;
    s32                sample_end_time;
    u8                 pad_0x017C[0x2C];
    void              *target_texture;
} K22TextureRendererInit;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22D3dxFontDescA) == 0x38, "K22D3dxFontDescA must be 0x38 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ButtonDibDesc, bmi) == 0x1C, "K22ButtonDibDesc.bmi mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ButtonDibDesc, bits) == 0x20, "K22ButtonDibDesc.bits mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TextureRendererInit, vtable_filter) == 0x0C, "K22TextureRendererInit.vtable_filter mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TextureRendererInit, vtable_pin_setup) == 0x10, "K22TextureRendererInit.vtable_pin_setup mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TextureRendererInit, vtable_qual_prop) == 0xE0, "K22TextureRendererInit.vtable_qual_prop mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TextureRendererInit, vtable_quality_ctrl) == 0xE4, "K22TextureRendererInit.vtable_quality_ctrl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TextureRendererInit, last_frame_tick) == 0x174, "K22TextureRendererInit.last_frame_tick mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TextureRendererInit, sample_end_time) == 0x178, "K22TextureRendererInit.sample_end_time mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TextureRendererInit, target_texture) == 0x1A8, "K22TextureRendererInit.target_texture mismatch");

/* Cross-module engine and middleware prototypes (verified in symbol_addrs.txt) */
s32  AcknexApi_PixelForVec(const AcknexTypesVECTOR *color_vec, var alpha, var format);
LRESULT CALLBACK Acknex_CustomButtonControlWndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
s32  K22_COM_CALL mw_proc_0048355d(void *device, const K22D3dxFontDescA *desc, K22D3dxFontCom **out_font);
void K22_THISCALL mw_proc_0057f300(void *self, const void *clsid, const char *name, void *outer_unk, HRESULT *hr_out);
void *K22_THISCALL CAudioMgr_ScalarDeletingDtor_VideoRendererFilter(void *self, u8 flags);
void K22_COM_CALL mw_proc_005817f0(void *self);
void K22_COM_CALL mw_proc_0057e520(void *self);
void K22_COM_CALL mw_proc_0057e530(void *self);
void K22_COM_CALL mw_proc_0057e000(void *self);
void K22_COM_CALL mw_proc_0057e040(void *self);
void K22_COM_CALL mw_proc_0057e080(void *self);

/* Module functions (core/ui_panels_text_core) */
void    Acknex_ResetTextOverlayState(void);
void    Acknex_HideWindowNoResize(K22Hwnd hwnd);
void    Acknex_CountTextLines(AcknexTypesSTRING *str_obj);
void    Acknex_UpdateWindowActivationFlags(void);
u32     Acknex_ModifyWindowStyleFlags(K22Hwnd hwnd, u32 clear_mask, u32 set_mask);
void    Acknex_InsertTextureDescriptor(void *node, void **list_head, u32 type_tag);
void    Acknex_SelectTextStringByIndex(K22Text *text, var index);
void    Acknex_RenderButtonDIBitsToWindow(K22Hwnd hwnd, const K22SplashDib *dib);
u32     Acknex_FindSplashControlById(K22SplashScreen **out_screen, u32 target_id);
void    Acknex_PumpPendingWindowsMessages(void);
u32     Acknex_ComputePanelAlphaMask(var alpha, const AcknexTypesCOLOR *color);
s32     Acknex_PumpWindowMessages(void);
void   *Acknex_InitVideoTextureFilter(void *mem, void *outer_unk, HRESULT *hr_out);
bool    Acknex_RegisterProgressWindowClass(K22Hinstance hinstance, s32 mode);
bool    Acknex_RegisterButtonWindowClass(K22Hinstance hinstance, s32 mode);
bool    Acknex_RegisterTextFieldWindowClass(K22Hinstance hinstance, s32 mode);
void    Acknex_DrawTextmodeImpl(const char *face_name, u32 height, u8 style_bits, void **out_font);
HGDIOBJ Acknex_CreateAndSelectGdiFont(K22Hdc hdc, HGDIOBJ *out_font, const char *font_name);

#endif /* K22_CORE_UI_PANELS_TEXT_CORE_H */
