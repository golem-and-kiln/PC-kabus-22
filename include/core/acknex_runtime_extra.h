#ifndef K22_CORE_ACKNEX_RUNTIME_EXTRA_H
#define K22_CORE_ACKNEX_RUNTIME_EXTRA_H

/* =========================================================================
 * Extended Core Acknex Runtime: Entrypoint, Video Modes, Symbols, Alloc & Loop
 * ========================================================================= */

#include "engine_globals.h"

#ifndef K22_FASTCALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_FASTCALL __fastcall
#else
#define K22_FASTCALL
#endif
#endif

#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>

#include "core/acknex_runtime_core.h"
#include "core/acknex_runtime_helpers.h"

#ifndef K22_THISCALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#else
#define K22_THISCALL
#endif
#endif

/* Fixed-point and memory allocation constants */
#define K22_EXTRA_VAR_ONE                 0x00000400
#define K22_EXTRA_VAR_HALF_PLUS_ONE       0x00000401
#define K22_EXTRA_VAR_SCALE_F             1024.0f
#define K22_EXTRA_PHYSICS_DIVISOR         16.0f
#define K22_EXTRA_FRAME_MS_SCALE          64000LL
#define K22_EXTRA_MIN_FRAME_TICKS         0x33
#define K22_EXTRA_TIME_FAC_NUM            0x100000LL
#define K22_EXTRA_FPS_DIV_NUM             0x1000000LL
#define K22_EXTRA_MIN_SLEEP_NUM           0xFA000LL
#define K22_ALLOC_ALIGN_MASK              0xFFFFFFFCU
#define K22_ERR_OUT_OF_MEMORY             0x3EC

/* Symbol table and skill purge constants */
#define K22_SYMTAB_INIT_BYTES             0x1400U
#define K22_SYM_REG_IN_SCRIPT_FLAG        2U
#define K22_SKILL_PURGE_LOCAL_FLAG        0x80U
#define K22_SKILL_PURGE_STATIC_FLAG       0x40U
#define K22_SKILL_PURGE_VAR_FLAG          0x02U
#define K22_SKILL_PURGE_NONZERO_MASK      0xC2U
#define K22_SKILL_MASK_LOCAL              0x04U
#define K22_SKILL_MASK_STATIC             0x02U
#define K22_SKILL_MASK_GLOBAL             0x20U

/* Video mode constants */
#define K22_VIDEO_MAX_BPP                 0x20
#define K22_VIDEO_BPP_8                   8
#define K22_VIDEO_BPP_16                  0x10
#define K22_VIDEO_BPP_24                  0x18
#define K22_VIDEO_BPP_32                  0x20
#define K22_VIDEO_MODE_MAX_IDX            0x0BU
#define K22_VIDEO_FALLBACK_MIN_IDX        5
#define K22_VIDEO_FALLBACK_UP_LIMIT       9
#define K22_ERR_VIDEO_INIT_FAILED         0x4DA

/* Net skill packet constants */
#define K22_SKILL_ENTITY_TAG_MASK         0xFFF00000U
#define K22_SKILL_ENTITY_TAG_VAL          0x05000000U
#define K22_SKILL_ENTITY_ID_MASK          0x000FFFFFU
#define K22_SKILL_FLAG_VEC3               0x01U
#define K22_SKILL_FLAG_FORCE_CLIENT       0x02U
#define K22_SKILL_FLAG_CHECK_STATE        0x04U
#define K22_SKILL_FLAG_UNRELIABLE         0x08U
#define K22_SKILL_CLIENT_FLUSH_MASK       0x0AU
#define K22_SKILL_STATE_READY_MASK        0x0800U
#define K22_SKILL_ENTITY_BUSY_MASK        0x08U
#define K22_SKILL_PKT_SINGLE              0x0E
#define K22_SKILL_PKT_VEC3                0x0F
#define K22_SKILL_SV_MODE_BIT             0x01U
#define K22_SKILL_CL_MODE_VAL             2

