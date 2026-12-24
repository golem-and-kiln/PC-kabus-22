/* Save-game buffer cursors, size calculators, file checksums, and basic save loaders. */

#include "vfs/acknex_save_io_core.h"

#define WIN32_LEAN_AND_MEAN
#define NOGDI
#include "types/win32_compat.h"

#include <string.h>

static char *raw_cstr_buf(void *storage)
{
    return (char *)storage;
}

static const char *raw_const_cstr_buf(const void *storage)
{
    return (const char *)storage;
}

static s32 calc_mesh_list_save_bytes(const K22MeshStateEntry *head)
{
    const K22MeshStateEntry *cur;
    s32 total_bytes = 0;

    if (head == NULL || head->next == NULL) {
        return 0;
    }

    for (cur = head; cur->next != NULL; cur = cur->next) {
        const K22MeshOwner *owner = cur->owner;
        if (owner != NULL && cur->sub_node != NULL) {
            const K22MeshSubNode *target_sub = cur->sub_node;
            if ((u32)(uintptr_t)owner == g_scr_state_128) {
                target_sub = (const K22MeshSubNode *)(uintptr_t)g_scr_state_116;
            }
            if (target_sub != NULL) {
                const K22MeshSubNode *node;
                for (node = owner->sub_head; node != NULL && node != target_sub; node = node->next) {
                }
            }
            total_bytes += ((owner->num_tris + 2) * 3 + owner->num_verts) * 4;
        }
    }
    return total_bytes;
}

/* Advances the active save buffer cursor by a signed byte delta. */
void Acknex_SeekSaveBufferOffset(s32 offset)
{
    g_save_buffer_cursor = (u32)((s32)g_save_buffer_cursor + offset);
}

/* Advances the active save buffer cursor and returns the new buffer pointer. */
u8 *Acknex_AdvanceSaveBufferPointer(s32 offset)
{
    g_save_buffer_cursor = (u32)((s32)g_save_buffer_cursor + offset);
    return g_save_buffer + g_save_buffer_cursor;
}

/* Frees the loaded port I/O helper DLL if currently mapped. */
void Acknex_UnloadDynamicLibrary(void)
{
    if (g_core_state_29 != 0U) {
        FreeLibrary((HMODULE)(uintptr_t)g_core_state_29);
        g_core_state_29 = 0U;
    }
}

/* Computes total serialized payload size for all active VIEW structures. */
s32 Acknex_CalcSavedScriptStructuresBufferSize(void)
{
    const K22View *view;
    s32 total_bytes = 0;

    for (view = g_view_list_head; view != NULL; view = (const K22View *)view->base.link.next) {
        total_bytes += K22_SAVED_VIEW_RECORD_SIZE;
    }
    return total_bytes;
}

/* Computes serialized buffer size for script var/array entries marked with save flag. */
s32 Acknex_CalcSavedVarArraysBufferSize(void)
{
    const K22ScriptVar *script_var_node;
    s32 total_bytes = 8;

    for (script_var_node = (const K22ScriptVar *)(uintptr_t)g_core_state_154;
         script_var_node != NULL;
         script_var_node = script_var_node->next) {
        if ((script_var_node->flags_and_id & K22_VAR_SAVE_FLAG) != 0U) {
            total_bytes += 8 + (script_var_node->count_var >> ACK_FIXED_SHIFT) * 4;
        }
    }
    return total_bytes;
}

/* Computes serialized buffer size for modified BMAPs flagged with BMPF_SAVE. */
s32 Acknex_CalcSavedBmapsBufferSize(void)
{
    const AcknexTypesBMAP *bmap;
    s32 total_bytes = 0;

    for (bmap = (const AcknexTypesBMAP *)(uintptr_t)g_ren_state_46;
         bmap != NULL;
         bmap = (const AcknexTypesBMAP *)bmap->link.next) {
        if ((bmap->flags & BMPF_SAVE) != 0) {
            total_bytes += 8 + bmap->bytespp * bmap->height * bmap->width;
        }
    }
    return total_bytes + 4;
}

