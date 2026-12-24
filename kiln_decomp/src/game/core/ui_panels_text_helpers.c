/* Splash screen initialization, font management, UI panel definition, mouse dispatch, and main WndProc. */

#include "core/ui_panels_text_helpers.h"

#include <string.h>

static const u32 k_vk_to_scancode_table[K22_VK_SCANCODE_TABLE_LEN] = {
    0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U,
    0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U,
    0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U,
    0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U,
    0x0000U, 0x4900U, 0x5100U, 0x4F00U, 0x4700U, 0x4B00U, 0x4800U, 0x4D00U,
    0x5000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x2500U, 0x5300U, 0x0000U,
    0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U,
    0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U,
    0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U,
    0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U,
    0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U,
    0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U,
    0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U,
    0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U, 0x0000U,
    0x3B00U, 0x3C00U, 0x3D00U, 0x3E00U, 0x3F00U, 0x4000U, 0x4100U, 0x4200U,
    0x4300U, 0x4400U
};

static s32 fixed_mul_round(s32 lhs, s32 rhs)
{
    s64 product = (s64)lhs * (s64)rhs;
    u64 bits = (u64)product;

    return (s32)(bits >> 10U) + (s32)((bits >> 9U) & 1ULL);
}

static void dispatch_splash_group_callbacks(u32 group_index)
{
    K22SplashScreen *screen = (K22SplashScreen *)(uintptr_t)g_core_state_197;

    if (screen != NULL && screen->group_table != NULL) {
        K22SplashGroupNode *node = screen->group_table[group_index];
        if (node != NULL) {
            do {
                K22SplashGroupCbFn callback = (K22SplashGroupCbFn)(uintptr_t)node->reserved_00;
                K22SplashGroupNode *next_node = node->next;
                if (callback != NULL) {
                    callback(node);
                }
                node = next_node;
            } while (node != NULL);
            Acknex_PumpPendingWindowsMessages();
        }
    }
}

static LRESULT handle_engine_shutdown_message(HWND hwnd)
{
    if ((g_app_state_173 & K22_WND_FLAG_SHUTDOWN) == 0U) {
        u32 flags = (g_app_state_173 & ~K22_WND_FLAG_RUNNING) | K22_WND_FLAG_SHUTDOWN;

        if (g_render_freeze_flag != 1 && (g_app_state_173 & K22_WND_FLAG_SPLASH_OPEN) != 0U) {
            g_core_state_198 = 0U;
            g_app_state_173 = flags;
            SendMessageA((HWND)(uintptr_t)g_ren_state_35, K22_WM_SPLASH_LOG, 0U, 0);
            g_core_state_198 = 1U;
            flags = g_app_state_173;
        }
        g_app_state_173 = flags;

        if ((flags & K22_WND_FLAG_INITIALIZED) != 0U && (flags & K22_WND_FLAG_FATAL_ERR) == 0U) {
            Acknex_ShutdownEngine();
            CAudioMgr_ShutdownAudioAndInputSubsystems();
            g_app_state_173 &= ~K22_WND_FLAG_INITIALIZED;
        }

        if (g_core_state_197 != 0U && g_render_freeze_flag != 1) {
            while (*(const u8 *)&g_core_state_201 == 0U) {
                if ((*(const u8 *)&g_app_state_154 & K22_MOUSE_BTN_LEFT) != 0U) {
                    break;
                }
                if (Acknex_PumpWindowMessages() != 0) {
                    break;
                }
                Sleep(100U);
                if (g_render_freeze_flag == 1) {
                    break;
                }
            }
        }

        Acknex_DiagImpl("\nClose window");
        DestroyWindow(hwnd);
        Acknex_DiagImpl("\nClose log");
    }
    return 0;
}

static LRESULT handle_wm_command(HWND hwnd, WPARAM wparam)
{
    if (wparam == K22_SPLASH_CMD_START) {
        if ((g_app_state_173 & K22_WND_FLAG_INITIALIZED) == 0U ||
            (g_app_state_173 & K22_WND_FLAG_RUNNING) != 0U ||
            (g_app_state_173 & K22_WND_FLAG_SPLASH_OPEN) != 0U) {
            return 0;
        }
        *(u8 *)&g_core_state_200 = 1U;
        if (g_render_freeze_flag == 1) {
            Acknex_ConfigureDedicatedServerWindow();
            g_app_state_173 |= K22_WND_FLAG_SERVER;
        } else {
            if (g_core_state_197 != 0U) {
                SendMessageA((HWND)(uintptr_t)g_ren_state_35, K22_WM_SPLASH_CLOSE_NOTIFY, 0U, 0);
                Acknex_DestroySplashWindowHandles(
                    hwnd,
                    &g_core_state_193,
                    (K22SplashScreen *)(uintptr_t)g_core_state_197,
                    (s32)(g_core_state_192 & 1U),
                    0);
                g_core_state_197 = 0U;
            }
            g_core_state_198 = 0U;
        }
        g_app_state_173 |= K22_WND_FLAG_RUNNING;
        Acknex_SetKeyboardRingBufferEnabled(1);
        return 0;
    }

    if (wparam == K22_SPLASH_CMD_CANCEL) {
        *(u8 *)&g_core_state_201 = 1U;
        if ((g_app_state_173 & K22_WND_FLAG_RUNNING) != 0U) {
            return 0;
        }
        PostMessageA(hwnd, WM_CHAR, VK_ESCAPE, 0);
        if (g_core_state_199 != K22_WM_SPLASH_LOG) {
            PostMessageA(hwnd, K22_WM_SPLASH_ABORT_NOTIFY, 0U, 0);
        }
        Acknex_PumpPendingWindowsMessages();
    }
    return 0;
}