/* Engine startup, main loop, and shutdown constants */
#define K22_OPEN_MAIN_ZERO_DWORDS         0x2F6
#define K22_APP_FLAG_RUNNING_MASK         0x08U
#define K22_APP_FLAG_CLEAR_RUN_MASK       0xFFFFFFF7U
#define K22_WM_SPLASH_STARTUP_MSG         0x150EU
#define K22_STARTER_FUNC_BIT              0x04U
#define K22_FREE_RES_ALL_MASK             0x12FU
#define K22_FREE_RES_INPUT_BIT            0x01U
#define K22_FREE_RES_INKEY_BIT            0x10U
#define K22_FREE_RES_OBJECTS_BIT          0x08U
#define K22_FREE_RES_ASSETS_BIT           0x100U
#define K22_FREE_RES_SKILL_MASK           0x26U
#define K22_FREE_RES_EXT_SYM_MASK         0x200U
#define K22_SHUTDOWN_SLEEP_MS             2000U
#define K22_LOOP_STARTUP_SLEEP_MS         1000U
#define K22_SERIAL_BASE_OFFSET            0x1E240
#define K22_TIME_ROUND_BIT                0x01U

#pragma pack(push, 4)

typedef struct K22VideoModeEntry {
    s32 width;
    s32 height;
} K22VideoModeEntry;

typedef struct K22CoreSymbolAlloc {
    K22CoreSymbolEntry entry;
    char               name_buf[4];
} K22CoreSymbolAlloc;

typedef struct K22ContactVector20 {
    u32                 reserved_00;
    K22ContactRecord20 *first;
    K22ContactRecord20 *last;
    K22ContactRecord20 *end;
} K22ContactVector20;

typedef struct K22RuntimeScriptFunc {
    C_LINK  link;
    void   *entry_ip;
    void   *target_ptr;
    u32     reserved_14;
    u32     reserved_18;
    u32     flags;
    s32     param_count;
} K22RuntimeScriptFunc;

typedef struct K22SharedLinkedNode {
    u32                         reserved_00;
    struct K22SharedLinkedNode *next;
} K22SharedLinkedNode;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22VideoModeEntry) == 0x08, "K22VideoModeEntry must be 8 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22CoreSymbolAlloc, name_buf) == 0x14, "K22CoreSymbolAlloc.name_buf mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22ContactVector20) == 0x10, "K22ContactVector20 must be 16 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22RuntimeScriptFunc, flags) == 0x1C, "K22RuntimeScriptFunc.flags mismatch");

/* Shared cross-module globals present in symbol_addrs.txt */
extern s32 g_d3d_device_ready;
extern s32 g_screen_width_px;
extern s32 g_screen_height_px;
extern s32 g_render_in_portal_view;

/* Cross-module engine prototypes present in symbol_addrs.txt */
void            Acknex_ReleaseDirectShowGraph(void *stream);
void            CAcknexApp_FreeLinkedNodeChain(void **head_ptr);
u8              CAcknexApp_SetVideoMode(s32 width, s32 height, u32 bpp, u32 fullscreen);
void            Acknex_SanitizePaletteBlackEntries(u32 palette_handle);
u32             CAcknexApp_SetD3DPaletteEntries(const void *palette_rgb);
const char     *Acknex_LookupTypeDescriptor(s32 type_id);
void            Acknex_ErrorDispatch_Error(s32 error_code, const char *detail_a, s32 detail_b);
void           *CWorldEntityMgr_ValidateElementAddress(void *pool, const void *addr);
s32             Acknex_IsClientNetworkSendReady(const void *entity_ptr);
s32             Acknex_FlushClientSkillBuffer(void *entity_ptr, u32 flags);
void            CWorldEntityMgr_CheckFlushBroadcastBuffer(u32 flags);
s32             Acknex_RemoveSymbol(const char *name, s32 free_obj);
void            Acknex_InitEngineGlobalPointers(void);
void            Acknex_DetectWindowsVersionAndUser(void);
void            Acknex_InitOverlayRenderCallbacks(void);
u32             Acknex_InitSplashAndDefaultFont(const char *wdf_path, K22Hinstance hinstance);
LRESULT CALLBACK Acknex_MainEngineWindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);
u32             CAudioMgr_InitAudioAndInputSubsystems(u32 app_instance, u32 window_handle);
u32             Acknex_PumpWindowMessagesPeek(void);
void            Acknex_PumpWindowMessagesWait(void);
void            Acknex_ConfigureDisplayWindowMetrics(void);
u32             CAcknexApp_InitGraphics(K22Hwnd hwnd, s32 width, s32 height, u32 bpp, u32 fullscreen);
void            CBspCollisionTree_RebuildGammaAndRgb565LookupTables(void);
u32             Acknex_UpdateKeyboardAndMovementAxes(void);
u32             CCScriptVM_WaitTicks(K22RuntimeScriptFunc *func);
void            Acknex_FillContactArrayCount(
    K22ContactRecord20 *dst,
    u32 count,
    const K22ContactRecord20 *src);
