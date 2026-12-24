#ifndef K22_CORE_ACKNEX_RUNTIME_HELPERS_H
#define K22_CORE_ACKNEX_RUNTIME_HELPERS_H

/* =========================================================================
 * Core Acknex Runtime Helpers: Symbols, CLI, Errors, Splash UI & Simulation
 * ========================================================================= */

#include "engine_globals.h"

#define WIN32_LEAN_AND_MEAN
#include "types/win32_compat.h"


#include "core/acknex_runtime_core.h"
#include "core/ui_panels_text_ops.h"
#include "math/matrix_transform.h"
#include "types/render.h"

/* Fixed-point / angle / math constants */
#define K22_HELPER_VAR_SCALE             1024.0f
#define K22_HELPER_VAR_ONE               0x00000400
#define K22_HELPER_VAR_INT_MASK          0xFFFFFC00U
#define K22_HELPER_SLIDE_EPSILON         1.01f
#define K22_HELPER_EFFECT_HANDLE_MASK    0x000FFFFFU
#define K22_HELPER_EFFECT_PKT_TAG        6
#define K22_HELPER_SERVER_MODE_BIT       0x01U

/* Symbol hash table constants */
#define K22_SYMTAB_BUCKET_COUNT          0x500
#define K22_SYMTAB_NAME_HASH_CAP         0x14
#define K22_SYMTAB_NAME_MAX_LEN          0x3F
#define K22_SYMTAB_PURGE_FREE_OBJ_BIT    1U

/* Bitmap purge constants */
#define K22_BMAP_D3D_TEX_SLOTS           8
#define K22_BMAP_PURGE_MODE_BIT          0x08U
#define K22_BMAP_KEEP_FLAGS_MASK         0xFFFF6FFFU
#define K22_BMAP_OWNED_PIXELS_BIT        0x00002000U

/* Object type IDs for Acknex_ResolveObjectHandleByType */
#define K22_OBJ_TYPE_ENTITY              1U
#define K22_OBJ_TYPE_TEXT                4U
#define K22_OBJ_TYPE_STRING              5U
#define K22_OBJ_TYPE_ENTITY_EX           6U
#define K22_OBJ_TYPE_BMAP                8U
#define K22_OBJ_TYPE_PANEL               11U
#define K22_OBJ_TYPE_VIEW                18U
#define K22_OBJ_TYPE_MATERIAL            19U

/* Error lookup / fatal abort flags */
#define K22_ERR_SCRATCH_DWORDS           0x80
#define K22_ERR_SCRATCH_CAP              0x200U
#define K22_ERR_FLAG_APPEND              0x00000001U
#define K22_ERR_FLAG_ABORT               0x00000002U
#define K22_ERR_FLAG_PARAM               0x00000008U
#define K22_ERR_FLAG_TEXT                0x00000010U
#define K22_ERR_FLAG_INFO                0x00000020U
#define K22_ERR_FLAG_ERROR               0x00000040U
#define K22_ERR_FLAG_STR                 0x00000080U
#define K22_ERR_FLAG_RAW                 0x00000100U
#define K22_ERR_FLAG_BUTTON              0x00002000U
#define K22_ERR_OUT_FLAGS_MASK           0x00002062U
#define K22_ERR_ABORT_MODAL_MASK         0x00000042U
#define K22_ERR_PEEK_MSG_LIMIT           0x20
#define K22_ERR_MB_ID_ABORT              2
#define K22_APP_FLAG_CLEAR_RUNNING_MASK  0xFFFFFFF7U

/* Command-line parser constants */
#define K22_CMD_LINE_BUF_LEN             512
#define K22_CMD_LINE_COPY_MAX            0x1FF
#define K22_CMD_SRC_WDL_BIT              0x01U
#define K22_CMD_SRC_LEVEL_BIT            0x04U
#define K22_CMD_SRC_CUBE6_BIT            0x10U
#define K22_CMD_SRC_PANORAMA2_BIT        0x20U
#define K22_CMD_NJ_CLEAR_MASK            0xFFFFFFFDU
#define K22_CMD_NM_CLEAR_MASK            0xFFFFFFFEU
#define K22_CMD_W3D_CLEAR_MASK           0xFFFFEFFFU
#define K22_CMD_V3D_VALUE                0x100U

