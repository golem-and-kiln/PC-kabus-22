#ifndef K22_AUDIO_ACKNEX_MEDIA_AUDIO_H
#define K22_AUDIO_ACKNEX_MEDIA_AUDIO_H

/* =========================================================================
 * Acknex CD Audio (MCI), Sound Create/Tune, Default View & DirectShow Graph
 * ========================================================================= */

#include "engine_globals.h"
#include "vfs/acknex_save_io_ext.h"
#include "types/win32_compat.h"
#if defined(__i386__) || defined(_M_IX86)
#define K22_MEDIA_THISCALL __thiscall
#else
#define K22_MEDIA_THISCALL
#endif

/* CD Audio MCI status/state bitflags in g_aud_state_23 */
#define K22_CD_DEVICE_OPEN             0x00000001U
#define K22_CD_PLAYING                 0x00000002U
#define K22_CD_PAUSED                  0x00000004U
#define K22_CD_TRACK_VALID             0x00000008U
#define K22_CD_RESUME_FLAGS            0x0000010AU
#define K22_CD_ERROR_CLEAR_MASK        0xFFFFFCF9U
#define K22_CD_MCI_ERR_CODE            0x000000D4U

#define K22_MCI_CMD_PLAY               0x0806U
#define K22_MCI_CMD_PAUSE              0x0809U
#define K22_MCI_CMD_STATUS             0x0814U
#define K22_MCI_FLAG_NOTIFY            0x0001U
#define K22_MCI_FLAG_WAIT              0x0002U
#define K22_MCI_FLAG_FROM_TO           0x000CU
#define K22_MCI_FLAG_STATUS_ITEM       0x0100U
#define K22_MCI_STATUS_POSITION        0x0002U
#define K22_MCI_STATUS_CURRENT_TRACK   0x0008U

/* DirectShow pin direction & renderer clock sync constants */
#define K22_PINDIR_INPUT               0
#define K22_PINDIR_SENTINEL            3

#define K22_CLOCK_PRE_ROLL_100NS       80000LL
#define K22_CLOCK_MAX_LATE_100NS       500000000LL
#define K22_CLOCK_MIN_LATE_100NS       (-500000000LL)
#define K22_CLOCK_MAX_FRAME_DELTA      10000000LL
#define K22_CLOCK_MAX_WAIT_AVG         80000
#define K22_CLOCK_MAX_RENDER_GAP       2500000LL
#define K22_CLOCK_DROP_THRESHOLD       (-9000000)

/* Sound tune clamping & View initialization constants */
#define K22_SND_VOL_MAX                63
#define K22_SND_PAN_MAX                63
#define K22_VIEW_SYM_TYPE              18
#define K22_VIEW_HANDLE_TAG            0x0C000000U
#define K22_VIEW_STRUCT_BYTES          0xC4U

/* Extended DirectShow COM vtables needed by graph/pin enumeration */
typedef struct K22IPinEx K22IPinEx;
typedef struct K22IPinExVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IPinEx *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IPinEx *self);
    ULONG   (K22_COM_CALL *Release)(K22IPinEx *self);
    void   *reserved_0c[3];
    HRESULT (K22_COM_CALL *ConnectedTo)(K22IPinEx *self, K22IPinEx **out_pin);
    HRESULT (K22_COM_CALL *ConnectionMediaType)(K22IPinEx *self, void *media_type);
    void   *reserved_20;
    HRESULT (K22_COM_CALL *QueryDirection)(K22IPinEx *self, s32 *out_dir);
} K22IPinExVtbl;
struct K22IPinEx {
    const K22IPinExVtbl *lpVtbl;
};

typedef struct K22IEnumPins K22IEnumPins;
typedef struct K22IEnumPinsVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IEnumPins *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IEnumPins *self);
    ULONG   (K22_COM_CALL *Release)(K22IEnumPins *self);
    HRESULT (K22_COM_CALL *Next)(K22IEnumPins *self, u32 count, K22IPinEx **pins, u32 *fetched);
    HRESULT (K22_COM_CALL *Skip)(K22IEnumPins *self, u32 count);
    HRESULT (K22_COM_CALL *Reset)(K22IEnumPins *self);
} K22IEnumPinsVtbl;
struct K22IEnumPins {
    const K22IEnumPinsVtbl *lpVtbl;
};

