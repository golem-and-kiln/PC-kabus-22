#ifndef K22_RENDER_VIEWPORT_2D_H
#define K22_RENDER_VIEWPORT_2D_H

/* =========================================================================
 * Render Engine 2D Viewport, Scissor/Clear, Overlay & Camera Setup
 * ========================================================================= */

#include "engine_globals.h"
#include "types/math.h"
#include "types/win32_d3d.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_COM_CALL __stdcall
#define K22_THISCALL __thiscall
#define K22_FASTCALL __fastcall
#else
#define K22_COM_CALL
#define K22_THISCALL
#define K22_FASTCALL
#endif

/* Direct3D 9 render state, texture stage, sampler & clear constants */
#define K22_VP_D3DCLEAR_TARGET              0x00000001U
#define K22_VP_D3DCLEAR_ZBUFFER             0x00000002U
#define K22_VP_D3DCLEAR_STENCIL             0x00000004U
#define K22_VP_D3DCLEAR_Z_AND_STENCIL       (K22_VP_D3DCLEAR_ZBUFFER | K22_VP_D3DCLEAR_STENCIL)

#define K22_VP_D3DTS_VIEW                   2U
#define K22_VP_D3DTS_PROJECTION             3U
#define K22_VP_D3DTS_WORLD                  0x100U

#define K22_VP_D3DRS_ZENABLE                7U
#define K22_VP_D3DRS_ZWRITEENABLE           14U
#define K22_VP_D3DRS_ALPHATESTENABLE        15U
#define K22_VP_D3DRS_LASTPIXEL              16U
#define K22_VP_D3DRS_SRCBLEND               19U
#define K22_VP_D3DRS_DESTBLEND              20U
#define K22_VP_D3DRS_CULLMODE               22U
#define K22_VP_D3DRS_ALPHABLENDENABLE       27U
#define K22_VP_D3DRS_FOGENABLE              28U
#define K22_VP_D3DRS_SPECULARENABLE         29U

#define K22_VP_D3DCULL_NONE                 1U
#define K22_VP_D3DBLEND_ONE                 2U
#define K22_VP_D3DBLEND_SRCALPHA            5U
#define K22_VP_D3DBLEND_INVSRCALPHA         6U

#define K22_VP_D3DTSS_COLOROP               1U
#define K22_VP_D3DTSS_COLORARG1             2U
#define K22_VP_D3DTSS_ALPHAOP               4U
#define K22_VP_D3DTSS_ALPHAARG1             5U

#define K22_VP_D3DTOP_DISABLE               1U
#define K22_VP_D3DTOP_SELECTARG1            2U
#define K22_VP_D3DTOP_MODULATE              4U

#define K22_VP_D3DTA_DIFFUSE                0U
#define K22_VP_D3DTA_TEXTURE                2U

#define K22_VP_D3DSAMP_ADDRESSU             1U
#define K22_VP_D3DSAMP_ADDRESSV             2U
#define K22_VP_D3DSAMP_MAGFILTER            5U
#define K22_VP_D3DSAMP_MINFILTER            6U

#define K22_VP_D3DTADDRESS_CLAMP            3U
#define K22_VP_D3DTEXF_POINT                1U

#define K22_VP_D3DERR_UNSUPPORTEDALPHAOP    ((s32)0x8876081B)

/* Fixed-point BGR packing masks and shifts */
#define K22_VP_FIXED_COLOR_BYTE_MASK        0x0003FC00
#define K22_VP_FIXED_BLUE_MASK              0x000003FC
#define K22_VP_FIXED_SHIFT                  10
#define K22_VP_FIXED_BLUE_PRE_SHIFT         8
#define K22_VP_FIXED_BG_POST_SHIFT          2
#define K22_VP_FIXED_RED_SHIFT              6

/* Engine flags, modes & defaults */
#define K22_VP_MODE_PORTAL                  1
#define K22_VP_MODE_FULLSCREEN              2