/* Mixer control constants */
#define K22_MIXER_CHANNEL_MAX            4U
#define K22_MIXER_CTRL_VOLUME_TYPE       0x50030001U
#define K22_MIXER_FLAG_ACTIVE            0x01U
#define K22_MIXER_FLAG_HAS_VALUES        0x02U
#define K22_MIXER_FLAG_HAS_SAVED         0x04U
#define K22_MIXER_FLAG_MAX_65535         0x08U
#define K22_MIXER_FDW_UNIFORM_BIT        0x01U
#define K22_MIXER_FDW_MULTI_BIT          0x02U
#define K22_MIXER_MAX_VOL_16BIT          0xFFFF
#define K22_MIXER_CTRL_ARRAY_END         0xFFFFFFFC

/* Startup splash child control constants */
#define K22_STARTUP_SLOT_COUNT           7
#define K22_STARTUP_MODE_EMBEDDED        (-2)
#define K22_STARTUP_MODE_CLIENT          (-1)
#define K22_STARTUP_STYLE_CHILD_CLEAR    0x04000000U
#define K22_STARTUP_STYLE_POPUP_DEFAULT  0x90000000U
#define K22_STARTUP_WS_CHILD_VISIBLE     0x50000000U
#define K22_STARTUP_CTRL_SUBTYPE_MASK    0x00FFFFFFU
#define K22_STARTUP_GRP_HIGH_MASK        0xFFFF0000U
#define K22_STARTUP_GRP_DISPATCH_TYPE    0x00010000U
#define K22_STARTUP_GRP_NOOP_TYPE        0x00020000U
#define K22_STARTUP_CMD_ID_MASK          0x0000FFFFU
#define K22_STARTUP_TEXT_MIN_ID          1U
#define K22_STARTUP_TEXT_MAX_ID          4U
#define K22_STARTUP_WM_SET_TEXT          0x1405U
#define K22_STARTUP_WM_NOTIFY_LOG        0x1501U
#define K22_STARTUP_COLOR_NONE           0xFFFFFFFFU

/* Simulation frame / level purge constants */
#define K22_LEVEL_STOP_SOUND_MASK        0x0C00U
#define K22_TIMER_CMD_RESET              5

#pragma pack(push, 4)

typedef struct K22ErrorTableEntry {
    s32         code;
    const char *flags_str;
    const char *format_str;
} K22ErrorTableEntry;

typedef struct K22MixerControlSlot {
    u32                         line_id;
    s32                         min_bound;
    s32                         max_bound;
    u32                         channels;
    u32                         item_count;
    MIXERCONTROLDETAILS        *details;
    u32                        *cur_values;
    u32                        *saved_values;
    u32                         flags;
    struct K22MixerControlSlot *next;
} K22MixerControlSlot;

typedef struct K22StartupStdButton {
    HWND                    hwnd;
    u32                     flags;
    u32                     id_and_type;
    s32                     x;
    s32                     y;
    s32                     width;
    s32                     height;
    char                    caption[20];
    struct K22SplashButton *next;
} K22StartupStdButton;

typedef struct K22StartupDibButton {
    HWND                    hwnd;
    u32                     flags;
    u32                     id_and_type;
    s32                     x;
    s32                     y;
    K22SplashDib           *dib_normal;
    u32                     reserved_18[6];
    struct K22SplashButton *next;
} K22StartupDibButton;

typedef struct K22StartupTextField {
    HWND                        hwnd;
    u32                         flags;
    s32                         x;
    s32                         y;
    s32                         width;
    s32                         height;
    u32                         reserved_18[6];
    struct K22SplashControl48  *next;
} K22StartupTextField;

typedef struct K22StartupProgressCtrl {
    HWND                        hwnd;
    u32                         flags;
    s32                         x;
    s32                         y;
    s32                         width;
    s32                         height;
    u32                         range_max;
    u32                         range_min;
    u32                         reserved_20;
    struct K22SplashControl4C  *next;
} K22StartupProgressCtrl;

typedef struct K22StartupProgressCreateArgs {
    u32 range_min;
    u32 range_max;
} K22StartupProgressCreateArgs;