typedef struct K22IBaseFilterEx K22IBaseFilterEx;
typedef struct K22IBaseFilterExVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IBaseFilterEx *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IBaseFilterEx *self);
    ULONG   (K22_COM_CALL *Release)(K22IBaseFilterEx *self);
    void   *reserved_0c[7];
    HRESULT (K22_COM_CALL *EnumPins)(K22IBaseFilterEx *self, K22IEnumPins **out_enum);
} K22IBaseFilterExVtbl;
struct K22IBaseFilterEx {
    const K22IBaseFilterExVtbl *lpVtbl;
};

typedef struct K22IEnumFilters K22IEnumFilters;
typedef struct K22IEnumFiltersVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IEnumFilters *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IEnumFilters *self);
    ULONG   (K22_COM_CALL *Release)(K22IEnumFilters *self);
    HRESULT (K22_COM_CALL *Next)(K22IEnumFilters *self, u32 count, K22IBaseFilterEx **filters, u32 *fetched);
    HRESULT (K22_COM_CALL *Skip)(K22IEnumFilters *self, u32 count);
    HRESULT (K22_COM_CALL *Reset)(K22IEnumFilters *self);
} K22IEnumFiltersVtbl;
struct K22IEnumFilters {
    const K22IEnumFiltersVtbl *lpVtbl;
};

typedef struct K22IGraphBuilderEx K22IGraphBuilderEx;
typedef struct K22IGraphBuilderExVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IGraphBuilderEx *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IGraphBuilderEx *self);
    ULONG   (K22_COM_CALL *Release)(K22IGraphBuilderEx *self);
    void   *reserved_0c[2];
    HRESULT (K22_COM_CALL *EnumFilters)(K22IGraphBuilderEx *self, K22IEnumFilters **out_enum);
} K22IGraphBuilderExVtbl;
struct K22IGraphBuilderEx {
    const K22IGraphBuilderExVtbl *lpVtbl;
};

typedef struct K22IReferenceClock K22IReferenceClock;
typedef struct K22IReferenceClockVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IReferenceClock *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IReferenceClock *self);
    ULONG   (K22_COM_CALL *Release)(K22IReferenceClock *self);
    HRESULT (K22_COM_CALL *GetTime)(K22IReferenceClock *self, s64 *time_out);
} K22IReferenceClockVtbl;
struct K22IReferenceClock {
    const K22IReferenceClockVtbl *lpVtbl;
};

typedef struct K22IMediaSample K22IMediaSample;
typedef struct K22IMediaSampleVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IMediaSample *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IMediaSample *self);
    ULONG   (K22_COM_CALL *Release)(K22IMediaSample *self);
    void   *reserved_0c[12];
    HRESULT (K22_COM_CALL *CheckSampleSync)(K22IMediaSample *self);
} K22IMediaSampleVtbl;
struct K22IMediaSample {
    const K22IMediaSampleVtbl *lpVtbl;
};

#pragma pack(push, 4)

typedef struct K22AmMediaType {
    GUID  majortype;
    GUID  subtype;
    s32   fixed_size_samples;
    s32   temporal_compression;
    u32   sample_size;
    GUID  formattype;
    void *punk;
    u32   cb_format;
    u8   *pb_format;
} K22AmMediaType;

typedef struct K22VideoClockRenderer K22VideoClockRenderer;
typedef struct K22VideoClockRendererVtbl {
    void   *reserved_00[48];
    HRESULT (K22_MEDIA_THISCALL *ScheduleSampleWorker)(K22VideoClockRenderer *self, s64 tr_late, s64 ref_time);
} K22VideoClockRendererVtbl;