/* Copies byte_count bytes from the active save buffer and advances the cursor. */
void Acknex_ReadFromSaveBuffer(void *dst, u32 byte_count)
{
    memcpy(dst, g_save_buffer + g_save_buffer_cursor, byte_count);
    g_save_buffer_cursor += byte_count;
}

/* Computes serialized buffer size for named skill/vector symbols eligible for saving. */
s32 Acknex_CalcSavedObjectPositionsBufferSize(void)
{
    const K22ScriptSymbol *sym;
    s32 total_bytes = 0;

    for (sym = (const K22ScriptSymbol *)(uintptr_t)g_core_state_136;
         sym != NULL;
         sym = sym->next) {
        if ((sym->flags & K22_SYM_SKILL_SAVED_MASK) != 0U &&
            (sym->flags & K22_SYM_SKIP_SAVE_MASK) == 0U) {
            total_bytes += (s32)strlen(sym->name) + 13;
        }
    }
    return total_bytes + 4;
}

/* Computes serialized buffer size for active non-excluded script STRING objects. */
s32 Acknex_CalcSavedStringsBufferSize(void)
{
    const AcknexTypesSTRING *str_obj;
    s32 total_bytes = 0;

    for (str_obj = (const AcknexTypesSTRING *)(uintptr_t)g_scr_state_178;
         str_obj != NULL;
         str_obj = (const AcknexTypesSTRING *)str_obj->link.next) {
        if ((str_obj->flags & K22_STR_SAVE_ACTIVE_MASK) != 0 &&
            (str_obj->flags & K22_STR_SKIP_SAVE_MASK) == 0) {
            total_bytes += (s32)strlen(str_obj->chars) + 5;
        }
    }
    return total_bytes + 4;
}

/* Opens filepath in binary mode and returns its byte length, or -1 on error. */
s32 Acknex_GetFileLengthByPath(const char *filepath)
{
    FILE *stream = fopen(filepath, "rb");
    s32 file_len;

    if (stream == NULL) {
        return -1;
    }
    file_len = (s32)_filelength(_fileno(stream));
    fclose(stream);
    return file_len;
}

/* Syncs embedded app metadata and validates engine executable integrity unless skipped. */
s32 Acknex_VerifyEngineFileIntegrity(s32 skip_check)
{
    if ((s8)g_core_state_15 != '\0') {
        strncpy(raw_cstr_buf(&g_core_state_190), raw_const_cstr_buf(&g_core_state_15), K22_APP_NAME_COPY_LEN);
    }
    if (g_core_state_16 != 0U && (s32)g_ent_state_1 <= (s32)g_core_state_16) {
        g_ent_state_1 = g_core_state_16;
    }
    if (skip_check != 0) {
        return 0;
    }
    return Acknex_ValidateEngineLicenseSignature();
}

/* Searches registered engine path prefixes for filename and populates find_data. */
u32 Acknex_FindFileInSearchPaths(const char *filename, void *find_data)
{
    const char *const *search_paths = (const char *const *)&g_core_state_99;
    char *resolved_path = raw_cstr_buf(&g_core_state_150);
    s32 idx;

    for (idx = 0; search_paths[idx] != NULL; ++idx) {
        strcpy(resolved_path, search_paths[idx]);
        strcat(resolved_path, filename);
        if (_findfirst(resolved_path, (struct _finddata_t *)find_data) != -1) {
            return 1U;
        }
    }
    return 0U;
}

/* Computes the byte-level rolling checksum for a script or data file on disk. */
s32 Acknex_ComputeFileChecksum(const char *filepath)
{
    FILE *probe_stream = fopen(filepath, "rb");
    FILE *read_stream;
    s32 file_len;
    s32 checksum = 0;
    u32 prev_byte = 0U;
    s32 idx;

    if (probe_stream == NULL) {
        return -1;
    }
    file_len = (s32)_filelength(_fileno(probe_stream));
    fclose(probe_stream);
    if (file_len == -1) {
        return -1;
    }

    read_stream = fopen(filepath, "rb");
    if (read_stream == NULL) {
        return -1;
    }

    for (idx = 0; idx < file_len; ++idx) {
        u8 cur_byte = 0U;
        u32 term;

        if (fread(&cur_byte, 1U, 1U, read_stream) != 1U) {
            checksum = -1;
            break;
        }
        term = ((u32)cur_byte != prev_byte) ? (u32)cur_byte : (u32)idx;
        checksum = (s32)((term + (u32)(checksum * 2)) - ((u32)checksum >> 31));
        prev_byte = (u32)cur_byte;
    }

    fclose(read_stream);
    return checksum;
}

