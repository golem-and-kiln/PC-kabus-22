#ifndef K22_RENDER_ACKNEX_RENDER_API_CORE_H
#define K22_RENDER_ACKNEX_RENDER_API_CORE_H

/* =========================================================================
 * Core Acknex Render API: Materials, BMAP Lookup, Vertex Access & Renderer Init
 * ========================================================================= */

#include "engine_globals.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_THISCALL __thiscall
#else
#define K22_THISCALL
#endif

/* Object lookup, material buffer, color packing & asset constants */
#define K22_HANDLE_INDEX_MASK           0x000FFFFFU
#define K22_MATERIAL_SAVE_RECORD_SIZE   0xF0
#define K22_PACKED_BLUE_MASK            0x000003FCU
#define K22_PACKED_GC_MASK              0x0003FC00U
#define K22_ASSET_FLAG_TERRAIN          0x00000080U
#define K22_ASSET_FLAG_DYNAMIC_DIRTY    0x00000400U
#define K22_ANIM_VERTEX_STRIDE          0x20

/* Overlay callback & render queue initialization constants */
#define K22_CORE_OVERLAY_STATE_DWORDS   0x2B4
#define K22_OVERLAY_SDK_VERSION         0x01FFU
#define K22_RENDER_QUEUE_STRIDE         0xB000U

/* D3D renderer init & white fallback texture constants */
#define K22_ERR_D3D_NO_DEVICE           0x4D9
#define K22_WHITE_TEX_SIZE_PX           8
#define K22_WHITE_TEX_BPP_BITS          16
#define K22_WHITE_TEX_DWORDS            32
#define K22_WHITE_TEX_PIXEL_FILL        0xFFFFFFFFU
#define K22_WHITE_TEX_UPLOAD_FLAGS      0x00200000U
#define K22_TEX_STAGE_DISABLE_FLAG      0x20U
#define K22_VERTS_CAP_MIN               0x40
#define K22_VERTS_CAP_MAX               0x4000
#define K22_VERT_RECORD_BYTES           40

/* GDI border & stock color indices */
#define K22_GDI_COLOR_BTNFACE           15
#define K22_GDI_COLOR_BTNSHADOW         16
#define K22_GDI_COLOR_BTNHIGHLIGHT      20

#pragma pack(push, 4)

typedef struct K22AnimVertex {
    f32 x;
    f32 y;
    f32 z;
    u8  pad_0x0c[0x14];
} K22AnimVertex;

typedef struct K22AnimFrameHeader {
    u8  pad_0x00[0x0C];
    f32 min_x;
    f32 min_y;
    f32 min_z;
    f32 max_x;
    f32 max_y;
    f32 max_z;
    u8  pad_0x24[0x14];
} K22AnimFrameHeader;

typedef struct AcknexRenderApiK22AnimModelData {
    u32 pad_0x00;
    s32 first_frame_offset;
    u32 pad_0x08;
    s32 frame_stride;
} AcknexRenderApiK22AnimModelData;

typedef struct K22RenderAssetHeader {
    u8                pad_0x00[0x20];
    u32               flags;
    u8                pad_0x24[0x0C];
    AcknexRenderApiK22AnimModelData *model_data;
    s32               num_frames;
} K22RenderAssetHeader;

typedef struct K22RenderEntityView {
    AcknexTypesENTITY                base;
    u8                    pad_0x258[0x230];
    K22RenderAssetHeader *asset;
} K22RenderEntityView;

typedef struct K22MeshColliderProxy K22MeshColliderProxy;

typedef struct K22MeshColliderProxyVtbl {
    void *reserved_00[28];
    K22RenderEntityView *(K22_THISCALL *get_entity)(K22MeshColliderProxy *self);
} K22MeshColliderProxyVtbl;

struct K22MeshColliderProxy {
    const K22MeshColliderProxyVtbl *lpVtbl;
    u8                              pad_0x0004[0x50];
    s32                             frame_index;
};

typedef struct K22VideoFilterLayout {
    const void *const *vtable_base;
    u8                 pad_0x0004[0x08];
    const void *const *vtable_filter;
    const void *const *vtable_pin_setup;
    u8                 pad_0x0014[0xCC];
    const void *const *vtable_qual_prop;
    const void *const *vtable_quality_ctrl;
} K22VideoFilterLayout;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22AnimVertex) == 0x20, "K22AnimVertex must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22AnimFrameHeader) == 0x38, "K22AnimFrameHeader must be 0x38 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimFrameHeader, min_x) == 0x0C, "K22AnimFrameHeader.min_x mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AnimFrameHeader, max_x) == 0x18, "K22AnimFrameHeader.max_x mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(AcknexRenderApiK22AnimModelData, first_frame_offset) == 0x04, "K22AnimModelData.first_frame_offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(AcknexRenderApiK22AnimModelData, frame_stride) == 0x0C, "K22AnimModelData.frame_stride mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderAssetHeader, flags) == 0x20, "K22RenderAssetHeader.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderAssetHeader, model_data) == 0x30, "K22RenderAssetHeader.model_data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderAssetHeader, num_frames) == 0x34, "K22RenderAssetHeader.num_frames mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderEntityView, asset) == 0x488, "K22RenderEntityView.asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MeshColliderProxyVtbl, get_entity) == 0x70, "K22MeshColliderProxyVtbl.get_entity mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22MeshColliderProxy, frame_index) == 0x54, "K22MeshColliderProxy.frame_index mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoFilterLayout, vtable_filter) == 0x0C, "K22VideoFilterLayout.vtable_filter mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoFilterLayout, vtable_pin_setup) == 0x10, "K22VideoFilterLayout.vtable_pin_setup mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoFilterLayout, vtable_qual_prop) == 0xE0, "K22VideoFilterLayout.vtable_qual_prop mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22VideoFilterLayout, vtable_quality_ctrl) == 0xE4, "K22VideoFilterLayout.vtable_quality_ctrl mismatch");

