/* Extended save/load orchestration, VFS file loading, plugin auto-loading, and DirectShow streams. */

#include "vfs/acknex_save_io_ext.h"
#include "types/win32_compat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _MSC_VER
#define k22_stricmp  _stricmp
#define k22_strnicmp _strnicmp
#else
#include <strings.h>
#define k22_stricmp  strcasecmp
#define k22_strnicmp strncasecmp
#endif

static const CLSID k_clsid_filter_graph = {
    0xE436EBB3U, 0x524FU, 0x11CEU, { 0x9FU, 0x53U, 0x00U, 0x20U, 0xAFU, 0x0BU, 0xA7U, 0x70U }
};
static const IID k_iid_igraph_builder = {
    0x56A868A9U, 0x0AD4U, 0x11CEU, { 0xB0U, 0x3AU, 0x00U, 0x20U, 0xAFU, 0x0BU, 0xA7U, 0x70U }
};
static const IID k_iid_imedia_control = {
    0x56A868B1U, 0x0AD4U, 0x11CEU, { 0xB0U, 0x3AU, 0x00U, 0x20U, 0xAFU, 0x0BU, 0xA7U, 0x70U }
};
static const IID k_iid_imedia_position = {
    0x56A868B2U, 0x0AD4U, 0x11CEU, { 0xB0U, 0x3AU, 0x00U, 0x20U, 0xAFU, 0x0BU, 0xA7U, 0x70U }
};
static const IID k_iid_imedia_event_ex = {
    0x56A868C0U, 0x0AD4U, 0x11CEU, { 0xB0U, 0x3AU, 0x00U, 0x20U, 0xAFU, 0x0BU, 0xA7U, 0x70U }
};
static const IID k_iid_ibasic_audio = {
    0x56A868B3U, 0x0AD4U, 0x11CEU, { 0xB0U, 0x3AU, 0x00U, 0x20U, 0xAFU, 0x0BU, 0xA7U, 0x70U }
};

static char *ext_raw_cstr(void *storage)
{
    return (char *)storage;
}

static const char *ext_raw_const_cstr(const void *storage)
{
    return (const char *)storage;
}

static void release_com_iface(void **iface_slot)
{
    K22IUnknown *iface = (K22IUnknown *)(*iface_slot);

    if (iface != NULL) {
        *iface_slot = NULL;
        iface->lpVtbl->Release(iface);
    }
}

static void release_dshow_locals(
    K22IPin **old_in_pin,
    K22IBaseFilter **old_renderer,
    K22IPin **upstream_out_pin,
    K22IPin **new_in_pin,
    K22IGraphBuilder **graph)
{
    release_com_iface((void **)old_in_pin);
    release_com_iface((void **)old_renderer);
    release_com_iface((void **)upstream_out_pin);
    release_com_iface((void **)new_in_pin);
    release_com_iface((void **)graph);
}

static void *load_file_from_wrs_archives(const char *filename, u32 *size_out, u32 max_buf_size, void *dst_buf, s32 report_errors)
{
    s32 entry_count = (s32)g_save_state_16;
    s32 idx;

    for (idx = 0; idx < entry_count; ++idx) {
        if (k22_stricmp(filename, g_wrs_entries[idx].name) == 0) {
            const WrsDirEntry *entry = &g_wrs_entries[idx];
            FILE *archive_stream;

            if (max_buf_size != 0U && entry->uncompressed_size > max_buf_size) {
                CScriptCompiler_ReportScriptError(
                    "Can't open", filename, (s32)(intptr_t)"invalid size", NULL, "138");
                return NULL;
            }
            archive_stream = g_wrs_archive_files[entry->archive_slot];
            fseek(archive_stream, entry->data_offset, SEEK_SET);
            if (dst_buf == NULL) {
                dst_buf = Acknex_EngineAllocAligned(entry->uncompressed_size + 4U);
            }
            ((u8 *)dst_buf)[entry->uncompressed_size] = 0U;
            {
                u32 decoded_size = (u32)CWrsVfs_DecompressWrsLzssStream(
                    archive_stream, (u8 *)dst_buf, entry->uncompressed_size, entry->packed_size);
                if (size_out != NULL) {
                    *size_out = decoded_size;
                }
            }
            return dst_buf;
        }
    }

    if (report_errors != 0) {
        CScriptCompiler_ReportScriptError("Can't open", NULL, (s32)(intptr_t)filename, NULL, "141");
    }
    return NULL;
}

/* Frees all nodes on the savegame pointer fixup list and resets the list head. */
void Acknex_FreeSavegamePointerFixupsList(void)
{
    Acknex_PurgeLinkedListByNextOffset(&g_scr_state_176, 0);
    g_scr_state_176 = 0U;
}

/* Reads and validates a 4-byte savegame section marker; frees buffer and reports error on mismatch. */
u32 Acknex_ValidateSavegameSectionTag(u32 expected_tag)
{
    if (CSaveSystem_ReadBufferDword() == expected_tag) {
        return 1U;
    }
    Acknex_FreeSaveBuffer();
    Acknex_ErrorDispatch_Error(K22_ERR_LOAD_TAG_MISMATCH, ext_raw_const_cstr(&g_scr_state_163), 0);
    return 0U;
}

