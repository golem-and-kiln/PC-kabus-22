/* Core UI panel layout/rendering, splash GDI/resource lifecycle, console output, and text search. */

#include "core/ui_panels_text_ops.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#define k22_strnicmp _strnicmp
#else
#include <strings.h>
#define k22_strnicmp strncasecmp
#endif

static void draw_bevel_box_gdi(HDC hdc, HPEN pen, s32 left, s32 top, s32 right, s32 bottom)
{
    SelectObject(hdc, pen);
    MoveToEx(hdc, left, bottom, NULL);
    LineTo(hdc, left, top);
    LineTo(hdc, right, top);
    LineTo(hdc, right, bottom);
    LineTo(hdc, left, bottom);
}

static void draw_3d_bevel_rect_gdi(
    HDC hdc,
    s32 left,
    s32 top,
    s32 right,
    s32 bottom,
    bool sunken)
{
    HPEN highlight_pen = CreatePen(PS_SOLID, 1, GetSysColor(K22_COLOR_BTNHIGHLIGHT));
    HPEN face_pen = CreatePen(PS_SOLID, 1, GetSysColor(K22_COLOR_BTNFACE));
    HPEN shadow_pen = CreatePen(PS_SOLID, 1, GetSysColor(K22_COLOR_BTNSHADOW));
    HGDIOBJ prev_pen = SelectObject(hdc, face_pen);
    HPEN top_left_pen = sunken ? shadow_pen : highlight_pen;
    HPEN bottom_right_pen = sunken ? highlight_pen : shadow_pen;

    MoveToEx(hdc, left, bottom, NULL);
    LineTo(hdc, left, top);
    LineTo(hdc, right, top);
    LineTo(hdc, right, bottom);
    LineTo(hdc, left, bottom);

    SelectObject(hdc, top_left_pen);
    MoveToEx(hdc, left + 1, bottom - 1, NULL);
    LineTo(hdc, left + 1, top + 1);
    LineTo(hdc, right - 1, top + 1);

    SelectObject(hdc, bottom_right_pen);
    LineTo(hdc, right - 1, bottom - 1);
    LineTo(hdc, left + 1, bottom - 1);

    draw_bevel_box_gdi(hdc, face_pen, left + 2, top + 2, right - 2, bottom - 2);

    MoveToEx(hdc, left + 3, bottom - 3, NULL);
    LineTo(hdc, left + 3, top + 3);
    LineTo(hdc, right - 3, top + 3);
    LineTo(hdc, right - 3, bottom - 3);
    LineTo(hdc, left + 3, bottom - 3);

    SelectObject(hdc, prev_pen);
    if (sunken) {
        DeleteObject(highlight_pen);
        DeleteObject(face_pen);
        DeleteObject(shadow_pen);
    } else {
        DeleteObject(shadow_pen);
        DeleteObject(face_pen);
        DeleteObject(highlight_pen);
    }
}

static void *relocate_splash_ptr(u8 *base_bytes, const void *rel_ptr)
{
    if (rel_ptr == NULL) {
        return NULL;
    }
    return (void *)(base_bytes + (size_t)rel_ptr);
}

static void relocate_splash_dib_chain(u8 *base_bytes, K22SplashDib **head_ptr)
{
    K22SplashDib *dib;

    *head_ptr = (K22SplashDib *)relocate_splash_ptr(base_bytes, *head_ptr);
    for (dib = *head_ptr; dib != NULL; dib = dib->next) {
        dib->bits = relocate_splash_ptr(base_bytes, dib->bits);
        dib->bmi = (const BITMAPINFO *)relocate_splash_ptr(base_bytes, dib->bmi);
        dib->next = (K22SplashDib *)relocate_splash_ptr(base_bytes, dib->next);
    }
}

static void relocate_splash_dib_single(u8 *base_bytes, K22SplashDib **dib_slot)
{
    K22SplashDib *dib = (K22SplashDib *)relocate_splash_ptr(base_bytes, *dib_slot);

    *dib_slot = dib;
    if (dib != NULL) {
        dib->bits = relocate_splash_ptr(base_bytes, dib->bits);
        dib->bmi = (const BITMAPINFO *)relocate_splash_ptr(base_bytes, dib->bmi);
    }
}

