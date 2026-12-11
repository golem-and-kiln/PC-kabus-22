#ifndef K22_VFS_WRS_ARCHIVE_H
#define K22_VFS_WRS_ARCHIVE_H

/* =========================================================================
 * Kabus 22 Conitec Resource Archive (WRS / WRS2) VFS & LZSS Decompressor
 * ========================================================================= */

#include "engine_globals.h"
#include <stdio.h>

#define WRS_MAX_ARCHIVES              16
#define WRS_MAX_ARCHIVE_LIMIT         128
#define WRS_MAX_ENTRIES               4096
#define WRS_ENTRY_NAME_LEN            32
#define ACKNEX_ERR_WRS_ARCHIVE_LIMIT  0x03ED

#define WRS_LZSS_RING_SIZE       4096
#define WRS_LZSS_RING_MASK       0x0FFFU
#define WRS_LZSS_INIT_CURSOR     0x0FEEU
#define WRS_LZSS_FILL_BYTE       0x20U
#define WRS_LZSS_MATCH_THRESH    2U
#define WRS_LZSS_FLAG_READY      0x0100U
#define WRS_LZSS_FLAG_RELOAD     0xFF00U
#define WRS_LZSS_OFFSET_HI_MASK  0xF0U
#define WRS_LZSS_LEN_MASK        0x0FU

#define WRS2_FILENAME_XOR_KEY    0xA5U
#define WRS1_NAME_PAD_BYTES      12
#define WRS2_NAME_PAD_BYTES      31

extern WrsDirEntry g_wrs_entries[WRS_MAX_ENTRIES];
extern s32         g_wrs_entry_count;
extern s32         g_wrs_archive_count;
extern char        g_wrs_archive_names[WRS_MAX_ARCHIVES][128];
extern FILE       *g_wrs_archive_files[WRS_MAX_ARCHIVES];
extern u8          g_wrs_filename_xor_key;

extern u8    g_wrs_lzss_ring[WRS_LZSS_RING_SIZE];
extern u8    g_wrs_lzss_raw_mode;
extern u8   *g_wrs_lzss_mem_src;
extern u32   g_wrs_lzss_match_offset;
extern u32   g_wrs_lzss_match_len;
extern s32   g_wrs_lzss_match_pos;
extern u32   g_wrs_lzss_bit_flags;
extern u32   g_wrs_lzss_ring_pos;
extern u32   g_wrs_lzss_bytes_read;
extern FILE *g_wrs_lzss_stream;

void   CAssetLoader_CopyStringBounded(char *dst, const char *src, s32 max_len);

u32    CWrsVfs_MountWrsArchiveDirectoryTable(s32 archive_slot);
size_t CWrsVfs_DecompressWrsLzssStream(FILE *stream, u8 *out_buf, u32 out_size, u32 packed_size);
s32    CWrsVfs_OpenResourceArchive(const char *archive_path);
void   CWrsVfs_CloseAllResourceArchives(void);

#endif /* K22_VFS_WRS_ARCHIVE_H */
