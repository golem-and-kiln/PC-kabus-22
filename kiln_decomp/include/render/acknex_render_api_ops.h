#ifndef K22_RENDER_ACKNEX_RENDER_API_OPS_H
#define K22_RENDER_ACKNEX_RENDER_API_OPS_H

/* =========================================================================
 * Acknex Render API Operations: Frame Overlays, Shaders, BSP & Scene Passes
 * ========================================================================= */

#include "engine_globals.h"
#include "vfs/acknex_save_io_helpers.h"

#ifndef K22_COM_CALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_COM_CALL __stdcall
#else
#define K22_COM_CALL
#endif
#endif

struct CAcknexApp;
struct K22D3dTexDesc;

/* Screen capture & Acknex logo overlay constants */
#define K22_BMAP_FLAG_DIRTY_SCREENSHOT      0x00000200U
#define K22_BMAP_FLAG_SYSMEM_COPY           0x00002000U
#define K22_BMAP_PURGE_CLEAR_MASK           0xFFFF6FFFU
#define K22_BMAP_HANDLE_BASE                0x07000001U
#define K22_LOGO_POS_TOP_RIGHT_MAX          0x0400
#define K22_LOGO_POS_BOT_RIGHT_MAX          0x0800
#define K22_LOGO_POS_BOT_LEFT_MAX           0x0C00
#define K22_LOGO_MARGIN_RIGHT_PX            0x1B
#define K22_LOGO_MARGIN_BOTTOM_PX           0x0E
#define K22_LOGO_MARGIN_TOP_LEFT_PX         2
#define K22_LOGO_SRC_X_LEGACY               0x2A
#define K22_LOGO_SRC_Y                      0x3C
#define K22_LOGO_WIDTH_LEGACY               0x17
#define K22_LOGO_WIDTH_TRANSFORM            0x19
#define K22_LOGO_HEIGHT                     0x0C
#define K22_LOGO_FLAGS_LEGACY               0x8F000400U
#define K22_LOGO_FLAGS_TRANSFORM            0xAF000400U
#define K22_CURSOR_HIT_ENTITY_FLAG          0x00040000U
#define K22_CURSOR_TOUCH_HIT_BIT            0x00000800U
#define K22_CURSOR_TOUCH_CLEAR_MASK         0xFFFFFBFFU
#define K22_CURSOR_DRAW_FLAGS               0xFF001000U

/* Material shader semantic flags & math constants */
#define K22_ERR_SHADER_COMPILE              0x060E
#define K22_SHADER_MAX_EMBEDDED_LEN         128
#define K22_SHADER_ERR_BUF_SIZE             4096
#define K22_MTL_STRUCT_ALLOC_SIZE           0x0214U
#define K22_MTL_HANDLE_TYPE_TAG             0x0D000000U
#define K22_MTL_SYMBOL_TYPE                 0x13
#define K22_MTL_DEF_COLOR_255               0x0003FC00
#define K22_MTL_DEF_ALPHA_100               0x00019000
#define K22_MTL_DEF_SUN_ALBEDO              0x0000C8DF
#define K22_MTL_DEF_CYCLE_480               0x00078000
#define K22_MTL_COLOR_INV_255_F             0.003921568859f
#define K22_MTL_ALPHA_INV_100_F             0.01f
#define K22_TWO_PI_F                        6.2831855f
#define K22_MTL_SEM_MAT_WORLD_VIEW          0x00000001U
#define K22_MTL_SEM_MAT_WORLD_VIEW_PROJ     0x00000002U
#define K22_MTL_SEM_MAT_WORLD_INV           0x00000004U
#define K22_MTL_SEM_MAT_VIEW_INV            0x00000008U
#define K22_MTL_SEM_ENT_SKILL41_VEC         0x00000010U
#define K22_MTL_SEM_MTL_SKILL               0x00000020U
#define K22_MTL_SEM_VEC_CYCLE               0x00000040U
#define K22_MTL_SEM_VEC_TIME                0x00000080U
#define K22_MTL_SEM_VEC_LIGHT               0x00000100U
#define K22_MTL_SEM_VEC_FOG                 0x00000200U
#define K22_MTL_SEM_MAT_MTL                 0x00000400U
#define K22_MTL_SEM_VEC_SKILL_BANK          0x00000800U
#define K22_MTL_SEM_MAT_GLOBAL              0x00001000U