/* Reads a WDF resource file into memory and validates its header and checksum. */
u32 Acknex_LoadAndValidateWdfFile(const char *filepath, void **out_buf)
{
    size_t file_size = 0U;
    void *file_buf = Acknex_ReadEntireFileToMemory(filepath, &file_size);

    *out_buf = file_buf;
    if (file_buf == NULL) {
        Acknex_SetLastErrorString(filepath);
        g_aud_state_25 = K22_WDF_ERR_INVALID;
        g_aud_state_26 = 10U;
        g_aud_state_27 = 0U;
        return K22_WDF_ERR_INVALID;
    }
    return (Acknex_ValidateWdfFileHeader((u8 *)file_buf, (u32)file_size) != 0U) ? g_aud_state_25 : 0U;
}

/* Loads the ackport.dll hardware port I/O plugin if available. */
void Acknex_LoadAckportPlugin(void)
{
    char dll_path[256];

    memset(dll_path, 0, sizeof(dll_path));
    strcat(dll_path, "ackport.dll");
    Acknex_LoadPortIoLibrary(dll_path);
}

/* Deserializes all active VIEW structures and their genius/portal/bmap references. */
u32 Acknex_ReadViewsFromSaveBuffer(void)
{
    K22View *view;

    for (view = g_view_list_head; view != NULL; view = (K22View *)view->base.link.next) {
        s32 portal_id;
        K22View *portal_view = NULL;

        Acknex_ReadFromSaveBuffer(&view->base.pos_x, K22_VIEW_POD_BYTES);
        view->base.genius = CWorldEntityMgr_ResolveEntityHandle((s32)CSaveSystem_ReadBufferDword());
        portal_id = (s32)CSaveSystem_ReadBufferDword();
        if (portal_id > 0) {
            K22View *cand;
            for (cand = g_view_list_head; cand != NULL; cand = (K22View *)cand->base.link.next) {
                if (((u32)cand->base.link.index & K22_VAR_INDEX_MASK) ==
                    ((u32)portal_id & K22_VAR_INDEX_MASK)) {
                    portal_view = cand;
                    break;
                }
            }
        }
        view->base.portal = (portal_view != NULL) ? &portal_view->base : NULL;
        view->base.bmap = Acknex_FindBmapById(CSaveSystem_ReadBufferDword());
        view->base.clip_near = (var)CSaveSystem_ReadBufferDword();
        view->base.clip_far = (var)CSaveSystem_ReadBufferDword();
    }
    return 0U;
}

/* Deserializes a linked chain of entity mesh states into pre-allocated entry storage. */
K22MeshStateEntry *Acknex_ReadEntityMeshStatesFromSaveBuffer(K22MeshStateEntry *entry, s32 count)
{
    if (count < 1) {
        entry->next = NULL;
        return entry;
    }

    for (;;) {
        K22MeshOwner *owner = (K22MeshOwner *)CWorldEntityMgr_FindEntityById((s32)CSaveSystem_ReadBufferDword());
        s32 sub_index;
        K22MeshSubNode *sub_node;
        K22MeshStateEntry *next_entry;

        entry->owner = owner;
        owner->mesh_state = CSaveSystem_ReadBufferDword();
        entry->state_flags = CSaveSystem_ReadBufferDword();
        sub_index = (s32)CSaveSystem_ReadBufferDword();

        for (sub_node = owner->sub_head; sub_node != NULL && sub_index > 0; sub_index -= 1) {
            K22MeshSubNode *next_sub = sub_node->next;
            sub_node = next_sub;
        }
        entry->sub_node = (sub_node != NULL) ? sub_node : owner->sub_head;
        entry->sub_next = entry->sub_node->next;
        entry->entity_a = CWorldEntityMgr_ResolveEntityHandle((s32)CSaveSystem_ReadBufferDword());
        entry->entity_b = CWorldEntityMgr_ResolveEntityHandle((s32)CSaveSystem_ReadBufferDword());

        Acknex_ReadFromSaveBuffer(entry->vert_slots, (u32)(owner->num_verts * 4));
        Acknex_ReadFromSaveBuffer(entry->tri_data, (u32)(owner->num_tris * 12));

        next_entry = (K22MeshStateEntry *)&entry->tri_data[owner->num_tris * 3];
        entry->next = next_entry;
        entry = next_entry;
        count -= 1;
        if (count == 0) {
            entry->next = NULL;
            return entry;
        }
    }
}

/* Reads the first 16 KB of a game data file and computes its validation key. */
u32 Acknex_ValidateFileHeaderAndComputeKey(const char *filepath)
{
    FILE *stream;
    s32 file_len;
    u8 *header_buf;

    if (filepath == NULL || filepath[0] == '\0' || g_app_state_98 != 0U) {
        return 0U;
    }

    g_app_state_99 |= K22_KEY_VALIDATION_ACTIVE;
    stream = fopen(filepath, "rb");
    if (stream == NULL) {
        Acknex_SendLogMessage("\n%s not found!", filepath);
        return 0U;
    }
    file_len = (s32)_filelength(_fileno(stream));
    if (file_len < 1) {
        Acknex_SendLogMessage("\n%s invalid size!", filepath, file_len);
        return 0U;
    }

    header_buf = (u8 *)malloc(K22_KEY_HDR_BUF_SIZE);
    if (header_buf == NULL) {
        Acknex_SendLogMessage("\nError: out of memory");
        return 0U;
    }
    memset(header_buf, 0, K22_KEY_HDR_BUF_SIZE);

    if (fread(header_buf, 1U, K22_KEY_HDR_BUF_SIZE, stream) == 0U) {
        Acknex_SendLogMessage("\nError: unable to read");
        free(header_buf);
        return 0U;
    }

    fclose(stream);
    g_app_state_98 = Acknex_ComputeFileValidationKey(header_buf, (u32)file_len);
    g_app_state_99 &= ~K22_KEY_VALIDATION_ACTIVE;
    return 0U;
}

