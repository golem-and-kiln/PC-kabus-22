/* Selects active model/sprite skin slots, detail textures, and triggers D3D texture upload. */

#include "entity/entity_animation_ops.h"

/* Resolves active primary/secondary/detail skin bitmaps for the current rendered entity. */
void CWorldEntityMgr_ComputeMeshKeyframes(void)
{
    K22OpsEntity *entity = (K22OpsEntity *)(uintptr_t)g_bsp_state_43;
    const K22OpsModelData *model_data = (const K22OpsModelData *)(uintptr_t)g_ren_state_332;
    const K22OpsModelMetrics *metrics;
    K22OpsAssetDesc *lod_asset;
    K22OpsAssetDesc *skin_override;
    K22OpsBmap *skin_table;
    K22OpsBmap *primary_skin;
    s32 skin_idx;
    s32 next_idx;

    if (entity->base.skin < ACK_VAR_FROM_INT(1)) {
        entity->base.skin = ACK_VAR_FROM_INT(1);
    } else {
        s32 max_skin = model_data->num_skins << ACK_FIXED_SHIFT;
        if (entity->base.skin > max_skin) {
            entity->base.skin = max_skin;
        }
    }

    entity = (K22OpsEntity *)(uintptr_t)g_bsp_state_43;
    model_data = (const K22OpsModelData *)(uintptr_t)g_ren_state_332;
    skin_idx = (entity->base.skin >> ACK_FIXED_SHIFT) - 1;
    skin_override = entity->skin_override;

    if (skin_override != NULL && (skin_override->flags & K22_OPS_ASSET_FLAG_SPRITE) != 0U) {
        const K22OpsSpriteSet *sprite_set = (const K22OpsSpriteSet *)skin_override->data;

        if (skin_idx < 0) {
            skin_idx = 0;
        } else if (skin_idx > sprite_set->frame_count - 1) {
            skin_idx = sprite_set->frame_count - 1;
        }

        primary_skin = sprite_set->frames[skin_idx];
        if (primary_skin->d3dtex == NULL) {
            CAssetLoader_UploadSpriteFrameTextureToD3D(skin_override, primary_skin);
            entity = (K22OpsEntity *)(uintptr_t)g_bsp_state_43;
            model_data = (const K22OpsModelData *)(uintptr_t)g_ren_state_332;
        }
    } else {
        const u8 *model_bytes = (const u8 *)model_data;

        skin_table = (K22OpsBmap *)(void *)&model_bytes[model_data->skins_offset];
        primary_skin = &skin_table[skin_idx];
    }

    metrics = (const K22OpsModelMetrics *)(uintptr_t)g_ren_state_299;
    g_ren_state_26 = (u32)(uintptr_t)primary_skin;
    g_ren_state_27 = 0U;
    g_ren_state_28 = 0U;
    g_ren_state_29 = 0U;
    g_ren_state_301 = 0U;

    next_idx = skin_idx + 1;
    if (next_idx < metrics->num_skins) {
        const u8 *model_bytes = (const u8 *)model_data;
        K22OpsBmap *secondary_skin;

        skin_table = (K22OpsBmap *)(void *)&model_bytes[model_data->skins_offset];
        secondary_skin = &skin_table[next_idx];
        g_ren_state_27 = (u32)(uintptr_t)secondary_skin;
        next_idx += 1;

        if (next_idx < metrics->num_skins) {
            g_ren_state_28 = (u32)(uintptr_t)&skin_table[next_idx];
            next_idx += 1;
            if (next_idx < metrics->num_skins) {
                g_ren_state_29 = (u32)(uintptr_t)&skin_table[next_idx];
            }
        }

        lod_asset = (K22OpsAssetDesc *)(uintptr_t)g_ren_state_482;
        if (secondary_skin != NULL &&
            (lod_asset->flags & K22_OPS_ASSET_FLAG_TERRAIN) != 0U &&
            *g_ack_detail_size != 0 &&
            (g_bsp_state_3 & K22_OPS_BSP_CAPS_MULTITEX_OK) != 0U &&
            secondary_skin->width != primary_skin->width) {
            g_ren_state_301 = (u32)(uintptr_t)secondary_skin;
        }

        if (primary_skin->d3dtex == NULL) {
            CAssetLoader_UploadModelSkinTexturesToD3D(
                lod_asset,
                (s32)(entity->internal_flags & K22_OPS_ENTITY_SKIN_NO_ALPHA));
        }
    }
}
