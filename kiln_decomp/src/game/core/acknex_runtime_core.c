/* Core Acknex runtime helpers: handle masking, COM ref-counting, global memory, wait queues, and contact arrays. */

#include "core/acknex_runtime_core.h"
#include <string.h>

#ifdef _MSC_VER
#define k22_stricmp _stricmp
#else
#include <strings.h>
#define k22_stricmp strcasecmp
#endif

/* No-op portal clipping hook invoked during non-portal render passes. */
void Acknex_NoOpPortalHook(f32 *clip_a, f32 *clip_b)
{
    (void)clip_a;
    (void)clip_b;
}

/* Extracts the 20-bit object index from an Acknex handle word. */
u32 Acknex_MaskObjectHandleId(const void *obj)
{
    const u32 *handle_ptr = (const u32 *)obj;

    return *handle_ptr & K22_HANDLE_ID_MASK;
}

/* Releases a COM interface pointer stored in iface_slot if non-NULL. */
void Acknex_SafeReleaseComInterface(void **iface_slot)
{
    K22ComUnknown *iface = (K22ComUnknown *)(*iface_slot);

    if (iface != NULL) {
        iface->lpVtbl->Release(iface);
    }
}

/* Allocates movable zero-initialized global memory and locks it for immediate access. */
void *Acknex_GlobalAllocLocked(u32 size_bytes)
{
    HGLOBAL mem_handle = GlobalAlloc(K22_GMEM_ALLOC_FLAGS, (SIZE_T)size_bytes);

    return GlobalLock(mem_handle);
}

/* Zero-initializes the 24-byte ATL base module structure and returns it. */
K22AtlBaseModule *Acknex_InitAtlBaseModule(K22AtlBaseModule *module)
{
    module->cb_size = 0U;
    module->module_instance = 0U;
    module->resource_instance = 0U;
    module->atl_version = 0U;
    module->guid_list_head = 0U;
    module->init_flags = 0U;
    return module;
}

/* Resets engine archive and save-state global slots prior to opening an archive. */
void Acknex_InitEngineGlobalPointers(void)
{
    u8 *first_archive_byte = (u8 *)&g_save_state_15;

    *first_archive_byte = 0U;
    g_wrs_archive_files[0] = NULL;
    g_save_state_16 = 0U;
    g_save_state_17 = 0U;
    g_core_state_151 = 0U;
}

/* Unlocks and frees a memory block previously returned by Acknex_GlobalAllocLocked. */
u32 Acknex_GlobalUnlockAndFree(void *block)
{
    HGLOBAL mem_handle = GlobalHandle(block);

    GlobalUnlock(mem_handle);
    mem_handle = GlobalHandle(block);
    GlobalFree(mem_handle);
    return 0U;
}

/* Decrements the COM initialization reference count and uninitializes when reaching zero. */
void Acknex_CoUninitializeRefCounted(void)
{
    if (g_app_state_124 != 0U) {
        s32 remaining = (s32)g_app_state_124 - 1;

        g_app_state_124 = (u32)remaining;
        if (remaining <= 0) {
            CoUninitialize();
            g_app_state_124 = 0U;
        }
    }
}

/* Atomically replaces the COM pointer at dst_slot with AddRef/Release semantics. */
void *Acknex_AssignComPointer(void *dst_slot, void *com_obj)
{
    K22ComUnknown **slot = (K22ComUnknown **)dst_slot;
    K22ComUnknown *new_iface = (K22ComUnknown *)com_obj;
    K22ComUnknown *old_iface;

    if (slot == NULL) {
        return NULL;
    }
    if (new_iface != NULL) {
        new_iface->lpVtbl->AddRef(new_iface);
    }
    old_iface = *slot;
    if (old_iface != NULL) {
        old_iface->lpVtbl->Release(old_iface);
    }
    *slot = new_iface;
    return new_iface;
}

/* Copies count waypoint vectors from the active waypoint node chain into vecs. */
void Acknex_CopyWaypointVectors(AcknexTypesVECTOR *vecs, s32 count)
{
    const K22WaypointNode *node = (const K22WaypointNode *)(uintptr_t)g_scr_state_177;
    s32 idx;

    for (idx = 0; idx < count; idx += 1) {
        const K22WaypointNode *next_node = node->next;

        vecs[idx] = node->vec;
        node = next_node;
    }
}

