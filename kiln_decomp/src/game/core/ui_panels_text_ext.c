/* Extended UI panel widgets, font text rendering, panel mouse hit testing, and UI lifecycle. */

#include "core/ui_panels_text_ext.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

static s32 *resolve_panel_var_slot(
    void *script_var_ptr,
    u32 ptr_flags,
    u32 struct_offset,
    u32 field_offset)
{
    u8 **base_ptr;

    if ((ptr_flags & K22_VAR_PTR_NESTED_BIT) != 0U) {
        base_ptr = (u8 **)script_var_ptr;
        if (*base_ptr == NULL) {
            return (s32 *)(void *)&g_app_state_23;
        }
        {
            u8 *nested_obj = *(u8 **)(*base_ptr + struct_offset);
            return (s32 *)(void *)(nested_obj + field_offset);
        }
    }
    if ((ptr_flags & K22_VAR_PTR_INDIRECT_BIT) != 0U) {
        base_ptr = (u8 **)script_var_ptr;
        if (*base_ptr == NULL) {
            return (s32 *)(void *)&g_app_state_23;
        }
        return (s32 *)(void *)(*base_ptr + struct_offset);
    }
    return (s32 *)script_var_ptr;
}

static s32 fixed_mul_round_10(s32 lhs, s32 rhs)
{
    s64 product = (s64)lhs * (s64)rhs;
    u64 unsigned_prod = (u64)product;
    s32 shifted = (s32)(product >> ACK_FIXED_SHIFT);
    s32 round_bit = (s32)((unsigned_prod >> (ACK_FIXED_SHIFT - 1)) & 1U);

    return shifted + round_bit;
}

static u32 compute_panel_alpha(const K22Panel *panel)
{
    AcknexTypesCOLOR panel_color;

    panel_color.blue = panel->base.blue;
    panel_color.green = panel->base.green;
    panel_color.red = panel->base.red;
    return Acknex_ComputePanelAlphaMask(panel->base.alpha, &panel_color);
}

static bool is_lparam_inside_dib(const K22SplashDib *dib, u32 packed_coords)
{
    u32 cursor_x = packed_coords & K22_LOWORD_MASK;
    u32 cursor_y = packed_coords >> 16U;

    return cursor_x < (u32)dib->width && cursor_y < (u32)dib->height;
}

/* Draws all horizontal or vertical slider knobs on a panel. */
void Acknex_RenderPanelSliders(K22Panel *panel)
{
    K22PanelSlider *slider;
    u32 alpha_mask = compute_panel_alpha(panel);

    for (slider = panel->sliders; slider != NULL; slider = slider->next) {
        s32 delta;
        s32 offset_px;
        s32 draw_x;
        s32 draw_y;

        if (slider->var_desc != NULL) {
            delta = slider->var_desc->value - slider->var_desc->min_value;
        } else {
            const s32 *script_var_slot = resolve_panel_var_slot(
                slider->var_ptr,
                slider->ptr_flags,
                slider->struct_offset,
                slider->field_offset);
            delta = *script_var_slot - slider->min_val;
        }

        offset_px = fixed_mul_round_10(slider->scale_factor, delta) >> ACK_FIXED_SHIFT;
        if (slider->length < 0) {
            offset_px = slider->max_pixels - offset_px;
        }
        if (offset_px > slider->max_pixels) {
            offset_px = slider->max_pixels;
        } else if (offset_px < 0) {
            offset_px = 0;
        }

        draw_x = slider->x;
        draw_y = slider->y;
        if (slider->is_vertical == 0) {
            draw_x += offset_px;
        } else {
            draw_y += offset_px;
        }

        CRenderEngine_Draw2DPanelBitmapElement(
            (panel->base.scale_x * draw_x + panel->base.pos_x) >> ACK_FIXED_SHIFT,
            (panel->base.scale_y * draw_y + panel->base.pos_y) >> ACK_FIXED_SHIFT,
            slider->knob_bmap,
            0,
            0,
            slider->knob_width,
            slider->knob_height,
            ((u32)panel->base.flags & K22_PANEL_DRAW_FLAG_MASK) | alpha_mask,
            (f32)panel->base.scale_x / ACKNEX_FIXED_SCALE_F,
            (f32)panel->base.scale_y / ACKNEX_FIXED_SCALE_F);
    }
}

/* Draws all scrolling/clipped window sub-bitmaps on a panel. */
void Acknex_RenderPanelWindows(K22Panel *panel)
{
    u32 alpha_mask = compute_panel_alpha(panel);
    K22PanelWindow *window_elem;

    for (window_elem = panel->windows; window_elem != NULL; window_elem = window_elem->next) {
        const s32 *x_slot = resolve_panel_var_slot(
            window_elem->x_var_ptr,
            window_elem->x_ptr_flags,
            window_elem->x_struct_offset,
            window_elem->x_field_offset);
        const s32 *y_slot = resolve_panel_var_slot(
            window_elem->y_var_ptr,
            window_elem->y_ptr_flags,
            window_elem->y_struct_offset,
            window_elem->y_field_offset);
        s32 src_x = *x_slot >> ACK_FIXED_SHIFT;
        s32 src_y = *y_slot >> ACK_FIXED_SHIFT;
        AcknexTypesBMAP *bmap = window_elem->bmap;
        s32 max_x = bmap->width - ABS(window_elem->size_x);
        s32 max_y = bmap->height - ABS(window_elem->size_y);

        if (src_x < 0) {
            src_x = 0;
        } else if (src_x > max_x) {
            src_x = max_x;
        }
        if (src_y < 0) {
            src_y = 0;
        } else if (src_y > max_y) {
            src_y = max_y;
        }

        CRenderEngine_Draw2DPanelBitmapElement(
            (window_elem->x * panel->base.scale_x + panel->base.pos_x) >> ACK_FIXED_SHIFT,
            (window_elem->y * panel->base.scale_y + panel->base.pos_y) >> ACK_FIXED_SHIFT,
            bmap,
            src_x,
            src_y,
            window_elem->size_x,
            window_elem->size_y,
            ((u32)panel->base.flags & K22_PANEL_DRAW_FLAG_MASK) | alpha_mask,
            (f32)panel->base.scale_x / ACKNEX_FIXED_SCALE_F,
            (f32)panel->base.scale_y / ACKNEX_FIXED_SCALE_F);
    }
}

