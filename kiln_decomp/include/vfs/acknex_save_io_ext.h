#ifndef K22_VFS_ACKNEX_SAVE_IO_EXT_H
#define K22_VFS_ACKNEX_SAVE_IO_EXT_H

/* =========================================================================
 * Extended Save/Load Orchestration, VFS File Loader & DirectShow Video Streams
 * ========================================================================= */

#include "engine_globals.h"
#include "vfs/acknex_save_io_ops.h"
#include "vfs/wrs_archive.h"

#define WIN32_LEAN_AND_MEAN
#define NOGDI
#include "types/win32_compat.h"
#include "types/win32_compat.h"
#if defined(__i386__) || defined(_M_IX86)
#define K22_COM_CALL __stdcall
#else
#define K22_COM_CALL
#endif

#define K22_SAVE_MAGIC_V1              0x00000A14U
#define K22_SAVE_SECTION_TAG           0x00002625U
#define K22_SAVE_FULL_FLAGS            0x000FFFFDU
#define K22_SAVE_INFO_FLAGS            0x00000016U
#define K22_SAVE_LEVEL_NAME_BYTES      0x20U
#define K22_SAVE_SIZE_OVERHEAD         0x06D4
#define K22_SAVE_INFO_OVERHEAD         0x040C
#define K22_SAVE_PANEL_RECORD_SIZE     0x0268
#define K22_SAVE_TEXT_BASE_SIZE        0x20
#define K22_SAVE_OVERLAY_RECORD_SIZE   0x14
#define K22_VIEW_POD_BYTES             0x68U

#define K22_BMAP_ALLOC_OWNED_FLAG      0x00002000U
#define K22_ERR_LOAD_TAG_MISMATCH      0x05E4
#define K22_KEY_HDR_BUF_SIZE           0x4000U
#define K22_KEY_VALIDATION_ACTIVE      0x00000004U
#define K22_DSHOW_INITIAL_VOL_VAR      0x00019000U
#define K22_DSHOW_STREAM_TYPE_TAG      0x15000000U
#define K22_DSHOW_NOTIFY_MSG           0x1528U
#define K22_DSHOW_EC_COMPLETE          1
#define K22_DSHOW_MEDIASTREAM_INIT     0x00000001U
#define K22_DSHOW_RENDERER_BYTES       0x01B0U
#define K22_SYM_TYPE_SKILL             9

#pragma pack(push, 4)

typedef struct K22SavePtrFixup {
    struct K22SavePtrFixup *next;
    u32                     obj_type;
    u32                     reserved_08;
    u32                     resolved_ptr;
    u32                    *target_slot;
} K22SavePtrFixup;

typedef struct K22PreloadedFile {
    char  name[32];
    void *data;
} K22PreloadedFile;

#pragma pack(pop)

/* COM vtable wrappers for DirectShow FilterGraph / Media interfaces */
typedef struct AcknexSaveIoK22IUnknown K22IUnknown;
typedef struct AcknexSaveIoK22IUnknownVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IUnknown *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IUnknown *self);
    ULONG   (K22_COM_CALL *Release)(K22IUnknown *self);
} AcknexSaveIoK22IUnknownVtbl;
struct AcknexSaveIoK22IUnknown {
    const AcknexSaveIoK22IUnknownVtbl *lpVtbl;
};

typedef struct K22IPin K22IPin;
typedef struct K22IPinVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IPin *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IPin *self);
    ULONG   (K22_COM_CALL *Release)(K22IPin *self);
    void   *reserved_0c[3];
    HRESULT (K22_COM_CALL *ConnectedTo)(K22IPin *self, K22IPin **out_pin);
} K22IPinVtbl;
struct K22IPin {
    const K22IPinVtbl *lpVtbl;
};

