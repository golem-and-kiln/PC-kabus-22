/* Conitec WRS/WRS2 virtual archive directory mounting and Okumura LZSS stream decompression. */

#include "vfs/wrs_archive.h"
#include <string.h>

#ifdef _MSC_VER
#define wrs_stricmp _stricmp
#else
#include <strings.h>
#define wrs_stricmp strcasecmp
#endif

WrsDirEntry g_wrs_entries[WRS_MAX_ENTRIES];
s32         g_wrs_entry_count = 0;
s32         g_wrs_archive_count = 0;
char        g_wrs_archive_names[WRS_MAX_ARCHIVES][128];
FILE       *g_wrs_archive_files[WRS_MAX_ARCHIVES];
u8          g_wrs_filename_xor_key = 0;

u8    g_wrs_lzss_ring[WRS_LZSS_RING_SIZE];
u8    g_wrs_lzss_raw_mode = 0;
u8   *g_wrs_lzss_mem_src = NULL;
u32   g_wrs_lzss_match_offset = 0;
u32   g_wrs_lzss_match_len = 0;
s32   g_wrs_lzss_match_pos = 0;
u32   g_wrs_lzss_bit_flags = 0;
u32   g_wrs_lzss_ring_pos = 0;
u32   g_wrs_lzss_bytes_read = 0;
FILE *g_wrs_lzss_stream = NULL;

static u32 read_be_u32(FILE *stream, s32 *last_byte_out)
{
    s32 byte0 = getc(stream);
    s32 byte1 = getc(stream);
    s32 byte2 = getc(stream);
    s32 byte3 = getc(stream);

    if (last_byte_out != NULL) {
        *last_byte_out = byte3;
    }
    return ((u32)byte0 << 24) | ((u32)byte1 << 16) | ((u32)byte2 << 8) | (u32)byte3;
}

static s32 read_next_wrs_byte(u32 packed_size)
{
    u32 byte_val;

    if (g_wrs_lzss_mem_src == NULL) {
        byte_val = (u32)getc(g_wrs_lzss_stream);
    } else {
        byte_val = (u32)(*g_wrs_lzss_mem_src);
        g_wrs_lzss_mem_src += 1;
    }
    g_wrs_lzss_bytes_read += 1U;
    if (g_wrs_lzss_bytes_read > packed_size) {
        return -1;
    }
    return (s32)byte_val;
}

/* Reads a WRS1 or WRS2 (XOR-obfuscated) archive directory into g_wrs_entries. */
u32 CWrsVfs_MountWrsArchiveDirectoryTable(s32 archive_slot)
{
    FILE *stream = g_wrs_archive_files[archive_slot];
    char entry_name[WRS_ENTRY_NAME_LEN];
    s32 name_stride = WRS1_NAME_PAD_BYTES;
    s32 idx;

    for (idx = 0; idx < 4; ++idx) {
        entry_name[idx] = (char)getc(stream);
    }
    entry_name[4] = '\0';

    g_wrs_filename_xor_key = 0;
    if (wrs_stricmp(entry_name, "WRS2") == 0) {
        name_stride = WRS2_NAME_PAD_BYTES;
        g_wrs_filename_xor_key = (u8)WRS2_FILENAME_XOR_KEY;
    } else {
        rewind(stream);
    }

    for (;;) {
        size_t name_len;
        u32 packed_size;
        u32 unpacked_size;
        s32 last_byte = 0;
        WrsDirEntry *entry;
        char *dst = entry_name;

        for (;;) {
            s32 raw_byte = getc(stream);
            if (raw_byte == 0) {
                *dst = '\0';
                break;
            }
            if (raw_byte == EOF) {
                return 0;
            }
            *dst = (char)((u8)raw_byte ^ g_wrs_filename_xor_key);
            dst += 1;
        }

        name_len = strlen(entry_name);
        fseek(stream, name_stride - (s32)name_len, SEEK_CUR);

        entry = &g_wrs_entries[g_wrs_entry_count];
        strcpy(entry->name, entry_name);

        packed_size = read_be_u32(stream, NULL);
        entry->packed_size = packed_size;

        unpacked_size = read_be_u32(stream, &last_byte);
        entry->uncompressed_size = unpacked_size;
        entry->data_offset = (s32)ftell(stream);
        entry->archive_slot = archive_slot;

        g_wrs_entry_count += 1;
        if (g_wrs_entry_count >= WRS_MAX_ENTRIES) {
            Acknex_ErrorDispatch_Error(
                ACKNEX_ERR_WRS_OVERFLOW,
                g_wrs_archive_names[g_wrs_archive_count],
                0
            );
        }

        fseek(stream, (s32)packed_size, SEEK_CUR);
        if (last_byte == EOF) {
            break;
        }
    }

    return 0;
}

