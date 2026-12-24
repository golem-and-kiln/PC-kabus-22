/* Save-game binary snapshot LZSS compression and buffered file decompression. */

#include "vfs/save_lzss.h"
#include "types/win32_compat.h"
#include <string.h>

s32         g_save_lzss_lchild[SAVE_LZSS_RING_SIZE + 1];
s32         g_save_lzss_rchild[SAVE_LZSS_RING_SIZE + 257];
s32         g_save_lzss_parent[SAVE_LZSS_RING_SIZE + 1];
u8          g_save_lzss_ring[SAVE_LZSS_RING_SIZE + SAVE_LZSS_MAX_MATCH];
s32         g_save_lzss_match_len = 0;
s32         g_save_lzss_match_pos = 0;
u32         g_save_lzss_encoded_bytes = 0;
u32         g_save_lzss_decoded_size = 0;
u32         g_save_lzss_packed_size = 0;
u8         *g_save_buffer = NULL;
FILE       *g_save_file = NULL;
u32         g_save_buffer_size = 0;
u32         g_save_buffer_cursor = 0;
const char *g_save_active_path = NULL;
u8          g_save_compression_enabled = 1;

static void flush_save_lzss_group(const u8 *group_buf, s32 group_len)
{
    s32 idx;

    for (idx = 0; idx < group_len; ++idx) {
        fputc((int)group_buf[idx], g_save_file);
        g_save_lzss_encoded_bytes += 1U;
    }
}

static u32 read_save_be_u32(FILE *stream)
{
    u32 byte0 = (u32)getc(stream);
    u32 byte1 = (u32)getc(stream);
    u32 byte2 = (u32)getc(stream);
    u32 byte3 = (u32)getc(stream);

    return (byte0 << 24U) | (byte1 << 16U) | (byte2 << 8U) | byte3;
}

static void write_save_be_u32(FILE *stream, u32 value)
{
    fputc((int)((value >> 24U) & 0xFFU), stream);
    fputc((int)((value >> 16U) & 0xFFU), stream);
    fputc((int)((value >> 8U) & 0xFFU), stream);
    fputc((int)(value & 0xFFU), stream);
}

static u32 read_optional_link_id(const void *obj_ptr)
{
    if (obj_ptr == NULL) {
        return SAVE_SENTINEL_ID;
    }
    return *(const u32 *)obj_ptr;
}

/* Returns the total byte length of an open stdio stream, or -1 if stream is NULL. */
s32 CSaveSystem_GetStreamFileLength(FILE *stream)
{
    s32 file_descriptor;

    if (stream == NULL) {
        return -1;
    }
    file_descriptor = _fileno(stream);
    return (s32)_filelength(file_descriptor);
}

/* Appends a 32-bit unsigned word to g_save_buffer and advances the cursor. */
void CSaveSystem_WriteBufferDword(u32 value)
{
    u32 *slot = (u32 *)(g_save_buffer + g_save_buffer_cursor);

    *slot = value;
    g_save_buffer_cursor += 4U;
}

/* Reads a 32-bit unsigned word from g_save_buffer and advances the cursor. */
u32 CSaveSystem_ReadBufferDword(void)
{
    const u32 *slot = (const u32 *)(g_save_buffer + g_save_buffer_cursor);

    g_save_buffer_cursor += 4U;
    return *slot;
}

/* Appends a raw byte block to g_save_buffer and advances the cursor. */
void CSaveSystem_WriteBufferBytes(const void *src, u32 byte_count)
{
    memcpy(g_save_buffer + g_save_buffer_cursor, src, byte_count);
    g_save_buffer_cursor += byte_count;
}

/* Returns the pointer to the current cursor position inside g_save_buffer. */
u8 *CSaveSystem_GetSaveBufferRemainingBytes(void)
{
    return g_save_buffer + g_save_buffer_cursor;
}