void            Acknex_TickScriptSchedulerAndKeyEvents(void);
void            CParticlePoolMgr_TickAllParticlesAndEvents(void);
void            Acknex_UpdateDirectShowStreams(void);
void            CAudioMgr_UpdateAudioStreamsAndVolume(void);
s32             Acknex_ProcessPendingLevelAndSaveCommands(void);
void            CWorldEntityMgr_ProcessServerAndClientNetPackets(void);
void            CPhysicsOde_ProcessSphereTreeUpdatesWrapper(void);
void            CPhysicsOde_TickPhysicsAndWaterSimulation(f32 dt);
void K22_THISCALL Acknex_Vector20InsertElement(
    K22ContactVector20 *vec,
    K22ContactRecord20 **out_iter,
    K22ContactRecord20 *pos,
    const K22ContactRecord20 *item);
void            CAudioMgr_SndStopallImpl(void);
void            Acknex_FreeExpressionBuffer(void);
void            Acknex_ClearInputCaptureState(void);
void            Acknex_ReadInkeyCharFromBuffer(void);
void            Acknex_FreeSearchPaths(void);
void            CScriptCompiler_PurgeCompiledScriptFunctions(void);
void            Acknex_FreePanelsAndTexts(void);
void            Acknex_FreeMacroDefinitions(s32 free_all);
void            Acknex_FreeSavegamePointerFixupsList(void);
void            Acknex_FreeScriptStructureList(void);
void            Acknex_PurgeAllStringSymbols(void);
void            Acknex_PurgeAllVarSymbols(void);
void            CWorldEntityMgr_Thunk_RemoveEntity(void);
void            Acknex_PurgeAllFonts(void);
void            Acknex_ReleaseObjectTextures(void);
void            CWrsVfs_CloseAllResourceArchives(void);
void            Acknex_UnloadAllPluginLibraries(void);
void            CRenderEngine_ReleaseDynamicBuffers(void);
void            Acknex_ResetRenderPipelineAndFlags(void);
void            Acknex_CdPauseImpl(void);
void            CAudioMgr_CloseCdAudioDevice(void);
void            Acknex_CloseActiveSession(void);
void            Acknex_CoUninitializeRefCounted(void);

/* Module functions */
void                Acknex_ReleaseAllSharedIndexBuffers(void);
K22CoreSymbolEntry *Acknex_FindSymbolByType(const char *name, s32 expected_type);
void                Acknex_ApplyVideoModeSettings(
    s32 width,
    s32 height,
    s32 bpp,
    u32 windowed_flag,
    s32 call_set_mode);
s32                 Acknex_RegisterSymbol(const char *name, s32 sym_type, void *obj_ptr, s32 flags);
u32                 Acknex_SendSkillImpl(var *skill_ptr, u32 flags);
u32 WINAPI          Acknex_EngineOpenMain(
    K22Hinstance hinstance,
    K22Hinstance prev_inst,
    const char *cmd_line,
    s32 cmd_show);
s32                 Acknex_VideoSetOrVideoSwitch(
    var mode,
    var depth,
    var screen,
    var custom_width,
    var custom_height);
void                Acknex_PurgeSkillSymbolsByMask(u8 mask);
void               *Acknex_ResolveSymbolObject(const char *name, u32 symbol_type, s32 report_missing);
void                Acknex_SwitchVideoModeWithFallback(void);
void                Acknex_RunEngineFrameAndStarterLoop(void);
void K22_THISCALL   Acknex_Vector20PushBack(K22ContactVector20 *vec, const K22ContactRecord20 *item);
void                Acknex_FreeEngineResources(u32 flags);
u32                 Acknex_ShutdownEngineOnError(const char *msg);
void                Acknex_ShutdownEngine(void);
void               *Acknex_EngineAllocAligned(u32 size_bytes);
void K22_FASTCALL   Acknex_LogIntegerWarning(const char *name, s32 value);
void               *Acknex_AllocZeroMemory(u32 size_bytes);

#endif /* K22_CORE_ACKNEX_RUNTIME_EXTRA_H */