#define K22_VP_BSP_STENCIL_BIT              0x00001000U
#define K22_VP_BSP_TRILINEAR_BIT            0x00000200U
#define K22_VP_BSP_TEXFILTER_BIT            0x00000100U
#define K22_VP_BSP_ANISO_OR_MIPS_MASK       0x00000018U
#define K22_VP_CLEAR_BG_RGB_MASK            0x00000003U
#define K22_VP_D3D_CLEAR_COLOR_BIT          0x00000001U

#define K22_VP_RENDER_MODE_CAMERA_RESET     1
#define K22_VP_VIEW_EDGE_PADDING_PX         4

#define K22_VP_PANEL_ALPHATEST_MASK         0x00001008U
#define K22_VP_PANEL_ALPHA_BYTE_MASK        0xFF000000U
#define K22_VP_PANEL_BRIGHT_BIT             0x00000400U
#define K22_VP_PANEL_MAX_HALF_ALPHA         0x7F800000U
#define K22_VP_PANEL_OPAQUE_WHITE_RGB       0x00FFFFFFU
#define K22_VP_PANEL_BMAP_ALPHA_BIT         0x00000100U
#define K22_VP_PANEL_BMAP_TILE_COUNT        8

#define K22_VP_BLEND_MODE_ALPHA             2U
#define K22_VP_BLEND_MODE_ADDITIVE          3U
#define K22_VP_ZSTATE_NONE                  0U
#define K22_VP_MIP_BIAS_ONE                 0x400

#define K22_VP_TEXT_DEFAULT_SIZE_BYTES      0x70
#define K22_VP_TEXT_ALLOC_BYTES             4U
#define K22_VP_TEXT_DEFAULT_LAYER           0xC800
#define K22_VP_TEXT_DEFAULT_SCALE           0x400
#define K22_VP_TEXT_DEFAULT_COLOR           0x0003FC00
#define K22_VP_TEXT_DEFAULT_STRINGS_MAX     0x7FFFFFFF

#define K22_VP_F32_ONE_BITS                 0x3F800000U
#define K22_VP_U64_SIGN_BIT                 0x8000000000000000ULL
#define K22_VP_FOV_MIN_F                    1.0f
#define K22_VP_FOV_MAX_F                    175.0f
#define K22_VP_ASPECT_REF_W_D               320.0
#define K22_VP_ASPECT_REF_H_D               240.0
#define K22_VP_DEG_TO_RAD_F                 0.01745329238474369f
#define K22_VP_HALF_DEG_TO_RAD_D            0.008726646259971648
#define K22_VP_HALF_PI_D                    1.5707963267948966
#define K22_VP_NEG_HALF_PI_RAD_F            (-1.5707963705062866f)
#define K22_VP_PIXEL_CENTER_D               0.5

#pragma pack(push, 4)

typedef struct K22ViewportD3dDevice9 K22ViewportD3dDevice9;

typedef struct K22ViewportD3dDevice9Vtbl {
    void *reserved_00[43];
    s32 (K22_COM_CALL *Clear)(
        K22ViewportD3dDevice9 *self,
        u32 count,
        const K22Rect *rects,
        u32 flags,
        u32 color,
        f32 z_val,
        u32 stencil);
    s32 (K22_COM_CALL *SetTransform)(
        K22ViewportD3dDevice9 *self,
        u32 state,
        const f32 *matrix);
    void *reserved_b4[2];
    s32 (K22_COM_CALL *SetViewport)(
        K22ViewportD3dDevice9 *self,
        const K22D3dViewport9 *viewport);
    void *reserved_c0[9];
    s32 (K22_COM_CALL *SetRenderState)(
        K22ViewportD3dDevice9 *self,
        u32 state,
        u32 value);
    void *reserved_e8[9];
    s32 (K22_COM_CALL *SetTextureStageState)(
        K22ViewportD3dDevice9 *self,
        u32 stage,
        u32 type,
        u32 value);
    void *reserved_110;
    s32 (K22_COM_CALL *SetSamplerState)(
        K22ViewportD3dDevice9 *self,
        u32 sampler,
        u32 type,
        u32 value);
    s32 (K22_COM_CALL *ValidateDevice)(
        K22ViewportD3dDevice9 *self,
        u32 *num_passes);
} K22ViewportD3dDevice9Vtbl;