/* Auto-loads all extension DLLs in the plugin directory, excluding compiler and ackport DLLs. */
void Acknex_AutoLoadPluginDllDirectory(void)
{
    u32 *plugin_slots = &g_scr_state_130;
    const char *plugin_dir = ext_raw_const_cstr(&g_core_state_188);
    char dir_prefix[256];
    char search_pattern[256];
    struct _finddata_t find_data;
    intptr_t find_handle;
    s32 slot_idx = 0;

    memset(plugin_slots, 0, sizeof(u32) * (size_t)K22_PLUGIN_DLL_MAX);
    memset(dir_prefix, 0, sizeof(dir_prefix));

    if (plugin_dir[0] != '\0') {
        size_t dir_len = strlen(plugin_dir);
        char last_ch = plugin_dir[dir_len - 1U];
        if (last_ch != '.') {
            strcpy(dir_prefix, plugin_dir);
            if (last_ch != '\\') {
                strcat(dir_prefix, "\\");
            }
        }
    }

    strcpy(search_pattern, dir_prefix);
    strcat(search_pattern, "*.dll");

    find_handle = _findfirst(search_pattern, &find_data);
    if (find_handle != -1) {
        do {
            char dll_path[256];
            strcpy(dll_path, dir_prefix);
            strcat(dll_path, find_data.name);

            if (k22_stricmp(find_data.name, "compiler.dll") != 0 &&
                k22_stricmp(find_data.name, "ackport.dll") != 0) {
                u32 dll_handle = Acknex_DllOpenImpl(dll_path);
                plugin_slots[slot_idx] = dll_handle;
                if (dll_handle != 0U) {
                    Acknex_SendLogMessage("\n%s opened", find_data.name);
                    slot_idx += 1;
                }
            }
        } while (_findnext(find_handle, &find_data) == 0 && slot_idx < K22_PLUGIN_DLL_MAX);

        _findclose(find_handle);
    }
}

/* Resolves object handles for all recorded savegame pointer fixup entries. */
u32 Acknex_ResolveSavegamePointerFixups(void)
{
    K22SavePtrFixup *fixup;

    for (fixup = (K22SavePtrFixup *)(uintptr_t)g_scr_state_176;
         fixup != NULL;
         fixup = fixup->next) {
        u32 resolved = Acknex_ResolveObjectHandleByType(fixup->obj_type, CSaveSystem_ReadBufferDword());
        fixup->resolved_ptr = resolved;
        if (fixup->target_slot != NULL) {
            *fixup->target_slot = resolved;
        }
    }
    return 0U;
}

/* Restores input/wait-queue state and dynamic entity mesh states from the save buffer. */
u32 Acknex_LoadSavedInputAndViewState(void)
{
    u32 mesh_count;

    Acknex_InitializeWaitQueues();
    *g_ack_inkey_active = (var)CSaveSystem_ReadBufferDword();
    if (*g_ack_inkey_active != 0) {
        Acknex_ClearAllKeyStates();
    }
    mesh_count = CSaveSystem_ReadBufferDword();
    g_scr_state_112 = (u32)(uintptr_t)Acknex_ReadEntityMeshStatesFromSaveBuffer(
        (K22MeshStateEntry *)(uintptr_t)g_scr_state_117, (s32)mesh_count);
    return 0U;
}

