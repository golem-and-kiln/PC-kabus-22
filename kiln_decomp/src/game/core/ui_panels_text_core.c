/* Core UI overlay state, GDI/D3DX font helpers, splash window registration, message pumping, and DirectShow texture filter init. */

#include "core/ui_panels_text_core.h"
#include "types/win32_compat.h"
#include <string.h>

static const GUID k_clsid_video_texture_renderer = {
    0x32B62CE4U, 0x4B6AU, 0x4DD5U, { 0x98U, 0x40U, 0x9FU, 0x52U, 0xBFU, 0xCCU, 0x34U, 0x9EU }
};

static const void *const s_video_renderer_base_vtbl[6] = {
    NULL,
    (const void *)(uintptr_t)mw_proc_005817f0,
    NULL,
    (const void *)(uintptr_t)CAudioMgr_ScalarDeletingDtor_VideoRendererFilter,
    NULL,
    NULL
};

static const void *const s_video_renderer_filter_vtbl[6] = {
    NULL,
    (const void *)(uintptr_t)mw_proc_0057e520,
    (const void *)(uintptr_t)mw_proc_0057e530,
    NULL,
    NULL,
    NULL
};

static const void *const s_video_renderer_pin_setup_vtbl[6] = {
    NULL, NULL, NULL, NULL, NULL, NULL
};

static const void *const s_video_renderer_qual_prop_vtbl[6] = {
    NULL,
    NULL,
    NULL,
    (const void *)(uintptr_t)mw_proc_0057e000,
    (const void *)(uintptr_t)mw_proc_0057e040,
    (const void *)(uintptr_t)mw_proc_0057e080
};

static const void *const s_video_renderer_quality_ctrl_vtbl[6] = {
    NULL, NULL, NULL, NULL, NULL, NULL
};