static const s32 *resolve_digits_var_slot(const K22PanelDigits *digit)
{
    const u8 *const *base_ptr;

    if ((digit->ptr_flags & K22_VAR_PTR_NESTED_BIT) != 0U) {
        base_ptr = (const u8 *const *)digit->var_ptr;
        if (*base_ptr == NULL) {
            return (const s32 *)(const void *)&g_app_state_23;
        }
        {
            const u8 *nested_obj = *(const u8 *const *)(*base_ptr + digit->struct_offset);
            return (const s32 *)(const void *)(nested_obj + digit->field_offset);
        }
    }
    if ((digit->ptr_flags & K22_VAR_PTR_INDIRECT_BIT) != 0U) {
        base_ptr = (const u8 *const *)digit->var_ptr;
        if (*base_ptr == NULL) {
            return (const s32 *)(const void *)&g_app_state_23;
        }
        return (const s32 *)(const void *)(*base_ptr + digit->struct_offset);
    }
    return (const s32 *)digit->var_ptr;
}

static void redraw_console_lines(K22Hdc hdc, K22ConsoleState *console)
{
    s32 line_start = 0;

    console->cursor_y = 0;
    console->cursor_x = 0;
    Acknex_BlitBitmapToHDC(hdc, console->bg_bitmap, 0, 0, console->width, console->height);

    while (line_start < console->buf_len) {
        s32 line_end = line_start;

        while (line_end < console->buf_len && console->text_buf[line_end] != '\n') {
            line_end += 1;
        }
        if (line_end > line_start) {
            TextOutA(
                (HDC)hdc,
                0,
                console->cursor_y,
                console->text_buf + line_start,
                line_end - line_start);
        }
        if (console->text_buf[line_end] == '\n') {
            console->cursor_y += console->line_height;
        }
        line_start = line_end + 1;
    }
}

/* Writes a formatted diagnostic message to the acklog file and optional debug window. */
s32 Acknex_DiagImpl(const char *fmt, ...)
{
    FILE *log_file = (FILE *)(uintptr_t)g_core_state_88;
    char msg_buf[K22_DIAG_BUF_LEN];
    va_list args;

    if (log_file != NULL) {
        s32 written_len;

        va_start(args, fmt);
        written_len = vsnprintf(msg_buf, sizeof(msg_buf), fmt, args);
        va_end(args);

        if (written_len > 0) {
            size_t write_bytes = strlen(msg_buf);
            fwrite(msg_buf, 1U, write_bytes, log_file);
        }

        fflush(log_file);
        if (g_render_freeze_flag == 1) {
            SendMessageA(
                (HWND)(intptr_t)g_ren_state_35,
                K22_WM_DIAG_LOG,
                (WPARAM)strlen(msg_buf),
                (LPARAM)msg_buf);
        }
    }
    return 0;
}

/* Registers the acknex_mainwin window class and creates the main engine HWND. */
K22Hwnd Acknex_CreateMainWindow(
    const K22MainWindowParams *params,
    K22Hinstance hinstance,
    void *wnd_proc)
{
    WNDCLASSEXA wnd_class;
    u32 window_style;
    const char *window_title;
    s32 width;
    s32 height;
    HWND hwnd;

    wnd_class.cbSize = (u32)sizeof(WNDCLASSEXA);
    wnd_class.style = K22_CLASS_CS_HREDRAW_VREDRAW;
    wnd_class.lpfnWndProc = (WNDPROC)wnd_proc;
    wnd_class.cbClsExtra = 0;
    wnd_class.cbWndExtra = 0;
    wnd_class.hInstance = (HINSTANCE)hinstance;
    wnd_class.hIcon = LoadIconA((HINSTANCE)hinstance, "a6icon");
    wnd_class.hIconSm = wnd_class.hIcon;
    wnd_class.hCursor = LoadCursorA(NULL, (LPCSTR)(uintptr_t)K22_IDC_ARROW_ID);
    wnd_class.hbrBackground = NULL;
    wnd_class.lpszMenuName = NULL;
    wnd_class.lpszClassName = "acknex_mainwin";
    RegisterClassExA(&wnd_class);

    if (params == NULL) {
        height = K22_CW_USEDEFAULT_VAL;
        width = K22_CW_USEDEFAULT_VAL;
        window_title = NULL;
        window_style = g_core_state_176;
    } else {
        height = params->height;
        width = params->width;
        window_title = params->title;
        window_style = params->style;
    }

    hwnd = CreateWindowExA(
        K22_WS_EX_TOPMOST_WIN,
        "acknex_mainwin",
        window_title,
        window_style | K22_MAINWIN_STYLE_EXTRA,
        K22_CW_USEDEFAULT_VAL,
        K22_CW_USEDEFAULT_VAL,
        width,
        height,
        NULL,
        NULL,
        (HINSTANCE)hinstance,
        NULL);
    return (K22Hwnd)hwnd;
}