/* Loads a WDF splash resource or constructs a fallback splash dialog and registers control classes. */
u32 Acknex_InitSplashAndDefaultFont(const char *wdf_path, K22Hinstance hinstance)
{
    K22SplashRoot *existing_root = (K22SplashRoot *)(uintptr_t)g_core_state_166;
    u32 class_flags = 0U;
    bool need_fallback = true;

    if (existing_root != NULL) {
        if (existing_root->is_packed_block == 0U) {
            Acknex_FreeSplashDialogControls(existing_root);
        } else {
            Acknex_GlobalUnlockAndFree(existing_root);
        }
        g_core_state_166 = 0U;
    }

    if (Acknex_LoadAndValidateWdfFile(wdf_path, (void **)(uintptr_t)&g_core_state_166) == 0U) {
        K22SplashRoot *loaded_root = (K22SplashRoot *)(uintptr_t)g_core_state_166;
        if (loaded_root != NULL) {
            class_flags = Acknex_RelocateSplashResourcePointers(loaded_root);
            if (class_flags == 0U) {
                return 0U;
            }
            need_fallback = false;
        }
    } else if (g_core_state_166 != 0U) {
        Acknex_GlobalUnlockAndFree((void *)(uintptr_t)g_core_state_166);
        g_core_state_166 = 0U;
    }

    if (need_fallback) {
        K22SplashRoot *fallback_root = (K22SplashRoot *)Acknex_GlobalAllocLocked(0x1CU);
        K22SplashScreen *screen;
        char *title_buf;
        K22SplashShape *shape;
        K22SplashTextBoxCtrl *text_ctrl;
        K22SplashLogFontInfo *font_info;

        g_core_state_166 = (u32)(uintptr_t)fallback_root;
        memset(fallback_root, 0, 0x1CU);
        fallback_root->is_packed_block = 0U;

        screen = (K22SplashScreen *)Acknex_GlobalAllocLocked((u32)sizeof(K22SplashScreen));
        memset(screen, 0, sizeof(K22SplashScreen));
        fallback_root->screens = screen;
        screen->id = 0U;

        title_buf = (char *)Acknex_GlobalAllocLocked(11U);
        screen->name = title_buf;
        strcpy(title_buf, "A6 Engine");
        screen->active = 2U;
        screen->width = K22_SPLASH_DEFAULT_W;
        screen->height = K22_SPLASH_DEFAULT_H;
        screen->reserved_20 = ((u8)g_core_state_167 != 0U) ? 0U : K22_SPLASH_COLOR_WHITE;

        shape = (K22SplashShape *)Acknex_GlobalAllocLocked((u32)sizeof(K22SplashShape));
        memset(shape, 0, sizeof(K22SplashShape));
        screen->shapes = shape;
        shape->shape_kind = 0U;
        shape->right = K22_SPLASH_DEFAULT_W;
        shape->bottom = K22_SPLASH_DEFAULT_H;

        text_ctrl = (K22SplashTextBoxCtrl *)Acknex_GlobalAllocLocked((u32)sizeof(K22SplashTextBoxCtrl));
        memset(text_ctrl, 0, sizeof(K22SplashTextBoxCtrl));
        screen->controls_48 = (K22SplashControl48 *)text_ctrl;
        text_ctrl->left = K22_SPLASH_LOGBOX_X;
        text_ctrl->top = K22_SPLASH_LOGBOX_Y;
        text_ctrl->flags = 0U;
        text_ctrl->width = K22_SPLASH_LOGBOX_W;
        text_ctrl->height = K22_SPLASH_LOGBOX_H;
        text_ctrl->text_color = ((u8)g_core_state_167 != 0U) ? K22_SPLASH_COLOR_BYTE_MASK : 0U;
        strcpy(text_ctrl->font_name, "Arial");

        font_info = (K22SplashLogFontInfo *)Acknex_GlobalAllocLocked((u32)sizeof(K22SplashLogFontInfo));
        memset(font_info, 0, sizeof(K22SplashLogFontInfo));
        text_ctrl->font_info = font_info;
        font_info->height_a = K22_SPLASH_FONT_HEIGHT;
        font_info->height_b = K22_SPLASH_FONT_HEIGHT;

        class_flags = K22_SPLASH_FLAG_SHAPE;
    }

    if ((class_flags & K22_SPLASH_FLAG_SHAPE) != 0U) {
        Acknex_RegisterTextFieldWindowClass(hinstance, 0);
    }
    if ((class_flags & K22_SPLASH_FLAG_CTRL4C) != 0U) {
        Acknex_RegisterProgressWindowClass(hinstance, 0);
    }
    if ((class_flags & K22_SPLASH_FLAG_BUTTONS) != 0U) {
        Acknex_RegisterButtonWindowClass(hinstance, 0);
    }
    return 0U;
}

