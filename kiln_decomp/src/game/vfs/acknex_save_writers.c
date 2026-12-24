/* Save-game section writers for materials, persistent blocks, pointer fixups, script state, UI, views, and BSP collision. */

#include "vfs/acknex_save_writers.h"

static u32 get_save_fixup_object_id(const K22SavePtrFixup *fixup)
{
    if (fixup == NULL || fixup->resolved_ptr == 0U) {
        return SAVE_SENTINEL_ID;
    }

    switch (fixup->obj_type) {
    case 1U:
    case 4U:
    case 5U:
    case 6U:
    case 8U:
    case 11U:
    case 18U:
    case 19U:
        return *(const u32 *)(uintptr_t)fixup->resolved_ptr;
    default:
        return SAVE_SENTINEL_ID;
    }
}

static u32 encode_script_event_id(const void *target_obj)
{
    s32 event_id;

    if (target_obj == NULL) {
        return SAVE_SENTINEL_ID;
    }
    event_id = *(const s32 *)target_obj;
    if (event_id >= SAVE_SCRIPT_EVENT_MIN_ID && event_id <= (s32)g_scr_state_59) {
        return (u32)event_id;
    }
    return 0U;
}

static void write_event_callback_slot(u32 slot_value)
{
    CSaveSystem_WriteBufferDword(encode_script_event_id((const void *)(uintptr_t)slot_value));
}

static u32 get_linked_object_id(const void *obj)
{
    if (obj == NULL) {
        return SAVE_SENTINEL_ID;
    }
    return *(const u32 *)obj;
}

static s32 write_entity_mesh_state_entry(const K22MeshStateEntry *entry, s32 size_only)
{
    const K22MeshOwner *owner = entry->owner;
    const K22MeshSubNode *target_sub;
    s32 sub_index = 0;

    if (owner == NULL || entry->sub_node == NULL) {
        return 0;
    }

    target_sub = entry->sub_node;
    if ((u32)(uintptr_t)owner == g_scr_state_128) {
        target_sub = (const K22MeshSubNode *)(uintptr_t)g_scr_state_116;
    }
    if (target_sub != NULL) {
        const K22MeshSubNode *node = owner->sub_head;
        while (node != NULL && node != target_sub) {
            const K22MeshSubNode *next_node = node->next;
            node = next_node;
            sub_index += 1;
        }
    }

    if (size_only == 0) {
        CSaveSystem_WriteBufferDword((u32)owner->link.index);
        CSaveSystem_WriteBufferDword(owner->mesh_state);
        CSaveSystem_WriteBufferDword(entry->state_flags);
        CSaveSystem_WriteBufferDword((u32)sub_index);
        CSaveSystem_WriteBufferDword(get_linked_object_id(entry->entity_a));
        CSaveSystem_WriteBufferDword(get_linked_object_id(entry->entity_b));
        CSaveSystem_WriteBufferBytes(entry->vert_slots, (u32)(owner->num_verts * 4));
    }

    if (size_only == 0) {
        CSaveSystem_WriteBufferBytes(entry->tri_data, (u32)(owner->num_tris * 12));
    }

    return 0x18 + owner->num_verts * 4 + owner->num_tris * 12;
}

static s32 count_mesh_entries_with_owner(const K22MeshStateEntry *entry)
{
    s32 count = 0;

    while (entry != NULL && entry->next != NULL) {
        const K22MeshStateEntry *next_entry = entry->next;
        if (entry->owner != NULL) {
            count += 1;
        }
        entry = next_entry;
    }
    return count;
}

static void write_mesh_entry_list(const K22MeshStateEntry *entry)
{
    while (entry != NULL && entry->next != NULL) {
        const K22MeshStateEntry *next_entry = entry->next;
        write_entity_mesh_state_entry(entry, 0);
        entry = next_entry;
    }
}

/* Serializes MATERIAL color/shader parameters for all active materials into the save buffer. */
void Acknex_SaveMaterialsToSaveGame(void)
{
    const AcknexTypesMATERIAL *mat;

    for (mat = (const AcknexTypesMATERIAL *)(uintptr_t)g_ren_state_52;
         mat != NULL;
         mat = (const AcknexTypesMATERIAL *)mat->link.next) {
        CSaveSystem_WriteBufferBytes(&mat->ambient_blue, K22_SAVED_MATERIAL_BYTES);
    }
}

/* Serializes registered persistent memory blocks into the save buffer. */
void Acknex_SerializePersistentVariables(void)
{
    const void *const *persist_ptrs = (const void *const *)&g_core_state_101;
    const u32 *persist_sizes = (const u32 *)&g_core_state_102;
    s32 idx;

    for (idx = 0; idx < (s32)g_core_state_104; ++idx) {
        CSaveSystem_WriteBufferBytes(persist_ptrs[idx], persist_sizes[idx]);
    }
}