/* Computes a panel's bounding box and fixed-point size from its bmap or child elements. */
void Acknex_CalculatePanelSize(K22Panel *panel)
{
    K22PanelButton *button;
    K22PanelSlider *slider;
    s32 min_x = K22_PANEL_COORD_SENTINEL;
    s32 max_x = -K22_PANEL_COORD_SENTINEL;
    s32 min_y = K22_PANEL_COORD_SENTINEL;
    s32 max_y = -K22_PANEL_COORD_SENTINEL;

    if (panel->base.bmap != NULL) {
        panel->offset_x = 0;
        panel->offset_y = 0;
        /* K22 stores vertical size at +0x3C and horizontal size at +0x40. */
        panel->base.size_x = panel->base.bmap->height << ACK_FIXED_SHIFT;
        panel->base.size_y = panel->base.bmap->width << ACK_FIXED_SHIFT;
        return;
    }

    for (button = panel->buttons; button != NULL; button = button->next) {
        if (button->x < min_x) {
            min_x = button->x;
        }
        if (max_x < button->x + button->width) {
            max_x = button->x + button->width;
        }
        if (button->y < min_y) {
            min_y = button->y;
        }
        if (max_y < button->y + button->height) {
            max_y = button->y + button->height;
        }
    }

    for (slider = panel->sliders; slider != NULL; slider = slider->next) {
        s32 span_x = (slider->is_vertical == 1) ? slider->knob_width : slider->length;
        s32 span_y = (slider->is_vertical == 1) ? slider->length : slider->knob_height;

        if (slider->x < min_x) {
            min_x = slider->x;
        }
        if (max_x < slider->x + span_x) {
            max_x = slider->x + span_x;
        }
        if (slider->y < min_y) {
            min_y = slider->y;
        }
        if (max_y < slider->y + span_y) {
            max_y = slider->y + span_y;
        }
    }

    if (min_x < max_x && min_y < max_y) {
        panel->offset_x = min_x << ACK_FIXED_SHIFT;
        panel->offset_y = min_y << ACK_FIXED_SHIFT;
        panel->base.size_y = (max_x - min_x) * ACK_FIXED_SCALE;
        panel->base.size_x = (max_y - min_y) * ACK_FIXED_SCALE;
    }
}

/* Resizes, clamps or centers, and optionally shows an engine window on the work area. */
u32 Acknex_PositionAndSizeWindow(
    K22Hwnd hwnd,
    s32 width,
    s32 height,
    s32 center_flag,
    s32 show_mode)
{
    HWND win = (HWND)hwnd;
    RECT win_rect;
    RECT work_rect;
    u32 style;
    BOOL has_menu;
    s32 target_x;
    s32 target_y;

    if (width == K22_SCREEN_METRIC_DEFAULT || height == K22_SCREEN_METRIC_DEFAULT) {
        HDC display_dc = CreateDCA("DISPLAY", NULL, NULL, NULL);
        width = GetDeviceCaps(display_dc, HORZRES);
        height = GetDeviceCaps(display_dc, VERTRES);
        DeleteDC(display_dc);
    }

    SetRect(&win_rect, 0, 0, width, height);
    if (show_mode == 3 || show_mode == 2) {
        SetWindowPos(win, NULL, 0, 0, 0, 0, K22_SWP_HIDE_NO_MOVE_SIZE);
        if (show_mode != 2) {
            show_mode = 1;
        }
    }

    has_menu = (GetMenu(win) != NULL) ? TRUE : FALSE;
    style = (u32)GetWindowLongA(win, GWL_STYLE);
    AdjustWindowRect(&win_rect, style, has_menu);
    SetWindowPos(
        win,
        NULL,
        0,
        0,
        win_rect.right - win_rect.left,
        win_rect.bottom - win_rect.top,
        K22_SWP_RESIZE_NO_MOVE);
    SetWindowPos(win, K22_HWND_NOTOPMOST_VAL, 0, 0, 0, 0, K22_SWP_NO_MOVE_SIZE);
    SystemParametersInfoA(K22_SPI_GET_WORK_AREA, 0U, &work_rect, 0U);
    GetWindowRect(win, &win_rect);

    target_x = work_rect.left;
    target_y = work_rect.top;
    if (center_flag == 0) {
        if (target_x <= win_rect.left) {
            target_x = win_rect.left;
        }
        if (work_rect.top <= win_rect.top) {
            target_y = win_rect.top;
        }
    } else {
        s32 free_w = ((work_rect.right - work_rect.left) - win_rect.right) + win_rect.left;
        s32 free_h = ((work_rect.bottom - work_rect.top) - win_rect.bottom) + win_rect.top;

        if (free_w >= 0) {
            target_x = free_w / 2;
        }
        if (free_h >= 0) {
            target_y = free_h / 2;
        }
    }

    SetWindowPos(win, NULL, target_x, target_y, 0, 0, K22_SWP_MOVE_ONLY);
    if (show_mode == 1) {
        SetWindowPos(win, NULL, 0, 0, 0, 0, K22_SWP_SHOW_NO_MOVE_SIZE);
    }
    return 1U;
}

