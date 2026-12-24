/* Auxiliary core Acknex runtime: linked object header allocation, action/skill registration, paths, and bone blending. */

#include "core/acknex_runtime_aux.h"
#include <string.h>

/* Allocates and links a zero-initialized object header, optionally registering it as a symbol. */
AcknexTypesVIEW *Acknex_AllocateObjectHeader(
    const char *name,
    s32 sym_type,
    u32 type_tag,
    u32 struct_size,
    void **list_head)
{
    K22CoreSymbolEntry *sym_entry = NULL;
    K22RuntimeObjHeader *obj;
    K22RuntimeObjHeader *head;

    g_ren_state_53 = K22_AUX_OBJ_HDR_STATE_INIT;
    if (name != NULL) {
        s32 sym_status = Acknex_RegisterSymbol(name, sym_type, NULL, 0);
        sym_entry = (K22CoreSymbolEntry *)(uintptr_t)g_ren_state_48;
        if (sym_status == -2 || sym_entry == NULL) {
            return NULL;
        }
        if (sym_entry->obj_ptr != NULL) {
            return (AcknexTypesVIEW *)sym_entry->obj_ptr;
        }
    }

    obj = (K22RuntimeObjHeader *)Acknex_AllocZeroMemory(struct_size);
    head = (K22RuntimeObjHeader *)*list_head;
    if (head == NULL) {
        type_tag += 1U;
    } else {
        type_tag = (head->handle_id & K22_AUX_OBJ_HANDLE_ID_MASK) + 1U + type_tag;
    }
    obj->handle_id = type_tag;
    obj->next = head;
    *list_head = obj;

    if (name != NULL) {
        sym_entry->obj_ptr = obj;
        obj->name = sym_entry->name;
    }
    return (AcknexTypesVIEW *)obj;
}

/* Registers a script action/bitmap symbol entry and allocates its 24-byte descriptor block. */
s32 Acknex_RegisterBitmapSymbol(const char *name)
{
    s32 sym_status;
    K22CoreSymbolEntry *sym_entry;
    K22ActionScriptObj *action_obj;

    g_core_state_144 = 0U;
    sym_status = Acknex_RegisterSymbol(name, K22_AUX_SYM_TYPE_ACTION, NULL, 0);
    if (sym_status == -2) {
        return -2;
    }
    sym_entry = (K22CoreSymbolEntry *)(uintptr_t)g_ren_state_48;
    if (sym_entry == NULL) {
        return -1;
    }

    action_obj = (K22ActionScriptObj *)sym_entry->obj_ptr;
    if (action_obj == NULL) {
        action_obj = (K22ActionScriptObj *)Acknex_AllocZeroMemory(K22_AUX_ACTION_ALLOC_BYTES);
        if (action_obj == NULL) {
            return -2;
        }
        action_obj->next = (K22ActionScriptObj *)(uintptr_t)g_scr_state_176;
        g_scr_state_176 = (u32)(uintptr_t)action_obj;
        sym_entry->obj_ptr = action_obj;
        action_obj->name = sym_entry->name;
    }

    g_core_state_144 = (u32)(uintptr_t)action_obj;
    action_obj->action_type = K22_AUX_ACTION_DEFAULT_TYPE;
    action_obj->entry_ptr = &action_obj->reserved_0c;
    return 0;
}

/* Registers a script skill symbol entry and links its 24-byte variable node if not yet allocated. */
s32 Acknex_RegisterSkillSymbol(const char *name)
{
    s32 sym_status;
    K22CoreSymbolEntry *sym_entry;
    K22CoreScriptSymbol *skill_obj;

    g_core_state_107 = 0U;
    sym_status = Acknex_RegisterSymbol(name, K22_AUX_SYM_TYPE_SKILL, NULL, 0);
    if (sym_status == -2) {
        return -2;
    }
    sym_entry = (K22CoreSymbolEntry *)(uintptr_t)g_ren_state_48;
    if (sym_entry == NULL) {
        return -1;
    }

    skill_obj = (K22CoreScriptSymbol *)sym_entry->obj_ptr;
    if (skill_obj != NULL) {
        g_core_state_107 = (u32)(uintptr_t)skill_obj;
        return 0;
    }

    skill_obj = (K22CoreScriptSymbol *)Acknex_AllocZeroMemory((u32)sizeof(K22CoreScriptSymbol));
    if (skill_obj == NULL) {
        return -2;
    }

    memset(skill_obj, 0, sizeof(K22CoreScriptSymbol));
    skill_obj->next = (K22CoreScriptSymbol *)(uintptr_t)g_core_state_136;
    g_core_state_136 = (u32)(uintptr_t)skill_obj;
    sym_entry->obj_ptr = skill_obj;
    skill_obj->name = sym_entry->name;
    g_core_state_107 = (u32)(uintptr_t)skill_obj;
    return 0;
}