typedef struct K22StartupGroupDispatchNode {
    void                       *callback;
    struct K22SplashGroupNode  *next;
    u32                         id_flags;
    u32                         wparam;
    char                        text_buf[64];
} K22StartupGroupDispatchNode;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22ErrorTableEntry) == 0x0C, "K22ErrorTableEntry must be 12 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22MixerControlSlot) == 0x28, "K22MixerControlSlot must be 40 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22StartupStdButton) == sizeof(K22SplashButton), "K22StartupStdButton size mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22StartupDibButton) == sizeof(K22SplashButton), "K22StartupDibButton size mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22StartupTextField) == sizeof(K22SplashControl48), "K22StartupTextField size mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22StartupProgressCtrl) == sizeof(K22SplashControl4C), "K22StartupProgressCtrl size mismatch");

/* Shared cross-module globals present in symbol_addrs.txt */
extern s32      g_render_freeze_flag;
extern K22View *g_view_list_head;

/* Cross-module engine prototypes present in symbol_addrs.txt */
void        Acknex_BuildRotationMatrix3x3FromEulerDeg(const K22Vec3f *angles_deg, K22Mat3x3 *out_mat);
void        Acknex_MultiplyMatrix3x3(const K22Mat3x3 *mat_a, const K22Mat3x3 *mat_b, K22Mat3x3 *out_mat);
void        Acknex_Matrix3x3ToEulerAngles(K22Vec3f *out_angles, const K22Mat3x3 *mat);
f32         CMath_NormalizeVector3(K22Vec3f *vec);
void       *Acknex_GlobalAllocLocked(u32 size_bytes);
u32         Acknex_GlobalUnlockAndFree(void *block);
u32         Acknex_ModifyWindowStyleFlags(HWND hwnd, u32 clear_mask, u32 set_mask);
void        Acknex_NoOpPortalHook(f32 *clip_a, f32 *clip_b);
void        CPhysicsOde_ShutdownPhysicsWorld(void);
s32         Acknex_DiagImpl(const char *fmt, ...);
void        Acknex_ReleaseTextureCacheBuffers(void);
void        CRenderEngine_FreeDynamicBuffer(void);
void        Acknex_SendLogMessage(const char *fmt, ...);
void        Acknex_PurgeBucketSymbols(K22CoreSymbolEntry **bucket_head, u32 purge_flags);
u32         Acknex_StrForNumImpl(void *block);
AcknexTypesENTITY     *CWorldEntityMgr_ResolveEntityHandle(s32 entity_handle);
AcknexTypesENTITY     *CWorldEntityMgr_FindEntityById(s32 id);
AcknexTypesC_LINK     *CCScriptVM_FindUiObjectByLinkId(s32 link_id);
AcknexTypesSTRING     *Acknex_FindScriptStringById(u32 id);
AcknexTypesBMAP       *Acknex_FindBmapById(u32 id);
u32         Acknex_FindScriptStructureById(u32 id);
AcknexTypesMATERIAL   *CCScriptVM_FindMaterialByLinkHandle(s32 link_handle);
char       *Acknex_FormatErrorMessageString(
    const char *fmt,
    char **out_msg_a,
    char **out_msg_b,
    s32 unused_param,
    s32 detail_val,
    u32 flags,
    char *buf,
    u32 *remaining);
void        CAssetLoader_CopyStringBounded(char *dst, const char *src, s32 max_len);
void        Acknex_CopyPathAndStripExtension(const char *src, char *dst);
u32         CScriptCompiler_DefineMacro(const char *name, const char *value, s32 kind);
void        crt_proc_005b86da(char *str);
void        CAcknexApp_UpdateHardwareCursor(void);
void        CWorldEntityMgr_TickEntityEventsAndServerSend(void);
void        Acknex_UpdateAllMaterials(void);
void        Acknex_FinishFrameRenderingPass(void);
void        CRenderEngine_RenderAllActiveViewsFrame(void);
void        Acknex_RenderAllViewsPanelsAndTexts(void);
void        CRenderEngine_FinishD3DScenePass(void);
void        CDPlayNetMgr_PollDPlayStatistics(void);
void        Acknex_YieldCpuWhenIdle(void);
void        CWorldEntityMgr_InterpolateClientEntitiesAndSendUpdate(void);
f32         Acknex_TimerImpl(s32 timer_cmd);
u32         AcknexApi_SndStopall(u32 mode_flags);
void        CWorldEntityMgr_UnloadAllEntities(void);
void        CRenderEngine_PurgeDeviceTextures(u32 texture_handle);
void        CWorldEntityMgr_LoadLevelAndRestartSubsystems(const char *level_name);
void       *CScriptCompiler_GetNextScriptToken(void);
s32         CScriptCompiler_ValidateNumericString(const char *str, s32 mode);
void        CScriptCompiler_ReportScriptError(
    const char *msg,
    const char *detail_a,
    s32 detail_b,
    const char *context,
    const char *line_str);