struct K22ViewportD3dDevice9 {
    const K22ViewportD3dDevice9Vtbl *lpVtbl;
};

typedef struct K22PanelBmap {
    AcknexTypesBMAP  base;
    void *d3dtex_extra[K22_VP_PANEL_BMAP_TILE_COUNT - 1];
    u32   pad_0x44[6];
    s32   ref_count;
} K22PanelBmap;

typedef struct K22ViewTextDefaults {
    AcknexTypesC_LINK link;
    u32    pad_0x0C[5];
    s32    layer;
    u32    pad_0x24[2];
    s32    pos_x;
    s32    pos_y;
    void  *pstring;
    s32    scale_x;
    s32    scale_y;
    s32    blue;
    s32    green;
    s32    red;
    u32    pad_0x4C[2];
    s32    alpha;
    u32    pad_0x58[3];
    s32    strings;
    u32    pad_0x68[2];
} K22ViewTextDefaults;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22ViewportD3dDevice9Vtbl, Clear) == 0xAC, "Clear vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ViewportD3dDevice9Vtbl, SetTransform) == 0xB0, "SetTransform vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ViewportD3dDevice9Vtbl, SetViewport) == 0xBC, "SetViewport vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ViewportD3dDevice9Vtbl, SetRenderState) == 0xE4, "SetRenderState vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ViewportD3dDevice9Vtbl, SetTextureStageState) == 0x10C, "SetTextureStageState vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ViewportD3dDevice9Vtbl, SetSamplerState) == 0x114, "SetSamplerState vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ViewportD3dDevice9Vtbl, ValidateDevice) == 0x118, "ValidateDevice vtbl mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22PanelBmap) == 0x60, "K22PanelBmap must be 0x60 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22ViewTextDefaults) == 0x70, "K22ViewTextDefaults must be 0x70 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ViewTextDefaults, layer) == 0x20, "K22ViewTextDefaults.layer mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ViewTextDefaults, pstring) == 0x34, "K22ViewTextDefaults.pstring mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ViewTextDefaults, strings) == 0x64, "K22ViewTextDefaults.strings mismatch");

/* Cross-module globals defined in render/view_render.c */
extern s32      g_screen_width_px;
extern s32      g_screen_height_px;
extern s32      g_d3d_device_ready;
extern s32      g_renderer_mode;
extern s32      g_view_viewport_left;
extern s32      g_view_viewport_top;
extern s32      g_view_viewport_right;
extern s32      g_view_viewport_bottom;
extern s32      g_view_scissor_left;
extern s32      g_view_scissor_top;
extern s32      g_view_scissor_right;
extern s32      g_view_scissor_bottom;
extern s32      g_portal_clip_left;
extern s32      g_portal_clip_top;
extern s32      g_portal_clip_right;
extern s32      g_portal_clip_bottom;
extern K22Vec3f g_view_eye_pos;
extern K22Vec3f g_view_eye_dir;

/* Cross-module prototypes (all verified in symbol_addrs.txt / sibling headers) */
char *CAcknexApp_GetDriverErrorString(s32 error_code);
s32   Acknex_DiagImpl(const char *fmt, ...);
void *Acknex_AllocZeroMemory(u32 size_bytes);
s32   Acknex_DrawBeginImpl(void);
void *K22_FASTCALL Acknex_BmapDispatch_BmapPreload(AcknexTypesBMAP *bmap, s32 unused_flags);