/* Computes total save-buffer bytes required for primary and secondary entity mesh lists. */
s32 Acknex_CalculateEntityMeshSaveBufferSize(void)
{
    s32 primary_bytes = calc_mesh_list_save_bytes((const K22MeshStateEntry *)(uintptr_t)g_scr_state_114);
    s32 secondary_bytes = calc_mesh_list_save_bytes((const K22MeshStateEntry *)(uintptr_t)g_scr_state_117);

    return secondary_bytes + 8 + primary_bytes;
}

/* Derives a 5-digit decimal validation key from the first 16 KB of a file and its length. */
u32 Acknex_ComputeFileValidationKey(const u8 *header_buf, u32 file_size)
{
    u32 byte_sum = 0U;
    u32 parsed_key = 0U;
    char digit_str[6];
    s32 block_idx;

    if (header_buf == NULL && file_size == 0U) {
        return 0U;
    }

    for (block_idx = 0; block_idx < K22_VALIDATION_BLOCK_COUNT; ++block_idx) {
        const u8 *chunk = header_buf + block_idx * 4;
        byte_sum += (u32)chunk[0] + (u32)chunk[1] + (u32)chunk[2] + (u32)chunk[3];
    }

    digit_str[0] = (char)('0' + ((((byte_sum >> 12) & K22_VALIDATION_HI_BITS_MASK) ^ file_size) &
                                 K22_VALIDATION_NIBBLE_MASK) % 10U);
    digit_str[1] = (char)('0' + (((((byte_sum >> 4) & K22_VALIDATION_MID1_MASK) ^ file_size) >> 5) &
                                 K22_VALIDATION_NIBBLE_MASK) % 10U);
    digit_str[2] = (char)('0' + ((((byte_sum & K22_VALIDATION_MID2_MASK) ^ (file_size >> 4)) >> 6) &
                                 K22_VALIDATION_NIBBLE_MASK) % 10U);
    digit_str[3] = (char)('0' + ((((byte_sum & K22_VALIDATION_MID3_MASK) ^ (file_size >> 12)) >> 3) &
                                 K22_VALIDATION_NIBBLE_MASK) % 10U);
    digit_str[4] = (char)('0' + (((byte_sum & K22_VALIDATION_HI_BITS_MASK) ^ (file_size >> 20)) &
                                 K22_VALIDATION_NIBBLE_MASK) % 10U);
    digit_str[5] = '\0';

    sscanf(digit_str, "%u", &parsed_key);
    return parsed_key;
}

/* Releases the active save-game memory buffer if allocated. */
void Acknex_FreeSaveBuffer(void)
{
    if (g_save_buffer != NULL) {
        Acknex_StrForNumImpl(g_save_buffer);
        g_save_buffer = NULL;
    }
}

/* Restores serialized MATERIAL color/shader parameters from the save buffer. */
u32 Acknex_LoadMaterialsFromSaveGame(void)
{
    AcknexTypesMATERIAL *mat;

    for (mat = (AcknexTypesMATERIAL *)(uintptr_t)g_ren_state_52;
         mat != NULL;
         mat = (AcknexTypesMATERIAL *)mat->link.next) {
        Acknex_ReadFromSaveBuffer(&mat->ambient_blue, K22_SAVED_MATERIAL_BYTES);
    }
    return 0U;
}

/* Restores serialized 3-var vector positions for eligible script symbols. */
u32 Acknex_LoadSavedObjectPositions(void)
{
    K22ScriptSymbol *sym;

    for (sym = (K22ScriptSymbol *)(uintptr_t)g_core_state_136;
         sym != NULL;
         sym = sym->next) {
        if ((sym->flags & K22_SYM_SKIP_POS_MASK) == 0U) {
            Acknex_ReadFromSaveBuffer(sym->vec, (u32)sizeof(sym->vec));
        }
    }
    return 0U;
}