static LRESULT CALLBACK progress_control_wnd_proc(
    HWND hwnd,
    UINT msg,
    WPARAM wparam,
    LPARAM lparam)
{
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

static LRESULT CALLBACK text_field_control_wnd_proc(
    HWND hwnd,
    UINT msg,
    WPARAM wparam,
    LPARAM lparam)
{
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

static bool register_splash_control_class(
    K22Hinstance hinstance,
    s32 mode,
    WNDPROC wnd_proc,
    const char *class_name)
{
    WNDCLASSA wnd_class;

    if (mode == 0) {
        GetStockObject(WHITE_BRUSH);
    }
    wnd_class.style = K22_WNDCLASS_STYLE_CONTROL;
    wnd_class.lpfnWndProc = wnd_proc;
    wnd_class.cbClsExtra = 0;
    wnd_class.cbWndExtra = K22_WND_EXTRA_PTR_BYTES;
    wnd_class.hInstance = (HINSTANCE)hinstance;
    wnd_class.hIcon = NULL;
    wnd_class.hCursor = LoadCursorA(NULL, (LPCSTR)(uintptr_t)K22_IDC_ARROW_ID);
    wnd_class.hbrBackground = NULL;
    wnd_class.lpszMenuName = NULL;
    wnd_class.lpszClassName = class_name;
    return RegisterClassA(&wnd_class) != 0;
}

/* Clears the mouse-picked overlay entity and active panel widget pointers. */
void Acknex_ResetTextOverlayState(void)
{
    g_mouse_picked_entity = NULL;
    g_app_state_21 = 0U;
}

/* Hides a Win32 window without changing its position, size, or Z-order. */
void Acknex_HideWindowNoResize(K22Hwnd hwnd)
{
    SetWindowPos((HWND)hwnd, NULL, 0, 0, 0, 0, K22_SWP_HIDE_NO_MOVE_SIZE);
}

/* Counts newline-delimited lines in a STRING object and stores the count in ext_state. */
void Acknex_CountTextLines(AcknexTypesSTRING *str_obj)
{
    K22ScriptStringObj *ext_str = (K22ScriptStringObj *)str_obj;
    const char *cursor = ext_str->base.chars;

    ext_str->ext_state = 1;
    while (*cursor != '\0') {
        char cur_char = *cursor;

        cursor += 1;
        if (cur_char == '\n') {
            ext_str->ext_state += 1;
        }
    }
}

/* Clears deferred DirectInput reacquire or active window input bits on focus transitions. */
void Acknex_UpdateWindowActivationFlags(void)
{
    if ((g_aud_state_23 & K22_INPUT_NO_AUTO_ACQUIRE_BIT) != 0U) {
        if ((g_aud_state_23 & K22_INPUT_DEFER_CLEAR_BIT) != 0U) {
            g_aud_state_23 &= ~K22_INPUT_DEFER_CLEAR_BIT;
            return;
        }
        g_aud_state_23 &= ~K22_INPUT_ACTIVE_BIT;
    }
}

/* Updates the Win32 GWL_STYLE bits of hwnd via (style & clear_mask) | set_mask. */
u32 Acknex_ModifyWindowStyleFlags(K22Hwnd hwnd, u32 clear_mask, u32 set_mask)
{
    u32 style = (u32)GetWindowLongA((HWND)hwnd, GWL_STYLE);

    SetWindowLongA((HWND)hwnd, GWL_STYLE, (LONG)((style & clear_mask) | set_mask));
    return 1U;
}

/* Prepends a texture/stream descriptor node to *list_head with a sequential handle and type tag. */
void Acknex_InsertTextureDescriptor(void *node, void **list_head, u32 type_tag)
{
    K22TextureNode *entry = (K22TextureNode *)node;
    K22TextureNode **head = (K22TextureNode **)list_head;

    if (*head == NULL) {
        entry->reserved_00 = type_tag + 1U;
    } else {
        entry->reserved_00 = ((*head)->reserved_00 & K22_TEX_HANDLE_INDEX_MASK) + 1U + type_tag;
    }
    entry->next = *head;
    *head = entry;
}

/* Selects a 1-based string entry inside a TEXT object by fixed-point var index. */
void Acknex_SelectTextStringByIndex(K22Text *text, var index)
{
    if (text != NULL &&
        text->strings_array != NULL &&
        (index >> ACK_FIXED_SHIFT) <= text->length &&
        index >= ACK_FIXED_SCALE) {
        text->index = index;
        text->active_string = text->strings_array[(index >> ACK_FIXED_SHIFT) - 1];
    }
}

/* Blits a splash button DIB onto hwnd using SetDIBitsToDevice. */
void Acknex_RenderButtonDIBitsToWindow(K22Hwnd hwnd, const K22SplashDib *dib)
{
    const K22ButtonDibDesc *btn_dib = (const K22ButtonDibDesc *)(const void *)dib;
    HDC hdc = GetDC((HWND)hwnd);

    SetStretchBltMode(hdc, COLORONCOLOR);
    SetDIBitsToDevice(
        hdc,
        0,
        0,
        (DWORD)btn_dib->width,
        (DWORD)btn_dib->height,
        0,
        0,
        0U,
        (UINT)btn_dib->height,
        btn_dib->bits,
        btn_dib->bmi,
        DIB_RGB_COLORS);
    ReleaseDC((HWND)hwnd, hdc);
}

/* Searches the active splash screen list for target_id; returns 0 on match or 8 if not found. */
u32 Acknex_FindSplashControlById(K22SplashScreen **out_screen, u32 target_id)
{
    K22SplashRoot *root = (K22SplashRoot *)(uintptr_t)g_core_state_166;
    K22SplashScreen *screen;

    *out_screen = NULL;
    if (root == NULL) {
        return K22_SPLASH_CTRL_NOT_FOUND;
    }

    screen = root->screens;
    *out_screen = screen;
    while (screen != NULL) {
        K22SplashScreen *next_screen;

        if ((screen->id & K22_SPLASH_TYPE_MASK) == target_id) {
            return 0U;
        }
        next_screen = screen->next;
        screen = next_screen;
        *out_screen = next_screen;
    }
    return K22_SPLASH_CTRL_NOT_FOUND;
}

/* Drains all queued Win32 messages while the engine message-pump active flag is set. */
void Acknex_PumpPendingWindowsMessages(void)
{
    MSG *msg = (MSG *)(void *)&g_core_state_203;

    while (g_ren_state_35 != 0U && PeekMessageA(msg, NULL, 0U, 0U, PM_REMOVE) != 0) {
        TranslateMessage(msg);
        DispatchMessageA(msg);
    }
}

/* Converts a 0..100 fixed-point alpha to an ARGB alpha mask and optionally packs color into g_core_state_77. */
u32 Acknex_ComputePanelAlphaMask(var alpha, const AcknexTypesCOLOR *color)
{
    s32 clamped_alpha = (alpha < 0) ? 0 : alpha;
    s64 scaled = (s64)clamped_alpha * K22_ALPHA_SCALE_FIXED;
    s32 round_bit = (s32)((((u64)scaled >> 9) & 1ULL) != 0ULL);
    u32 alpha_byte = (u32)(((s32)(scaled >> 10) + round_bit) >> 10);

    if (alpha_byte > K22_ALPHA_BYTE_MAX) {
        alpha_byte = K22_ALPHA_BYTE_MAX;
    }
    if (color != NULL) {
        AcknexTypesVECTOR color_vec;
        s32 packed_rgb;

        color_vec.x = color->blue;
        color_vec.y = color->green;
        color_vec.z = color->red;
        packed_rgb = AcknexApi_PixelForVec(&color_vec, 0, K22_PIXFMT_888_VAR);
        g_core_state_77 = (u32)packed_rgb | (alpha_byte << K22_ALPHA_SHIFT_BITS);
    }
    return alpha_byte << K22_ALPHA_SHIFT_BITS;
}

/* Pumps one queued Win32 message or returns a pending splash ring-buffer command code. */
s32 Acknex_PumpWindowMessages(void)
{
    MSG *msg = (MSG *)(void *)&g_core_state_163;

    if (g_app_state_166 != 0U) {
        return 1;
    }
    if (g_app_state_168 != g_app_state_169) {
        const s32 *cmd_ring = (const s32 *)(const void *)&g_app_state_167;
        return cmd_ring[g_app_state_168];
    }
    if (PeekMessageA(msg, NULL, 0U, 0U, PM_NOREMOVE) != 0) {
        if (GetMessageA(msg, NULL, 0U, 0U) != 0) {
            TranslateMessage(msg);
            DispatchMessageA(msg);
        }
    }
    return 0;
}

/* Initializes the DirectShow CBaseVideoRenderer subclass vtables and texture state fields. */
void *Acknex_InitVideoTextureFilter(void *mem, void *outer_unk, HRESULT *hr_out)
{
    K22TextureRendererInit *renderer = (K22TextureRendererInit *)mem;

    mw_proc_0057f300(renderer, &k_clsid_video_texture_renderer, NULL, outer_unk, hr_out);
    renderer->vtable_base = s_video_renderer_base_vtbl;
    renderer->vtable_filter = s_video_renderer_filter_vtbl;
    renderer->vtable_pin_setup = s_video_renderer_pin_setup_vtbl;
    renderer->vtable_qual_prop = s_video_renderer_qual_prop_vtbl;
    renderer->vtable_quality_ctrl = s_video_renderer_quality_ctrl_vtbl;
    *hr_out = S_OK;
    renderer->target_texture = NULL;
    renderer->last_frame_tick = 0U;
    renderer->sample_end_time = 0;
    return renderer;
}

/* Registers the custom splash progress-bar window class (class_WrProgress). */
bool Acknex_RegisterProgressWindowClass(K22Hinstance hinstance, s32 mode)
{
    return register_splash_control_class(
        hinstance,
        mode,
        progress_control_wnd_proc,
        "class_WrProgress");
}

/* Registers the custom splash bitmap-button window class (class_WrBtn4). */
bool Acknex_RegisterButtonWindowClass(K22Hinstance hinstance, s32 mode)
{
    return register_splash_control_class(
        hinstance,
        mode,
        Acknex_CustomButtonControlWndProc,
        "class_WrBtn4");
}

/* Registers the custom splash text-field window class (class_WrTextF). */
bool Acknex_RegisterTextFieldWindowClass(K22Hinstance hinstance, s32 mode)
{
    return register_splash_control_class(
        hinstance,
        mode,
        text_field_control_wnd_proc,
        "class_WrTextF");
}

/* Creates (or recreates) an ID3DXFont from face_name, pixel height, and bold/italic flags. */
void Acknex_DrawTextmodeImpl(const char *face_name, u32 height, u8 style_bits, void **out_font)
{
    K22D3dxFontDescA font_desc;
    K22D3dxFontCom **font_slot;

    memset(&font_desc, 0, sizeof(font_desc));
    font_desc.height = (s32)height;
    if ((style_bits & 1U) != 0U) {
        font_desc.weight = K22_D3DX_FONT_BOLD_WEIGHT;
    }
    if ((style_bits & 2U) != 0U) {
        font_desc.italic = 1;
    }
    font_desc.char_set = K22_D3DX_FONT_DEFAULT_CHARSET;
    font_desc.pitch_and_family = K22_D3DX_FONT_DEFAULT_PITCH;
    strncpy(font_desc.face_name, face_name, sizeof(font_desc.face_name) - 1U);

    font_slot = (out_font != NULL)
        ? (K22D3dxFontCom **)out_font
        : (K22D3dxFontCom **)(void *)&g_ren_state_78;

    if (*font_slot != NULL) {
        (*font_slot)->lpVtbl->Release(*font_slot);
        *font_slot = NULL;
    }
    mw_proc_0048355d((void *)(uintptr_t)g_ren_state_72, &font_desc, font_slot);
}

/* Lazily creates an 8-pt GDI font from font_name (falling back to SYSTEM_FONT) and selects it into hdc. */
HGDIOBJ Acknex_CreateAndSelectGdiFont(K22Hdc hdc, HGDIOBJ *out_font, const char *font_name)
{
    HGDIOBJ font_obj = *out_font;

    if (font_obj == NULL) {
        if (font_name != NULL && font_name[0] != '\0') {
            LOGFONTA log_font;

            memset(&log_font, 0, sizeof(log_font));
            log_font.lfHeight = -MulDiv(
                K22_GDI_FONT_PT_SIZE,
                GetDeviceCaps((HDC)hdc, LOGPIXELSY),
                K22_GDI_FONT_DPI_DIV);
            log_font.lfWeight = FW_NORMAL;
            strcpy(log_font.lfFaceName, font_name);
            *out_font = (HGDIOBJ)CreateFontIndirectA(&log_font);
        }
        font_obj = *out_font;
        if (font_obj == NULL) {
            font_obj = GetStockObject(K22_GDI_SYSTEM_FONT_ID);
        }
    }
    return SelectObject((HDC)hdc, font_obj);
}