/* Decompresses an Okumura-style LZSS (N=4096, F=18) resource stream from file or memory. */
size_t CWrsVfs_DecompressWrsLzssStream(FILE *stream, u8 *out_buf, u32 out_size, u32 packed_size)
{
    u8 *out_ptr = out_buf;
    u8 *out_end = out_buf + out_size;
    u32 ring_pos;

    if (stream != NULL) {
        g_wrs_lzss_stream = stream;
    }

    memset(g_wrs_lzss_ring, (int)WRS_LZSS_FILL_BYTE, sizeof(g_wrs_lzss_ring));
    g_wrs_lzss_bytes_read = 0U;
    g_wrs_lzss_ring_pos = WRS_LZSS_INIT_CURSOR;
    g_wrs_lzss_bit_flags = 0U;
    g_wrs_lzss_match_pos = 0;

    if (out_size == 0U) {
        return 0U;
    }

    if (g_wrs_lzss_raw_mode != 0U) {
        if (g_wrs_lzss_mem_src == NULL) {
            return fread(out_buf, 1U, out_size, g_wrs_lzss_stream);
        }
        memcpy(out_buf, g_wrs_lzss_mem_src, out_size);
        return 0U;
    }

    ring_pos = WRS_LZSS_INIT_CURSOR;
    while (out_ptr < out_end) {
        g_wrs_lzss_bit_flags >>= 1U;
        if ((g_wrs_lzss_bit_flags & WRS_LZSS_FLAG_READY) == 0U) {
            s32 flag_byte = read_next_wrs_byte(packed_size);
            if (flag_byte < 0) {
                break;
            }
            g_wrs_lzss_bit_flags = (u32)flag_byte | WRS_LZSS_FLAG_RELOAD;
        }

        if ((g_wrs_lzss_bit_flags & 1U) != 0U) {
            s32 lit_byte = read_next_wrs_byte(packed_size);
            if (lit_byte < 0) {
                break;
            }
            *out_ptr = (u8)lit_byte;
            out_ptr += 1;
            g_wrs_lzss_ring[ring_pos] = (u8)lit_byte;
            ring_pos = (ring_pos + 1U) & WRS_LZSS_RING_MASK;
            g_wrs_lzss_ring_pos = ring_pos;
        } else {
            s32 low_byte = read_next_wrs_byte(packed_size);
            s32 high_byte;
            u32 match_len;
            u32 match_offset;
            s32 step;

            g_wrs_lzss_match_offset = (u32)low_byte;
            if (low_byte < 0) {
                break;
            }
            high_byte = read_next_wrs_byte(packed_size);
            if (high_byte < 0) {
                break;
            }

            match_offset = (u32)low_byte | (((u32)high_byte & WRS_LZSS_OFFSET_HI_MASK) << 4U);
            match_len = ((u32)high_byte & WRS_LZSS_LEN_MASK) + WRS_LZSS_MATCH_THRESH;
            g_wrs_lzss_match_offset = match_offset;
            g_wrs_lzss_match_len = match_len;

            for (step = 0; step <= (s32)match_len; ++step) {
                u8 copy_byte = g_wrs_lzss_ring[(match_offset + (u32)step) & WRS_LZSS_RING_MASK];
                *out_ptr = copy_byte;
                out_ptr += 1;
                g_wrs_lzss_ring[ring_pos] = copy_byte;
                ring_pos = (ring_pos + 1U) & WRS_LZSS_RING_MASK;
                g_wrs_lzss_ring_pos = ring_pos;
                g_wrs_lzss_match_pos = step + 1;
                if (out_ptr >= out_end) {
                    return (size_t)(out_ptr - out_buf);
                }
            }
            g_wrs_lzss_match_pos = 0;
        }
    }

    return (size_t)(out_ptr - out_buf);
}

/* Opens a WRS/WRS2 resource archive if not already mounted and indexes its entries. */
s32 CWrsVfs_OpenResourceArchive(const char *archive_path)
{
    s32 idx;
    FILE *stream;

    if (archive_path == NULL || archive_path[0] == '\0') {
        return 0;
    }

    for (idx = 0; idx < g_wrs_archive_count; ++idx) {
        if (wrs_stricmp(archive_path, g_wrs_archive_names[idx]) == 0) {
            return 0;
        }
    }

    stream = fopen(archive_path, "rb");
    g_wrs_archive_files[g_wrs_archive_count] = stream;
    if (stream == NULL) {
        return -1;
    }

    CAssetLoader_CopyStringBounded(
        g_wrs_archive_names[g_wrs_archive_count],
        archive_path,
        WRS_ENTRY_NAME_LEN
    );
    CWrsVfs_MountWrsArchiveDirectoryTable(g_wrs_archive_count);

    g_wrs_archive_count += 1;
    if (g_wrs_archive_count >= WRS_MAX_ARCHIVE_LIMIT) {
        Acknex_ErrorDispatch_Error(ACKNEX_ERR_WRS_ARCHIVE_LIMIT, NULL, WRS_MAX_ARCHIVE_LIMIT);
    }

    return g_wrs_entry_count;
}

/* Closes all open WRS resource archive streams and resets the VFS mount table. */
void CWrsVfs_CloseAllResourceArchives(void)
{
    s32 idx;

    for (idx = 0; idx < WRS_MAX_ARCHIVES; ++idx) {
        if (g_wrs_archive_files[idx] != NULL) {
            fclose(g_wrs_archive_files[idx]);
            g_wrs_archive_files[idx] = NULL;
        }
    }

    g_wrs_entry_count = 0;
    g_wrs_archive_count = 0;
    g_wrs_archive_names[0][0] = '\0';
}