/* Writes resolved object IDs (or sentinel -1) for all savegame pointer fixup entries. */
void Acknex_WriteSavegamePointerFixups(void)
{
    K22SavePtrFixup *fixup;

    for (fixup = (K22SavePtrFixup *)(uintptr_t)g_scr_state_176;
         fixup != NULL;
         fixup = fixup->next) {
        if (fixup->resolved_ptr == 0U) {
            u32 target_val = *fixup->target_slot;
            fixup->resolved_ptr = target_val;
            if (target_val == 0U) {
                CSaveSystem_WriteBufferDword(SAVE_SENTINEL_ID);
                continue;
            }
        }
        CSaveSystem_WriteBufferDword(get_save_fixup_object_id(fixup));
    }
}

/* Serializes 3-var vector positions for all eligible named script symbols. */
void Acknex_SaveObjectPositions(void)
{
    const K22ScriptSymbol *sym;

    for (sym = (const K22ScriptSymbol *)(uintptr_t)g_core_state_136;
         sym != NULL;
         sym = sym->next) {
        if ((sym->flags & K22_SYM_SKIP_POS_MASK) == 0U) {
            CSaveSystem_WriteBufferBytes(sym->vec, (u32)sizeof(sym->vec));
        }
    }
}

/* Serializes all script var/array objects and their lengths into the save buffer. */
void Acknex_SaveAllScriptVariables(void)
{
    const K22ScriptVar *script_var_node;
    s32 total_bytes = 0;

    for (script_var_node = (const K22ScriptVar *)(uintptr_t)g_core_state_154;
         script_var_node != NULL;
         script_var_node = script_var_node->next) {
        total_bytes += 4 + (script_var_node->count_var >> ACK_FIXED_SHIFT) * 4;
    }

    CSaveSystem_WriteBufferDword((u32)total_bytes);

    for (script_var_node = (const K22ScriptVar *)(uintptr_t)g_core_state_154;
         script_var_node != NULL;
         script_var_node = script_var_node->next) {
        s32 elem_count = script_var_node->count_var >> ACK_FIXED_SHIFT;
        CSaveSystem_WriteBufferDword((u32)elem_count);
        CSaveSystem_WriteBufferBytes(script_var_node->data, (u32)(elem_count * 4));
    }
}

/* Serializes global script event callback slots and engine callback pointers. */
void Acknex_SaveScriptEventCallbacks(void)
{
    const u32 *event_slots = &g_scr_state_60;
    const u32 *key_slots_a = &g_scr_state_22;
    const u32 *key_slots_b = &g_scr_state_62;
    s32 idx;

    for (idx = 0; idx < K22_EVENT_SLOT_COUNT; ++idx) {
        write_event_callback_slot(event_slots[idx]);
    }
    for (idx = 0; idx < K22_KEY_CALLBACK_COUNT; ++idx) {
        write_event_callback_slot(key_slots_a[idx]);
        write_event_callback_slot(key_slots_b[idx]);
    }

    write_event_callback_slot(g_scr_state_81);
    write_event_callback_slot(g_scr_state_82);
    write_event_callback_slot(g_scr_state_83);
    write_event_callback_slot(g_scr_state_84);
    write_event_callback_slot(g_scr_state_85);
    write_event_callback_slot(g_scr_state_86);
    write_event_callback_slot(g_scr_state_78);
    write_event_callback_slot(g_scr_state_79);
    write_event_callback_slot(g_ent_state_13);
    write_event_callback_slot(g_ent_state_14);
    write_event_callback_slot(g_ent_state_9);
    write_event_callback_slot(g_net_state_1);
    write_event_callback_slot(g_scr_state_77);
    write_event_callback_slot(g_scr_state_80);
    write_event_callback_slot(g_ren_state_22);
    write_event_callback_slot(g_ent_state_10);
    write_event_callback_slot(g_ent_state_11);
    write_event_callback_slot(g_ent_state_12);
}