/* Renders visible lines of a TEXT object within its offset_y and lines window. */
void Acknex_RenderTextObjectLines(K22Text *text)
{
    f32 scale_x;
    f32 scale_y;
    s32 lines_limit;
    s32 lines_left;
    s32 skip_y;
    s32 total_y;
    s32 sel_idx;
    AcknexTypesCOLOR text_color;
    u32 alpha_mask;
    s32 i;

    if (text == NULL || text->font == NULL || text->strings_array == NULL) {
        return;
    }

    if (text->lines < 0) {
        text->lines = 0;
    }
    if (text->offset_y < 0) {
        text->offset_y = 0;
    }

    scale_x = (f32)text->scale_x / ACKNEX_FIXED_SCALE_F;
    scale_y = (f32)text->scale_y / ACKNEX_FIXED_SCALE_F;
    lines_limit = text->lines >> ACK_FIXED_SHIFT;
    lines_left = lines_limit;
    skip_y = -1;
    total_y = 0;
    sel_idx = text->index >> ACK_FIXED_SHIFT;

    if (sel_idx <= text->length && text->index >= ACK_FIXED_SCALE) {
        text->active_string = text->strings_array[sel_idx - 1];
    }

    text_color.blue = text->blue;
    text_color.green = text->green;
    text_color.red = text->red;
    alpha_mask = Acknex_ComputePanelAlphaMask(text->alpha, &text_color);

    for (i = 0; i < text->length; i += 1) {
        AcknexTypesSTRING *str_obj = text->strings_array[i];

        if (str_obj == NULL || ((u32)str_obj->flags & K22_TEXT_LINE_HIDDEN_BIT) != 0U) {
            continue;
        }
        if (((u32)str_obj->flags & K22_TEXT_LINE_DIRTY_BIT) != 0U) {
            Acknex_CountTextLines(str_obj);
            str_obj->flags &= (s32)~K22_TEXT_LINE_DIRTY_BIT;
        }

        if (skip_y == -1) {
            s32 next_total_y = total_y + text->font->dy * str_obj->length;
            s32 offset_px = text->offset_y >> ACK_FIXED_SHIFT;

            if (offset_px <= next_total_y) {
                skip_y = offset_px - total_y;
            }
            total_y = next_total_y;
        }

        if (skip_y >= 0) {
            s32 lines_drawn = lines_limit - lines_left;
            s32 draw_y = (s32)((f32)lines_drawn * scale_y + (f32)(text->pos_y >> ACK_FIXED_SHIFT));

            Acknex_RenderStringWithCursor(
                text->font,
                str_obj,
                text->pos_x >> ACK_FIXED_SHIFT,
                draw_y,
                (u32)text->flags | alpha_mask,
                skip_y,
                &lines_left,
                scale_x,
                scale_y);
            skip_y = 0;
        }

        if (lines_left <= 0) {
            return;
        }
    }
}

/* Draws a horizontal or vertical bar/gauge element clipped according to its tracked var. */
void Acknex_RenderPanelBarOrWindowElement(K22PanelBar *bar, K22Panel *panel)
{
    u32 alpha_mask = compute_panel_alpha(panel);
    const s32 *script_var_slot = resolve_panel_var_slot(
        bar->var_ptr,
        bar->ptr_flags,
        bar->struct_offset,
        bar->field_offset);
    s32 bar_size = bar->size;
    s32 offset_px = bar_size - (fixed_mul_round_10(*script_var_slot, bar->factor) >> ACK_FIXED_SHIFT);
    AcknexTypesBMAP *bmap = bar->bmap;

    if (offset_px < 0) {
        offset_px = 0;
    } else if (offset_px > bar_size) {
        offset_px = bar_size;
    }

    if (bar->is_vertical == 0) {
        s32 draw_w = bmap->width - offset_px;
        if (bar_size < draw_w) {
            draw_w = bar_size;
        }
        if (draw_w > 0) {
            CRenderEngine_Draw2DPanelBitmapElement(
                (bar->x * panel->base.scale_x + panel->base.pos_x) >> ACK_FIXED_SHIFT,
                (bar->y * panel->base.scale_y + panel->base.pos_y) >> ACK_FIXED_SHIFT,
                bmap,
                offset_px,
                0,
                draw_w,
                bmap->height,
                ((u32)panel->base.flags & K22_PANEL_DRAW_FLAG_MASK) | alpha_mask,
                (f32)panel->base.scale_x / ACKNEX_FIXED_SCALE_F,
                (f32)panel->base.scale_y / ACKNEX_FIXED_SCALE_F);
        }
    } else {
        s32 rem_h = bmap->height - offset_px;
        s32 draw_h = (bar_size < rem_h) ? bar_size : rem_h;
        s32 panel_scale_x = panel->base.scale_x;

        CRenderEngine_Draw2DPanelBitmapElement(
            (bar->x * panel_scale_x + panel->base.pos_x) >> ACK_FIXED_SHIFT,
            (bar->y * panel_scale_x + panel->base.pos_y) >> ACK_FIXED_SHIFT,
            bmap,
            0,
            offset_px,
            bmap->width,
            draw_h,
            ((u32)panel->base.flags & K22_PANEL_DRAW_FLAG_MASK) | alpha_mask,
            (f32)panel_scale_x / ACKNEX_FIXED_SCALE_F,
            (f32)panel->base.scale_y / ACKNEX_FIXED_SCALE_F);
    }
}

