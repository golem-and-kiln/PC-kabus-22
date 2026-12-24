#ifndef K22_VFS_SAVE_LZSS_H
#define K22_VFS_SAVE_LZSS_H

/* =========================================================================
 * Kabus 22 Save-Game Binary Snapshot LZSS Compressor / Loader
 * ========================================================================= */

#include "engine_globals.h"
#include <stdio.h>

#define SAVE_LZSS_RING_SIZE             4096
#define SAVE_LZSS_RING_MASK             0x0FFFU
#define SAVE_LZSS_TREE_NIL              4096
#define SAVE_LZSS_INIT_CURSOR           0x0FEEU
#define SAVE_LZSS_MAX_MATCH             18
#define SAVE_LZSS_MIN_MATCH             3
#define SAVE_LZSS_FILL_BYTE             0x20U
#define SAVE_LZSS_OFFSET_HI_MASK        0xF0U
#define SAVE_LZSS_LEN_MASK              0x0FU
#define SAVE_LZSS_MATCH_THRESH          2U
#define SAVE_LZSS_FLAG_READY            0x0100U
#define SAVE_LZSS_FLAG_RELOAD           0xFF00U
#define SAVE_LZSS_GROUP_BUF_SIZE        20

#define SAVE_ERR_OPEN_FAILED            ((size_t)-1)
#define SAVE_ERR_OUT_OF_MEMORY          ((size_t)-5)

#define SAVE_ENTITY_BASE_PACKET_BYTES   0x02A4
#define SAVE_ENTITY_ATTACH_NAME_BYTES   0x0020
#define SAVE_ENTITY_HANDLE_PREFIX_MASK  0xFFF00000U
#define SAVE_ENTITY_LEVEL_HANDLE_TAG    0x63000000U
#define SAVE_ENTITY_TYPE_NAME_BYTES     32U
#define SAVE_ENTITY_CORE_SLICE_BYTES    0x023CU
#define SAVE_ENTITY_TAIL_SLICE_BYTES    0x0018U
#define SAVE_SCRIPT_EVENT_MIN_ID        0x11000001
#define SAVE_SENTINEL_ID                0xFFFFFFFFU

#pragma pack(push, 4)

/* Extended K22 ENTITY record including internal UI, script, and parent link fields (+0x258..+0x274) */
typedef struct SaveLzssK22Entity {
    AcknexTypesENTITY  base;
    void   *ui_obj_a;
    void   *ui_obj_b;
    void   *script_func_a;
    void   *script_func_b;
    u32     reserved_268[2];
    u32     state_flags;
    AcknexTypesENTITY *parent_entity;
} SaveLzssK22Entity;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(SaveLzssK22Entity, ui_obj_a) == 0x258, "K22Entity.ui_obj_a mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(SaveLzssK22Entity, ui_obj_b) == 0x25C, "K22Entity.ui_obj_b mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(SaveLzssK22Entity, script_func_a) == 0x260, "K22Entity.script_func_a mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(SaveLzssK22Entity, script_func_b) == 0x264, "K22Entity.script_func_b mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(SaveLzssK22Entity, state_flags) == 0x270, "K22Entity.state_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(SaveLzssK22Entity, parent_entity) == 0x274, "K22Entity.parent_entity mismatch");

extern s32         g_save_lzss_lchild[SAVE_LZSS_RING_SIZE + 1];
extern s32         g_save_lzss_rchild[SAVE_LZSS_RING_SIZE + 257];
extern s32         g_save_lzss_parent[SAVE_LZSS_RING_SIZE + 1];
extern u8          g_save_lzss_ring[SAVE_LZSS_RING_SIZE + SAVE_LZSS_MAX_MATCH];
extern s32         g_save_lzss_match_len;
extern s32         g_save_lzss_match_pos;
extern u32         g_save_lzss_encoded_bytes;
extern u32         g_save_lzss_decoded_size;
extern u32         g_save_lzss_packed_size;
extern u8         *g_save_buffer;
extern FILE       *g_save_file;
extern u32         g_save_buffer_size;
extern u32         g_save_buffer_cursor;
extern const char *g_save_active_path;
extern u8          g_save_compression_enabled;

void   CScriptCompiler_ReportScriptError(const char *msg, const char *detail_a, s32 detail_b, const char *context, const char *line_str);

s32    CSaveSystem_GetStreamFileLength(FILE *stream);
void   CSaveSystem_WriteBufferDword(u32 value);
u32    CSaveSystem_ReadBufferDword(void);
void   CSaveSystem_WriteBufferBytes(const void *src, u32 byte_count);
u8    *CSaveSystem_GetSaveBufferRemainingBytes(void);
void   CSaveSystem_LzssInsertNode(s32 node_pos);
void   CSaveSystem_LzssDeleteNode(s32 node_pos);
void   CSaveSystem_LzssDecompress(u8 *out_buf);
void   CSaveSystem_CompressSaveBufferLzssToFile(void);
s32    CSaveSystem_SavePackFile(const char *filepath);
size_t CSaveSystem_ReadAndDecompressSaveFileToBuffer(const char *filepath);
s32    CSaveSystem_CalculateEntityStatePacketSize(void);
u32    CSaveSystem_SaveAllWorldEntitiesToStream(void);

#endif /* K22_VFS_SAVE_LZSS_H */