/* Serializes the complete engine, level, entity, physics, UI, and script state to a save file. */
u32 Acknex_SerializeFullGameSaveState(const char *base_name, var slot_num)
{
    s32 vars_bytes = 4;
    s32 strings_bytes;
    s32 sym_pos_bytes = 0;
    s32 fixups_bytes = 0;
    s32 bmaps_bytes;
    s32 mesh_bytes;
    s32 ui_misc_bytes = 0;
    s32 ui_panel_bytes = 0;
    s32 views_bytes;
    s32 ui_sky_bytes = 0;
    s32 entities_bytes;
    s32 physics_bytes;
    s32 materials_bytes;
    s32 bsp_bytes;
    s32 persist_bytes = 0;
    s32 total_bytes;
    s32 persist_idx;
    const K22ScriptVar *script_var_node;
    const K22ScriptSymbol *sym;
    const K22SavePtrFixup *fixup;
    const K22SaveUiNode *ui_node;
    const s32 *persist_sizes = (const s32 *)&g_core_state_102;
    void *physics_buf;

    if (Acknex_FileDispatch_FileCpy(base_name, slot_num, 1, "SAV") < 0) {
        return 0U;
    }

    for (script_var_node = (const K22ScriptVar *)(uintptr_t)g_core_state_154;
         script_var_node != NULL;
         script_var_node = script_var_node->next) {
        vars_bytes += 4 + (script_var_node->count_var >> ACK_FIXED_SHIFT) * 4;
    }
    strings_bytes = Acknex_CalcSavedStringsBufferSize();

    for (sym = (const K22ScriptSymbol *)(uintptr_t)g_core_state_136;
         sym != NULL;
         sym = sym->next) {
        if ((sym->flags & K22_SYM_SKIP_POS_MASK) == 0U) {
            sym_pos_bytes += 12;
        }
    }
    for (fixup = (const K22SavePtrFixup *)(uintptr_t)g_scr_state_176;
         fixup != NULL;
         fixup = fixup->next) {
        fixups_bytes += 4;
    }
    bmaps_bytes = Acknex_CalcSavedBmapsBufferSize();
    mesh_bytes = Acknex_CalculateEntityMeshSaveBufferSize();

    for (ui_node = (const K22SaveUiNode *)(uintptr_t)g_ent_state_21;
         ui_node != NULL;
         ui_node = (const K22SaveUiNode *)ui_node->link.next) {
        if (ui_node->obj_type == K22_UI_TYPE_TEXT) {
            const K22SaveText *text_obj = (const K22SaveText *)ui_node;
            ui_misc_bytes += K22_SAVE_TEXT_BASE_SIZE + text_obj->num_strings * 4;
        } else if (ui_node->obj_type == K22_UI_TYPE_OVERLAY) {
            ui_misc_bytes += K22_SAVE_OVERLAY_RECORD_SIZE;
        } else if (ui_node->obj_type == K22_UI_TYPE_PANEL) {
            const K22SavePanel *panel = (const K22SavePanel *)ui_node;
            if ((panel->body.ext.panel_flags2 & K22_PANEL_EXT_SKIP_MASK) == 0U) {
                ui_panel_bytes += K22_SAVE_PANEL_RECORD_SIZE;
            } else {
                ui_sky_bytes += K22_SAVE_PANEL_RECORD_SIZE;
            }
        }
    }

    views_bytes = Acknex_CalcSavedScriptStructuresBufferSize();
    entities_bytes = CSaveSystem_CalculateEntityStatePacketSize();
    physics_bytes = CPhysicsOde_CalculateSerializedPhysicsStateSize();
    materials_bytes = Acknex_GetTotalMaterialsBufferSize();
    bsp_bytes = CWorldEntityMgr_CalcBspCollisionDataSize();

    for (persist_idx = 0; persist_idx < (s32)g_core_state_104; ++persist_idx) {
        persist_bytes += persist_sizes[persist_idx];
    }

    total_bytes = persist_bytes + strings_bytes + vars_bytes + sym_pos_bytes + bmaps_bytes +
                  fixups_bytes + mesh_bytes + ui_misc_bytes + views_bytes + ui_panel_bytes +
                  entities_bytes + ui_sky_bytes + physics_bytes + materials_bytes + bsp_bytes +
                  K22_SAVE_SIZE_OVERHEAD;

    if (Acknex_AllocateSaveBuffer((u32)total_bytes) == 0U) {
        Acknex_FreeSaveBuffer();
        return 0U;
    }

    CSaveSystem_WriteBufferDword(K22_SAVE_MAGIC_V1);
    CSaveSystem_WriteBufferDword(K22_SAVE_FULL_FLAGS);
    CSaveSystem_WriteBufferBytes(&g_ent_state_31, K22_SAVE_LEVEL_NAME_BYTES);
    CSaveSystem_SaveAllWorldEntitiesToStream();
    CSaveSystem_WriteBufferDword(K22_SAVE_SECTION_TAG);

    physics_bytes = CPhysicsOde_CalculateSerializedPhysicsStateSize();
    CSaveSystem_WriteBufferDword((u32)physics_bytes);
    physics_buf = malloc((size_t)physics_bytes);
    CPhysicsOde_SerializePhysicsStateToStream(physics_buf);
    CSaveSystem_WriteBufferBytes(physics_buf, (u32)physics_bytes);
    free(physics_buf);

    CSaveSystem_WriteBufferDword(K22_SAVE_SECTION_TAG);
    Acknex_SaveAllScriptVariables();
    CSaveSystem_WriteBufferDword(K22_SAVE_SECTION_TAG);
    Acknex_SaveScriptStrings();
    CSaveSystem_WriteBufferDword(K22_SAVE_SECTION_TAG);
    Acknex_WriteModifiedBitmapsToSaveBuffer();
    CSaveSystem_WriteBufferDword(K22_SAVE_SECTION_TAG);
    Acknex_WriteSavegamePointerFixups();
    CSaveSystem_WriteBufferDword(K22_SAVE_SECTION_TAG);
    Acknex_SaveObjectPositions();
    Acknex_SaveScriptEventCallbacks();
    Acknex_SaveInputAndViewState();
    CSaveSystem_WriteBufferDword(K22_SAVE_SECTION_TAG);
    Acknex_SaveViewsPanelsAndTexts(SV_PANELS);
    CSaveSystem_WriteBufferDword(K22_SAVE_SECTION_TAG);
    Acknex_WriteViewsToSaveBuffer();
    Acknex_SaveViewsPanelsAndTexts(SV_VIEWS);
    CSaveSystem_WriteBufferDword(K22_SAVE_SECTION_TAG);
    Acknex_SaveViewsPanelsAndTexts(SV_SKY);
    CSaveSystem_WriteBufferDword(K22_SAVE_SECTION_TAG);
    Acknex_SaveMaterialsToSaveGame();
    CSaveSystem_WriteBufferDword(K22_SAVE_SECTION_TAG);
    CCollisionBsp_SaveBspCollisionState();
    CSaveSystem_WriteBufferDword(K22_SAVE_SECTION_TAG);
    Acknex_SerializePersistentVariables();
    CSaveSystem_WriteBufferDword(K22_SAVE_SECTION_TAG);

    return (CSaveSystem_SavePackFile(ext_raw_const_cstr(&g_scr_state_163)) >= 0) ? SV_PANELS : 0U;
}