/* Serializes PANEL, TEXT, and overlay UI objects matching save_flags. */
void Acknex_SaveViewsPanelsAndTexts(u32 save_flags)
{
    const K22SaveUiNode *ui_node;

    for (ui_node = (const K22SaveUiNode *)(uintptr_t)g_ent_state_21;
         ui_node != NULL;
         ui_node = (const K22SaveUiNode *)ui_node->link.next) {
        if (ui_node->obj_type == K22_UI_TYPE_PANEL) {
            const K22SavePanel *panel = (const K22SavePanel *)ui_node;
            u32 is_ext = (panel->body.ext.panel_flags2 & K22_PANEL_EXT_SKIP_MASK);

            if (((save_flags & SV_VIEWS) != 0U && is_ext == 0U) ||
                ((save_flags & SV_SKY) != 0U && is_ext != 0U)) {
                CSaveSystem_WriteBufferDword((u32)panel->pos_x);
                CSaveSystem_WriteBufferDword((u32)panel->pos_y);
                CSaveSystem_WriteBufferDword((u32)panel->flags);
                CSaveSystem_WriteBufferBytes(panel->body.body_data, K22_PANEL_BODY_BYTES);
                CSaveSystem_WriteBufferBytes(panel->body.fields.tail_data, K22_PANEL_TAIL_BYTES);
                write_event_callback_slot(panel->body.fields.event_ref);
                CSaveSystem_WriteBufferDword(
                    get_linked_object_id((const void *)(uintptr_t)panel->body.fields.view_ref));
            }
        } else if (ui_node->obj_type == K22_UI_TYPE_TEXT) {
            if ((save_flags & SV_PANELS) != 0U) {
                const K22SaveText *text_obj = (const K22SaveText *)ui_node;
                s32 str_idx;

                CSaveSystem_WriteBufferDword((u32)text_obj->pos_x);
                CSaveSystem_WriteBufferDword((u32)text_obj->pos_y);
                CSaveSystem_WriteBufferDword((u32)text_obj->flags);
                CSaveSystem_WriteBufferDword((u32)text_obj->scale_x);
                CSaveSystem_WriteBufferDword((u32)text_obj->scale_y);
                CSaveSystem_WriteBufferDword((u32)(uintptr_t)text_obj->bmap);
                CSaveSystem_WriteBufferDword(get_linked_object_id(text_obj->material));
                CSaveSystem_WriteBufferDword(get_linked_object_id(text_obj->target_string));
                for (str_idx = 0; str_idx < text_obj->num_strings; ++str_idx) {
                    CSaveSystem_WriteBufferDword(get_linked_object_id(text_obj->strings[str_idx]));
                }
            }
        } else if (ui_node->obj_type == K22_UI_TYPE_OVERLAY && (save_flags & SV_PANELS) != 0U) {
            const K22SaveOverlay *overlay = (const K22SaveOverlay *)ui_node;

            CSaveSystem_WriteBufferDword((u32)overlay->pos_x);
            CSaveSystem_WriteBufferDword((u32)overlay->pos_y);
            CSaveSystem_WriteBufferDword((u32)overlay->flags);
            CSaveSystem_WriteBufferDword(encode_script_event_id(overlay->event_entity));
            CSaveSystem_WriteBufferDword(get_linked_object_id(overlay->bmap));
        }
    }
}

/* Serializes active inkey input state and dynamic entity mesh state chains. */
void Acknex_SaveInputAndViewState(void)
{
    const K22MeshStateEntry *primary_head = (const K22MeshStateEntry *)(uintptr_t)g_scr_state_114;
    const K22MeshStateEntry *secondary_head = (const K22MeshStateEntry *)(uintptr_t)g_scr_state_117;
    s32 total_entries;

    CSaveSystem_WriteBufferDword((u32)*g_ack_inkey_active);
    total_entries = count_mesh_entries_with_owner(primary_head) +
                    count_mesh_entries_with_owner(secondary_head);
    CSaveSystem_WriteBufferDword((u32)total_entries);

    write_mesh_entry_list(secondary_head);
    write_mesh_entry_list(primary_head);
}

/* Serializes all active VIEW structures and their genius, portal, and bmap references. */
void Acknex_WriteViewsToSaveBuffer(void)
{
    const K22View *view;

    for (view = g_view_list_head;
         view != NULL;
         view = (const K22View *)view->base.link.next) {
        CSaveSystem_WriteBufferBytes(&view->base.pos_x, K22_VIEW_POD_BYTES);
        CSaveSystem_WriteBufferDword(get_linked_object_id(view->base.genius));
        CSaveSystem_WriteBufferDword(get_linked_object_id(view->base.portal));
        CSaveSystem_WriteBufferDword(get_linked_object_id(view->base.bmap));
        CSaveSystem_WriteBufferDword((u32)view->base.clip_near);
        CSaveSystem_WriteBufferDword((u32)view->base.clip_far);
    }
}

/* Serializes BSP collision region states into the save buffer when BSP data is dirty. */
void CCollisionBsp_SaveBspCollisionState(void)
{
    const K22BspCollisionState *bsp = (const K22BspCollisionState *)(uintptr_t)g_bsp_state_14;
    const K22BspCollisionRegion *region;
    s32 idx;

    if (bsp == NULL || bsp->region_count == 0) {
        return;
    }
    if (g_bsp_state_15 == 0U) {
        CSaveSystem_WriteBufferDword(0U);
        return;
    }

    CSaveSystem_WriteBufferDword((u32)CWorldEntityMgr_CalcBspCollisionDataSize());
    region = bsp->regions_base;
    for (idx = 0; idx < bsp->region_count; ++idx) {
        s32 payload_bytes = region->count_a * K22_BSP_REGION_ELEM_A_BYTES +
                            region->count_b * K22_BSP_REGION_ELEM_B_BYTES;
        CSaveSystem_WriteBufferBytes(region->payload, (u32)payload_bytes);
        region = (const K22BspCollisionRegion *)(region->payload + payload_bytes);
    }
}
