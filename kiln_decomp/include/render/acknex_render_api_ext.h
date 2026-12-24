#ifndef K22_RENDER_ACKNEX_RENDER_API_EXT_H
#define K22_RENDER_ACKNEX_RENDER_API_EXT_H

/* =========================================================================
 * Extended Acknex Render API: Cursor String Draw & Builtin Default Materials
 * ========================================================================= */

#include "engine_globals.h"
#include "core/ui_panels_text_ops.h"

/* Cursor blink & builtin material fixed-point preset constants */
#define K22_CURSOR_BLINK_BIT            0x00001000U
#define K22_CURSOR_GLYPH_CHAR           '\x7F'
#define K22_MTL_VAL_255                 0x0003FC00
#define K22_MTL_VAL_200                 0x00032000
#define K22_MTL_VAL_128                 0x00020000
#define K22_MTL_VAL_100                 0x00019000
#define K22_MTL_VAL_50                  0x0000C800
#define K22_MTL_VAL_4                   0x00001000

#pragma pack(push, 4)

typedef struct K22RenderStringEx {
    AcknexTypesSTRING base;
    s32    line_count;
    s32    cursor_pos;
} K22RenderStringEx;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22RenderStringEx, line_count) == 0x18, "K22RenderStringEx.line_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderStringEx, cursor_pos) == 0x1C, "K22RenderStringEx.cursor_pos mismatch");

/* Cross-module globals & prototypes (verified in symbol_addrs.txt) */
extern u32 g_ren_state_32;
extern u32 g_ren_state_33;
extern u32 g_core_state_36;
extern u32 g_core_state_37;
extern u32 g_core_state_38;
extern u32 g_ent_state_16;
extern u32 g_ent_state_17;
extern u32 g_ent_state_18;
extern u32 g_ent_state_19;
extern u32 g_ent_state_20;

AcknexTypesMATERIAL *Acknex_MtlCreateImpl(const char *name);

/* Module functions (render/acknex_render_api_ext) */
void Acknex_RenderStringWithCursor(
    K22Font *font,
    AcknexTypesSTRING *str_obj,
    s32 pos_x,
    s32 pos_y,
    u32 flags,
    s32 skip_y,
    s32 *lines_left,
    f32 scale_x,
    f32 scale_y
);
void Acknex_InitBuiltinDefaultMaterials(void);

#endif /* K22_RENDER_ACKNEX_RENDER_API_EXT_H */