/* Loads a file from the preloaded table, disk search paths, or mounted WRS archives. */
void *Acknex_FileLoadImpl(const char *filename, u32 *size_out, void *dst_buf, s32 report_errors)
{
    u32 max_buf_size = (size_out != NULL) ? *size_out : 0U;
    const char *dot = strchr(filename, '.');
    s32 wdl_mode = 0;
    const K22PreloadedFile *preloaded = (const K22PreloadedFile *)&g_core_state_149;
    char *resolved_path = ext_raw_cstr(&g_core_state_150);
    struct _finddata_t find_data;
    s32 idx;

    if (dot != NULL && k22_stricmp(dot, ".WDL") == 0) {
        if (g_app_state_3 != 0U) {
            return load_file_from_wrs_archives(filename, size_out, max_buf_size, dst_buf, report_errors);
        }
        if (g_core_state_17 == 0U) {
            if (report_errors != 0) {
                CScriptCompiler_ReportScriptError(
                    "Can't open", NULL, (s32)(intptr_t)filename, NULL, "141");
            }
            return NULL;
        }
        wdl_mode = 2;
    }

    for (idx = 0; idx < (s32)g_core_state_151; ++idx) {
        if (k22_stricmp(preloaded[idx].name, filename) == 0) {
            g_core_state_148 = 1U;
            return preloaded[idx].data;
        }
    }

    g_core_state_148 = 0U;
    strcpy(resolved_path, filename);

    if (_findfirst(resolved_path, &find_data) != -1 ||
        Acknex_FindFileInSearchPaths(filename, &find_data) != 0U) {
        FILE *stream = fopen(resolved_path, "rb");
        if (stream == NULL) {
            if (report_errors != 0) {
                CScriptCompiler_ReportScriptError("Can't open", resolved_path, 0, NULL, "138");
            }
            return NULL;
        }
        if (wdl_mode == 2 && Acknex_IsFileChecksumWhitelisted(resolved_path) == 0U) {
            if (report_errors != 0) {
                CScriptCompiler_ReportScriptError(
                    "Can't open", resolved_path, (s32)(intptr_t)"- script modified", NULL, "138");
            }
            fclose(stream);
            return NULL;
        }
        if (dst_buf != NULL && max_buf_size != 0U && (u32)find_data.size > max_buf_size) {
            if (report_errors != 0) {
                CScriptCompiler_ReportScriptError(
                    "Can't open", resolved_path, (s32)(intptr_t)"invalid size", NULL, "138");
            }
            fclose(stream);
            return NULL;
        }
        if (dst_buf == NULL) {
            dst_buf = Acknex_EngineAllocAligned((u32)find_data.size + 4U);
        }
        ((u8 *)dst_buf)[find_data.size] = 0U;
        fread(dst_buf, 1U, (size_t)find_data.size, stream);
        fclose(stream);
        if (size_out != NULL) {
            *size_out = (u32)find_data.size;
        }
        return dst_buf;
    }

    return load_file_from_wrs_archives(filename, size_out, max_buf_size, dst_buf, report_errors);
}

/* Deserializes modified BMAP pixel buffers from the save buffer and purges their GPU textures. */
u32 Acknex_ReadModifiedBitmapsFromSaveBuffer(void)
{
    s32 bmap_count = (s32)CSaveSystem_ReadBufferDword();
    s32 idx;

    for (idx = 0; idx < bmap_count; ++idx) {
        u32 bmap_id = CSaveSystem_ReadBufferDword();
        u32 pixel_bytes = CSaveSystem_ReadBufferDword();
        AcknexTypesBMAP *bmap = Acknex_FindBmapById(bmap_id);

        if (bmap == NULL) {
            Acknex_AdvanceSaveBufferPointer((s32)pixel_bytes);
        } else {
            if (((u32)bmap->flags & K22_BMAP_ALLOC_OWNED_FLAG) == 0U) {
                bmap->flags = (s32)((u32)bmap->flags | K22_BMAP_ALLOC_OWNED_FLAG);
                bmap->pixels = (u8 *)Acknex_EngineAllocAligned(pixel_bytes);
            }
            Acknex_ReadFromSaveBuffer(bmap->pixels, pixel_bytes);
            bmap->flags |= BMPF_SAVE;
            Acknex_BmapPurgeImpl(bmap);
        }
    }
    return 0U;
}

/* Serializes lightweight game-info metadata (vars, skills, strings, modified bitmaps) to disk. */
u32 Acknex_SaveGameInfo(const char *base_name, var slot_num)
{
    s32 total_bytes;

    if (Acknex_FileDispatch_FileCpy(base_name, slot_num, 1, "SAV") < 0) {
        return 0U;
    }

    total_bytes = Acknex_CalcSavedObjectPositionsBufferSize() +
                  Acknex_CalcSavedVarArraysBufferSize() +
                  Acknex_CalcSavedStringsBufferSize() +
                  Acknex_CalcSavedBmapsBufferSize() +
                  K22_SAVE_INFO_OVERHEAD;

    if (Acknex_AllocateSaveBuffer((u32)total_bytes) != 0U) {
        CSaveSystem_WriteBufferDword(K22_SAVE_MAGIC_V1);
        CSaveSystem_WriteBufferDword(K22_SAVE_INFO_FLAGS);
        Acknex_SaveScriptVariables();
        Acknex_WriteSkillsToSaveBuffer();
        CSaveSystem_WriteBufferDword(K22_SAVE_SECTION_TAG);
        Acknex_SaveScriptStrings();
        CSaveSystem_WriteBufferDword(K22_SAVE_SECTION_TAG);
        Acknex_WriteModifiedBitmapsToSaveBuffer();
        CSaveSystem_WriteBufferDword(K22_SAVE_SECTION_TAG);
        return (CSaveSystem_SavePackFile(ext_raw_const_cstr(&g_scr_state_163)) >= 0) ? SV_PANELS : 0U;
    }

    Acknex_FreeSaveBuffer();
    return 0U;
}