/* BSP surface flags, clipping, projection & ambient light/sound slot constants */
#define K22_BSP_CLIP_MAX_VERTS              128
#define K22_BSP_SURF_NO_HW_TNL              0x00000004U
#define K22_BSP_SURF_FLIPPED                0x00010000U
#define K22_BSP_SURF_VIEW_MARK              0x00100000U
#define K22_TEXINFO_SPECIAL_OR_SKY          0x00002000U
#define K22_VIEW_SKY_OR_MIRROR_FLAG         0x00000002U
#define K22_VIEW_PORTAL_CLIP_FLAG           0x00200000U
#define K22_VIEW_NO_SHADOWS_FLAG            0x00400000U
#define K22_SHADOW_STENCIL_WORLD_BIT        0x00001000U
#define K22_BSP_PLANE_EPSILON_F             0.005f
#define K22_BSP_MIN_VIEW_Z_F                0.01f
#define K22_ACTIVE_AMBIENT_SLOT_COUNT       4
#define K22_AMBIENT_MAX_DIST_INIT_F         5000.0f

/* Script parser, BMAP creation, and builtin color var constants */
#define K22_SYM_BMAP_TYPE                   8
#define K22_SYM_DUPLICATE_ABORT             (-2)
#define K22_PARSER_REDEFINE_ALLOW_FLAG      0x00000100U
#define K22_PARSER_SKIP_EXEC_FLAG           0x00000040U
#define K22_PARSER_NO_LOAD_FLAG             0x00000008U
#define K22_BUILTIN_COLOR_COUNT             256
#define K22_COLOR_VAR_TYPE                  3
#define K22_COLOR_VAR_FLAGS                 0x13000000U
#define K22_ASSET_SPRITE_FLAG               0x00000040U
#define K22_ASSET_MODEL_OR_TERRAIN_FLAG     0x000000A0U

#pragma pack(push, 4)

typedef struct K22D3dColorRgba {
    f32 r;
    f32 g;
    f32 b;
    f32 a;
} K22D3dColorRgba;

typedef struct K22D3dxBufferOps K22D3dxBufferOps;
typedef struct K22D3dxBufferOpsVtbl {
    void  *reserved_00[3];
    const char *(K22_COM_CALL *GetBufferPointer)(K22D3dxBufferOps *self);
} K22D3dxBufferOpsVtbl;
struct K22D3dxBufferOps {
    const K22D3dxBufferOpsVtbl *lpVtbl;
};

typedef struct K22D3dxEffectOps K22D3dxEffectOps;
typedef struct K22D3dxEffectOpsVtbl {
    void        *reserved_00[9];
    const char *(K22_COM_CALL *GetParameterByName)(K22D3dxEffectOps *self, const char *parent, const char *name);
    void        *reserved_28[54];
    s32         (K22_COM_CALL *IsParameterUsed)(K22D3dxEffectOps *self, const char *param, const char *technique);
} K22D3dxEffectOpsVtbl;
struct K22D3dxEffectOps {
    const K22D3dxEffectOpsVtbl *lpVtbl;
};