/* Copies a decoded DirectShow video sample into a locked 16-bit D3D9 texture. */
u32 Acknex_BlitDecodedVideoFrameToTexture(
    K22VideoTextureRenderer *self,
    K22IMediaSample *sample)
{
    u8 *sample_buf = NULL;
    UiPanelsTextK22D3dLockedRect locked_rect;
    u32 copy_height;
    u32 copy_width;
    u8 *src_row;
    u8 *dst_row;
    u32 row;

    self->sample_end_time = self->frame_base_time + self->frame_duration;
    if (sample->lpVtbl->GetPointer(sample, &sample_buf) < 0) {
        return 0U;
    }

    src_row = sample_buf + (ptrdiff_t)((s32)(self->src_height - 1U) * self->src_pitch);
    if (self->target_texture->lpVtbl->LockRect(
            self->target_texture,
            0U,
            &locked_rect,
            NULL,
            0U) < 0) {
        return 0U;
    }

    self->is_updating = 1U;
    copy_height = (self->src_height <= self->tex_height) ? self->src_height : self->tex_height;
    copy_width = (self->src_width <= self->tex_width) ? self->src_width : self->tex_width;
    dst_row = (u8 *)locked_rect.bits;

    if (self->d3d_format == K22_D3DFMT_A1R5G5B5 || self->d3d_format == K22_D3DFMT_X1R5G5B5) {
        for (row = 0U; row < copy_height; row += 1U) {
            const u16 *src_pixels = (const u16 *)(const void *)src_row;
            u16 *dst_pixels = (u16 *)(void *)dst_row;
            u32 col;

            for (col = 0U; col < copy_width; col += 1U) {
                u16 pixel = src_pixels[col];
                dst_pixels[col] = (u16)(
                    (pixel & K22_RGB565_BLUE_MASK)
                    + K22_ARGB1555_ALPHA_BIT
                    + ((pixel >> 1U) & K22_RGB565_HIGH_MASK));
            }
            src_row -= self->src_pitch;
            dst_row += locked_rect.pitch;
        }
    } else if (self->d3d_format == K22_D3DFMT_R5G6B5) {
        size_t row_bytes = (size_t)copy_width * 2U;

        for (row = 0U; row < copy_height; row += 1U) {
            memcpy(dst_row, src_row, row_bytes);
            src_row -= self->src_pitch;
            dst_row += locked_rect.pitch;
        }
    }

    self->target_texture->lpVtbl->UnlockRect(self->target_texture, 0U);
    self->last_frame_tick = (u32)(*g_ack_total_frames);
    self->is_updating = 0U;
    return 0U;
}

/* Draws a 4-pixel sunken 3D bevel rectangle using GDI system button colors. */
void Acknex_DrawSunken3DBevelRectGdi(K22Hdc hdc, s32 left, s32 top, s32 right, s32 bottom)
{
    draw_3d_bevel_rect_gdi((HDC)hdc, left, top, right, bottom, true);
}

/* Draws a 4-pixel raised 3D bevel rectangle using GDI system button colors. */
void Acknex_DrawRaised3DBevelRectGdi(K22Hdc hdc, s32 left, s32 top, s32 right, s32 bottom)
{
    draw_3d_bevel_rect_gdi((HDC)hdc, left, top, right, bottom, false);
}