/* Inserts a ring-buffer position into the LZSS binary search tree and updates longest match. */
void CSaveSystem_LzssInsertNode(s32 node_pos)
{
    s32 cmp = 1;
    s32 child;
    s32 tree_node = (s32)g_save_lzss_ring[node_pos] + SAVE_LZSS_RING_SIZE + 1;
    s32 match_step;

    g_save_lzss_lchild[node_pos] = SAVE_LZSS_TREE_NIL;
    g_save_lzss_rchild[node_pos] = SAVE_LZSS_TREE_NIL;
    g_save_lzss_match_len = 0;

    for (;;) {
        if (cmp >= 0) {
            child = g_save_lzss_rchild[tree_node];
            if (child == SAVE_LZSS_TREE_NIL) {
                g_save_lzss_rchild[tree_node] = node_pos;
                g_save_lzss_parent[node_pos] = tree_node;
                return;
            }
        } else {
            child = g_save_lzss_lchild[tree_node];
            if (child == SAVE_LZSS_TREE_NIL) {
                g_save_lzss_lchild[tree_node] = node_pos;
                g_save_lzss_parent[node_pos] = tree_node;
                return;
            }
        }

        tree_node = child;
        for (match_step = 1; match_step < SAVE_LZSS_MAX_MATCH; ++match_step) {
            cmp = (s32)g_save_lzss_ring[node_pos + match_step] -
                  (s32)g_save_lzss_ring[tree_node + match_step];
            if (cmp != 0) {
                break;
            }
        }

        if (match_step > g_save_lzss_match_len) {
            g_save_lzss_match_pos = tree_node;
            g_save_lzss_match_len = match_step;
            if (match_step >= SAVE_LZSS_MAX_MATCH) {
                break;
            }
        }
    }

    g_save_lzss_parent[node_pos] = g_save_lzss_parent[tree_node];
    g_save_lzss_lchild[node_pos] = g_save_lzss_lchild[tree_node];
    g_save_lzss_rchild[node_pos] = g_save_lzss_rchild[tree_node];
    g_save_lzss_parent[g_save_lzss_lchild[tree_node]] = node_pos;
    g_save_lzss_parent[g_save_lzss_rchild[tree_node]] = node_pos;

    if (g_save_lzss_rchild[g_save_lzss_parent[tree_node]] == tree_node) {
        g_save_lzss_rchild[g_save_lzss_parent[tree_node]] = node_pos;
    } else {
        g_save_lzss_lchild[g_save_lzss_parent[tree_node]] = node_pos;
    }
    g_save_lzss_parent[tree_node] = SAVE_LZSS_TREE_NIL;
}

/* Removes a ring-buffer position from the LZSS binary search tree. */
void CSaveSystem_LzssDeleteNode(s32 node_pos)
{
    s32 replacement;

    if (g_save_lzss_parent[node_pos] == SAVE_LZSS_TREE_NIL) {
        return;
    }

    if (g_save_lzss_rchild[node_pos] == SAVE_LZSS_TREE_NIL) {
        replacement = g_save_lzss_lchild[node_pos];
    } else if (g_save_lzss_lchild[node_pos] == SAVE_LZSS_TREE_NIL) {
        replacement = g_save_lzss_rchild[node_pos];
    } else {
        replacement = g_save_lzss_lchild[node_pos];
        if (g_save_lzss_rchild[replacement] != SAVE_LZSS_TREE_NIL) {
            do {
                replacement = g_save_lzss_rchild[replacement];
            } while (g_save_lzss_rchild[replacement] != SAVE_LZSS_TREE_NIL);

            g_save_lzss_rchild[g_save_lzss_parent[replacement]] = g_save_lzss_lchild[replacement];
            g_save_lzss_parent[g_save_lzss_lchild[replacement]] = g_save_lzss_parent[replacement];
            g_save_lzss_lchild[replacement] = g_save_lzss_lchild[node_pos];
            g_save_lzss_parent[g_save_lzss_lchild[node_pos]] = replacement;
        }
        g_save_lzss_rchild[replacement] = g_save_lzss_rchild[node_pos];
        g_save_lzss_parent[g_save_lzss_rchild[node_pos]] = replacement;
    }

    g_save_lzss_parent[replacement] = g_save_lzss_parent[node_pos];
    if (g_save_lzss_rchild[g_save_lzss_parent[node_pos]] == node_pos) {
        g_save_lzss_rchild[g_save_lzss_parent[node_pos]] = replacement;
    } else {
        g_save_lzss_lchild[g_save_lzss_parent[node_pos]] = replacement;
    }
    g_save_lzss_parent[node_pos] = SAVE_LZSS_TREE_NIL;
}