typedef struct K22MaterialRuntime {
    AcknexTypesMATERIAL          base;
    K22D3dColorRgba   diffuse;
    K22D3dColorRgba   ambient;
    K22D3dColorRgba   specular;
    K22D3dColorRgba   emissive;
    f32               power;
    f32               inv_scale1;
    f32               inv_scale2;
    f32               cycle_phase;
    f32               cycle_sin;
    f32               cycle_cos;
    f32               cycle_tan;
    K22D3dxEffectOps *effect_com;
    u32               pad_0x170[12];
    const char       *vec_sun_diffuse_handle;
    u32               pad_0x1a4[18];
    const char       *vec_light_color_handle;
    const char       *vec_light_pos_handle;
    const char       *ent_skin_handles[8];
} K22MaterialRuntime;

typedef struct K22CaptureTexDesc {
    void *surface;
    u8    pad_0x04[0x28];
    s32   pitch;
} K22CaptureTexDesc;

typedef struct K22DeviceBeginSceneOps K22DeviceBeginSceneOps;
typedef struct K22DeviceBeginSceneOpsVtbl {
    void *reserved_00[41];
    s32 (K22_COM_CALL *BeginScene)(K22DeviceBeginSceneOps *self);
} K22DeviceBeginSceneOpsVtbl;
struct K22DeviceBeginSceneOps {
    const K22DeviceBeginSceneOpsVtbl *lpVtbl;
};

typedef struct K22BspPlane {
    f32 nx;
    f32 ny;
    f32 nz;
    f32 dist;
    s8  axis_type;
    u8  pad_0x11[3];
} K22BspPlane;

typedef struct K22ShaderSemanticEntry {
    const char *param_name;
    u32         semantic_bit;
} K22ShaderSemanticEntry;

typedef struct K22BspTexInfo {
    u8  pad_0x00[0x28];
    u32 flags;
} K22BspTexInfo;

typedef struct K22BspRenderSurface {
    K22BspTexInfo *texinfo;
    u32            pad_0x04;
    u32            tex_slot_08;
    u32            tex_flag_0c;
    u32            flags;
    K22BspPlane   *plane;
    s32            first_surfedge;
    s32            num_verts;
} K22BspRenderSurface;

typedef struct K22WmbEdge {
    s32 v0;
    s32 v1;
} K22WmbEdge;

typedef struct K22WmbRenderLevel {
    u8          pad_0x00[0x48];
    K22WmbEdge *edges;
    u8          pad_0x4c[0x1c];
    s32        *surfedges;
    u8          pad_0x6c[0xdc];
    f32         scale;
} K22WmbRenderLevel;

typedef struct AcknexRenderApiK22BspClipPlane {
    f32                     nx;
    f32                     ny;
    f32                     nz;
    f32                     dist;
    struct AcknexRenderApiK22BspClipPlane *next;
} AcknexRenderApiK22BspClipPlane;

typedef struct K22BspVertOut {
    f32 world_x;
    f32 world_y;
    f32 world_z;
    f32 screen_x;
    f32 screen_y;
    u32 pad_0x14;
    u32 pad_0x18;
    f32 inv_z;
} K22BspVertOut;

typedef struct K22WmbAmbientSoundSlot {
    K22Vec3f pos;
    f32      volume;
    u8       pad_0x10[0x0C];
    f32      range;
    u8       pad_0x20[0x08];
    AcknexTypesSOUND   *sound;
    u32      pad_0x2c;
} K22WmbAmbientSoundSlot;

typedef struct K22WmbSceneHeader {
    u8                      pad_0x00[0x18];
    s32                     num_ambient_sounds;
    K22WmbAmbientSoundSlot *ambient_sounds;
} K22WmbSceneHeader;

typedef struct K22SymbolNode {
    u32   pad_0x00;
    char *sym_name;
    u32   pad_0x08;
    s32   sym_type;
    void *obj_ptr;
} K22SymbolNode;

typedef struct K22RenderAssetOps {
    u8    pad_0x00[0x20];
    u32   flags;
    u8    pad_0x24[0x0C];
    void *model_data;
} K22RenderAssetOps;