/* Releases all loaded bitmap/TrueType fonts and their D3D texture/COM resources. */
void Acknex_PurgeAllFonts(void)
{
    K22FontRuntime *font = (K22FontRuntime *)(uintptr_t)g_ren_state_47;

    while (font != NULL) {
        g_ren_state_47 = (u32)(uintptr_t)font->link.next;

        if (font->cpl == K22_FONT_TT_CPL) {
            K22IUnknown *d3dx_font = (K22IUnknown *)font->bmap.ptr;
            if (d3dx_font != NULL) {
                d3dx_font->lpVtbl->Release(d3dx_font);
            }
        } else {
            u32 *tex_slots = (u32 *)&font->bmap.d3dtex;
            s32 slot_idx;

            for (slot_idx = 0; slot_idx < K22_FONT_TEX_SLOT_COUNT; ++slot_idx) {
                if (tex_slots[slot_idx] == 0U) {
                    break;
                }
                CRenderEngine_PurgeDeviceTextures(tex_slots[slot_idx]);
                tex_slots[slot_idx] = 0U;
            }
            font->bmap.flags = (s32)((u32)font->bmap.flags & K22_FONT_BMAP_PURGE_MASK);
            if (((u32)font->bmap.flags & K22_FONT_BMAP_PIXELS_OWNED) != 0U &&
                font->bmap.pixels != NULL) {
                Acknex_StrForNumImpl(font->bmap.pixels);
                font->bmap.pixels = NULL;
            }
        }

        Acknex_StrForNumImpl(font);
        font = (K22FontRuntime *)(uintptr_t)g_ren_state_47;
    }
}

/* Posts shutdown to the main window, drains Win32 messages, and tears down audio/splash state. */
void Acknex_PumpWindowMessagesWait(void)
{
    if ((g_app_state_173 & K22_WND_FLAG_SHUTDOWN) == 0U) {
        MSG msg_buf;

        Acknex_SetKeyboardRingBufferEnabled(0);
        g_app_state_173 |= K22_WND_FLAG_SPLASH_OPEN;
        PostMessageA((HWND)(uintptr_t)g_ren_state_35, K22_WM_ENGINE_CLOSE, 0U, 0);
        while (GetMessageA(&msg_buf, NULL, 0U, 0U) != 0) {
            TranslateMessage(&msg_buf);
            DispatchMessageA(&msg_buf);
            *(MSG *)&g_core_state_195 = msg_buf;
        }
    }

    if ((g_app_state_173 & K22_WND_FLAG_FATAL_ERR) != 0U) {
        MessageBeep(0xFFFFFFFFU);
        CAcknexApp_ShowMessageBox(
            NULL,
            (const char *)(uintptr_t)g_ack_runtime,
            (const char *)&g_core_state_170,
            0x2000U);
    }

    CAudioMgr_ShutdownAudioAndInputSubsystems();
    Acknex_ReleaseSplashScreenResource();
    crt_proc_005ba4d4();
    g_ren_state_35 = 0U;
}