void K22_FASTCALL CRenderEngine_ApplyMipmapLodBias(s32 mipmapping_mode, s32 lod_bias_fixed);
void K22_FASTCALL CRenderEngine_SetAlphaTestEnable(s32 enable);
void              CWorldEntityMgr_ForwardToPhysicsMgr(K22Vec3f *vec);
void              CMath_TransformVectorToViewSpace(const K22Vec3f *world_vec, K22Vec3f *view_vec);
void              Acknex_BuildRotationMatrix3x3FromEulerDeg(const K22Vec3f *angles_deg, K22Mat3x3 *out_mat);
void              CWorldEntityMgr_CopyMatrix3x3(const K22Mat3x3 *src, K22Mat3x3 *dst);
void              CBspCollisionTree_TransformVectorByMatrix3x3(const K22Vec3f *in_vec, const K22Mat3x3 *mat, K22Vec3f *out_vec);
void              CRenderEngine_UpdateCollisionBoundingBox(const K22Vec3f *angles_deg);
void              CRenderEngine_SetupSceneViewAndFogStates(void);
void              CRenderEngine_SetupModulatedSingleTexStates(void);
void              CRenderEngine_BuildViewFrustumClipPlanes(void);
void              CRenderEngine_ComputeViewClipPlanesAndGuardBand(void);
void              CRenderEngine_UpdateViewMipLodAndFogParameters(void);
void              CRenderEngine_TransformFrustumPlanesToWorldSpace(void);
void              CRenderEngine_ComputeFrustumAabbCornerIndices(void);
void              CRenderEngine_Draw2DTexturedScreenQuad(
                      void *d3d_tex,
                      s32 dst_x,
                      s32 dst_y,
                      s32 dst_w,
                      s32 dst_h,
                      s32 src_x,
                      s32 src_y,
                      s32 src_w,
                      s32 src_h);

f32 *K22_COM_CALL mw_proc_0047d309(f32 *out_mat, const f32 *mat_a, const f32 *mat_b);
f32 *K22_COM_CALL mw_proc_0047d82f(f32 *out_mat, f32 *out_det, const f32 *src_mat);
f32 *K22_COM_CALL mw_proc_0047dc83(f32 *out_mat, f32 tx, f32 ty, f32 tz);
f32 *K22_COM_CALL mw_proc_0047dd17(f32 *out_mat, f32 angle_rad);
f32 *K22_COM_CALL mw_proc_0047ddb9(f32 *out_mat, f32 angle_rad);
f32 *K22_COM_CALL mw_proc_0047de5c(f32 *out_mat, f32 angle_rad);
f32 *K22_COM_CALL mw_proc_0047e9c9(f32 *out_mat, f32 fovy, f32 aspect, f32 z_near, f32 z_far);

/* Module functions (16) */
void              CRenderEngine_ClearViewportRect(const var *color_vec, const K22Rect *rect);
void K22_FASTCALL CRenderEngine_SetD3DViewport(s32 left, s32 top, s32 right, s32 bottom);
void K22_FASTCALL CRenderEngine_ProjectPoint2DToScreen(f32 *out_x, f32 *out_y, f32 pos_x, f32 pos_y);
s32  K22_FASTCALL CRenderEngine_ClassifyPointToLine2D(const K22Vec2f *origin, const K22Vec2f *pt_a, const K22Vec2f *pt_b);
void              CRenderEngine_ClearViewBuffers(u32 clear_flags);
void              CRenderEngine_CalculateViewViewportRect(K22View *view);
void              CRenderEngine_Set2DOverlayRenderState(void);
void              CRenderEngine_Setup2DPanelRenderStates(void);
void              CRenderEngine_ClampViewRectAndComputeFovScale(void);
void              CRenderEngine_ApplyViewportMode(s32 mode);
void              CRenderEngine_ValidateDirect3DDevice(void);
void              CRenderEngine_SyncPortalViewPosition(void);
void              CRenderEngine_SetupSceneViewFrustumContext(void);
void              CRenderEngine_Draw2DPanelBitmapElement(
                      s32 dst_x,
                      s32 dst_y,
                      AcknexTypesBMAP *bmap,
                      s32 src_x,
                      s32 src_y,
                      s32 src_w,
                      s32 src_h,
                      u32 flags_and_alpha,
                      f32 scale_x,
                      f32 scale_y);
void              CRenderEngine_SetupCameraViewAndProjection(void);
void              CRenderEngine_InitViewDefaults(K22ViewTextDefaults *text_obj);

#endif /* K22_RENDER_VIEWPORT_2D_H */