/* Fixes up offset-based pointers inside a loaded WDF splash resource block. */
u32 Acknex_RelocateSplashResourcePointers(K22SplashRoot *root)
{
    u8 *base_bytes = (u8 *)root;
    K22SplashScreen *screen;
    u32 feature_flags = 0U;

    root->screens = (K22SplashScreen *)relocate_splash_ptr(base_bytes, root->screens);

    for (screen = &root->inline_screen; screen != NULL; screen = screen->next) {
        K22SplashTextLabel *label;
        K22SplashButton *button;
        K22SplashShape *shape;
        K22SplashControl48 *ctrl48;
        K22SplashControl4C *ctrl4c;

        screen->name = (char *)relocate_splash_ptr(base_bytes, screen->name);
        screen->extra_controls = relocate_splash_ptr(base_bytes, screen->extra_controls);
        screen->font_name = (const char *)relocate_splash_ptr(base_bytes, screen->font_name);

        screen->labels = (K22SplashTextLabel *)relocate_splash_ptr(base_bytes, screen->labels);
        for (label = screen->labels; label != NULL; label = label->next) {
            label->text = (const char *)relocate_splash_ptr(base_bytes, label->text);
            label->next = (K22SplashTextLabel *)relocate_splash_ptr(base_bytes, label->next);
        }

        screen->buttons = (K22SplashButton *)relocate_splash_ptr(base_bytes, screen->buttons);
        for (button = screen->buttons; button != NULL; button = button->next) {
            u32 ctrl_kind = button->id_and_type & K22_SPLASH_TYPE_MASK;

            if (ctrl_kind == 0U) {
                feature_flags |= K22_SPLASH_FLAG_DIB;
            } else if (ctrl_kind == K22_SPLASH_CTRL_TYPE_BUTTON) {
                feature_flags |= K22_SPLASH_FLAG_BUTTONS;
                relocate_splash_dib_single(base_bytes, &button->dib_normal);
                relocate_splash_dib_single(base_bytes, &button->dib_down);
                relocate_splash_dib_single(base_bytes, &button->dib_over);
                relocate_splash_dib_single(base_bytes, &button->dib_disabled);
            }
            button->next = (K22SplashButton *)relocate_splash_ptr(base_bytes, button->next);
        }

        screen->shapes = (K22SplashShape *)relocate_splash_ptr(base_bytes, screen->shapes);
        for (shape = screen->shapes; shape != NULL; shape = shape->next) {
            shape->next = (K22SplashShape *)relocate_splash_ptr(base_bytes, shape->next);
        }

        screen->controls_48 = (K22SplashControl48 *)relocate_splash_ptr(
            base_bytes,
            screen->controls_48);
        for (ctrl48 = screen->controls_48; ctrl48 != NULL; ctrl48 = ctrl48->next) {
            if ((ctrl48->type_flags & K22_SPLASH_TYPE_MASK) <= K22_SPLASH_SHAPE_MAX) {
                feature_flags |= K22_SPLASH_FLAG_SHAPE;
            }
            ctrl48->aux_data = relocate_splash_ptr(base_bytes, ctrl48->aux_data);
            ctrl48->next = (K22SplashControl48 *)relocate_splash_ptr(base_bytes, ctrl48->next);
        }

        screen->controls_4c = (K22SplashControl4C *)relocate_splash_ptr(
            base_bytes,
            screen->controls_4c);
        for (ctrl4c = screen->controls_4c; ctrl4c != NULL; ctrl4c = ctrl4c->next) {
            if ((ctrl4c->type_flags & K22_SPLASH_TYPE_MASK) == 0U) {
                feature_flags |= K22_SPLASH_FLAG_CTRL4C;
            }
            ctrl4c->next = (K22SplashControl4C *)relocate_splash_ptr(base_bytes, ctrl4c->next);
        }

        relocate_splash_dib_chain(base_bytes, &screen->fg_dibs);
        relocate_splash_dib_chain(base_bytes, &screen->bg_dib);

        if (screen->group_table != NULL) {
            K22SplashGroupNode **table = (K22SplashGroupNode **)relocate_splash_ptr(
                base_bytes,
                screen->group_table);
            s32 group_index;

            screen->group_table = table;
            for (group_index = 0; group_index < K22_SPLASH_GROUP_COUNT; group_index += 1) {
                K22SplashGroupNode *node;

                table[group_index] = (K22SplashGroupNode *)relocate_splash_ptr(
                    base_bytes,
                    table[group_index]);
                for (node = table[group_index]; node != NULL; node = node->next) {
                    node->next = (K22SplashGroupNode *)relocate_splash_ptr(base_bytes, node->next);
                }
            }
        }

        screen->next = (K22SplashScreen *)relocate_splash_ptr(base_bytes, screen->next);
    }

    return feature_flags;
}

/* Releases the two global texture cache scratch buffers if allocated. */
void Acknex_ReleaseTextureCacheBuffers(void)
{
    Acknex_StrForNumImpl((void *)(uintptr_t)g_ent_state_104);
    g_ent_state_104 = 0U;
    Acknex_StrForNumImpl((void *)(uintptr_t)g_ent_state_105);
    g_ent_state_105 = 0U;
}

/* Unlinks a descriptor node from a singly linked list (next at +0x04) and frees it. */
void Acknex_RemoveTextureDescriptor(void *node, void **list_head)
{
    K22TextureNode *target = (K22TextureNode *)node;
    K22TextureNode *cur = (K22TextureNode *)(*list_head);

    if (target == cur) {
        *list_head = (void *)cur->next;
        Acknex_StrForNumImpl(target);
        return;
    }

    while (cur->next != NULL) {
        K22TextureNode *next_node = cur->next;
        if (next_node == target) {
            cur->next = target->next;
            break;
        }
        cur = next_node;
    }

    Acknex_StrForNumImpl(target);
}