/* Cross-module globals & prototypes (verified in symbol_addrs.txt) */
extern u32 g_d3d_device_ready;
extern s32 g_screen_width_px;
extern s32 g_screen_height_px;
extern u32 g_ren_state_8;
extern u32 g_ren_state_34;
extern u32 g_ren_state_36;
extern u32 g_ren_state_37;
extern u32 g_ren_state_38;
extern u32 g_ren_state_46;
extern u32 g_ren_state_47;
extern u32 g_ren_state_50;
extern u32 g_ren_state_51;
extern u32 g_ren_state_52;
extern u32 g_ren_state_61;
extern u32 g_ren_state_185;
extern u32 g_ren_state_186;
extern u32 g_ren_state_249;
extern u32 g_ren_state_250;
extern u32 g_ren_state_254;
extern u32 g_ren_state_332;
extern u32 g_ren_state_482;
extern u32 g_core_state_32;
extern u32 g_core_state_56;
extern u32 g_core_state_57;
extern u32 g_core_state_59;
extern u32 g_core_state_60;
extern u32 g_core_state_61;
extern u32 g_core_state_62;
extern u32 g_core_state_63;
extern u32 g_core_state_64;
extern u32 g_core_state_65;
extern u32 g_core_state_66;
extern u32 g_core_state_67;
extern u32 g_core_state_68;
extern u32 g_core_state_69;
extern u32 g_core_state_72;
extern u32 g_core_state_73;
extern u32 g_core_state_137;
extern u32 g_core_state_138;
extern u32 g_core_state_139;
extern u32 g_core_state_140;
extern u32 g_core_state_141;
extern u32 g_core_state_142;
extern u32 g_core_state_143;
extern u32 g_scr_state_112;
extern u32 g_scr_state_114;
extern u32 g_scr_state_115;
extern u32 g_scr_state_117;
extern u32 g_scr_state_125;
extern u32 g_ent_state_1;
extern u32 g_aud_state_1;
extern u32 g_aud_state_12;
extern u32 g_app_state_10;
extern u32 g_bsp_state_3;
extern u32 g_bsp_state_4;
extern u32 g_bsp_state_5;

void *Acknex_EngineAllocAligned(u32 size_bytes);
void  Acknex_NoOpPortalHook(void);
void  CScriptCompiler_ResetCompilerState(void);
u32   CAudioMgr_GetClientRenderTargetCapabilityCode(void);
void  CRenderEngine_InitDefaultD3DRenderStates(void);
void  CRenderEngine_AllocManagedTextureAndTrackBytes(
    void **d3dtex_out,
    const u8 *pixels,
    s32 width,
    s32 height,
    s32 bpp_bits,
    s32 unused_zero,
    u32 flags
);
void  CRenderEngine_ClearViewportRect(const var *color_vec, const K22Rect *rect);
void  K22_THISCALL mw_proc_0057f2b0(void *self);

/* Module functions (render/acknex_render_api_core) */
s32       Acknex_GetTotalMaterialsBufferSize(void);
void     *K22_THISCALL Acknex_ComputeMeshVertexAddress(K22MeshColliderProxy *self);
u32       Acknex_PackFixedPointRgbColor(var *color_vec);
void      Acknex_DestructVideoRendererFilter(void *self);
AcknexTypesBMAP     *Acknex_FindBmapById(u32 id);
AcknexTypesMATERIAL *Acknex_FindMaterialById(u32 id);
AcknexTypesMATERIAL *Acknex_FindMaterialByName(const char *name);
void      Acknex_BmapForScreenImpl(AcknexTypesBMAP *bmap, s32 pos_x, s32 pos_y);
void      Acknex_DrawDispatch_DrawLine(const AcknexTypesVECTOR *src_vec, K22Vec3f *dst_vec);
void      Acknex_GetEntityVertexPosition(K22Vec3f *out_pos, const AcknexTypesENTITY *entity, s32 vert_index);
void      Acknex_DrawRectangleBorder(K22Hdc hdc, s32 left, s32 top, s32 right, s32 bottom);
void      Acknex_InitOverlayRenderCallbacks(void);
void      Acknex_SetEntityVertexPositionAndUpdateBounds(const K22Vec3f *pos, AcknexTypesENTITY *entity, s32 vert_index);
void      Acknex_Draw3DBorderRect(K22Hdc hdc, s32 left, s32 top, s32 right, s32 bottom);
void      Acknex_ClearFullScreenViewport(void);
s32       Acknex_ResetRenderTargetMetrics(void);
void      Acknex_AllocateRenderQueues(void);
u32       Acknex_InitD3DRendererSubsystem(void);

#endif /* K22_RENDER_ACKNEX_RENDER_API_CORE_H */