/* Validates that [rect_x, rect_y, rect_w, rect_h] lies inside [0..max_w, 0..max_h], returning 0 or -1. */
s32 Acknex_ValidateRectBounds(s32 max_w, s32 max_h, s32 rect_x, s32 rect_y, s32 rect_w, s32 rect_h)
{
    if (rect_y < 0 || rect_x < 0 || rect_x + rect_w > max_w) {
        return -1;
    }
    return (rect_y + rect_h <= max_h) ? 0 : -1;
}

/* XOR-decrypts byte_count bytes in buf using xor_key and returns the biased byte sum. */
s32 Acknex_XorDecryptBufferAndComputeChecksum(u32 byte_count, u8 *buf, s8 xor_key)
{
    u32 byte_sum = 0U;
    u32 idx;

    for (idx = 0U; idx < byte_count; idx += 1U) {
        u8 decoded = (u8)(buf[idx] ^ (u8)xor_key);

        buf[idx] = decoded;
        byte_sum += (u32)decoded;
    }
    return (s32)byte_sum + K22_WDF_CHECKSUM_BIAS;
}

/* Resets the double-buffered VM wait-queue cursors and clears both head nodes. */
void Acknex_InitializeWaitQueues(void)
{
    K22WaitQueueNode *queue_a = (K22WaitQueueNode *)(uintptr_t)g_ren_state_50;
    K22WaitQueueNode *queue_b = (K22WaitQueueNode *)(uintptr_t)g_ren_state_51;

    g_scr_state_115 = g_ren_state_50;
    g_scr_state_114 = g_ren_state_50;
    g_scr_state_112 = g_ren_state_51;
    g_scr_state_117 = g_ren_state_51;

    queue_b->next = NULL;
    queue_a->next = NULL;
    queue_b->func = NULL;
    queue_a->func = NULL;
}

/* Fills count 20-byte contact records at dst (if non-NULL) with *src. */
void Acknex_FillContactArrayCount(K22ContactRecord20 *dst, u32 count, const K22ContactRecord20 *src)
{
    u32 remaining = count;

    while (remaining != 0U) {
        if (dst != NULL) {
            *dst = *src;
        }
        dst += 1;
        remaining -= 1U;
    }
}

/* Searches a symbol bucket case-insensitively and sets the referenced bit if found. */
K22CoreSymbolEntry *Acknex_FindSymbolAndMarkReferenced(const char *name, K22CoreSymbolEntry *head)
{
    K22CoreSymbolEntry *entry;

    if (*name == '\0') {
        return NULL;
    }
    for (entry = head; entry != NULL; entry = entry->next) {
        if (k22_stricmp(entry->name, name) == 0) {
            entry->reserved_08 |= K22_SYM_REF_FLAG;
            return entry;
        }
    }
    return NULL;
}

/* Copies 20-byte contact records in [begin, end) into dst (if non-NULL). */
void Acknex_CopyContactArrayRange(
    const K22ContactRecord20 *begin,
    const K22ContactRecord20 *end,
    K22ContactRecord20 *dst)
{
    const K22ContactRecord20 *cursor;

    for (cursor = begin; cursor != end; cursor += 1) {
        if (dst != NULL) {
            *dst = *cursor;
        }
        dst += 1;
    }
}

/* Fills 20-byte contact records in [begin, end) with *src. */
void Acknex_FillContactArrayRange(
    K22ContactRecord20 *begin,
    K22ContactRecord20 *end,
    const K22ContactRecord20 *src)
{
    K22ContactRecord20 *cursor;

    for (cursor = begin; cursor != end; cursor += 1) {
        *cursor = *src;
    }
}

/* Counts savable and persistent skill/vector symbols in the global symbol list. */
void Acknex_CountSavableObjects(void)
{
    const K22CoreScriptSymbol *sym;

    g_core_state_134 = 0U;
    g_core_state_135 = 0U;
    for (sym = (const K22CoreScriptSymbol *)(uintptr_t)g_core_state_136;
         sym != NULL;
         sym = sym->next) {
        if ((sym->flags & K22_SYM_SKIP_POS_MASK) == 0U) {
            g_core_state_134 += 1U;
        }
        if ((sym->flags & K22_SYM_SAVED_FLAG_BIT) != 0U) {
            g_core_state_135 += 1U;
        }
    }
}