/* Decompresses g_save_lzss_packed_size bytes from g_save_file into out_buf via Okumura LZSS. */
void CSaveSystem_LzssDecompress(u8 *out_buf)
{
    u32 bytes_read = 0U;
    u32 ring_pos = SAVE_LZSS_INIT_CURSOR;
    u32 flags = 0U;
    u8 *out_ptr = out_buf;

    memset(g_save_lzss_ring, (int)SAVE_LZSS_FILL_BYTE, SAVE_LZSS_RING_SIZE);

    for (;;) {
        flags >>= 1U;
        if ((flags & SAVE_LZSS_FLAG_READY) == 0U) {
            s32 flag_byte = getc(g_save_file);
            bytes_read += 1U;
            if (bytes_read > g_save_lzss_packed_size) {
                return;
            }
            flags = (u32)flag_byte | SAVE_LZSS_FLAG_RELOAD;
        }

        if ((flags & 1U) != 0U) {
            s32 lit_byte = getc(g_save_file);
            bytes_read += 1U;
            if (bytes_read > g_save_lzss_packed_size) {
                return;
            }
            *out_ptr = (u8)lit_byte;
            out_ptr += 1;
            g_save_lzss_encoded_bytes += 1U;
            g_save_lzss_ring[ring_pos] = (u8)lit_byte;
            ring_pos = (ring_pos + 1U) & SAVE_LZSS_RING_MASK;
        } else {
            u32 low_byte = (u32)getc(g_save_file);
            u32 high_byte = (u32)getc(g_save_file);
            u32 match_offset;
            s32 match_len;
            s32 step;

            bytes_read += 2U;
            if (bytes_read > g_save_lzss_packed_size) {
                return;
            }

            match_offset = low_byte | ((high_byte & SAVE_LZSS_OFFSET_HI_MASK) << 4U);
            match_len = (s32)((high_byte & SAVE_LZSS_LEN_MASK) + SAVE_LZSS_MATCH_THRESH);
            for (step = 0; step <= match_len; ++step) {
                u8 copy_byte = g_save_lzss_ring[(match_offset + (u32)step) & SAVE_LZSS_RING_MASK];
                *out_ptr = copy_byte;
                out_ptr += 1;
                g_save_lzss_encoded_bytes += 1U;
                g_save_lzss_ring[ring_pos] = copy_byte;
                ring_pos = (ring_pos + 1U) & SAVE_LZSS_RING_MASK;
            }
        }
    }
}

/* Compresses g_save_buffer[0..g_save_buffer_size) to g_save_file using binary-tree LZSS. */
void CSaveSystem_CompressSaveBufferLzssToFile(void)
{
    u8 group_buf[SAVE_LZSS_GROUP_BUF_SIZE];
    s32 *tree_roots = &g_save_lzss_rchild[SAVE_LZSS_RING_SIZE + 1];
    u32 delete_cursor = 0U;
    u32 insert_cursor = SAVE_LZSS_INIT_CURSOR;
    s32 lookahead_len = 0;
    s32 group_len;
    u8 group_mask;
    s32 idx;

    for (idx = 0; idx < 256; ++idx) {
        tree_roots[idx] = SAVE_LZSS_TREE_NIL;
    }
    for (idx = 0; idx < SAVE_LZSS_RING_SIZE; ++idx) {
        g_save_lzss_parent[idx] = SAVE_LZSS_TREE_NIL;
    }
    memset(g_save_lzss_ring, (int)SAVE_LZSS_FILL_BYTE, SAVE_LZSS_RING_SIZE);

    while (lookahead_len < SAVE_LZSS_MAX_MATCH && g_save_buffer_cursor < g_save_buffer_size) {
        g_save_lzss_ring[insert_cursor + (u32)lookahead_len] = g_save_buffer[g_save_buffer_cursor];
        g_save_buffer_cursor += 1U;
        lookahead_len += 1;
    }
    if (lookahead_len == 0) {
        return;
    }

    for (idx = 1; idx <= SAVE_LZSS_MAX_MATCH; ++idx) {
        CSaveSystem_LzssInsertNode((s32)insert_cursor - idx);
    }
    CSaveSystem_LzssInsertNode((s32)insert_cursor);

    group_buf[0] = 0;
    group_len = 1;
    group_mask = 1U;

    while (lookahead_len > 0) {
        s32 step_limit;
        s32 step_idx;

        if (g_save_lzss_match_len > lookahead_len) {
            g_save_lzss_match_len = lookahead_len;
        }

        if (g_save_lzss_match_len < SAVE_LZSS_MIN_MATCH) {
            g_save_lzss_match_len = 1;
            group_buf[0] |= group_mask;
            group_buf[group_len] = g_save_lzss_ring[insert_cursor];
        } else {
            s32 encoded_len = g_save_lzss_match_len - SAVE_LZSS_MIN_MATCH;
            u32 offset_hi = ((u32)g_save_lzss_match_pos >> 4U) & SAVE_LZSS_OFFSET_HI_MASK;
            group_buf[group_len] = (u8)g_save_lzss_match_pos;
            group_len += 1;
            group_buf[group_len] = (u8)(offset_hi | (u32)encoded_len);
        }

        group_len += 1;
        group_mask = (u8)(group_mask << 1U);
        if (group_mask == 0U) {
            flush_save_lzss_group(group_buf, group_len);
            group_buf[0] = 0;
            group_len = 1;
            group_mask = 1U;
        }

        step_limit = g_save_lzss_match_len;
        step_idx = 0;
        while (step_idx < step_limit && g_save_buffer_cursor < g_save_buffer_size) {
            u8 next_byte = g_save_buffer[g_save_buffer_cursor];
            g_save_buffer_cursor += 1U;

            CSaveSystem_LzssDeleteNode((s32)delete_cursor);
            g_save_lzss_ring[delete_cursor] = next_byte;
            if (delete_cursor < (u32)(SAVE_LZSS_MAX_MATCH - 1)) {
                g_save_lzss_ring[delete_cursor + SAVE_LZSS_RING_SIZE] = next_byte;
            }
            delete_cursor = (delete_cursor + 1U) & SAVE_LZSS_RING_MASK;
            insert_cursor = (insert_cursor + 1U) & SAVE_LZSS_RING_MASK;
            CSaveSystem_LzssInsertNode((s32)insert_cursor);
            step_idx += 1;
        }

        while (step_idx < step_limit) {
            CSaveSystem_LzssDeleteNode((s32)delete_cursor);
            delete_cursor = (delete_cursor + 1U) & SAVE_LZSS_RING_MASK;
            insert_cursor = (insert_cursor + 1U) & SAVE_LZSS_RING_MASK;
            lookahead_len -= 1;
            if (lookahead_len != 0) {
                CSaveSystem_LzssInsertNode((s32)insert_cursor);
            }
            step_idx += 1;
        }
    }

    if (group_len > 1) {
        flush_save_lzss_group(group_buf, group_len);
    }
}