/* Repaints a GDI startup/splash dialog screen including DIBs, borders, and text labels. */
u32 Acknex_PaintStartupSplashWindowGdi(
    K22Hdc hdc,
    const PAINTSTRUCT *paint_struct,
    K22SplashScreen *screen)
{
    K22SplashDib *dib;
    K22SplashShape *shape;
    K22SplashTextLabel *label;

    if (screen == NULL || g_core_state_166 == 0U) {
        return 0U;
    }

    if (screen->bg_brush != NULL) {
        FillRect((HDC)hdc, &paint_struct->rcPaint, screen->bg_brush);
    }

    if (screen->bg_dib != NULL && (screen->bg_dib->type_flags & K22_SPLASH_TYPE_MASK) == 0U) {
        Acknex_TileDibToDevice(
            hdc,
            screen->bg_dib,
            screen->x,
            screen->y,
            screen->width + screen->x,
            screen->height + screen->y);
    }

    for (dib = screen->fg_dibs; dib != NULL; dib = dib->next) {
        if ((dib->type_flags & K22_SPLASH_TYPE_MASK) == 0U) {
            Acknex_TileDibToDevice(
                hdc,
                dib,
                dib->dst_x,
                dib->dst_y,
                (s32)dib->extent_w + dib->dst_x,
                (s32)dib->extent_h + dib->dst_y);
        } else {
            g_aud_state_25 = K22_SPLASH_EXT_TYPE_MARKER;
            g_aud_state_26 = 0U;
            g_aud_state_27 = 0U;
        }
    }

    for (shape = screen->shapes; shape != NULL; shape = shape->next) {
        switch (shape->shape_kind & K22_SPLASH_TYPE_MASK) {
        case 0U:
            Acknex_DrawRectangleBorder(
                hdc,
                shape->left,
                shape->top,
                shape->right - 1,
                shape->bottom - 1);
            break;
        case 1U:
            Acknex_Draw3DBorderRect(
                hdc,
                shape->left,
                shape->top,
                shape->right - 1,
                shape->bottom - 1);
            break;
        case 2U:
            Acknex_DrawSunken3DBevelRectGdi(
                hdc,
                shape->left,
                shape->top,
                shape->right - 1,
                shape->bottom - 1);
            break;
        case 3U:
            Acknex_DrawRaised3DBevelRectGdi(
                hdc,
                shape->left,
                shape->top,
                shape->right - 1,
                shape->bottom - 1);
            break;
        default:
            break;
        }
    }

    label = screen->labels;
    if (label != NULL) {
        HGDIOBJ created_font = NULL;
        HGDIOBJ old_font = Acknex_CreateAndSelectGdiFont(hdc, &created_font, screen->font_name);

        SetBkMode((HDC)hdc, TRANSPARENT);
        SetTextColor((HDC)hdc, screen->text_color);
        for (; label != NULL; label = label->next) {
            TextOutA((HDC)hdc, label->x, label->y, label->text, label->length);
        }
        if (created_font != NULL) {
            DeleteObject(created_font);
        }
        if (old_font != NULL) {
            SelectObject((HDC)hdc, old_font);
        }
    }

    return 1U;
}