struct K22VideoClockRenderer {
    const K22VideoClockRendererVtbl *lpVtbl;
    u8                               pad_0x04[0x14];
    K22IReferenceClock              *clock;
    u32                              pad_0x1C;
    s64                              start_time;
    u8                               pad_0x28[0xC0];
    s32                              consecutive_late;
    s32                              sample_schedule_valid;
    u32                              pad_0xF0;
    s32                              render_time;
    u8                               pad_0xF8[0x08];
    s32                              frame_earliness;
    u32                              pad_0x104;
    s32                              wait_avg;
    s32                              frame_duration;
    s32                              frame_duration_prev;
    u32                              pad_0x114;
    s64                              last_start_time;
    u8                               pad_0x120[0x18];
    s64                              last_render_time;
    u8                               pad_0x140[0x2C];
    s32                              has_audio;
};

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22AmMediaType) == 0x48, "K22AmMediaType must be 0x48 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22IPinExVtbl, ConnectionMediaType) == 0x1C, "IPin.ConnectionMediaType mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IPinExVtbl, QueryDirection) == 0x24, "IPin.QueryDirection mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IBaseFilterExVtbl, EnumPins) == 0x28, "IBaseFilter.EnumPins mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IGraphBuilderExVtbl, EnumFilters) == 0x14, "IGraphBuilder.EnumFilters mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22IMediaSampleVtbl, CheckSampleSync) == 0x3C, "IMediaSample.CheckSampleSync mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoClockRendererVtbl, ScheduleSampleWorker) == 0xC0, "ScheduleSampleWorker mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoClockRenderer, clock) == 0x18, "K22VideoClockRenderer.clock mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoClockRenderer, start_time) == 0x20, "K22VideoClockRenderer.start_time mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoClockRenderer, consecutive_late) == 0xE8, "K22VideoClockRenderer.consecutive_late mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoClockRenderer, sample_schedule_valid) == 0xEC, "K22VideoClockRenderer.sample_schedule_valid mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoClockRenderer, render_time) == 0xF4, "K22VideoClockRenderer.render_time mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoClockRenderer, frame_earliness) == 0x100, "K22VideoClockRenderer.frame_earliness mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoClockRenderer, wait_avg) == 0x108, "K22VideoClockRenderer.wait_avg mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoClockRenderer, frame_duration) == 0x10C, "K22VideoClockRenderer.frame_duration mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoClockRenderer, frame_duration_prev) == 0x110, "K22VideoClockRenderer.frame_duration_prev mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoClockRenderer, last_start_time) == 0x118, "K22VideoClockRenderer.last_start_time mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoClockRenderer, last_render_time) == 0x138, "K22VideoClockRenderer.last_render_time mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoClockRenderer, has_audio) == 0x16C, "K22VideoClockRenderer.has_audio mismatch");

/* Cross-module declarations */
extern K22View *g_view_list_head;

void K22_COM_CALL mw_proc_005819d0(void *media_type);
void              CRenderEngine_ReleaseSharedIndexBuffer(void);
s32               CAudioMgr_CreateAndLoadSoundAsset(const char *filename, const char *symbol_name);
s32               CAudioMgr_TuneSoundSlotByHandle(s32 handle, s32 volume, s32 freq_scale, s32 pan);
AcknexTypesVIEW             *Acknex_AllocateObjectHeader(const char *name, s32 sym_type, u32 type_tag, u32 struct_size, void **list_head);

/* Module functions */
u32      Acknex_CdTrackImpl(void);
u32      Acknex_CdStartImpl(void);
void     Acknex_ProcessDirectShowEvents(void);
u32      Acknex_CdPauseImpl(void);
s32      Acknex_CountDirectShowFilterPins(K22IBaseFilter *filter, s32 *in_pins_out, s32 *out_pins_out);
s32      Acknex_FindDirectShowFilterPin(K22IBaseFilter *filter, s32 want_dir, s32 index, K22IPin **out_pin);
HRESULT  Acknex_SyncDirectShowVideoSampleClock(K22VideoClockRenderer *self, K22IMediaSample *sample, s64 *start_time, s64 *end_time);
u32      Acknex_SndCreateImpl(const char *filename);
K22IPin *Acknex_GetDirectShowFilterPin(K22IBaseFilter *filter, s32 index);
s32      Acknex_SndTuneImpl(s32 handle, var volume, var balance, s32 pan);
s32      Acknex_FindGraphFilterByMediaType(K22IGraphBuilder *graph, const GUID *media_type, K22IBaseFilter **out_filter);
void     Acknex_ConfigureVideoTextureMediaTypeRGB(K22IGraphBuilder *graph, K22IBaseFilter **out_filter);
void     Acknex_ConfigureVideoTextureMediaTypeAlternate(K22IGraphBuilder *graph, K22IBaseFilter **out_filter);
void     Acknex_ReleaseDirectShowGraph(K22MediaStream *stream);
AcknexTypesVIEW    *Acknex_InitDefaultCameraView(const char *name);

#endif /* K22_AUDIO_ACKNEX_MEDIA_AUDIO_H */