/* Updates active DirectShow video/audio texture streams, volume attenuation, and completion events. */
void Acknex_UpdateDirectShowStreams(void)
{
    K22MediaStream *stream;

    *g_ack_num_mediastreams = 0;
    if ((g_core_state_161 & K22_DSHOW_MEDIASTREAM_INIT) == 0U) {
        g_core_state_161 |= K22_DSHOW_MEDIASTREAM_INIT;
        g_core_state_160 = K22_DSHOW_INITIAL_VOL_VAR;
    }

    stream = (K22MediaStream *)(uintptr_t)g_core_state_159;
    while (stream != NULL) {
        K22MediaStream *next_stream = stream->next;
        s32 event_code = 0;
        intptr_t param1 = 0;
        intptr_t param2 = 0;

        *g_ack_num_mediastreams += ACK_FIXED_SCALE;
        if (g_core_state_160 != (u32)*g_ack_midi_vol) {
            s32 atten = CAudioMgr_LookupVolumeAttenuation(stream->volume, *g_ack_midi_vol);
            stream->basic_audio->lpVtbl->put_Volume(stream->basic_audio, atten);
        }

        while (stream->media_event->lpVtbl->GetEvent(
                   stream->media_event, &event_code, &param1, &param2, 0) >= 0) {
            stream->media_event->lpVtbl->FreeEventParams(
                stream->media_event, event_code, param1, param2);
            if (event_code == K22_DSHOW_EC_COMPLETE) {
                if (stream->loop_flag == 0) {
                    Acknex_ReleaseDirectShowGraph(stream);
                    Acknex_RemoveTextureDescriptor(stream, (void **)(uintptr_t)&g_core_state_159);
                    *g_ack_num_mediastreams -= ACK_FIXED_SCALE;
                    break;
                }
                stream->media_pos->lpVtbl->put_CurrentPosition(stream->media_pos, 0.0);
            }
        }
        stream = next_stream;
    }
    g_core_state_160 = (u32)*g_ack_midi_vol;
}

