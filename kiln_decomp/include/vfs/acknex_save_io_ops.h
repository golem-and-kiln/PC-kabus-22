#ifndef K22_VFS_ACKNEX_SAVE_IO_OPS_H
#define K22_VFS_ACKNEX_SAVE_IO_OPS_H

/* =========================================================================
 * Save-Game Buffer Allocation, Serialization Ops, WDF & Script Loaders
 * ========================================================================= */

#include "engine_globals.h"
#include "vfs/acknex_save_io_core.h"

#define K22_VAR_SKIP_LOAD_MASK         0x11000000U
#define K22_STR_DYNAMIC_MASK           0x00000010
#define K22_PLUGIN_DLL_MAX             64
#define K22_CHECKSUM_WHITELIST_MAX     40
#define K22_EVENT_SLOT_COUNT           128
#define K22_KEY_CALLBACK_COUNT         12

#define K22_WDF_MIN_SIZE               0x84U
#define K22_WDF_HEADER_SIZE            0x1CU
#define K22_WDF_ERR_INVALID            0x15AU

#define K22_CMD_SAVE_BUSY              0x00000040U
#define K22_CMD_SAVE_GAME              0x00000001U
#define K22_CMD_LOAD_GAME              0x00000002U
#define K22_CMD_LOAD_LEVEL             0x00000008U
#define K22_CMD_SAVE_INFO              0x00000010U
#define K22_CMD_LOAD_INFO              0x00000020U

#define K22_UI_TYPE_PANEL              1
#define K22_UI_TYPE_TEXT               4
#define K22_UI_TYPE_OVERLAY            11
#define K22_PANEL_EXT_SKIP_MASK        0x00020000U
#define K22_OVERLAY_CLEAR_FLAG_MASK    0x01000000U
#define K22_OVERLAY_RESET_VAL          ((s32)0x80000000U)
#define K22_PANEL_BODY_BYTES           0x23CU
#define K22_PANEL_TAIL_BYTES           0x18U

#pragma pack(push, 4)

typedef struct K22WdfHeader {
    char magic[4];
    u32  version;
    u32  reserved_08;
    s32  checksum;
    u32  file_size;
    u32  reserved_14;
    u32  reserved_18;
    u8   payload[1];
} K22WdfHeader;

typedef struct K22SaveUiNode {
    AcknexTypesC_LINK link;
    s32    obj_type;
} K22SaveUiNode;

typedef struct K22SavePanel {
    AcknexTypesC_LINK link;
    s32    obj_type;
    var    layer;
    var    pos_x;
    var    pos_y;
    s32    flags;
    u8     pad_0x20[0x10];
    union {
        u8 body_data[K22_PANEL_BODY_BYTES];
        struct {
            u8  pad_0x30_to_0xb4[0x84];
            u32 view_ref;
            u8  pad_0xb8_to_0x24c[0x194];
            u8  tail_data[K22_PANEL_TAIL_BYTES];
            u32 event_ref;
        } fields;
        struct {
            u8  pad_0x30_to_0x25c[0x22C];
            u32 panel_flags2;
        } ext;
    } body;
} K22SavePanel;

typedef struct K22SaveText {
    AcknexTypesC_LINK    link;
    s32       obj_type;
    var       layer;
    var       pos_x;
    var       pos_y;
    s32       flags;
    var       alpha;
    AcknexTypesBMAP     *bmap;
    var       unused_28;
    AcknexTypesMATERIAL *material;
    s32       num_strings;
    AcknexTypesSTRING  **strings;
    u8        pad_0x38[0x18];
    AcknexTypesSTRING   *target_string;
    var       scale_x;
    u8        pad_0x58[0x0C];
    var       scale_y;
} K22SaveText;