typedef struct K22RenderEntityOps {
    AcknexTypesENTITY             base;
    u8                 pad_0x258[0x230];
    K22RenderAssetOps *asset;
    u32                pad_0x48c;
    K22RenderAssetOps *lod_asset;
} K22RenderEntityOps;

typedef struct K22ModelSkinData {
    u8  pad_0x00[0x20];
    s32 skin_offset;
    s32 skin_count;
} K22ModelSkinData;

typedef struct K22ViewFlagsOnly {
    u8  pad_0x00[0x1C];
    u32 flags;
} K22ViewFlagsOnly;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22D3dxBufferOpsVtbl, GetBufferPointer) == 0x0C, "K22D3dxBufferOpsVtbl.GetBufferPointer mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dxEffectOpsVtbl, GetParameterByName) == 0x24, "K22D3dxEffectOpsVtbl.GetParameterByName mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22D3dxEffectOpsVtbl, IsParameterUsed) == 0x100, "K22D3dxEffectOpsVtbl.IsParameterUsed mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MaterialRuntime, diffuse) == 0x110, "K22MaterialRuntime.diffuse mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MaterialRuntime, ambient) == 0x120, "K22MaterialRuntime.ambient mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MaterialRuntime, specular) == 0x130, "K22MaterialRuntime.specular mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MaterialRuntime, emissive) == 0x140, "K22MaterialRuntime.emissive mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MaterialRuntime, power) == 0x150, "K22MaterialRuntime.power mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MaterialRuntime, cycle_phase) == 0x15C, "K22MaterialRuntime.cycle_phase mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MaterialRuntime, effect_com) == 0x16C, "K22MaterialRuntime.effect_com mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MaterialRuntime, vec_sun_diffuse_handle) == 0x1A0, "K22MaterialRuntime.vec_sun_diffuse_handle mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MaterialRuntime, vec_light_color_handle) == 0x1EC, "K22MaterialRuntime.vec_light_color_handle mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MaterialRuntime, vec_light_pos_handle) == 0x1F0, "K22MaterialRuntime.vec_light_pos_handle mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MaterialRuntime, ent_skin_handles) == 0x1F4, "K22MaterialRuntime.ent_skin_handles mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22MaterialRuntime) == 0x214, "K22MaterialRuntime must be 0x214 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22CaptureTexDesc, pitch) == 0x2C, "K22CaptureTexDesc.pitch mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22DeviceBeginSceneOpsVtbl, BeginScene) == 0xA4, "K22DeviceBeginSceneOpsVtbl.BeginScene mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbRenderLevel, edges) == 0x48, "K22WmbRenderLevel.edges mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbRenderLevel, surfedges) == 0x68, "K22WmbRenderLevel.surfedges mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbRenderLevel, scale) == 0x148, "K22WmbRenderLevel.scale mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22BspVertOut) == 0x20, "K22BspVertOut must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbAmbientSoundSlot) == 0x30, "K22WmbAmbientSoundSlot must be 0x30 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbSceneHeader, num_ambient_sounds) == 0x18, "K22WmbSceneHeader.num_ambient_sounds mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderEntityOps, lod_asset) == 0x490, "K22RenderEntityOps.lod_asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ModelSkinData, skin_offset) == 0x20, "K22ModelSkinData.skin_offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ModelSkinData, skin_count) == 0x24, "K22ModelSkinData.skin_count mismatch");

