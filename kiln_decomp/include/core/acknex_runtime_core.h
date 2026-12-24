#ifndef K22_CORE_ACKNEX_RUNTIME_CORE_H
#define K22_CORE_ACKNEX_RUNTIME_CORE_H

/* =========================================================================
 * Core Acknex Runtime Primitives: Handles, COM Helpers, Memory & Contact Arrays
 * ========================================================================= */

#include "engine_globals.h"
#include "vfs/wrs_archive.h"

#define WIN32_LEAN_AND_MEAN
#include "types/win32_compat.h"
#include "types/win32_compat.h"
#ifndef K22_COM_CALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_COM_CALL __stdcall
#else
#define K22_COM_CALL
#endif
#endif

#define K22_HANDLE_ID_MASK         0x000FFFFFU
#define K22_GMEM_ALLOC_FLAGS       0x2042U
#define K22_WDF_CHECKSUM_BIAS      0x170
#define K22_SYM_REF_FLAG           0x00000001U
#define K22_SYM_SKIP_POS_MASK      0x00000044U
#define K22_SYM_SAVED_FLAG_BIT     0x00000080U

#pragma pack(push, 4)

typedef struct K22AtlBaseModule {
    u32 cb_size;
    u32 module_instance;
    u32 resource_instance;
    u32 atl_version;
    u32 guid_list_head;
    u32 init_flags;
} K22AtlBaseModule;

typedef struct K22WaypointNode {
    u32                     reserved_00;
    struct K22WaypointNode *next;
    u32                     reserved_08;
    u32                     reserved_0c;
    AcknexTypesVECTOR                  vec;
} K22WaypointNode;

typedef struct K22ContactRecord20 {
    u32 fields[5];
} K22ContactRecord20;

typedef struct K22WaitQueueNode {
    struct K22WaitQueueNode *next;
    void                    *func;
} K22WaitQueueNode;

typedef struct K22CoreSymbolEntry {
    struct K22CoreSymbolEntry *next;
    char                      *name;
    u32                        reserved_08;
    s32                        sym_type;
    void                      *obj_ptr;
} K22CoreSymbolEntry;

typedef struct K22CoreScriptSymbol {
    char                       *name;
    var                         vec[3];
    struct K22CoreScriptSymbol *next;
    u32                         flags;
} K22CoreScriptSymbol;

#pragma pack(pop)

typedef struct K22ComUnknown K22ComUnknown;
typedef struct K22ComUnknownVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22ComUnknown *self, const void *riid, void **ppv);
    u32     (K22_COM_CALL *AddRef)(K22ComUnknown *self);
    u32     (K22_COM_CALL *Release)(K22ComUnknown *self);
} K22ComUnknownVtbl;

struct K22ComUnknown {
    const K22ComUnknownVtbl *lpVtbl;
};

K22_ASSERT_X86_LAYOUT(sizeof(K22AtlBaseModule) == 0x18, "K22AtlBaseModule must be 24 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaypointNode, next) == 0x04, "K22WaypointNode.next mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WaypointNode, vec) == 0x10, "K22WaypointNode.vec mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22ContactRecord20) == 0x14, "K22ContactRecord20 must be 20 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22CoreSymbolEntry, sym_type) == 0x0C, "K22CoreSymbolEntry.sym_type mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CoreSymbolEntry, obj_ptr) == 0x10, "K22CoreSymbolEntry.obj_ptr mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CoreScriptSymbol, next) == 0x10, "K22CoreScriptSymbol.next mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22CoreScriptSymbol, flags) == 0x14, "K22CoreScriptSymbol.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ComUnknownVtbl, AddRef) == 0x04, "K22ComUnknown.AddRef mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ComUnknownVtbl, Release) == 0x08, "K22ComUnknown.Release mismatch");

/* Module functions */
void               Acknex_NoOpPortalHook(f32 *clip_a, f32 *clip_b);
u32                Acknex_MaskObjectHandleId(const void *obj);
void               Acknex_SafeReleaseComInterface(void **iface_slot);
void              *Acknex_GlobalAllocLocked(u32 size_bytes);
K22AtlBaseModule  *Acknex_InitAtlBaseModule(K22AtlBaseModule *module);
void               Acknex_InitEngineGlobalPointers(void);
u32                Acknex_GlobalUnlockAndFree(void *block);
void               Acknex_CoUninitializeRefCounted(void);
void              *Acknex_AssignComPointer(void *dst_slot, void *com_obj);
void               Acknex_CopyWaypointVectors(AcknexTypesVECTOR *vecs, s32 count);
s32                Acknex_ValidateRectBounds(s32 max_w, s32 max_h, s32 rect_x, s32 rect_y, s32 rect_w, s32 rect_h);
s32                Acknex_XorDecryptBufferAndComputeChecksum(u32 byte_count, u8 *buf, s8 xor_key);
void               Acknex_InitializeWaitQueues(void);
void               Acknex_FillContactArrayCount(K22ContactRecord20 *dst, u32 count, const K22ContactRecord20 *src);
K22CoreSymbolEntry *Acknex_FindSymbolAndMarkReferenced(const char *name, K22CoreSymbolEntry *head);
void               Acknex_CopyContactArrayRange(const K22ContactRecord20 *begin, const K22ContactRecord20 *end, K22ContactRecord20 *dst);
void               Acknex_FillContactArrayRange(K22ContactRecord20 *begin, K22ContactRecord20 *end, const K22ContactRecord20 *src);
void               Acknex_CountSavableObjects(void);

#endif /* K22_CORE_ACKNEX_RUNTIME_CORE_H */