/* Renders a visible PANEL background bitmap and all buttons, sliders, windows, digits, and bars. */
void Acknex_RenderPanel(K22Panel *panel)
{
    if (panel == NULL) {
        return;
    }

    if (((u32)panel->base.flags & K22_PANEL_VISIBLE_FLAG) != 0U && panel->base.bmap != NULL) {
        AcknexTypesCOLOR panel_color;
        u32 alpha_mask;
        AcknexTypesBMAP *bmap = panel->base.bmap;

        panel_color.blue = panel->base.blue;
        panel_color.green = panel->base.green;
        panel_color.red = panel->base.red;
        alpha_mask = Acknex_ComputePanelAlphaMask(panel->base.alpha, &panel_color);
        CRenderEngine_Draw2DPanelBitmapElement(
            panel->base.pos_x >> ACK_FIXED_SHIFT,
            panel->base.pos_y >> ACK_FIXED_SHIFT,
            bmap,
            0,
            0,
            bmap->width,
            bmap->height,
            ((u32)panel->base.flags & K22_PANEL_DRAW_FLAG_MASK) | alpha_mask,
            (f32)panel->base.scale_x / ACKNEX_FIXED_SCALE_F,
            (f32)panel->base.scale_y / ACKNEX_FIXED_SCALE_F);
    }

    Acknex_RenderPanelButtons(panel);
    Acknex_RenderPanelSliders(panel);
    Acknex_RenderPanelWindows(panel);
    Acknex_RenderPanelDigitsAndStrings(panel);
    panel->prev_pos_x = panel->base.pos_x;
    panel->prev_pos_y = panel->base.pos_y;
}

/* Draws all button elements on a panel according to their current interaction state. */
void Acknex_RenderPanelButtons(K22Panel *panel)
{
    AcknexTypesCOLOR panel_color;
    u32 alpha_mask;
    K22PanelButton *button;

    panel_color.blue = panel->base.blue;
    panel_color.green = panel->base.green;
    panel_color.red = panel->base.red;
    alpha_mask = Acknex_ComputePanelAlphaMask(panel->base.alpha, &panel_color);

    for (button = panel->buttons; button != NULL; button = button->next) {
        AcknexTypesBMAP *bmap = button->bmap_off;

        if (button->state > 0) {
            bmap = button->bmap_on;
            button->state -= 1;
        } else if (button->state < 0) {
            bmap = button->bmap_over;
            button->state += 1;
        }

        if (bmap != NULL) {
            CRenderEngine_Draw2DPanelBitmapElement(
                (button->x * panel->base.scale_x + panel->base.pos_x) >> ACK_FIXED_SHIFT,
                (button->y * panel->base.scale_y + panel->base.pos_y) >> ACK_FIXED_SHIFT,
                bmap,
                0,
                0,
                button->width,
                button->height,
                ((u32)panel->base.flags & K22_PANEL_DRAW_FLAG_MASK) | alpha_mask,
                (f32)panel->base.scale_x / ACKNEX_FIXED_SCALE_F,
                (f32)panel->base.scale_y / ACKNEX_FIXED_SCALE_F);
        }
    }
}

/* Destroys Win32 child handles and optional background brush owned by a splash screen. */
u32 Acknex_DestroySplashWindowHandles(
    K22Hwnd hwnd,
    u32 *out_state,
    K22SplashScreen *screen,
    s32 hide_window,
    s32 keep_bg_resources)
{
    if (out_state != NULL) {
        out_state[0] = 0U;
        out_state[1] = 0U;
        if (keep_bg_resources == 0) {
            out_state[2] = 0U;
        }
        out_state[3] = 0U;
        out_state[4] = 0U;
        out_state[5] = 0U;
        out_state[6] = 0U;
    }

    if (screen != NULL) {
        K22SplashControl4C *ctrl4c;
        K22SplashButton *button;
        K22SplashControl48 *ctrl48;

        if (hide_window != 0 && screen->active != 0U) {
            Acknex_HideWindowNoResize(hwnd);
        }

        for (ctrl4c = screen->controls_4c; ctrl4c != NULL; ctrl4c = ctrl4c->next) {
            if (ctrl4c->hwnd != NULL) {
                DestroyWindow((HWND)ctrl4c->hwnd);
                ctrl4c->hwnd = NULL;
            }
        }

        for (button = screen->buttons; button != NULL; button = button->next) {
            if (button->hwnd != NULL) {
                DestroyWindow((HWND)button->hwnd);
                button->hwnd = NULL;
            }
        }

        if (keep_bg_resources == 0) {
            for (ctrl48 = screen->controls_48; ctrl48 != NULL; ctrl48 = ctrl48->next) {
                if (ctrl48->hwnd != NULL) {
                    DestroyWindow((HWND)ctrl48->hwnd);
                    ctrl48->hwnd = NULL;
                }
            }
            if (screen->bg_brush != NULL) {
                DeleteObject(screen->bg_brush);
                screen->bg_brush = NULL;
            }
        }
    }

    return 1U;
}