void       *Acknex_EngineAllocAligned(u32 size_bytes);
s32         CSaveSystem_GetStreamFileLength(FILE *stream);
u8         *Acknex_FindLicenseSignatureBlock(u8 *buf, s32 buf_len);
void        Acknex_DrawDispatch_DrawLine(const AcknexTypesVECTOR *src_vec, K22Vec3f *dst_vec);
void        CParticlePoolMgr_SpawnParticles(
    void *effect_fn,
    s32 count,
    const K22Vec3f *pos,
    const AcknexTypesVECTOR *vel,
    void *particle_mgr_param);
void        CWorldEntityMgr_CheckFlushClientBuffer(u32 a, u32 b);
void        CWorldEntityMgr_WriteNetBufferByte(CWorldEntityMgr *mgr, s32 value);
void        CWorldEntityMgr_WriteNetBufferInt16(CWorldEntityMgr *mgr, s32 value);
void        CWorldEntityMgr_WriteNetBufferInt24(CWorldEntityMgr *mgr, s32 value);
void        CWorldEntityMgr_WriteNetBufferInt32(CWorldEntityMgr *mgr, s32 value);
void        Acknex_UnescapeStringInPlace(char *text);
s32         CAcknexApp_ShowMessageBox(HWND hwnd, const char *text, const char *caption, u32 flags);
void        Acknex_ShutdownEngine(void);
u32         CAudioMgr_ShutdownAudioAndInputSubsystems(void);
u32         Acknex_ReleaseSplashScreenResource(void);
void        crt_proc_005ba4d4(void);

/* Module functions */
u32                  Acknex_AngAddImpl(AcknexTypesVECTOR *ang1, const AcknexTypesVECTOR *ang2, s32 diff_flag);
void                 Acknex_CalculateSlideDeflectionVector(
    const K22Vec3f *v_in,
    const K22Vec3f *normal,
    const K22Vec3f *v_target,
    f32 min_z,
    K22Vec3f *out_dir,
    f32 *out_len);
MMRESULT             Acknex_QueryWinMMMixerLineControls(const MIXERLINEA *mixer_line, u32 channel_type);
u32                  Acknex_CreateStartupAndLogChildControls(
    K22Hinstance hinstance,
    HWND hwnd,
    u32 *out_state,
    K22SplashScreen *screen,
    void *metrics_block);
void                 Acknex_CleanupVideoAndNexusBuffers(void);
void                 Acknex_SendDebugLogNotification(void);
void                 Acknex_PurgeSymbolTable(u32 flags);
u32                  Acknex_ResolveObjectHandleByType(u32 obj_type, u32 obj_id);
u32                  Acknex_LookupEngineErrorMessageAndFlags(
    s32 err_code,
    u8 flags_byte,
    s32 detail_val,
    u32 *out_flags,
    char **out_msg,
    char **out_log);
void                 Acknex_ParseCommandLineOptions(const char *cmd_line);
void                 Acknex_UpdateSimulationFrame(void);
void                 Acknex_PurgeLevelAndResetSubsystems(const char *level_name);
void                 Acknex_PurgeAllBitmaps(void);
s32                  Acknex_ParseIntegerParameter(void);
s32                  Acknex_ValidateEngineLicenseSignature(void);
K22CoreSymbolEntry **Acknex_GetSymbolHashBucket(const char *name);
u32                  Acknex_EffectOrEffectLocal(
    void *effect_fn,
    s32 count,
    const AcknexTypesVECTOR *pos,
    const AcknexTypesVECTOR *vel,
    s32 local_flag);
void                 Acknex_FatalErrorAbort(u32 err_code, u32 err_subcode, u32 err_extra);

#endif /* K22_CORE_ACKNEX_RUNTIME_HELPERS_H */
