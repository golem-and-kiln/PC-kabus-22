/* Extended Acknex render API: blinking cursor string rendering and builtin default material presets. */

#include "render/acknex_render_api_ext.h"

/* Allocates and configures one builtin engine material preset by uniform color/power settings. */
static AcknexTypesMATERIAL *create_builtin_material_preset(
    const char *name,
    var sun_albedo,
    var ambient_rgb,
    var diffuse_rgb,
    var specular_rgb,
    var emissive_rgb,
    var power)
{
    AcknexTypesMATERIAL *mat = Acknex_MtlCreateImpl(name);

    mat->sun_albedo = sun_albedo;
    mat->ambient_red = ambient_rgb;
    mat->ambient_green = ambient_rgb;
    mat->ambient_blue = ambient_rgb;
    mat->diffuse_red = diffuse_rgb;
    mat->diffuse_green = diffuse_rgb;
    mat->diffuse_blue = diffuse_rgb;
    mat->specular_red = specular_rgb;
    mat->specular_green = specular_rgb;
    mat->specular_blue = specular_rgb;
    mat->emissive_red = emissive_rgb;
    mat->emissive_green = emissive_rgb;
    mat->emissive_blue = emissive_rgb;
    mat->power = power;
    return mat;
}

/* Renders a font string with an optional blinking edit cursor glyph and updates remaining line height. */
void Acknex_RenderStringWithCursor(
    K22Font *font,
    AcknexTypesSTRING *str_obj,
    s32 pos_x,
    s32 pos_y,
    u32 flags,
    s32 skip_y,
    s32 *lines_left,
    f32 scale_x,
    f32 scale_y)
{
    K22RenderStringEx *str_ext = (K22RenderStringEx *)str_obj;
    s32 cursor_pos;

    if (str_obj == NULL || str_obj->chars == NULL || font == NULL) {
        return;
    }

    cursor_pos = str_ext->cursor_pos;
    if (cursor_pos != -1) {
        char orig_glyph = str_obj->chars[cursor_pos];

        if (((u32)(*g_ack_total_ticks) & K22_CURSOR_BLINK_BIT) == 0U) {
            str_obj->chars[cursor_pos] = K22_CURSOR_GLYPH_CHAR;
        }
        if (orig_glyph == '\0') {
            str_obj->chars[cursor_pos + 1] = '\0';
        }

        Acknex_RenderFontStringWithShadowAndOutline(
            font, str_obj->chars, pos_x, pos_y, flags, skip_y, lines_left, scale_x, scale_y);
        str_obj->chars[cursor_pos] = orig_glyph;
        return;
    }

    if (str_obj->chars[0] != '\0') {
        Acknex_RenderFontStringWithShadowAndOutline(
            font, str_obj->chars, pos_x, pos_y, flags, skip_y, lines_left, scale_x, scale_y);
        if (font->cpl == -1) {
            *lines_left -= font->dy * str_ext->line_count;
        }
    }
}

/* Creates and registers the 10 builtin Acknex engine materials (mat_flat .. mat_shadow). */
void Acknex_InitBuiltinDefaultMaterials(void)
{
    AcknexTypesMATERIAL *mat_shadow;

    g_ren_state_32 = (u32)(uintptr_t)create_builtin_material_preset(
        "mat_flat", K22_MTL_VAL_100, K22_MTL_VAL_200, K22_MTL_VAL_128, 0, 0, 0);
    g_core_state_36 = (u32)(uintptr_t)create_builtin_material_preset(
        "mat_shaded", 0, K22_MTL_VAL_255, K22_MTL_VAL_255, 0, 0, 0);
    g_ent_state_17 = (u32)(uintptr_t)create_builtin_material_preset(
        "mat_terrain", K22_MTL_VAL_50, K22_MTL_VAL_200, K22_MTL_VAL_255, 0, 0, 0);
    g_ent_state_16 = (u32)(uintptr_t)create_builtin_material_preset(
        "mat_model", K22_MTL_VAL_50, K22_MTL_VAL_200, K22_MTL_VAL_255, 0, 0, 0);
    g_ent_state_18 = (u32)(uintptr_t)create_builtin_material_preset(
        "mat_sprite", 0, K22_MTL_VAL_200, K22_MTL_VAL_128, 0, 0, 0);
    g_core_state_37 = (u32)(uintptr_t)create_builtin_material_preset(
        "mat_particle", 0, K22_MTL_VAL_200, 0, 0, 0, 0);
    g_ren_state_33 = (u32)(uintptr_t)create_builtin_material_preset(
        "mat_unlit", 0, 0, 0, 0, K22_MTL_VAL_128, 0);
    g_ent_state_19 = (u32)(uintptr_t)create_builtin_material_preset(
        "mat_metal", K22_MTL_VAL_50, K22_MTL_VAL_100, K22_MTL_VAL_100, K22_MTL_VAL_200, 0, K22_MTL_VAL_4);
    g_ent_state_20 = (u32)(uintptr_t)create_builtin_material_preset(
        "mat_sky", 0, K22_MTL_VAL_255, 0, 0, 0, 0);

    mat_shadow = create_builtin_material_preset("mat_shadow", 0, 0, 0, 0, 0, 0);
    mat_shadow->alpha = K22_MTL_VAL_50;
    g_core_state_38 = (u32)(uintptr_t)mat_shadow;
}