/* Renders all digits and bar/needle elements attached to a panel. */
void Acknex_RenderPanelDigitsAndStrings(K22Panel *panel)
{
    AcknexTypesCOLOR panel_color;
    u32 alpha_mask;
    K22PanelDigits *digit;
    K22PanelBar *bar;

    panel_color.blue = panel->base.blue;
    panel_color.green = panel->base.green;
    panel_color.red = panel->base.red;
    alpha_mask = Acknex_ComputePanelAlphaMask(panel->base.alpha, &panel_color);

    for (digit = panel->digits; digit != NULL; digit = digit->next) {
        const s32 *script_var_slot = resolve_digits_var_slot(digit);
        const char *fmt_chars = (digit->format_str != NULL) ? digit->format_str->chars : NULL;
        f32 scaled_value = (f32)(((f64)(*script_var_slot) / (f64)ACKNEX_FIXED_SCALE_F) * digit->factor);

        Acknex_RenderPanelDigits(
            digit->font,
            scaled_value,
            digit->digits_fmt,
            (digit->x * panel->base.scale_x + panel->base.pos_x) >> ACK_FIXED_SHIFT,
            (digit->y * panel->base.scale_y + panel->base.pos_y) >> ACK_FIXED_SHIFT,
            (u32)panel->base.flags | alpha_mask,
            fmt_chars,
            (f32)panel->base.scale_x / ACKNEX_FIXED_SCALE_F,
            (f32)panel->base.scale_y / ACKNEX_FIXED_SCALE_F);
    }

    for (bar = panel->bars; bar != NULL; bar = bar->next) {
        Acknex_RenderPanelBarOrWindowElement(bar, panel);
    }
}

/* Frees all dynamically allocated splash screen descriptors and DIB pixel buffers. */
void Acknex_FreeSplashDialogControls(K22SplashRoot *root)
{
    if (root == NULL) {
        return;
    }

    while (root->screens != NULL) {
        K22SplashScreen *screen = root->screens;

        if (screen->name != NULL) {
            Acknex_GlobalUnlockAndFree(screen->name);
            screen->name = NULL;
        }
        while (screen->buttons != NULL) {
            K22SplashButton *button = screen->buttons;
            screen->buttons = button->next;
            Acknex_GlobalUnlockAndFree(button);
        }
        while (screen->shapes != NULL) {
            K22SplashShape *shape = screen->shapes;
            screen->shapes = shape->next;
            Acknex_GlobalUnlockAndFree(shape);
        }
        while (screen->controls_48 != NULL) {
            K22SplashControl48 *ctrl48 = screen->controls_48;
            screen->controls_48 = ctrl48->next;
            Acknex_GlobalUnlockAndFree(ctrl48);
        }
        while (screen->controls_4c != NULL) {
            K22SplashControl4C *ctrl4c = screen->controls_4c;
            screen->controls_4c = ctrl4c->next;
            Acknex_GlobalUnlockAndFree(ctrl4c);
        }
        while (screen->fg_dibs != NULL) {
            K22SplashDib *dib = screen->fg_dibs;
            if (dib->bits != NULL) {
                Acknex_GlobalUnlockAndFree(dib->bits);
            }
            screen->fg_dibs = dib->next;
            Acknex_GlobalUnlockAndFree(dib);
        }
        while (screen->bg_dib != NULL) {
            K22SplashDib *dib = screen->bg_dib;
            if (dib->bits != NULL) {
                Acknex_GlobalUnlockAndFree(dib->bits);
            }
            screen->bg_dib = dib->next;
            Acknex_GlobalUnlockAndFree(dib);
        }

        root->screens = screen->next;
        Acknex_GlobalUnlockAndFree(screen);
    }

    Acknex_GlobalUnlockAndFree(root);
}