/* Allocates or looks up a TEXT or PANEL object and binds it to out_obj and out_alias. */
u32 Acknex_DefinePanelOrText(const char *name, s32 obj_type, void **out_obj, void **out_alias)
{
    AcknexTypesC_LINK *obj_link;
    AcknexTypesC_LINK *alias_link;

    if (out_alias == NULL || *out_alias == NULL || out_obj == NULL) {
        return 0xFFFFFFFFU;
    }

    *out_obj = NULL;
    if (*name != '\0') {
        s32 reg_status;
        K22SymEntry *sym_entry;

        g_ren_state_53 = 2U;
        reg_status = Acknex_RegisterSymbol(name, obj_type, NULL, 0);
        if (reg_status == -2) {
            return 0xFFFFFFFEU;
        }
        sym_entry = (K22SymEntry *)(uintptr_t)g_ren_state_48;
        if (sym_entry == NULL) {
            return 0xFFFFFFFFU;
        }
        *out_obj = sym_entry->obj_ptr;
        if (*out_obj != NULL) {
            if ((g_ren_state_57 & K22_SYM_REDEFINE_ALLOW_MASK) == 0U) {
                CScriptCompiler_ReportScriptError(
                    "Double definition",
                    name,
                    (s32)(intptr_t)Acknex_LookupTypeDescriptor(sym_entry->sym_type),
                    Acknex_LookupTypeDescriptor(sym_entry->sym_type),
                    "0");
                return 0xFFFFFFFFU;
            }
            obj_link = (AcknexTypesC_LINK *)(*out_obj);
            alias_link = (AcknexTypesC_LINK *)(*out_alias);
            ((K22SaveUiNode *)alias_link)->obj_type = ((K22SaveUiNode *)obj_link)->obj_type;
            alias_link->next = obj_link->next;
            alias_link->index = obj_link->index;
            alias_link->name = obj_link->name;
            return 0U;
        }
    }

    if (obj_type == K22_UI_TYPE_TEXT_OBJ) {
        *out_obj = Acknex_AllocZeroMemory(K22_TEXT_ALLOC_BYTES);
        g_core_state_95 += 1U;
        ((AcknexTypesC_LINK *)(*out_obj))->index = (s32)(g_core_state_95 | K22_TEXT_HANDLE_TAG);
    } else if (obj_type == K22_UI_TYPE_PANEL_OBJ) {
        *out_obj = Acknex_AllocZeroMemory(K22_PANEL_ALLOC_BYTES);
        g_core_state_95 += 1U;
        ((AcknexTypesC_LINK *)(*out_obj))->index = (s32)(g_core_state_95 | K22_PANEL_HANDLE_TAG);
    }

    obj_link = (AcknexTypesC_LINK *)(*out_obj);
    obj_link->next = (AcknexTypesC_LINK *)(uintptr_t)g_ent_state_21;
    g_ent_state_21 = (u32)(uintptr_t)obj_link;

    if (*name != '\0') {
        K22SymEntry *sym_entry = (K22SymEntry *)(uintptr_t)g_ren_state_48;
        sym_entry->obj_ptr = obj_link;
        obj_link->name = sym_entry->name;
    }
    ((K22SaveUiNode *)obj_link)->obj_type = obj_type;

    alias_link = (AcknexTypesC_LINK *)(*out_alias);
    ((K22SaveUiNode *)alias_link)->obj_type = ((K22SaveUiNode *)obj_link)->obj_type;
    alias_link->next = obj_link->next;
    alias_link->index = obj_link->index;
    alias_link->name = obj_link->name;
    return 0U;
}

/* Registers and initializes a bitmap grid font or TrueType font asset. */
K22FontRuntime *Acknex_CreateBitmapFontAsset(const char *source_name, const char *symbol_name, s32 char_width, s32 char_height)
{
    K22SymEntry *sym_entry;
    K22FontRuntime *font;

    g_ren_state_53 = 2U;
    if (Acknex_RegisterSymbol(symbol_name, 7, NULL, 0) == -2 || g_ren_state_48 == 0U) {
        return NULL;
    }

    sym_entry = (K22SymEntry *)(uintptr_t)g_ren_state_48;
    font = (K22FontRuntime *)sym_entry->obj_ptr;
    if (font == NULL) {
        font = (K22FontRuntime *)Acknex_AllocZeroMemory((u32)sizeof(K22FontRuntime));
        if (font == NULL) {
            return NULL;
        }
        if (g_ren_state_47 == 0U) {
            font->link.index = K22_FONT_HANDLE_BASE;
        } else {
            const K22FontRuntime *head = (const K22FontRuntime *)(uintptr_t)g_ren_state_47;
            font->link.index = head->link.index + 1;
        }
        font->link.next = (AcknexTypesC_LINK *)(uintptr_t)g_ren_state_47;
        g_ren_state_47 = (u32)(uintptr_t)font;
        sym_entry->obj_ptr = font;
        font->link.name = sym_entry->name;
    } else if ((g_ren_state_57 & K22_SYM_REDEFINE_ALLOW_MASK) == 0U) {
        CScriptCompiler_ReportScriptError(
            "Double definition",
            symbol_name,
            (s32)(intptr_t)Acknex_LookupTypeDescriptor(sym_entry->sym_type),
            Acknex_LookupTypeDescriptor(sym_entry->sym_type),
            "167");
        return NULL;
    }

    if ((g_ren_state_57 & K22_SYM_SKIP_INIT_MASK) != 0U) {
        return font;
    }

    font->dx = char_width;
    font->dy = char_height;
    g_ren_state_53 = 3U;
    g_ren_state_1 = 1U;

    if (char_width < K22_FONT_MIN_TT_DX) {
        CAssetLoader_CopyStringBounded(font->face_name, source_name, K22_FONT_FACE_BUF_LEN);
        font->cpl = K22_FONT_TT_CPL;
        return font;
    }

    CAssetLoader_LoadBmapRegionFromImageFile(&font->bmap, source_name, 0, 0, 0, 0);
    font->cpl = font->bmap.width / char_width;
    if (char_width < 1 || (font->bmap.width % char_width) != 0 ||
        char_height < 1 || (font->bmap.height % char_height) != 0) {
        CScriptCompiler_ReportScriptError("Range over/underrun", "odd font size", 0, NULL, "164");
        return NULL;
    }

    font->num = (font->bmap.height * font->bmap.width) / (char_width * char_height);
    if (font->num > K22_FONT_MAX_CHARS) {
        CScriptCompiler_ReportScriptError("Range over/underrun", "> 256 chars", 0, NULL, "166");
        return NULL;
    }
    return font;
}