typedef struct K22SaveOverlay {
    AcknexTypesC_LINK  link;
    s32     obj_type;
    var     layer;
    var     pos_x;
    var     pos_y;
    s32     flags;
    var     alpha;
    AcknexTypesBMAP   *bmap;
    u8      pad_0x28[0x20];
    AcknexTypesENTITY *event_entity;
    s32     reset_a;
    s32     reset_b;
} K22SaveOverlay;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22WdfHeader, checksum) == 0x0C, "K22WdfHeader.checksum mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WdfHeader, file_size) == 0x10, "K22WdfHeader.file_size mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WdfHeader, payload) == 0x1C, "K22WdfHeader.payload mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SavePanel, body) == 0x30, "K22SavePanel.body mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SavePanel, body.fields.view_ref) == 0xB4, "K22SavePanel.view_ref mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SavePanel, body.fields.tail_data) == 0x24C, "K22SavePanel.tail_data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SavePanel, body.ext.panel_flags2) == 0x25C, "K22SavePanel.panel_flags2 mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SavePanel, body.fields.event_ref) == 0x264, "K22SavePanel.event_ref mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SaveText, material) == 0x2C, "K22SaveText.material mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SaveText, num_strings) == 0x30, "K22SaveText.num_strings mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SaveText, strings) == 0x34, "K22SaveText.strings mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SaveText, target_string) == 0x50, "K22SaveText.target_string mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SaveText, scale_x) == 0x54, "K22SaveText.scale_x mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SaveText, scale_y) == 0x64, "K22SaveText.scale_y mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SaveOverlay, bmap) == 0x24, "K22SaveOverlay.bmap mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SaveOverlay, event_entity) == 0x48, "K22SaveOverlay.event_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SaveOverlay, reset_a) == 0x4C, "K22SaveOverlay.reset_a mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SaveOverlay, reset_b) == 0x50, "K22SaveOverlay.reset_b mismatch");

/* Cross-module engine prototypes */
void      *Acknex_EngineAllocAligned(u32 size_bytes);
void      *Acknex_GlobalAllocLocked(u32 size_bytes);
void       Acknex_StrCatImpl(AcknexTypesSTRING *dst, const char *src, s32 length, s32 flags);
void       Acknex_CountTextLines(AcknexTypesSTRING *str_obj);
AcknexTypesSTRING    *Acknex_FindScriptStringById(u32 id);
AcknexTypesMATERIAL  *Acknex_FindMaterialById(u32 id);
AcknexTypesBMAP      *Acknex_FindBmapById(u32 id);
u32        Acknex_FindScriptStructureById(u32 id);
AcknexTypesENTITY    *CWorldEntityMgr_FindEntityById(s32 id);
void       CAssetLoader_CopyStringBounded(char *dst, const char *src, s32 max_len);
s32        Acknex_XorDecryptBufferAndComputeChecksum(u32 byte_count, u8 *buf, s8 xor_key);
u32        Acknex_ParseWDLScriptBufferDeclarations(void *script_buf, s32 flags);
void       Acknex_PurgeLevelAndResetSubsystems(const char *level_name);
char      *Acknex_Thunk_strrchr(const char *str);

u32        Acknex_SerializeFullGameSaveState(const char *base_name, var slot_num);
u32        Acknex_SaveGameInfo(const char *base_name, var slot_num);
u32        Acknex_GameLoadImpl(const char *base_name, var slot_num);

/* Module functions */
u32   Acknex_AllocateSaveBuffer(u32 byte_count);
void  Acknex_UnloadAllPluginLibraries(void);
u32   Acknex_IsFileChecksumWhitelisted(const char *filepath);
u32   Acknex_LoadScriptVariables(void);
u32   Acknex_ReadVariablesFromSaveBuffer(void);
u32   Acknex_SaveScriptStrings(void);
void *Acknex_ReadEntireFileToMemory(const char *filepath, size_t *size_out);
u32   Acknex_LoadPortIoLibrary(const char *dll_path);
u32   Acknex_WriteModifiedBitmapsToSaveBuffer(void);
u32   Acknex_WriteSkillsToSaveBuffer(void);
u32   Acknex_SaveScriptVariables(void);
u32   Acknex_LoadScriptStrings(void);
u32   Acknex_ValidateWdfFileHeader(u8 *file_buf, u32 file_size);
u32   Acknex_LoadDefaultInternalScript(void);
u32   Acknex_ProcessPendingLevelAndSaveCommands(void);
u32   Acknex_LoadViewsPanelsAndTextsFromSave(u32 load_flags);
s32   Acknex_FileDispatch_FileCpy(const char *base_name, var slot_num, s32 check_mode, const char *default_ext);
u32   Acknex_LoadScriptEventCallbacksFromSave(void);

#endif /* K22_VFS_ACKNEX_SAVE_IO_OPS_H */