/* Opens filepath, allocates g_save_buffer, and decompresses or reads the save payload. */
size_t CSaveSystem_ReadAndDecompressSaveFileToBuffer(const char *filepath)
{
    size_t out_size;

    if (g_save_buffer != NULL) {
        Acknex_StrForNumImpl(g_save_buffer);
        g_save_buffer = NULL;
    }
    if (g_save_file != NULL) {
        fclose(g_save_file);
        g_save_file = NULL;
    }

    g_save_file = fopen(filepath, "rb");
    if (g_save_file == NULL) {
        return SAVE_ERR_OPEN_FAILED;
    }

    if (g_save_compression_enabled == 0U) {
        s32 file_descriptor = _fileno(g_save_file);
        out_size = (size_t)_filelength(file_descriptor);
        g_save_buffer = (u8 *)Acknex_AllocZeroMemory((u32)out_size);
        if (g_save_buffer == NULL) {
            fclose(g_save_file);
            g_save_file = NULL;
            return SAVE_ERR_OUT_OF_MEMORY;
        }
        fread(g_save_buffer, 1U, out_size, g_save_file);
    } else {
        g_save_lzss_packed_size = read_save_be_u32(g_save_file);
        out_size = (size_t)read_save_be_u32(g_save_file);
        g_save_active_path = filepath;
        g_save_lzss_decoded_size = (u32)out_size;

        g_save_buffer = (u8 *)Acknex_AllocZeroMemory((u32)out_size);
        if (g_save_buffer == NULL) {
            fclose(g_save_file);
            g_save_file = NULL;
            return SAVE_ERR_OUT_OF_MEMORY;
        }
        CSaveSystem_LzssDecompress(g_save_buffer);
    }

    fclose(g_save_file);
    g_save_buffer_cursor = 0U;
    g_save_file = NULL;
    return out_size;
}