typedef struct K22IBaseFilter K22IBaseFilter;
typedef struct K22IBaseFilterVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IBaseFilter *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IBaseFilter *self);
    ULONG   (K22_COM_CALL *Release)(K22IBaseFilter *self);
    void   *reserved_0c[8];
    HRESULT (K22_COM_CALL *FindPin)(K22IBaseFilter *self, LPCWSTR pin_id, K22IPin **out_pin);
} K22IBaseFilterVtbl;
struct K22IBaseFilter {
    const K22IBaseFilterVtbl *lpVtbl;
};

typedef struct K22IGraphBuilder K22IGraphBuilder;
typedef struct K22IGraphBuilderVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IGraphBuilder *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IGraphBuilder *self);
    ULONG   (K22_COM_CALL *Release)(K22IGraphBuilder *self);
    HRESULT (K22_COM_CALL *AddFilter)(K22IGraphBuilder *self, K22IBaseFilter *filter, LPCWSTR name);
    HRESULT (K22_COM_CALL *RemoveFilter)(K22IGraphBuilder *self, K22IBaseFilter *filter);
    void   *reserved_14[2];
    HRESULT (K22_COM_CALL *ConnectDirect)(K22IGraphBuilder *self, K22IPin *pin_out, K22IPin *pin_in, const void *media_type);
    void   *reserved_20;
    HRESULT (K22_COM_CALL *Disconnect)(K22IGraphBuilder *self, K22IPin *pin);
    void   *reserved_28[3];
    HRESULT (K22_COM_CALL *RenderFile)(K22IGraphBuilder *self, LPCWSTR filename, LPCWSTR playlist);
} K22IGraphBuilderVtbl;
struct K22IGraphBuilder {
    const K22IGraphBuilderVtbl *lpVtbl;
};

typedef struct K22IMediaControl K22IMediaControl;
typedef struct K22IMediaControlVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IMediaControl *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IMediaControl *self);
    ULONG   (K22_COM_CALL *Release)(K22IMediaControl *self);
    void   *reserved_0c[4];
    HRESULT (K22_COM_CALL *Run)(K22IMediaControl *self);
    void   *reserved_20;
    HRESULT (K22_COM_CALL *Stop)(K22IMediaControl *self);
} K22IMediaControlVtbl;
struct K22IMediaControl {
    const K22IMediaControlVtbl *lpVtbl;
};

typedef struct K22IMediaPosition K22IMediaPosition;
typedef struct K22IMediaPositionVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IMediaPosition *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IMediaPosition *self);
    ULONG   (K22_COM_CALL *Release)(K22IMediaPosition *self);
    void   *reserved_0c[5];
    HRESULT (K22_COM_CALL *put_CurrentPosition)(K22IMediaPosition *self, f64 position);
} K22IMediaPositionVtbl;
struct K22IMediaPosition {
    const K22IMediaPositionVtbl *lpVtbl;
};

typedef struct K22IMediaEventEx K22IMediaEventEx;
typedef struct K22IMediaEventExVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IMediaEventEx *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IMediaEventEx *self);
    ULONG   (K22_COM_CALL *Release)(K22IMediaEventEx *self);
    void   *reserved_0c[5];
    HRESULT (K22_COM_CALL *GetEvent)(K22IMediaEventEx *self, s32 *event_code, intptr_t *param1, intptr_t *param2, s32 timeout_ms);
    void   *reserved_24[3];
    HRESULT (K22_COM_CALL *FreeEventParams)(K22IMediaEventEx *self, s32 event_code, intptr_t param1, intptr_t param2);
    HRESULT (K22_COM_CALL *SetNotifyWindow)(K22IMediaEventEx *self, intptr_t hwnd, s32 msg, intptr_t instance_data);
} K22IMediaEventExVtbl;
struct K22IMediaEventEx {
    const K22IMediaEventExVtbl *lpVtbl;
};