/* Opens a DirectShow filter graph for filename, attaches a texture renderer, and starts playback. */
s32 Acknex_OpenDirectShowVideoTextureStream(s32 target_bmap, const char *filename, s32 volume, s32 loop_flag)
{
    K22MediaStream *stream;
    K22IGraphBuilder *graph = NULL;
    K22IBaseFilter *old_renderer = NULL;
    K22IPin *old_in_pin = NULL;
    K22IPin *upstream_out_pin = NULL;
    K22IPin *new_in_pin = NULL;
    K22TextureRenderer *renderer = NULL;
    HRESULT com_hr = S_OK;
    WCHAR wide_path[260];
    s32 stream_id = 0;

    stream = (K22MediaStream *)Acknex_AllocZeroMemory((u32)sizeof(K22MediaStream));
    Acknex_InsertTextureDescriptor(stream, (void **)(uintptr_t)&g_core_state_159, K22_DSHOW_STREAM_TYPE_TAG);
    g_core_state_18 += 1U;
    stream->id = (s32)g_core_state_18;
    if (loop_flag != 0) {
        stream->loop_flag = 1;
    }
    stream->volume = volume;

    com_hr = CoCreateInstance(&k_clsid_filter_graph, NULL, CLSCTX_INPROC_SERVER, &k_iid_igraph_builder, (void **)&graph);
    if (com_hr >= 0) {
        K22IGraphBuilder *graph_ref = graph;
        if (graph_ref != NULL) {
            graph_ref->lpVtbl->AddRef(graph_ref);
        }
        if (stream->graph != NULL) {
            stream->graph->lpVtbl->Release(stream->graph);
        }
        stream->graph = graph_ref;

        MultiByteToWideChar(CP_ACP, 0U, filename, -1, wide_path, 260);
        com_hr = graph->lpVtbl->RenderFile(graph, wide_path, NULL);
    }

    if (com_hr >= 0) {
        Acknex_ConfigureVideoTextureMediaTypeAlternate(graph, &old_renderer);
        if (old_renderer != NULL) {
            K22IPin *pin_tmp = Acknex_GetDirectShowFilterPin(old_renderer, 0);
            if (Acknex_AssignComPointer(&old_in_pin, pin_tmp) == 0) {
                com_hr = E_FAIL;
            }
            if (com_hr >= 0) {
                com_hr = old_in_pin->lpVtbl->ConnectedTo(old_in_pin, &upstream_out_pin);
            }
            if (com_hr >= 0) {
                com_hr = graph->lpVtbl->Disconnect(graph, upstream_out_pin);
            }
            if (com_hr >= 0) {
                com_hr = graph->lpVtbl->Disconnect(graph, old_in_pin);
            }
            if (com_hr >= 0) {
                com_hr = graph->lpVtbl->RemoveFilter(graph, old_renderer);
            }
            if (com_hr >= 0) {
                release_com_iface((void **)&old_renderer);
                void *renderer_mem = malloc(K22_DSHOW_RENDERER_BYTES);
                renderer = (renderer_mem != NULL)
                               ? Acknex_InitVideoTextureFilter(renderer_mem, NULL, &com_hr)
                               : NULL;
            }
            if (com_hr >= 0 && renderer != NULL) {
                K22MediaStream *cur_stream = (K22MediaStream *)(uintptr_t)g_core_state_159;
                renderer->target_bmap = target_bmap;
                while (cur_stream != NULL) {
                    K22MediaStream *next_stream = cur_stream->next;
                    if (cur_stream != stream && cur_stream->renderer != NULL) {
                        if ((cur_stream->renderer->active_flag != 0U && target_bmap == 0) ||
                            cur_stream->renderer->target_bmap == target_bmap) {
                            Acknex_ReleaseDirectShowGraph(cur_stream);
                            Acknex_RemoveTextureDescriptor(cur_stream, (void **)(uintptr_t)&g_core_state_159);
                        }
                    }
                    cur_stream = next_stream;
                }
                stream->renderer = renderer;
                com_hr = graph->lpVtbl->AddFilter(graph, &renderer->filter_iface, L"TextureRenderer");
            }
            if (com_hr >= 0) {
                com_hr = renderer->filter_iface.lpVtbl->FindPin(&renderer->filter_iface, L"In", &new_in_pin);
            }
            if (com_hr >= 0) {
                com_hr = graph->lpVtbl->ConnectDirect(graph, upstream_out_pin, new_in_pin, NULL);
            }
            if (com_hr >= 0) {
                Acknex_ConfigureVideoTextureMediaTypeRGB(graph, &old_renderer);
                renderer->has_audio = (volume != 0 && old_renderer != NULL) ? 1U : 0U;
            }
        }
    }

    if (com_hr >= 0) {
        graph->lpVtbl->QueryInterface(graph, &k_iid_imedia_control, (void **)&stream->media_control);
        graph->lpVtbl->QueryInterface(graph, &k_iid_imedia_position, (void **)&stream->media_pos);
        graph->lpVtbl->QueryInterface(graph, &k_iid_imedia_event_ex, (void **)&stream->media_event);
        graph->lpVtbl->QueryInterface(graph, &k_iid_ibasic_audio, (void **)&stream->basic_audio);

        stream->basic_audio->lpVtbl->put_Volume(
            stream->basic_audio, CAudioMgr_LookupVolumeAttenuation(stream->volume, *g_ack_midi_vol));
        if (stream->loop_flag != 0) {
            stream->media_event->lpVtbl->SetNotifyWindow(
                stream->media_event, (intptr_t)g_ren_state_35, (s32)K22_DSHOW_NOTIFY_MSG, 0);
        }
        com_hr = stream->media_control->lpVtbl->Run(stream->media_control);
    }

    if (com_hr >= 0) {
        stream_id = stream->id;
    } else {
        Acknex_ReleaseDirectShowGraph(stream);
        Acknex_RemoveTextureDescriptor(stream, (void **)(uintptr_t)&g_core_state_159);
    }

    release_dshow_locals(&old_in_pin, &old_renderer, &upstream_out_pin, &new_in_pin, &graph);
    return stream_id;
}

/* Deserializes skill vectors by symbol name from the save buffer. */
u32 Acknex_ReadSkillsFromSaveBuffer(void)
{
    s32 skill_count = (s32)CSaveSystem_ReadBufferDword();
    s32 idx;

    for (idx = 0; idx < skill_count; ++idx) {
        const char *sym_name = (const char *)CSaveSystem_GetSaveBufferRemainingBytes();
        K22ScriptSymbol *sym = (K22ScriptSymbol *)Acknex_ResolveSymbolObject(sym_name, K22_SYM_TYPE_SKILL, 1);

        if (sym == NULL) {
            CScriptCompiler_ReportScriptError("Skill unknown", sym_name, 0, NULL, "154");
            return (u32)-1;
        }
        if ((sym->flags & K22_SYM_SKILL_SAVED_MASK) == 0U) {
            CScriptCompiler_ReportScriptError(
                "Load error", sym->name, (s32)(intptr_t)"skill-type", NULL, "153");
            return (u32)-1;
        }
        Acknex_AdvanceSaveBufferPointer((s32)strlen(sym->name) + 1);
        Acknex_ReadFromSaveBuffer(sym->vec, (u32)sizeof(sym->vec));
    }
    return 0U;
}