/* Writes the accumulated save buffer to filepath (raw or LZSS-compressed) and frees it. */
s32 CSaveSystem_SavePackFile(const char *filepath)
{
    g_save_buffer_size = g_save_buffer_cursor;
    g_save_buffer_cursor = 0U;

    g_save_file = fopen(filepath, "wb");
    if (g_save_file == NULL) {
        CScriptCompiler_ReportScriptError("Can't open", filepath, 0, "pack-file", "159");
        return -1;
    }

    if (g_save_compression_enabled == 0U) {
        fwrite(g_save_buffer, 1U, g_save_buffer_size, g_save_file);
    } else {
        s32 pad_idx;

        for (pad_idx = 0; pad_idx < 8; ++pad_idx) {
            fputc(0, g_save_file);
        }
        g_save_lzss_encoded_bytes = 0U;
        CSaveSystem_CompressSaveBufferLzssToFile();

        fseek(g_save_file, 0, SEEK_SET);
        write_save_be_u32(g_save_file, g_save_lzss_encoded_bytes);
        write_save_be_u32(g_save_file, g_save_buffer_size);
    }

    fclose(g_save_file);
    g_save_file = NULL;
    if (g_save_buffer != NULL) {
        Acknex_StrForNumImpl(g_save_buffer);
        g_save_buffer = NULL;
    }
    return 0;
}

/* Computes the serialized byte size needed to snapshot all active dynamic world entities. */
s32 CSaveSystem_CalculateEntityStatePacketSize(void)
{
    const SaveLzssK22Entity *entity;
    s32 total_bytes = 8;

    for (entity = (const SaveLzssK22Entity *)g_pEntityListHead;
         entity != NULL;
         entity = (const SaveLzssK22Entity *)entity->base.link.next) {
        if (entity->base.emask != 0 &&
            ((u32)entity->base.link.index & SAVE_ENTITY_HANDLE_PREFIX_MASK) != SAVE_ENTITY_LEVEL_HANDLE_TAG) {
            total_bytes += SAVE_ENTITY_BASE_PACKET_BYTES;
            if (entity->base.attachname != NULL) {
                total_bytes += SAVE_ENTITY_ATTACH_NAME_BYTES;
            }
        }
    }
    return total_bytes;
}

/* Serializes all active dynamic world entities and their link references into g_save_buffer. */
u32 CSaveSystem_SaveAllWorldEntitiesToStream(void)
{
    const SaveLzssK22Entity *entity;

    for (entity = (const SaveLzssK22Entity *)g_pEntityListHead;
         entity != NULL;
         entity = (const SaveLzssK22Entity *)entity->base.link.next) {
        s32 event_id;

        if (entity->base.emask == 0 ||
            ((u32)entity->base.link.index & SAVE_ENTITY_HANDLE_PREFIX_MASK) == SAVE_ENTITY_LEVEL_HANDLE_TAG) {
            continue;
        }

        CSaveSystem_WriteBufferDword((u32)entity->base.link.index);
        CSaveSystem_WriteBufferBytes(&entity->base.type, SAVE_ENTITY_CORE_SLICE_BYTES);
        CSaveSystem_WriteBufferBytes(entity->base.type, SAVE_ENTITY_TYPE_NAME_BYTES);

        if (entity->base.event == NULL) {
            event_id = -1;
        } else {
            event_id = *(const s32 *)entity->base.event;
            if (event_id < SAVE_SCRIPT_EVENT_MIN_ID || event_id > (s32)g_scr_state_59) {
                event_id = 0;
            }
        }
        CSaveSystem_WriteBufferDword((u32)event_id);

        CSaveSystem_WriteBufferDword(read_optional_link_id(entity->parent_entity));
        CSaveSystem_WriteBufferDword(read_optional_link_id(entity->base.string1));
        CSaveSystem_WriteBufferDword(read_optional_link_id(entity->base.string2));
        CSaveSystem_WriteBufferDword(read_optional_link_id(entity->ui_obj_a));
        CSaveSystem_WriteBufferDword(read_optional_link_id(entity->ui_obj_b));
        CSaveSystem_WriteBufferDword(read_optional_link_id(entity->script_func_a));
        CSaveSystem_WriteBufferDword(read_optional_link_id(entity->script_func_b));
        CSaveSystem_WriteBufferDword(entity->state_flags);

        CSaveSystem_WriteBufferBytes(&entity->base.material, SAVE_ENTITY_TAIL_SLICE_BYTES);
        if (entity->base.attachname != NULL) {
            CSaveSystem_WriteBufferBytes(entity->base.attachname, SAVE_ENTITY_TYPE_NAME_BYTES);
        }
        CSaveSystem_WriteBufferDword(read_optional_link_id(entity->base.material));
    }

    CSaveSystem_WriteBufferDword(SAVE_SENTINEL_ID);
    return 0U;
}