/* Main Win32 window procedure handling splash lifecycle, keyboard/mouse input, and shutdown. */
LRESULT CALLBACK Acknex_MainEngineWindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
{
    u8 *key_down = (u8 *)&g_app_state_51;
    u8 *key_edge = (u8 *)&g_app_state_57;
    u32 *key_ring = &g_app_state_167;
    u8 *mouse_buttons = (u8 *)&g_app_state_154;
    u16 *mouse_press_counts = (u16 *)&g_app_state_156;
    HWND *splash_hwnds = (HWND *)&g_core_state_193;

    if (g_core_state_58 != 0U) {
        K22WndProcHookFn hook_fn = (K22WndProcHookFn)(uintptr_t)g_core_state_58;
        s32 hook_result = hook_fn(msg, (u32)wparam, (s32)lparam);
        if (hook_result != 0) {
            return (LRESULT)hook_result;
        }
    }

    if (msg == K22_WM_TIMER_ACTIVATE) {
        Acknex_UpdateWindowActivationFlags();
        return 0;
    }

    if (msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN) {
        u32 scancode = ((u32)lparam >> 16U) & K22_KEY_SCANCODE_MASK;
        if (key_down[scancode] == 0U) {
            key_edge[scancode] = 1U;
            g_app_state_176 = scancode;
        }
        key_down[scancode] = 1U;
        if (g_app_state_166 == 0U &&
            (u32)wparam < K22_VK_SCANCODE_TABLE_LEN &&
            k_vk_to_scancode_table[wparam] != 0U) {
            key_ring[g_app_state_169] = k_vk_to_scancode_table[wparam];
            g_app_state_169 = (g_app_state_169 + 1U) & K22_KEY_RING_MASK;
        }
        return 0;
    }

    if (msg == WM_KEYUP || msg == WM_SYSKEYUP) {
        key_down[((u32)lparam >> 16U) & K22_KEY_SCANCODE_MASK] = 0U;
        return 0;
    }

    if (msg == WM_CHAR || msg == WM_SYSCHAR) {
        key_ring[g_app_state_169] = (u32)wparam & 0xFFU;
        g_app_state_169 = (g_app_state_169 + 1U) & K22_KEY_RING_MASK;
        if ((g_app_state_173 & K22_WND_FLAG_RUNNING) == 0U && wparam == VK_ESCAPE) {
            *(u8 *)&g_core_state_201 = 1U;
        }
        return 0;
    }

    switch (msg) {
    case WM_CREATE:
        Acknex_InitScreenMetricsAndTitle(hwnd);
        break;
    case WM_DESTROY:
        SendMessageA(hwnd, WM_CHAR, VK_SPACE, 0);
        g_app_state_173 &= ~K22_WND_FLAG_RUNNING;
        if (g_core_state_197 != 0U) {
            SendMessageA((HWND)(uintptr_t)g_ren_state_35, K22_WM_SPLASH_CLOSE_NOTIFY, 0U, 0);
            Acknex_DestroySplashWindowHandles(
                hwnd,
                &g_core_state_193,
                (K22SplashScreen *)(uintptr_t)g_core_state_197,
                1,
                0);
        }
        g_app_state_173 |= K22_WND_FLAG_SHUTDOWN;
        g_ren_state_35 = 0U;
        PostQuitMessage(0);
        return 0;
    case WM_MOVE:
        CAcknexApp_SetDeviceGamma((u32)(uintptr_t)hwnd);
        break;
    case WM_SIZE:
        if (g_core_state_198 != 0U) {
            Acknex_PositionAndSizeWindow(
                hwnd,
                (s32)(u16)g_core_state_179,
                (s32)(u16)g_core_state_180,
                0,
                0);
            CAcknexApp_SetDeviceGamma((u32)(uintptr_t)hwnd);
            return 0;
        }
        CAcknexApp_SetDeviceGamma((u32)(uintptr_t)hwnd);
        break;
    case WM_PAINT: {
        PAINTSTRUCT paint_struct;
        HDC hdc = BeginPaint(hwnd, &paint_struct);
        if (g_core_state_197 != 0U) {
            Acknex_PaintStartupSplashWindowGdi(
                hdc,
                &paint_struct,
                (K22SplashScreen *)(uintptr_t)g_core_state_197);
        }
        EndPaint(hwnd, &paint_struct);
        return 0;
    }
    case WM_CLOSE:
        if ((g_app_state_173 & K22_WND_FLAG_RUNNING) == 0U) {
            PostMessageA(hwnd, WM_CHAR, VK_ESCAPE, 0);
            return 0;
        }
        g_app_state_173 |= K22_WND_FLAG_CLOSE_REQ;
        return 0;
    case WM_ACTIVATEAPP:
        if (Acknex_OnWindowActivationChangeMouse(hwnd, (u32)wparam) != 0) {
            return 0;
        }
        break;
    case WM_SETCURSOR:
        CAcknexApp_UpdateSystemCursor();
        return 1;
    case WM_COMMAND:
        return handle_wm_command(hwnd, wparam);
    case WM_MOUSEMOVE:
        CAcknexApp_UpdateHardwareCursor();
        return 0;
    case WM_LBUTTONDOWN:
        *mouse_buttons |= K22_MOUSE_BTN_LEFT;
        mouse_press_counts[0] += 1U;
        return 0;
    case WM_LBUTTONUP:
        *mouse_buttons &= (u8)(~K22_MOUSE_BTN_LEFT);
        return 0;
    case WM_RBUTTONDOWN:
        *mouse_buttons |= K22_MOUSE_BTN_RIGHT;
        mouse_press_counts[1] += 1U;
        return 0;
    case WM_RBUTTONUP:
        *mouse_buttons &= (u8)(~K22_MOUSE_BTN_RIGHT);
        return 0;
    case WM_MBUTTONDOWN:
        *mouse_buttons |= K22_MOUSE_BTN_MID;
        mouse_press_counts[2] += 1U;
        return 0;
    case WM_MBUTTONUP:
        *mouse_buttons &= (u8)(~K22_MOUSE_BTN_MID);
        return 0;
    case WM_HOTKEY:
        return 0;
    case K22_WM_SPLASH_GRP1:
        dispatch_splash_group_callbacks(1U);
        return 0;
    case K22_WM_SPLASH_GRP2:
        dispatch_splash_group_callbacks(2U);
        return 0;
    case K22_WM_SPLASH_GRP3:
        dispatch_splash_group_callbacks(3U);
        return 0;
    case K22_WM_PROGRESS_TICK:
        if (g_core_state_194 != 0U) {
            SendMessageA((HWND)(uintptr_t)g_core_state_194, K22_WM_SPLASH_STEP, 1U, 0);
        }
        g_core_state_202 += 1U;
        Acknex_PumpPendingWindowsMessages();
        return 0;
    case K22_WM_ENGINE_INIT:
        g_core_state_202 = 0U;
        if (Acknex_InitializeEngineAndCompileScripts() == 0 || *(const u8 *)&g_core_state_201 != 0U) {
            g_app_state_173 &= ~K22_WND_FLAG_INITIALIZED;
            if (*(const u8 *)&g_core_state_201 == 0U) {
                PostMessageA(hwnd, WM_CHAR, VK_SPACE, 0);
                PostMessageA(hwnd, K22_WM_SPLASH_FAIL_NOTIFY, 0U, 0);
                Acknex_PumpPendingWindowsMessages();
                Acknex_FatalErrorAbort(K22_ERR_INIT_SCRIPTS_FAIL, 0U, 0U);
                *(u8 *)&g_core_state_201 = 1U;
                PostMessageA(hwnd, K22_WM_ENGINE_CLOSE, 0U, 0);
                return 0;
            }
            Acknex_FatalErrorAbort(K22_ERR_INIT_ABORTED, 0U, 0U);
            PostMessageA(hwnd, K22_WM_ENGINE_CLOSE, 0U, 0);
            return 0;
        }
        g_app_state_173 |= K22_WND_FLAG_INITIALIZED;
        Acknex_SendLogMessage("\n%d objects", g_core_state_202);
        SendMessageA((HWND)(uintptr_t)g_ren_state_35, K22_WM_SPLASH_READY, 0U, 0);
        if (g_core_state_193 == 0U) {
            PostMessageA(hwnd, WM_COMMAND, K22_SPLASH_CMD_START, 0);
            return 0;
        }
        EnableWindow((HWND)(uintptr_t)g_core_state_193, TRUE);
        return 0;
    case K22_WM_NOOP_1506:
    case K22_WM_NOOP_150B:
        return 0;
    case K22_WM_ENGINE_ABORT:
        g_app_state_173 |= K22_WND_FLAG_FATAL_ERR;
        *(u8 *)&g_core_state_201 = 1U;
        return handle_engine_shutdown_message(hwnd);
    case K22_WM_ENGINE_CLOSE:
        return handle_engine_shutdown_message(hwnd);
    case K22_WM_SPLASH_STARTUP:
        *(u8 *)&g_core_state_200 = 0U;
        *(u8 *)&g_core_state_201 = 0U;
        Acknex_FindSplashControlById((K22SplashScreen **)(uintptr_t)&g_core_state_197, 0U);
        if (g_core_state_197 != 0U) {
            Acknex_CreateStartupAndLogChildControls(
                (K22Hinstance)(uintptr_t)g_aud_state_53,
                hwnd,
                &g_core_state_193,
                (K22SplashScreen *)(uintptr_t)g_core_state_197,
                (void *)&g_core_state_178);
        }
        SendMessageA((HWND)(uintptr_t)g_ren_state_35, K22_WM_SPLASH_SHOW, 0U, 0);
        Acknex_PumpPendingWindowsMessages();
        g_core_state_198 = 1U;
        PostMessageA((HWND)(uintptr_t)g_ren_state_35, K22_WM_ENGINE_INIT, 0U, 0);
        return 0;
    case K22_WM_SPLASH_LOG:
        if (g_core_state_199 != K22_WM_SPLASH_LOG) {
            g_core_state_199 = K22_WM_SPLASH_LOG;
            if (g_core_state_197 != 0U) {
                Acknex_DestroySplashWindowHandles(
                    hwnd,
                    &g_core_state_193,
                    (K22SplashScreen *)(uintptr_t)g_core_state_197,
                    1,
                    0);
            }
            Acknex_FlushKeyboardRingBuffer();
            *(u8 *)&g_core_state_200 = 0U;
            *(u8 *)&g_core_state_201 = 0U;
            Acknex_FindSplashControlById((K22SplashScreen **)(uintptr_t)&g_core_state_197, 1U);
            if (g_core_state_197 == 0U) {
                *(u8 *)&g_core_state_201 = 1U;
            } else {
                Acknex_CreateStartupAndLogChildControls(
                    (K22Hinstance)(uintptr_t)g_aud_state_53,
                    hwnd,
                    &g_core_state_193,
                    (K22SplashScreen *)(uintptr_t)g_core_state_197,
                    (void *)&g_core_state_178);
            }
            SendMessageA((HWND)(uintptr_t)g_ren_state_35, K22_WM_SPLASH_SHOW, 0U, 0);
            Acknex_PumpPendingWindowsMessages();
            return 0;
        }
        break;
    case K22_WM_CTRL_SLOT_2:
    case K22_WM_CTRL_SLOT_3:
    case K22_WM_CTRL_SLOT_4:
    case K22_WM_CTRL_SLOT_5: {
        u32 ctrl_slot = msg - K22_WM_CTRL_MSG_BASE;
        if (splash_hwnds[ctrl_slot] != NULL) {
            SendMessageA(splash_hwnds[ctrl_slot], K22_WM_SPLASH_PROGRESS_VAL, wparam, lparam);
        }
        return 0;
    }
    case K22_WM_SPLASH_SHOW:
        dispatch_splash_group_callbacks(0U);
        return 0;
    case K22_WM_SPLASH_GRP4:
    case K22_WM_SPLASH_READY:
    case K22_WM_SPLASH_CLOSE_NOTIFY:
    case K22_WM_SPLASH_FAIL_NOTIFY:
    case K22_WM_SPLASH_ABORT_NOTIFY:
        dispatch_splash_group_callbacks((msg - K22_WM_SPLASH_GRP4) + 4U);
        return 0;
    case K22_WM_DSHOW_NOTIFY:
        Acknex_ProcessDirectShowEvents();
        return 0;
    default:
        break;
    }

    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

/* Drains queued Win32 messages while running and executes the main engine frame loop. */
u32 Acknex_PumpWindowMessagesPeek(void)
{
    if ((g_app_state_173 & K22_WND_FLAG_RUNNING) != 0U) {
        MSG msg_buf;

        do {
            if (PeekMessageA(&msg_buf, NULL, 0U, 0U, PM_NOREMOVE) == 0 ||
                GetMessageA(&msg_buf, NULL, 0U, 0U) == 0) {
                break;
            }
            TranslateMessage(&msg_buf);
            DispatchMessageA(&msg_buf);
            *(MSG *)&g_core_state_195 = msg_buf;
        } while ((g_app_state_173 & K22_WND_FLAG_RUNNING) != 0U);

        if ((g_app_state_173 & K22_WND_FLAG_RUNNING) != 0U) {
            Acknex_RunEngineFrameAndStarterLoop();
            return 1U;
        }
    }
    return 0U;
}

/* Updates mouse button edges, hit-tests active UI panels, and dispatches mouse click/hover events. */
void Acknex_UpdateMouseButtonsAndDispatchEvents(void)
{
    u8 mouse_buttons = (u8)g_app_state_89;
    K22Panel *panel;
    K22Panel *hovered_panel;
    K22Panel *prev_hovered_panel;

    g_app_state_18 = 0U;
    g_app_state_17 = 0U;

    if (g_app_state_26 == 0U) {
        if ((mouse_buttons & K22_MOUSE_BTN_LEFT) != 0U) {
            g_app_state_17 = 1U;
        }
    } else if (g_scr_state_170 == 0U) {
        g_app_state_17 = 2U;
    }

    if (g_app_state_27 == 0U) {
        if ((mouse_buttons & K22_MOUSE_BTN_RIGHT) != 0U) {
            g_app_state_18 = 1U;
        }
    } else if (g_scr_state_171 == 0U) {
        g_app_state_18 = 2U;
    }

    g_app_state_27 = g_scr_state_171;
    g_app_state_26 = g_scr_state_170;
    g_app_state_24 = g_app_state_25;
    g_app_state_25 = 0U;

    panel = (K22Panel *)(uintptr_t)g_ent_state_21;
    if (panel != NULL) {
        do {
            K22Panel *next_panel = (K22Panel *)panel->base.link.next;
            if (panel->base.type == K22_UI_TYPE_PANEL_OBJ &&
                (panel->base.flags & K22_PANEL_ACTIVE_MASK) != 0) {
                s32 hit_h = fixed_mul_round(panel->base.size_x, panel->base.scale_y);
                s32 hit_w = fixed_mul_round(panel->base.size_y, panel->base.scale_x);
                s32 off_y = fixed_mul_round(panel->offset_y, panel->base.scale_y);
                s32 off_x = fixed_mul_round(panel->offset_x, panel->base.scale_x);
                s32 left = panel->base.pos_x + off_x;
                s32 top = panel->base.pos_y + off_y;
                s32 cursor_x = (s32)g_app_state_19;
                s32 cursor_y = (s32)g_app_state_20;

                if (cursor_x >= left && cursor_x <= left + hit_w &&
                    cursor_y >= top && cursor_y <= top + hit_h) {
                    g_app_state_25 = (u32)(uintptr_t)panel;
                }
            }
            panel = next_panel;
        } while (panel != NULL);

        hovered_panel = (K22Panel *)(uintptr_t)g_app_state_25;
        if (hovered_panel != NULL) {
            if (hovered_panel->reserved_6c != 0U) {
                g_app_state_22 = hovered_panel->reserved_6c;
            }
            if (Acknex_ProcessPanelMouseHitAndCallbacks(hovered_panel) != 0U) {
                return;
            }
        }
    }

    prev_hovered_panel = (K22Panel *)(uintptr_t)g_app_state_24;
    hovered_panel = (K22Panel *)(uintptr_t)g_app_state_25;
    if (prev_hovered_panel != NULL && prev_hovered_panel != hovered_panel) {
        Acknex_ProcessPanelMouseHitAndCallbacks(prev_hovered_panel);
    }

    if (*g_ack_enable_mouse != 0 && *g_ack_mouse_valid != 0) {
        AcknexTypesENTITY *prev_picked = (AcknexTypesENTITY *)(uintptr_t)g_app_state_21;

        if (g_mouse_picked_entity != prev_picked) {
            if (prev_picked != NULL && (prev_picked->emask & K22_MOUSE_EVENT_LEAVE) != 0) {
                CCScriptVM_TriggerEntityEventWithContext(
                    prev_picked->event,
                    (s32)(uintptr_t)prev_picked,
                    0,
                    0x4400);
            }
            if (g_mouse_picked_entity != NULL &&
                (g_mouse_picked_entity->emask & K22_MOUSE_EVENT_ENTER) != 0) {
                CCScriptVM_TriggerEntityEventWithContext(
                    g_mouse_picked_entity->event,
                    (s32)(uintptr_t)g_mouse_picked_entity,
                    0,
                    0x4000);
            }
            g_app_state_21 = (u32)(uintptr_t)g_mouse_picked_entity;
        }

        if (g_app_state_17 == 1U) {
            g_bsp_state_5 = 0U;
            g_bsp_state_4 = 0U;
            hovered_panel = (K22Panel *)(uintptr_t)g_app_state_25;
            if (hovered_panel != NULL &&
                hovered_panel->reserved_48 != 0U &&
                hovered_panel->base.bmap != NULL) {
                CCScriptVM_InvokeScriptCallbackWithOneArg(
                    (void *)(uintptr_t)hovered_panel->reserved_48,
                    (s32)(uintptr_t)hovered_panel);
            } else if (g_mouse_picked_entity != NULL &&
                       (g_mouse_picked_entity->emask & K22_MOUSE_EVENT_CLICK) != 0) {
                CCScriptVM_TriggerEntityEventWithContext(
                    g_mouse_picked_entity->event,
                    (s32)(uintptr_t)g_mouse_picked_entity,
                    0,
                    0x4800);
            } else {
                CCScriptVM_ExecuteFunction(g_scr_state_85);
            }
        }

        if (g_app_state_18 == 1U &&
            g_mouse_picked_entity != NULL &&
            (g_mouse_picked_entity->emask & K22_MOUSE_EVENT_RCLICK) != 0) {
            CCScriptVM_TriggerEntityEventWithContext(
                g_mouse_picked_entity->event,
                (s32)(uintptr_t)g_mouse_picked_entity,
                0,
                0x4C00);
        }
    }
}