/* Win32 window procedure for custom DIB-backed splash dialog buttons. */
LRESULT CALLBACK Acknex_CustomButtonControlWndProc(
    HWND hwnd,
    UINT msg,
    WPARAM wparam,
    LPARAM lparam)
{
    K22SplashButton *button;
    const K22SplashDib *dib;

    if (msg == WM_CLOSE || msg == WM_DESTROY) {
        GetWindowLongA(hwnd, 0);
        return 0;
    }

    if (msg == WM_CREATE) {
        const CREATESTRUCTA *create_struct = (const CREATESTRUCTA *)(intptr_t)lparam;
        button = (K22SplashButton *)create_struct->lpCreateParams;
        SetWindowLongA(hwnd, 0, (LONG)(intptr_t)button);
        button->btn_state = K22_BTN_STATE_NORMAL;
        return DefWindowProcA(hwnd, msg, wparam, lparam);
    }

    if (msg == WM_ENABLE) {
        button = (K22SplashButton *)(intptr_t)GetWindowLongA(hwnd, 0);
        if (wparam != 0 && (button->btn_state & K22_BTN_STATE_ENABLED_KEEP) != 0U) {
            Acknex_RenderButtonDIBitsToWindow((K22Hwnd)hwnd, button->dib_normal);
            button->btn_state = K22_BTN_STATE_ENABLE_RESTORE;
            return 1;
        }
        if ((button->btn_state & K22_BTN_STATE_CAPTURED) != 0U) {
            ReleaseCapture();
        }
        if ((s8)button->btn_state >= 0) {
            Acknex_RenderButtonDIBitsToWindow((K22Hwnd)hwnd, button->dib_disabled);
        }
        button->btn_state = K22_BTN_STATE_DISABLED_INIT;
        return 1;
    }

    if (msg == WM_PAINT) {
        PAINTSTRUCT paint_struct;
        HDC hdc;

        button = (K22SplashButton *)(intptr_t)GetWindowLongA(hwnd, 0);
        hdc = BeginPaint(hwnd, &paint_struct);
        if ((s8)button->btn_state < 0) {
            dib = button->dib_disabled;
        } else if ((button->btn_state & K22_BTN_STATE_OVER) != 0U) {
            dib = button->dib_over;
        } else if ((button->btn_state & K22_BTN_STATE_DOWN) != 0U) {
            dib = button->dib_down;
        } else {
            dib = button->dib_normal;
            button->btn_state = (button->btn_state & K22_BTN_STATE_CLEAR_MODE) | K22_BTN_STATE_NORMAL;
        }
        SetStretchBltMode(hdc, COLORONCOLOR);
        SetDIBitsToDevice(
            hdc,
            0,
            0,
            (DWORD)dib->width,
            (DWORD)dib->height,
            0,
            0,
            0U,
            (UINT)dib->height,
            dib->bits,
            dib->bmi,
            DIB_RGB_COLORS);
        EndPaint(hwnd, &paint_struct);
        return 0;
    }

    if (msg == WM_LBUTTONDOWN) {
        SetCapture(hwnd);
        button = (K22SplashButton *)(intptr_t)GetWindowLongA(hwnd, 0);
        Acknex_RenderButtonDIBitsToWindow((K22Hwnd)hwnd, button->dib_down);
        button->btn_state = K22_BTN_STATE_LBTN_DOWN;
        return 1;
    }

    if (msg == WM_NCLBUTTONUP) {
        button = (K22SplashButton *)(intptr_t)GetWindowLongA(hwnd, 0);
        if ((button->btn_state & K22_BTN_STATE_CAPTURED) != 0U) {
            ReleaseCapture();
        }
        button->btn_state &= ~K22_BTN_STATE_CAPTURED;
        return 1;
    }

    if (msg == WM_MOUSEMOVE) {
        u32 packed_coords = (u32)lparam;
        button = (K22SplashButton *)(intptr_t)GetWindowLongA(hwnd, 0);
        if ((button->btn_state & K22_BTN_STATE_CLICKING) != 0U) {
            dib = button->dib_normal;
            if (is_lparam_inside_dib(dib, packed_coords)) {
                Acknex_RenderButtonDIBitsToWindow((K22Hwnd)hwnd, button->dib_down);
                button->btn_state = (button->btn_state & K22_BTN_STATE_CLEAR_MODE) | K22_BTN_STATE_DOWN;
            } else {
                Acknex_RenderButtonDIBitsToWindow((K22Hwnd)hwnd, dib);
                button->btn_state = (button->btn_state & K22_BTN_STATE_CLEAR_MODE) | K22_BTN_STATE_NORMAL;
            }
            return 1;
        }
        if ((button->btn_state & K22_BTN_STATE_CAPTURED) == 0U) {
            SetCapture(hwnd);
            Acknex_RenderButtonDIBitsToWindow((K22Hwnd)hwnd, button->dib_over);
            button->btn_state = K22_BTN_STATE_HOVER_CAPTURE;
            return 1;
        }
        if (is_lparam_inside_dib(button->dib_normal, packed_coords)) {
            return 1;
        }
        ReleaseCapture();
        Acknex_RenderButtonDIBitsToWindow((K22Hwnd)hwnd, button->dib_normal);
        button->btn_state = K22_BTN_STATE_NORMAL;
        return 1;
    }

    if (msg == WM_LBUTTONUP) {
        u32 packed_coords = (u32)lparam;
        ReleaseCapture();
        button = (K22SplashButton *)(intptr_t)GetWindowLongA(hwnd, 0);
        dib = button->dib_normal;
        if (is_lparam_inside_dib(dib, packed_coords)) {
            Acknex_RenderButtonDIBitsToWindow((K22Hwnd)hwnd, button->dib_over);
            button->btn_state = K22_BTN_STATE_OVER;
            PostMessageA(
                GetParent(hwnd),
                WM_COMMAND,
                (WPARAM)GetWindowLongA(hwnd, GWL_ID),
                0);
        } else {
            Acknex_RenderButtonDIBitsToWindow((K22Hwnd)hwnd, dib);
            button->btn_state = K22_BTN_STATE_NORMAL;
        }
        return 1;
    }

    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

/* Renders a bitmap or D3DX TrueType string with alignment, line clipping, shadow, and outline. */
void Acknex_RenderFontStringWithShadowAndOutline(
    K22Font *font,
    const char *str,
    s32 pos_x,
    s32 pos_y,
    u32 flags,
    s32 skip_y,
    s32 *lines_left,
    f32 scale_x,
    f32 scale_y)
{
    s32 screen_w;
    s32 screen_h;
    s32 cur_x = 0;
    s32 cur_y = 0;
    s32 char_advance;
    s32 line_start_x;
    s32 skipped_px = 0;
    u32 draw_flags;
    const char *scan;

    if (font == NULL || str == NULL || *str == '\0') {
        return;
    }

    if (font->cpl == K22_FONT_TRUETYPE_CPL) {
        u32 shadow_color = g_core_state_77 & K22_FONT_D3DX_OPAQUE_ALPHA;
        u32 align_flag = ((flags & CENTER_X) != 0U) ? 1U : 0U;

        if (font->bmap.ptr == NULL) {
            Acknex_DrawTextmodeImpl(
                font->face_name,
                (u32)font->dy,
                (u8)font->dx,
                &font->bmap.ptr);
        }
        if ((flags & K22_FONT_ALPHA_BYPASS_MASK) == 0U) {
            g_core_state_77 |= K22_FONT_D3DX_OPAQUE_ALPHA;
        }
        if ((flags & K22_FONT_OUTLINE_FLAG) != 0U) {
            CAcknexApp_RenderD3DText(
                str,
                pos_x - 1,
                pos_y - 1,
                shadow_color,
                (K22ID3DXFont *)font->bmap.ptr,
                align_flag);
            CAcknexApp_RenderD3DText(
                str,
                pos_x + 1,
                pos_y - 1,
                shadow_color,
                (K22ID3DXFont *)font->bmap.ptr,
                align_flag);
            CAcknexApp_RenderD3DText(
                str,
                pos_x - 1,
                pos_y + 1,
                shadow_color,
                (K22ID3DXFont *)font->bmap.ptr,
                align_flag);
        }
        if ((flags & K22_FONT_SHADOW_OR_OUTLINE) != 0U) {
            CAcknexApp_RenderD3DText(
                str,
                pos_x + 1,
                pos_y + 1,
                shadow_color,
                (K22ID3DXFont *)font->bmap.ptr,
                align_flag);
        }
        CAcknexApp_RenderD3DText(
            str,
            pos_x,
            pos_y,
            g_core_state_77,
            (K22ID3DXFont *)font->bmap.ptr,
            align_flag);
        return;
    }

    screen_w = g_screen_width_px;
    screen_h = g_screen_height_px;
    char_advance = font->dx;

    if (skip_y > 0) {
        const char *line_head = str;
        s32 remaining = skip_y;

        for (scan = str; *scan != '\0' && remaining > 0; scan += 1) {
            if (*scan == '\n') {
                line_head = scan + 1;
                remaining -= font->dy;
            }
        }
        str = line_head;
        skipped_px = remaining;
    }

    if (lines_left != NULL) {
        *lines_left += skipped_px - font->dy;
        if (skipped_px > 0 || *lines_left <= 0) {
            return;
        }
    }

    if ((flags & K22_FONT_TIGHT_SPACE_1) != 0U) {
        char_advance -= 1;
    }
    if ((flags & K22_FONT_TIGHT_SPACE_2) != 0U) {
        char_advance -= 2;
    }

    if ((flags & CENTER_X) != 0U) {
        for (scan = str; *scan != '\0' && *scan != '\n'; scan += 1) {
            cur_x -= char_advance / 2;
        }
    }
    if ((flags & CENTER_Y) != 0U) {
        for (scan = str; *scan != '\0'; scan += 1) {
            if (*scan == '\n') {
                cur_y += font->dy / 2;
            }
        }
        cur_y -= font->dy / 2;
    }

    draw_flags = (flags & K22_FONT_DRAW_FLAG_MASK) | K22_FONT_CHAR_DRAW_FLAG;
    cur_y -= skipped_px;
    line_start_x = cur_x;

    for (; *str != '\0'; str += 1) {
        if (*str == '\n') {
            if (lines_left != NULL) {
                *lines_left -= font->dy;
                if (*lines_left <= 0) {
                    return;
                }
            }
            if ((flags & CENTER_X) != 0U) {
                line_start_x = 0;
                for (scan = str + 1; *scan != '\0' && *scan != '\n'; scan += 1) {
                    line_start_x -= char_advance / 2;
                }
            }
            cur_y += font->dy;
            cur_x = line_start_x;
        } else {
            s32 glyph_idx = (s32)(u8)*str;

            if (font->num < K22_FONT_COMPACT_CHAR_LIMIT) {
                glyph_idx -= K22_FONT_COMPACT_BASE_CHAR;
            }
            if (cur_x + pos_x >= 0
                && cur_y + pos_y >= 0
                && cur_x + char_advance + pos_x < screen_w
                && font->dy + cur_y + pos_y < screen_h
                && glyph_idx >= 0
                && glyph_idx < font->num) {
                s32 dst_x = (s32)((f32)cur_x * scale_x + (f32)pos_x);
                s32 dst_y = (s32)((f32)cur_y * scale_y + (f32)pos_y);

                CRenderEngine_Draw2DPanelBitmapElement(
                    dst_x,
                    dst_y,
                    &font->bmap,
                    font->dx * (glyph_idx % font->cpl),
                    font->dy * (glyph_idx / font->cpl),
                    font->dx,
                    font->dy,
                    draw_flags,
                    scale_x,
                    scale_y);
                draw_flags = 1U;
            }
            cur_x += char_advance;
        }
    }
}

/* Processes panel button hover/click callbacks and mouse dragging of panel sliders. */
u32 Acknex_ProcessPanelMouseHitAndCallbacks(K22Panel *panel)
{
    s32 rel_mouse_x;
    s32 rel_mouse_y;
    K22PanelButton *button;
    K22PanelSlider *slider;
    bool slider_captured;

    if (*g_ack_mouse_mode == 0) {
        return 0U;
    }

    rel_mouse_x = ((s32)g_app_state_19 - panel->base.pos_x) >> ACK_FIXED_SHIFT;
    rel_mouse_y = ((s32)g_app_state_20 - panel->base.pos_y) >> ACK_FIXED_SHIFT;

    for (button = panel->buttons; button != NULL; button = button->next) {
        s32 scaled_x = (button->x * panel->base.scale_x) >> ACK_FIXED_SHIFT;
        s32 scaled_y = (button->y * panel->base.scale_y) >> ACK_FIXED_SHIFT;
        s32 scaled_w = (button->width * panel->base.scale_x) >> ACK_FIXED_SHIFT;
        s32 scaled_h = (button->height * panel->base.scale_y) >> ACK_FIXED_SHIFT;
        bool inside = (rel_mouse_x >= scaled_x
            && rel_mouse_x <= scaled_x + scaled_w
            && rel_mouse_y >= scaled_y
            && rel_mouse_y <= scaled_y + scaled_h);

        if (*g_ack_mouse_valid != 0 && inside) {
            g_bsp_state_5 = 0U;
            g_bsp_state_4 = 0U;
            if (g_app_state_17 == K22_MOUSE_EVT_LEFT_DOWN) {
                *g_ack_event_type = K22_PANEL_MOUSE_CLICK_EVT;
                CCScriptVM_InvokeScriptCallbackWithTwoArgs(
                    button->on_click,
                    (button->id + 1) * ACK_FIXED_SCALE,
                    (s32)(intptr_t)panel);
                *g_ack_event_type = 0;
            } else if (g_app_state_17 == K22_MOUSE_EVT_RIGHT_DOWN) {
                *g_ack_event_type = K22_PANEL_MOUSE_RCLICK_EVT;
                CCScriptVM_InvokeScriptCallbackWithTwoArgs(
                    button->on_leave,
                    (button->id + 1) * ACK_FIXED_SCALE,
                    (s32)(intptr_t)panel);
                *g_ack_event_type = 0;
                button->state = K22_PANEL_BTN_RCLICKED_STATE;
                return 0xFFFFFFFFU;
            } else if (g_scr_state_170 == 0U) {
                if (button->state == 0) {
                    *g_ack_event_type = K22_PANEL_MOUSE_OVER_EVT;
                    CCScriptVM_InvokeScriptCallbackWithTwoArgs(
                        button->on_over,
                        (button->id + 1) * ACK_FIXED_SCALE,
                        (s32)(intptr_t)panel);
                    *g_ack_event_type = 0;
                }
                button->state = K22_PANEL_BTN_OVER_STATE;
                return 0xFFFFFFFFU;
            }
            button->state = K22_PANEL_BTN_CLICKED_STATE;
            return 0xFFFFFFFFU;
        }

        if (button->state < 0) {
            *g_ack_event_type = K22_PANEL_MOUSE_LEAVE_EVT;
            CCScriptVM_InvokeScriptCallbackWithTwoArgs(
                button->on_leave,
                (button->id + 1) * ACK_FIXED_SCALE,
                (s32)(intptr_t)panel);
            *g_ack_event_type = 0;
        }
        button->state = 0;
    }

    slider_captured = false;
    for (slider = panel->sliders; slider != NULL; slider = slider->next) {
        if (g_scr_state_170 != 0U && !slider_captured) {
            s32 *script_var_slot;

            if (slider->var_desc != NULL) {
                script_var_slot = &slider->var_desc->value;
                slider->min_val = slider->var_desc->min_value;
            } else {
                script_var_slot = resolve_panel_var_slot(
                    slider->var_ptr,
                    slider->ptr_flags,
                    slider->struct_offset,
                    slider->field_offset);
            }

            if (slider->is_vertical == 0) {
                if (Acknex_HitTestScaledRect(
                        rel_mouse_x,
                        rel_mouse_y,
                        slider->x,
                        slider->y,
                        ABS(slider->length),
                        slider->knob_height,
                        panel->base.scale_x,
                        panel->base.scale_y) != 0) {
                    s32 clamped_sx = (panel->base.scale_x > 1) ? panel->base.scale_x : 1;
                    f32 scale_fx = (f32)clamped_sx / ACKNEX_FIXED_SCALE_F;
                    s32 center_x = slider->x + (slider->knob_width >> 1);
                    s32 drag_px = (s32)((f32)rel_mouse_x - (f32)center_x * scale_fx);

                    if (slider->length < 0) {
                        drag_px = slider->max_pixels - drag_px;
                    }
                    slider_captured = true;
                    *script_var_slot = (s32)((f32)(slider->step_scale * drag_px) / scale_fx) + slider->min_val;
                }
            } else {
                if (Acknex_HitTestScaledRect(
                        rel_mouse_x,
                        rel_mouse_y,
                        slider->x,
                        slider->y,
                        slider->knob_width,
                        ABS(slider->length),
                        panel->base.scale_x,
                        panel->base.scale_y) != 0) {
                    s32 clamped_sy = (panel->base.scale_y > 1) ? panel->base.scale_y : 1;
                    f32 scale_fy = (f32)clamped_sy / ACKNEX_FIXED_SCALE_F;
                    s32 center_y = slider->y + (slider->knob_height >> 1);
                    s32 drag_px = (s32)((f32)rel_mouse_y - (f32)center_y * scale_fy);

                    if (slider->length < 0) {
                        drag_px = slider->max_pixels - drag_px;
                    }
                    slider_captured = true;
                    *script_var_slot = (s32)((f32)(slider->step_scale * drag_px) / scale_fy) + slider->min_val;
                }
            }

            if (slider->var_desc != NULL) {
                if (slider->var_desc->value < slider->var_desc->min_value) {
                    slider->var_desc->value = slider->var_desc->min_value;
                } else if (slider->var_desc->value > slider->var_desc->max_value) {
                    slider->var_desc->value = slider->var_desc->max_value;
                }
            } else {
                if (*script_var_slot < slider->min_val) {
                    *script_var_slot = slider->min_val;
                } else if (*script_var_slot > slider->max_val) {
                    *script_var_slot = slider->max_val;
                }
            }
        }
    }

    return slider_captured ? 0xFFFFFFFFU : 0U;
}

/* Releases the active splash screen resource block if loaded. */
u32 Acknex_ReleaseSplashScreenResource(void)
{
    K22SplashRoot *splash_root = (K22SplashRoot *)(uintptr_t)g_core_state_166;

    if (splash_root != NULL) {
        if (splash_root->is_packed_block != 0U) {
            Acknex_GlobalUnlockAndFree(splash_root);
        } else {
            Acknex_FreeSplashDialogControls(splash_root);
        }
        g_core_state_166 = 0U;
    }
    return 0U;
}

/* Releases owned pixel buffers and D3D texture COM interfaces on the texture object list. */
void Acknex_ReleaseObjectTextures(void)
{
    K22TextureObject *tex_obj;

    for (tex_obj = (K22TextureObject *)(uintptr_t)g_ren_state_52;
         tex_obj != NULL;
         tex_obj = tex_obj->next) {
        if (tex_obj->pixel_data != NULL && (tex_obj->flags & K22_TEX_OWNED_DATA_FLAG) != 0U) {
            Acknex_StrForNumImpl(tex_obj->pixel_data);
            tex_obj->pixel_data = NULL;
        }
        if (tex_obj->d3d_tex != NULL) {
            tex_obj->d3d_tex->lpVtbl->Release(tex_obj->d3d_tex);
            tex_obj->d3d_tex = NULL;
        }
    }

    CAcknexApp_FreeLinkedNodeChain((struct K22LinkedNode **)(void *)&g_ren_state_52);
}

/* Switches the main window into full display mode and caches desktop screen bounds. */
void Acknex_ConfigureDisplayWindowMetrics(void)
{
    K22SplashScreen *screen = (K22SplashScreen *)(uintptr_t)g_core_state_197;

    if (screen != NULL) {
        Acknex_DestroySplashWindowHandles(
            (K22Hwnd)(uintptr_t)g_ren_state_35,
            (u32 *)(void *)&g_core_state_193,
            screen,
            0,
            1);
    }

    Acknex_FindSplashControlById(
        (K22SplashScreen **)(void *)&g_core_state_197,
        K22_SPLASH_CTRL_ID_DISPLAY);
    SetWindowLongA(
        (HWND)(intptr_t)g_ren_state_35,
        GWL_STYLE,
        (LONG)K22_WS_DISPLAY_WINDOW_STYLE);
    g_app_state_174 = (u32)(GetSystemMetrics(SM_CXSCREEN) - 1);
    g_app_state_175 = (u32)(GetSystemMetrics(SM_CYSCREEN) - 1);
}

/* Frees all 6 linked element lists (digits, bars, windows, buttons, sliders, aux) on a panel. */
void Acknex_FreePanelElements(K22Panel *panel)
{
    if (panel->digits != NULL) {
        Acknex_PurgeLinkedListByNextOffset(&panel->digits, 0);
    }
    if (panel->bars != NULL) {
        Acknex_PurgeLinkedListByNextOffset(&panel->bars, 0);
    }
    if (panel->windows != NULL) {
        Acknex_PurgeLinkedListByNextOffset(&panel->windows, 0);
    }
    if (panel->buttons != NULL) {
        Acknex_PurgeLinkedListByNextOffset(&panel->buttons, 0);
    }
    if (panel->unknown_64 != NULL) {
        Acknex_PurgeLinkedListByNextOffset(&panel->unknown_64, 0);
    }
    if (panel->sliders != NULL) {
        Acknex_PurgeLinkedListByNextOffset(&panel->sliders, 0);
    }
}

/* Configures the main engine window for dedicated server console display. */
void Acknex_ConfigureDedicatedServerWindow(void)
{
    char title_buf[K22_SERVER_TITLE_BUF_LEN];
    K22SplashScreen *screen = (K22SplashScreen *)(uintptr_t)g_core_state_197;
    HWND hwnd = (HWND)(intptr_t)g_ren_state_35;

    if (screen != NULL) {
        Acknex_DestroySplashWindowHandles(
            (K22Hwnd)hwnd,
            (u32 *)(void *)&g_core_state_193,
            screen,
            0,
            1);
    }

    sprintf(title_buf, "%s Server", (const char *)(void *)&g_ent_state_30);
    SetWindowTextA(hwnd, title_buf);
    Acknex_ModifyWindowStyleFlags(
        (K22Hwnd)hwnd,
        K22_WS_SERVER_WINDOW_MASK,
        K22_WS_SERVER_WINDOW_STYLE);
    SetWindowPos(hwnd, NULL, 0, 0, 0, 0, K22_SWP_SERVER_WINDOW_FLAGS);
}

/* Word-wraps and writes text into the GDI console buffer based on GetTextExtentPointA widths. */
void Acknex_DrawWordWrappedText(
    K22Hdc hdc,
    K22ConsoleState *console,
    const char *text,
    s32 length)
{
    s32 cursor = 0;

    while (cursor < length) {
        s32 line_end;
        s32 remain_plus_one;

        while (cursor < length && (text[cursor] == '\n' || text[cursor] == '\r')) {
            Acknex_WriteConsoleWindowText(hdc, console, "\n", 1U);
            cursor += 1;
        }
        if (cursor >= length) {
            return;
        }

        line_end = cursor;
        while (line_end < length && text[line_end] != '\n' && text[line_end] != '\r') {
            line_end += 1;
        }

        remain_plus_one = (line_end - cursor) + 1;
        while (remain_plus_one > 1) {
            s32 fit_len = remain_plus_one;
            SIZE text_extent;

            do {
                fit_len -= 1;
                if (!GetTextExtentPointA((HDC)hdc, text + cursor, fit_len, &text_extent)) {
                    break;
                }
            } while (text_extent.cx > console->width - console->cursor_x);

            if (fit_len < 1) {
                Acknex_WriteConsoleWindowText(hdc, console, "\n", 1U);
            } else {
                s32 next_x;

                Acknex_WriteConsoleWindowText(hdc, console, text + cursor, (u32)fit_len);
                cursor += fit_len;
                next_x = console->cursor_x + text_extent.cx;
                remain_plus_one = (line_end - cursor) + 1;
                console->cursor_x = next_x;
                if (next_x >= console->width) {
                    Acknex_WriteConsoleWindowText(hdc, console, "\n", 1U);
                }
            }
        }

        if (line_end >= length) {
            return;
        }
    }
}

/* Opens the acklog file and writes engine version, OS version, username, and CLI options. */
void Acknex_DetectWindowsVersionAndUser(void)
{
    const char *log_filename;
    time_t now_time;
    const char *time_str;
    OSVERSIONINFOA os_info;
    CHAR user_name[24];
    DWORD name_len;
    const char *platform_label;

    if (g_core_state_87 == 0U) {
        return;
    }

    if (g_render_freeze_flag == (s32)K22_LOG_CLIENT_MODE) {
        log_filename = "acklog_cl.txt";
    } else if (((u32)g_render_freeze_flag & K22_LOG_SERVER_FLAG) == 0U) {
        log_filename = "acklog.txt";
    } else {
        log_filename = "acklog_sv.txt";
    }

    Acknex_FileDispatch_FileCpy(log_filename, -1, 1, NULL);
    g_core_state_88 = (u32)(uintptr_t)fopen((const char *)(void *)&g_scr_state_163, "wt");

    now_time = time(NULL);
    time_str = ctime(&now_time);
    Acknex_DiagImpl("Log of %s %s run at %s", "A6 engine", "6.31.4", time_str);

    os_info.dwOSVersionInfoSize = (DWORD)sizeof(OSVERSIONINFOA);
    GetVersionExA(&os_info);
    name_len = K22_LOG_USERNAME_BUF_LEN;
    GetUserNameA(user_name, &name_len);

    platform_label = (os_info.dwPlatformId == K22_LOG_OS_PLATFORM_NT)
        ? "NT/2000/XP"
        : "95/98/ME";

    Acknex_DiagImpl(
        "%s on Windows %s version %d.%d Build %d",
        user_name,
        platform_label,
        (u32)os_info.dwMajorVersion,
        (u32)os_info.dwMinorVersion,
        (u32)(u16)os_info.dwBuildNumber);
    Acknex_DiagImpl("\nOptions %s\n", (const char *)(uintptr_t)g_core_state_177);
}

/* Updates window activation state, flushes keyboard ring, and acquires or releases input devices. */
u32 Acknex_OnWindowActivationChangeMouse(u32 unused_hwnd, s32 active)
{
    (void)unused_hwnd;

    if ((s32)g_app_state_172 != active) {
        g_app_state_172 = (u32)active;
        Acknex_FlushKeyboardRingBuffer();
        if ((g_app_state_173 & K22_INPUT_ACTIVE_FLAG) != 0U
            && (g_app_state_173 & K22_INPUT_NO_AUTO_ACQUIRE) == 0U) {
            if (active != 1) {
                CAcknexApp_ReleaseInputDevicesByMask(K22_INPUT_ALL_DEVICES_MASK);
                return 1U;
            }
            CAcknexApp_AcquireInputDevicesByMask(K22_INPUT_ALL_DEVICES_MASK);
        }
    }
    return 0U;
}

/* Releases all UI panels, text objects, and sky layer wrappers on the global UI list. */
void Acknex_FreePanelsAndTexts(void)
{
    K22UiListEntry *entry = (K22UiListEntry *)(uintptr_t)g_ent_state_21;

    while (entry != NULL) {
        g_ent_state_21 = (u32)(uintptr_t)entry->header.link.next;
        if (entry->header.type == K22_UI_TYPE_SKY) {
            Acknex_Thunk_StrForNumImpl(&entry->sky.entity);
        } else if (entry->header.type == K22_UI_TYPE_TEXT) {
            Acknex_StrForNumImpl(entry->text.strings_array);
        } else if (entry->header.type == K22_UI_TYPE_PANEL) {
            Acknex_FreePanelElements(&entry->panel);
        }
        Acknex_StrForNumImpl(entry);
        entry = (K22UiListEntry *)(uintptr_t)g_ent_state_21;
    }

    g_ent_state_21 = 0U;
    g_core_state_95 = 0U;
}

/* Renders all active sky layers, 3D scene quad transition, panels, and text objects in layer order. */
void Acknex_RenderAllViewsPanelsAndTexts(void)
{
    bool need_scene_quad = true;
    K22UiListEntry *entry;
    const s32 *layer_threshold = (const s32 *)(uintptr_t)g_core_state_133;

    g_bsp_state_5 = 0U;
    g_bsp_state_4 = 0U;
    Acknex_UpdateMousePositionAndHitTest();
    CRenderEngine_RenderSkyEntityLayers(NULL, 0);

    for (entry = (K22UiListEntry *)(uintptr_t)g_ent_state_21;
         entry != NULL;
         entry = (K22UiListEntry *)entry->header.link.next) {
        u32 flags;

        if (need_scene_quad
            && (entry->header.link.next == NULL || entry->header.layer >= *layer_threshold)) {
            CRenderEngine_RenderFullscreenTexturedQuad();
            need_scene_quad = false;
        }

        flags = (u32)entry->header.flags;
        if ((flags & K22_PANEL_VISIBLE_FLAG) == 0U) {
            if ((flags & K22_PANEL_RENDERED_FLAG) != 0U) {
                entry->header.flags = (s32)(flags & ~K22_PANEL_RENDERED_FLAG);
            }
            continue;
        }

        if (entry->header.type == K22_UI_TYPE_SKY) {
            if (((u32)entry->sky.entity.flags2 & SKY) == 0U) {
                CRenderEngine_RenderSkyEntityLayers(&entry->sky.entity, entry->header.layer);
            }
        } else if (entry->header.type == K22_UI_TYPE_TEXT) {
            Acknex_RenderTextObjectLines(&entry->text);
        } else if (entry->header.type == K22_UI_TYPE_PANEL) {
            if ((flags & K22_PANEL_RENDERED_FLAG) == 0U) {
                K22PanelButton *button;
                for (button = entry->panel.buttons; button != NULL; button = button->next) {
                    button->state = 0;
                }
            }
            Acknex_RenderPanel(&entry->panel);
        }

        entry->header.flags = (s32)((u32)entry->header.flags | K22_PANEL_RENDERED_FLAG);
    }
}