/* Formats a numeric value using digits_fmt or an explicit printf format string and draws it. */
void Acknex_RenderPanelDigits(
    K22Font *font,
    f32 value,
    var digits_fmt,
    s32 pos_x,
    s32 pos_y,
    u32 flags,
    const char *fmt_str,
    f32 scale_x,
    f32 scale_y)
{
    char fmt_buf[K22_DIGITS_BUF_LEN];
    char text_buf[K22_TEXT_BUF_LEN];

    if (font == NULL) {
        return;
    }

    if (fmt_str != NULL) {
        CAssetLoader_CopyStringBounded(fmt_buf, fmt_str, K22_DIGITS_BUF_LEN);
    } else {
        s32 abs_digits = (digits_fmt < 0) ? -digits_fmt : digits_fmt;
        s32 int_digits = abs_digits >> ACK_FIXED_SHIFT;
        f32 max_val = (f32)pow(10.0, (f64)int_digits) - 1.0f;
        const char *meta_fmt = (digits_fmt < 0) ? "%s0%1.1f%s" : "%s%1.1f%s";

        if (value < -max_val) {
            value = -max_val;
        } else if (value > max_val) {
            value = max_val;
        }
        sprintf(
            fmt_buf,
            meta_fmt,
            "%",
            (f64)((f32)abs_digits / ACKNEX_FIXED_SCALE_F),
            "f");
    }

    sprintf(text_buf, fmt_buf, (f64)value);
    Acknex_RenderFontStringWithShadowAndOutline(
        font,
        text_buf,
        pos_x,
        pos_y,
        flags,
        -1,
        NULL,
        scale_x,
        scale_y);
}

/* Appends text to the GDI console buffer, scrolling older lines when full or out of height. */
u32 Acknex_WriteConsoleWindowText(
    K22Hdc hdc,
    K22ConsoleState *console,
    const char *text,
    u32 length)
{
    if (console->buf_len + (s32)length >= console->buf_capacity
        || console->cursor_y >= console->height - console->line_height) {
        do {
            s32 scan = 0;
            s32 write_idx = 0;

            while (scan < console->buf_len && console->text_buf[scan] != '\n') {
                scan += 1;
            }
            scan += 1;
            while (scan < console->buf_len) {
                console->text_buf[write_idx] = console->text_buf[scan];
                scan += 1;
                write_idx += 1;
            }
            console->buf_len = write_idx;
            redraw_console_lines(hdc, console);
        } while (console->buf_len + (s32)length >= console->buf_capacity);
    }

    if (*text == '\n') {
        console->cursor_y += console->line_height;
        console->cursor_x = 0;
        console->text_buf[console->buf_len] = '\n';
        console->buf_len += 1;
        return 0U;
    }

    memcpy(console->text_buf + console->buf_len, text, (size_t)length);
    console->buf_len += (s32)length;
    TextOutA((HDC)hdc, console->cursor_x, console->cursor_y, text, (s32)length);
    return 0U;
}

/* Case-insensitively searches a TEXT object's strings array for pattern and selects it. */
void Acknex_SearchTextObjectString(K22Text *text, const AcknexTypesSTRING *pattern)
{
    var index_var;
    const char *needle;
    size_t needle_len;
    s32 font_dy;
    s32 total_lines;
    var found_index;
    var cur_index;
    s32 i;

    if (text->font == NULL || text->strings_array == NULL || pattern == NULL) {
        return;
    }

    index_var = text->index;
    if ((index_var >> ACK_FIXED_SHIFT) > text->length
        || text->length <= 1
        || index_var < ACK_FIXED_SCALE) {
        return;
    }

    Acknex_SelectTextStringByIndex(text, index_var);
    needle = pattern->chars;
    if (needle == NULL) {
        return;
    }
    needle_len = strlen(needle);
    font_dy = text->font->dy;

    *g_ack_size_y = 0;
    *g_ack_lines = 0;
    *g_ack_result = -ACK_FIXED_SCALE;
    total_lines = 0;
    found_index = -ACK_FIXED_SCALE;
    cur_index = ACK_FIXED_SCALE;

    for (i = 0; i < text->length; i += 1) {
        AcknexTypesSTRING *entry = text->strings_array[i];
        if (entry != NULL) {
            if (found_index < 0
                && entry->chars != NULL
                && (((u8)entry->chars[0] | K22_CASE_LOWER_BIT)
                    == ((u8)needle[0] | K22_CASE_LOWER_BIT))
                && k22_strnicmp(entry->chars, needle, needle_len) == 0) {
                found_index = cur_index;
                text->offset_y = total_lines * font_dy;
            }
            cur_index += ACK_FIXED_SCALE;
            total_lines += (s32)(entry->length * ACK_FIXED_SCALE);
        }
    }

    *g_ack_lines = total_lines;
    *g_ack_result = found_index;
    *g_ack_size_y = total_lines * font_dy;
    if (found_index > 0) {
        Acknex_SelectTextStringByIndex(text, found_index);
    }
}