typedef struct K22IBasicAudio K22IBasicAudio;
typedef struct K22IBasicAudioVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IBasicAudio *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IBasicAudio *self);
    ULONG   (K22_COM_CALL *Release)(K22IBasicAudio *self);
    void   *reserved_0c[4];
    HRESULT (K22_COM_CALL *put_Volume)(K22IBasicAudio *self, s32 volume);
} K22IBasicAudioVtbl;
struct K22IBasicAudio {
    const K22IBasicAudioVtbl *lpVtbl;
};

#pragma pack(push, 4)

typedef struct K22TextureRenderer {
    void          *base_vtbl;
    u8             pad_0x04[0x08];
    K22IBaseFilter filter_iface;
    u8             pad_0x10[0x15C];
    u32            has_audio;
    u32            active_flag;
    u8             pad_0x174[0x34];
    s32            target_bmap;
} K22TextureRenderer;

typedef struct K22MediaStream {
    s32                   id;
    struct K22MediaStream *next;
    s32                   volume;
    u32                   reserved_0c;
    s32                   loop_flag;
    K22TextureRenderer   *renderer;
    K22IGraphBuilder     *graph;
    K22IMediaControl     *media_control;
    K22IMediaPosition    *media_pos;
    K22IMediaEventEx     *media_event;
    K22IBasicAudio       *basic_audio;
} K22MediaStream;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22SavePtrFixup) == 0x14, "K22SavePtrFixup must be 20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22PreloadedFile) == 0x24, "K22PreloadedFile must be 36 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22MediaStream) == 0x2C, "K22MediaStream must be 44 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22TextureRenderer, filter_iface) == 0x0C, "K22TextureRenderer.filter_iface mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TextureRenderer, has_audio) == 0x16C, "K22TextureRenderer.has_audio mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TextureRenderer, active_flag) == 0x170, "K22TextureRenderer.active_flag mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22TextureRenderer, target_bmap) == 0x1A8, "K22TextureRenderer.target_bmap mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IGraphBuilderVtbl, AddFilter) == 0x0C, "IGraphBuilder.AddFilter mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IGraphBuilderVtbl, RemoveFilter) == 0x10, "IGraphBuilder.RemoveFilter mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IGraphBuilderVtbl, ConnectDirect) == 0x1C, "IGraphBuilder.ConnectDirect mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IGraphBuilderVtbl, Disconnect) == 0x24, "IGraphBuilder.Disconnect mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IGraphBuilderVtbl, RenderFile) == 0x34, "IGraphBuilder.RenderFile mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IMediaControlVtbl, Run) == 0x1C, "IMediaControl.Run mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IMediaPositionVtbl, put_CurrentPosition) == 0x20, "IMediaPosition.put_CurrentPosition mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IMediaEventExVtbl, GetEvent) == 0x20, "IMediaEventEx.GetEvent mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IMediaEventExVtbl, FreeEventParams) == 0x30, "IMediaEventEx.FreeEventParams mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IMediaEventExVtbl, SetNotifyWindow) == 0x34, "IMediaEventEx.SetNotifyWindow mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IBasicAudioVtbl, put_Volume) == 0x1C, "IBasicAudio.put_Volume mismatch");