/* Loads and decompresses a save file, restoring all flagged engine subsystems in section order. */
u32 Acknex_GameLoadImpl(const char *base_name, var slot_num)
{
    u32 save_flags;

    if (Acknex_FileDispatch_FileCpy(base_name, slot_num, 1, "SAV") < 0) {
        return 0U;
    }
    if ((s32)CSaveSystem_ReadAndDecompressSaveFileToBuffer(ext_raw_const_cstr(&g_scr_state_163)) < 0) {
        return 0U;
    }
    if (CSaveSystem_ReadBufferDword() != K22_SAVE_MAGIC_V1) {
        Acknex_FreeSaveBuffer();
        return 0U;
    }

    save_flags = CSaveSystem_ReadBufferDword();
    if ((save_flags & SV_LEVEL) != 0U) {
        char level_name[32];
        Acknex_ResetTextOverlayState();
        CWorldEntityMgr_ResetParticlePoolAndCount();
        memset(level_name, 0, sizeof(level_name));
        Acknex_ReadFromSaveBuffer(level_name, K22_SAVE_LEVEL_NAME_BYTES);
        if (k22_strnicmp(level_name, ext_raw_const_cstr(&g_ent_state_31), K22_SAVE_LEVEL_NAME_BYTES) != 0) {
            Acknex_PurgeLevelAndResetSubsystems(level_name);
        }
        if (CCScriptVM_DeserializeGameEntities() != 0 ||
            Acknex_ValidateSavegameSectionTag(K22_SAVE_SECTION_TAG) == 0U) {
            return 0U;
        }
    }

    if ((save_flags & SV_PHYSICS) != 0U) {
        u32 physics_bytes = CSaveSystem_ReadBufferDword();
        void *physics_buf = malloc((size_t)physics_bytes);
        Acknex_ReadFromSaveBuffer(physics_buf, physics_bytes);
        CPhysicsOde_DeserializePhysicsStateFromStream(physics_buf);
        free(physics_buf);
        if (Acknex_ValidateSavegameSectionTag(K22_SAVE_SECTION_TAG) == 0U) {
            return 0U;
        }
    }

    if ((save_flags & SV_VARS) != 0U) {
        if (Acknex_LoadScriptVariables() != 0U ||
            Acknex_ValidateSavegameSectionTag(K22_SAVE_SECTION_TAG) == 0U) {
            return 0U;
        }
    }

    if ((save_flags & SV_INFO) != 0U) {
        if (Acknex_ReadVariablesFromSaveBuffer() != 0U ||
            Acknex_ReadSkillsFromSaveBuffer() != 0U ||
            Acknex_ValidateSavegameSectionTag(K22_SAVE_SECTION_TAG) == 0U) {
            return 0U;
        }
    }

    if ((save_flags & SV_STRINGS) != 0U) {
        if (Acknex_LoadScriptStrings() != 0U ||
            Acknex_ValidateSavegameSectionTag(K22_SAVE_SECTION_TAG) == 0U) {
            return 0U;
        }
    }

    if ((save_flags & SV_BMAPS) != 0U) {
        if (Acknex_ReadModifiedBitmapsFromSaveBuffer() != 0U ||
            Acknex_ValidateSavegameSectionTag(K22_SAVE_SECTION_TAG) == 0U) {
            return 0U;
        }
    }

    if ((save_flags & SV_POINTERS) != 0U) {
        if (Acknex_ResolveSavegamePointerFixups() != 0U ||
            Acknex_ValidateSavegameSectionTag(K22_SAVE_SECTION_TAG) == 0U) {
            return 0U;
        }
    }

    if ((save_flags & SV_SYS) != 0U && Acknex_LoadSavedObjectPositions() != 0U) {
        return 0U;
    }
    if ((save_flags & SV_KEYS) != 0U && Acknex_LoadScriptEventCallbacksFromSave() != 0U) {
        return 0U;
    }

    if ((save_flags & SV_FUNCTIONS) != 0U) {
        if (Acknex_LoadSavedInputAndViewState() != 0U ||
            Acknex_ValidateSavegameSectionTag(K22_SAVE_SECTION_TAG) == 0U) {
            return 0U;
        }
    }

    if ((save_flags & SV_PANELS) != 0U) {
        if (Acknex_LoadViewsPanelsAndTextsFromSave(SV_PANELS) != 0U ||
            Acknex_ValidateSavegameSectionTag(K22_SAVE_SECTION_TAG) == 0U) {
            return 0U;
        }
    }

    if ((save_flags & SV_VIEWS) != 0U) {
        if (Acknex_ReadViewsFromSaveBuffer() != 0U ||
            Acknex_LoadViewsPanelsAndTextsFromSave(SV_VIEWS) != 0U ||
            Acknex_ValidateSavegameSectionTag(K22_SAVE_SECTION_TAG) == 0U) {
            return 0U;
        }
    }

    if ((save_flags & SV_SKY) != 0U) {
        if (Acknex_LoadViewsPanelsAndTextsFromSave(SV_SKY) != 0U ||
            Acknex_ValidateSavegameSectionTag(K22_SAVE_SECTION_TAG) == 0U) {
            return 0U;
        }
    }

    if ((save_flags & SV_MATERIAL) != 0U) {
        if (Acknex_LoadMaterialsFromSaveGame() != 0U ||
            Acknex_ValidateSavegameSectionTag(K22_SAVE_SECTION_TAG) == 0U) {
            return 0U;
        }
    }

    if ((save_flags & SV_PATH) != 0U) {
        if (CCollisionBsp_LoadBspCollisionState() != 0 ||
            Acknex_ValidateSavegameSectionTag(K22_SAVE_SECTION_TAG) == 0U) {
            return 0U;
        }
    }

    if ((save_flags & SV_STRUCT) != 0U) {
        if (Acknex_DeserializePersistentVariables() != 0 ||
            Acknex_ValidateSavegameSectionTag(K22_SAVE_SECTION_TAG) == 0U) {
            return 0U;
        }
    }

    Acknex_FreeSaveBuffer();
    if ((save_flags & SV_FUNCTIONS) != 0U) {
        CCScriptVM_ExecuteFunction(g_scr_state_78);
    }
    g_core_state_157 = 1U;
    return SV_PANELS;
}