/* Cross-module globals & prototypes (verified in symbol_addrs.txt) */
extern u32     g_d3d_device_ready;
extern u32     g_portal_pass_active;
extern u32     g_active_view;
extern s32     g_screen_width_px;
extern s32     g_screen_height_px;
extern AcknexTypesENTITY *g_mouse_picked_entity;
extern f32     g_render_inflate_px;
extern u32     g_ren_state_1;
extern u32     g_ren_state_34;
extern u32     g_ren_state_38;
extern u32     g_ren_state_46;
extern u32     g_ren_state_48;
extern u32     g_ren_state_52;
extern u32     g_ren_state_53;
extern u32     g_ren_state_54;
extern u32     g_ren_state_55;
extern u32     g_ren_state_56;
extern u32     g_ren_state_57;
extern u32     g_ren_state_72;
extern u32     g_ren_state_79;
extern u32     g_ren_state_104;
extern u32     g_ren_state_395;
extern u32     g_ren_state_396;
extern u32     g_ren_state_397;
extern u32     g_ren_state_398;
extern u32     g_ren_state_399;
extern u32     g_ren_state_400;
extern u32     g_ren_state_401;
extern u32     g_ren_state_402;
extern u32     g_ren_state_405;
extern u32     g_ren_state_421;
extern u32     g_ren_state_422;
extern u32     g_ren_state_423;
extern u32     g_ren_state_424;
extern u32     g_ren_state_425;
extern u32     g_ren_state_475;
extern u32     g_ren_state_476;
extern u32     g_ren_state_477;
extern u32     g_ren_state_478;
extern u32     g_ren_state_481;
extern u32     g_ren_state_482;
extern u32     g_ren_state_503;
extern u32     g_ren_state_527;
extern u32     g_ren_state_528;
extern u32     g_ren_state_529;
extern u32     g_ren_state_530;
extern u32     g_ren_state_531;
extern u32     g_ren_state_532;
extern u32     g_ren_state_533;
extern u32     g_ren_state_534;
extern u32     g_ren_state_561;
extern u32     g_ren_state_562;
extern u32     g_ren_state_563;
extern u32     g_ren_state_564;
extern u32     g_ren_state_624;
extern u32     g_core_state_74;
extern u32     g_core_state_75;
extern u32     g_core_state_94;
extern u32     g_core_state_154;
extern u32     g_core_state_210;
extern u32     g_core_state_211;
extern u32     g_core_state_212;
extern u32     g_core_state_221;
extern u32     g_core_state_224;
extern u32     g_scr_state_177;
extern u32     g_ent_state_44;
extern u32     g_ent_state_97;
extern u32     g_bsp_state_2;
extern u32     g_bsp_state_3;
extern u32     g_bsp_state_14;
extern u32     g_bsp_state_100;
extern u32     g_app_state_22;