/* Cross-module engine prototypes (existing in symbol_addrs.txt) */
void    Acknex_PurgeLinkedListByNextOffset(void *head_ptr, s32 next_offset);
void    Acknex_SetLastErrorString(const char *msg);
AcknexTypesENTITY *CWorldEntityMgr_ResolveEntityHandle(s32 entity_handle);
void    Acknex_SendLogMessage(const char *fmt, ...);
u32     Acknex_DllOpenImpl(const char *dll_path);
u32     Acknex_ResolveObjectHandleByType(u32 obj_type, u32 obj_id);
void    Acknex_InitializeWaitQueues(void);
void    Acknex_ClearAllKeyStates(void);
s32     CPhysicsOde_CalculateSerializedPhysicsStateSize(void);
void    CPhysicsOde_SerializePhysicsStateToStream(void *dst);
void    CPhysicsOde_DeserializePhysicsStateFromStream(const void *src);
s32     Acknex_GetTotalMaterialsBufferSize(void);
s32     CWorldEntityMgr_CalcBspCollisionDataSize(void);
void    Acknex_BmapPurgeImpl(AcknexTypesBMAP *bmap);
s32     CAudioMgr_LookupVolumeAttenuation(s32 base_vol, var master_vol);
void    Acknex_ReleaseDirectShowGraph(K22MediaStream *stream);
void    Acknex_InsertTextureDescriptor(void *node, void **list_head, u32 type_tag);
void    Acknex_RemoveTextureDescriptor(void *node, void **list_head);
void    Acknex_ConfigureVideoTextureMediaTypeAlternate(K22IGraphBuilder *graph, K22IBaseFilter **out_filter);
void    Acknex_ConfigureVideoTextureMediaTypeRGB(K22IGraphBuilder *graph, K22IBaseFilter **out_filter);
K22IPin *Acknex_GetDirectShowFilterPin(K22IBaseFilter *filter, s32 index);
s32     Acknex_AssignComPointer(void *dst_slot, void *com_obj);
K22TextureRenderer *Acknex_InitVideoTextureFilter(void *mem, void *outer_unk, HRESULT *hr_out);
void   *Acknex_ResolveSymbolObject(const char *name, s32 sym_type, s32 mode);
void    Acknex_ResetTextOverlayState(void);
void    CWorldEntityMgr_ResetParticlePoolAndCount(void);
s32     CCScriptVM_DeserializeGameEntities(void);
s32     CCollisionBsp_LoadBspCollisionState(void);
s32     Acknex_DeserializePersistentVariables(void);
u32     CCScriptVM_ExecuteFunction(u32 func_ptr);

/* Post-free SerializeFullGameSaveState save helpers (missing from Ghidra CFG due to noreturn free) */
void    Acknex_SaveMaterialsToSaveGame(void);
void    Acknex_SerializePersistentVariables(void);
void    Acknex_WriteSavegamePointerFixups(void);
void    Acknex_SaveObjectPositions(void);
void    Acknex_SaveAllScriptVariables(void);
void    Acknex_SaveScriptEventCallbacks(void);
void    Acknex_SaveViewsPanelsAndTexts(u32 save_flags);
void    Acknex_SaveInputAndViewState(void);
void    Acknex_WriteViewsToSaveBuffer(void);
void    CCollisionBsp_SaveBspCollisionState(void);

/* Module functions */
void               Acknex_FreeSavegamePointerFixupsList(void);
u32                Acknex_ValidateSavegameSectionTag(u32 expected_tag);
u32                Acknex_LoadAndValidateWdfFile(const char *filepath, void **out_buf);
void               Acknex_LoadAckportPlugin(void);
u32                Acknex_ReadViewsFromSaveBuffer(void);
K22MeshStateEntry *Acknex_ReadEntityMeshStatesFromSaveBuffer(K22MeshStateEntry *entry, s32 count);
u32                Acknex_ValidateFileHeaderAndComputeKey(const char *filepath);
void               Acknex_AutoLoadPluginDllDirectory(void);
u32                Acknex_ResolveSavegamePointerFixups(void);
u32                Acknex_LoadSavedInputAndViewState(void);
u32                Acknex_SerializeFullGameSaveState(const char *base_name, var slot_num);
void              *Acknex_FileLoadImpl(const char *filename, u32 *size_out, void *dst_buf, s32 report_errors);
u32                Acknex_ReadModifiedBitmapsFromSaveBuffer(void);
u32                Acknex_SaveGameInfo(const char *base_name, var slot_num);
void               Acknex_UpdateDirectShowStreams(void);
s32                Acknex_OpenDirectShowVideoTextureStream(s32 target_bmap, const char *filename, s32 volume, s32 loop_flag);
u32                Acknex_ReadSkillsFromSaveBuffer(void);
u32                Acknex_GameLoadImpl(const char *base_name, var slot_num);

#endif /* K22_VFS_ACKNEX_SAVE_IO_EXT_H */