/* Appends a search path or WRS resource path to the corresponding engine table if not present. */
u32 Acknex_AddFolderOrAddResource(const char *path, s32 is_resource)
{
    char **path_table;
    s32 slot_idx;

    if (path == NULL) {
        return 0U;
    }

    path_table = (is_resource != 0)
        ? (char **)(void *)&g_core_state_100
        : (char **)(void *)&g_core_state_99;

    for (slot_idx = 0; slot_idx <= K22_AUX_PATH_SLOT_MAX; slot_idx += 1) {
        size_t path_len;
        char *copy_buf;

        if (path_table[slot_idx] != NULL) {
            if (_stricmp(path_table[slot_idx], path) == 0) {
                return 1U;
            }
            continue;
        }

        path_len = strlen(path);
        copy_buf = (char *)Acknex_EngineAllocAligned((u32)(path_len + 2U));
        path_table[slot_idx] = copy_buf;
        strcpy(copy_buf, path);
        if (path_len > 0U && copy_buf[path_len - 1U] != '\\') {
            strcat(copy_buf, "\\");
        }
        path_table[slot_idx + 1] = NULL;
        return 1U;
    }

    return 0U;
}

/* Blends/interpolates skeletal bone transform matrices across one or two animation frames. */
void Acknex_InterpolateModelFrameVertices(
    K22AnimEntity *entity,
    const K22ModelAnimFrame *cur_frame,
    const K22ModelAnimFrame *next_frame,
    f32 frame_frac,
    f32 blend_weight,
    s32 additive_flag)
{
    K22ModelAssetHeader *model_asset = entity->model_asset;
    const u8 *model_bytes;
    K22ModelBoneState *bone_states;
    const K22ModelBoneTransform *cur_bones;
    f32 inv_weight;
    f32 inv_frac;
    s32 bone_idx;

    if (model_asset == NULL || (model_asset->flags & K22_MODEL_BONE_FLAG_MASK) == 0U) {
        return;
    }

    model_bytes = (const u8 *)model_asset->model_data;
    g_ren_state_332 = (u32)(uintptr_t)model_bytes;
    g_ren_state_299 = (u32)(uintptr_t)&model_bytes[model_asset->model_data[0]];
    g_ren_state_482 = (u32)(uintptr_t)model_asset;

    if (entity->bone_slot_base == NULL) {
        return;
    }

    bone_states = CWorldEntityMgr_GetOrBuildEntityBoneBuffer(entity);
    cur_bones = (const K22ModelBoneTransform *)(const void *)cur_frame->verts;
    inv_weight = 1.0f - blend_weight;
    inv_frac = 1.0f - frame_frac;

    for (bone_idx = 0; bone_idx < cur_frame->bone_count; bone_idx += 1) {
        const K22ModelBoneTransform *bone = &cur_bones[bone_idx];
        K22ModelBoneState *state = &bone_states[bone->bone_index];
        s32 elem_idx;

        if (blend_weight == 0.0f) {
            if (additive_flag != 0) {
                memcpy(state->mat_prev, state->mat_cur, sizeof(state->mat_prev));
                mw_proc_0047d309(state->mat_cur, state->mat_cur, bone->matrix);
            } else {
                memcpy(state->mat_cur, bone->matrix, sizeof(state->mat_cur));
            }
        } else {
            f32 cur_scale = (next_frame == NULL) ? inv_weight : (inv_frac * inv_weight);
            for (elem_idx = 0; elem_idx < K22_MODEL_BONE_MATRIX_FLOATS; elem_idx += 1) {
                state->mat_cur[elem_idx] =
                    blend_weight * state->mat_cur[elem_idx] + cur_scale * bone->matrix[elem_idx];
            }
        }
        state->dirty_flag = 1;
    }

    if (next_frame != NULL) {
        const K22ModelBoneTransform *next_bones =
            (const K22ModelBoneTransform *)(const void *)next_frame->verts;

        for (bone_idx = 0; bone_idx < next_frame->bone_count; bone_idx += 1) {
            const K22ModelBoneTransform *bone = &next_bones[bone_idx];
            K22ModelBoneState *state = &bone_states[bone->bone_index];
            s32 elem_idx;

            if (blend_weight == 0.0f) {
                if (additive_flag == 0) {
                    for (elem_idx = 0; elem_idx < K22_MODEL_BONE_MATRIX_FLOATS; elem_idx += 1) {
                        state->mat_cur[elem_idx] =
                            inv_frac * state->mat_cur[elem_idx] + frame_frac * bone->matrix[elem_idx];
                    }
                } else {
                    f32 scaled_prev[K22_MODEL_BONE_MATRIX_FLOATS];
                    f32 mul_out[K22_MODEL_BONE_MATRIX_FLOATS];

                    for (elem_idx = 0; elem_idx < K22_MODEL_BONE_MATRIX_FLOATS; elem_idx += 1) {
                        scaled_prev[elem_idx] = frame_frac * state->mat_prev[elem_idx];
                    }
                    mw_proc_0047d309(mul_out, scaled_prev, bone->matrix);
                    for (elem_idx = 0; elem_idx < K22_MODEL_BONE_MATRIX_FLOATS; elem_idx += 1) {
                        state->mat_cur[elem_idx] =
                            mul_out[elem_idx] + inv_frac * state->mat_cur[elem_idx];
                    }
                }
            } else {
                f32 next_scale = inv_weight * frame_frac;
                for (elem_idx = 0; elem_idx < K22_MODEL_BONE_MATRIX_FLOATS; elem_idx += 1) {
                    state->mat_cur[elem_idx] =
                        next_scale * bone->matrix[elem_idx] + state->mat_cur[elem_idx];
                }
            }
            state->dirty_flag = 1;
        }
    }

    entity->anim_flags |= K22_ENTITY_ANIM_DIRTY_BIT;
    model_asset->flags |= K22_MODEL_ASSET_UPDATED_BIT;
}