void       *Acknex_EngineAllocAligned(u32 size_bytes);
void *K22_FASTCALL Acknex_BmapDispatch_BmapPreload(AcknexTypesBMAP *bmap, s32 unused_flags);
void        CAcknexApp_CaptureScreenToTexture(struct K22D3dTexDesc *tex_desc, const K22Rect *src_rect);
u8         *CRenderEngine_LockTextureLevel(struct K22D3dTexDesc *tex_desc, u32 level);
void        CAssetLoader_CopyImageScanlines(u8 *dst, const u8 *src, u32 row_bytes, s32 row_count, s32 src_stride);
void        CRenderEngine_ResetRenderTargetSurface(struct K22D3dTexDesc *tex_desc);
void        CRenderEngine_Draw2DPanelBitmapElement(
    s32 dst_x,
    s32 dst_y,
    AcknexTypesBMAP *bmap,
    s32 src_x,
    s32 src_y,
    s32 src_w,
    s32 src_h,
    u32 flags_and_alpha,
    f32 scale_x,
    f32 scale_y
);
void        CAcknexApp_CaptureScreenshotToFile(const char *filename);
void        CMath_TransformVectorToViewSpace(const K22Vec3f *world_vec, K22Vec3f *view_vec);
void        CRenderEngine_RenderLightmappedBspSurface(void);
void        CRenderEngine_RenderSpecialOrSkyBspSurface(void);
void        Acknex_SanitizePaletteBlackEntries(u32 palette_handle);
u32         CAcknexApp_SetD3DPaletteEntries(const void *palette_rgb);
void        CRenderEngine_FinishD3DScenePass(void);
void        CAcknexApp_RestoreAppFocus(void);
f32         CAudioMgr_ComputeManhattanDistanceToListener(const K22Vec3f *pos);
s32         CAudioMgr_PlayOrUpdateSoundChannel(
    AcknexTypesSOUND *sound,
    s32 channel_handle,
    var volume,
    const K22Vec3f *pos,
    const K22Vec3f *vel,
    f32 max_distance,
    u32 sound_flags
);
void        CRenderEngine_PurgeDeviceTextures(u32 texture_handle);
void        CWorldEntityMgr_CollectAndDepthSortVisibleEntities(void);
void        CWorldEntityMgr_RenderAllViewsAndSceneFrame(void);
void        CAcknexApp_ResetRenderPipeline(void);
u32         CScriptCompiler_ExpectParameterToken(void);
s32         Acknex_ParseIntegerParameter(void);
s32         Acknex_RegisterSymbol(const char *name, s32 sym_type, void *obj_ptr, s32 flags);
const char *Acknex_LookupTypeDescriptor(s32 type_id);
void        CScriptCompiler_ReportScriptError(
    const char *msg,
    const char *detail_a,
    const char *detail_b,
    const char *detail_c,
    const char *err_code
);
void        CAssetLoader_LoadBmapRegionFromImageFile(
    AcknexTypesBMAP *bmap,
    const char *filename,
    s32 src_x,
    s32 src_y,
    s32 width,
    s32 height
);
u32         Acknex_InitD3DRendererSubsystem(void);
s32         CAcknexApp_HandleDeviceLost(struct CAcknexApp *self);
AcknexTypesVIEW       *Acknex_AllocateObjectHeader(const char *name, s32 sym_type, u32 type_tag, u32 struct_size, void **list_head);
s32         Acknex_DefineGlobalScriptVarOrArray(
    const char *name,
    s32 count,
    u32 flags,
    s32 init_count,
    const var *init_values
);
u32         Acknex_EntPreloadImpl(AcknexTypesENTITY *entity);
s32         K22_COM_CALL mw_proc_00481008(
    K22IDirect3DDevice9 *device,
    const char *src_data,
    u32 src_len,
    const void *defines,
    void *include_handler,
    u32 flags,
    void *pool,
    K22D3dxEffectOps **out_effect,
    K22D3dxBufferOps **out_errors
);

/* Module functions (render/acknex_render_api_ops) */
void      Acknex_RenderPostFrameOverlays(void);
void      Acknex_CompileMaterialEffectAndSyncColors(AcknexTypesMATERIAL *mat);
void      Acknex_RenderBspSurfacePolygon(K22BspRenderSurface *surface);
void      Acknex_SetEngineColorPalette(void *palette);
void      Acknex_FinishFrameRenderingPass(void);
void      Acknex_SelectAndBindActiveHardwareLights(void);
void      Acknex_BmapPurgeImpl(AcknexTypesBMAP *bmap);
void      Acknex_ExecuteSceneRenderPass(void);
void      Acknex_ResetRenderPipelineAndFlags(void);
s32       Acknex_ParseScriptBmapDeclaration(const char *bmap_name);
K22Bmap  *Acknex_BmapCreateImpl(
    const char *filename,
    const char *name,
    s32 crop_x,
    s32 crop_y,
    s32 crop_w,
    s32 crop_h,
    s32 create_mode
);
void      Acknex_UpdateAllMaterials(void);
s32       Acknex_BeginRenderScenePass(void);
s32       Acknex_DrawBeginImpl(void);
AcknexTypesMATERIAL *Acknex_MtlCreateImpl(const char *name);
void      Acknex_RegisterBuiltinColorVariables(void);
void      Acknex_RenderMouseCursor(void);
AcknexTypesBMAP     *Acknex_BmapForEntityImpl(AcknexTypesENTITY *entity, var frame);

#endif /* K22_RENDER_ACKNEX_RENDER_API_OPS_H */
