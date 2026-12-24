#ifndef K22_RENDER_MATERIALS_SHADERS_OPS_H
#define K22_RENDER_MATERIALS_SHADERS_OPS_H

/* =========================================================================
 * Render Engine Texture Descriptors, Material State Batches & Shader Setup
 * ========================================================================= */

#include "engine_globals.h"
#include "render/materials_shaders_core.h"

/* Texture allocation, purge, and 2D quad constants */
#define K22_TEX_ALLOC_RENDERTARGET_REQ      0x00080000U
#define K22_TEX_ALLOC_BMAP_FLAG             0x00200000U
#define K22_TEX_ALLOC_SHADOW_FLAG           0x00040000U
#define K22_TEX_ALLOC_MIP_COUNT_MASK        0x00000003U
#define K22_TEX_ALLOC_AUTOMIP_FLAG          0x00000040U
#define K22_TEX_ALLOC_TAG_BASE              0x01000000U
#define K22_TEX_ALLOC_BMAP_SHIFT            3
#define K22_TEX_ERR_ALLOC_FAILED            0x04CE

#define K22_D3DCULL_NONE                    1U
#define K22_D3DTADDRESS_WRAP                1U
#define K22_2D_QUAD_FVF_STRIDE              0xA0U
#define K22_2D_QUAD_VERTEX_COUNT            4
#define K22_2D_QUAD_VERTEX_BYTES            0x28U
#define K22_2D_PIXEL_CENTER_BIAS_F          0.49f

#define K22_ENT_FLAG_TRANSPARENT_MASK       0x00008400U
#define K22_ENT_FLAG_LIGHT_SPEC_BIT         0x00000002U
#define K22_ENT_ALPHA_SHIFT                 24
#define K22_ENT_OPAQUE_ALPHA_DWORD          0xFF000000U
#define K22_BMAP_FLAG_ALPHA_CHANNEL         0x00000100U
#define K22_PRELOAD_MODE_ALPHA              16
#define K22_PRELOAD_MODE_COLORKEY           1

#define K22_MTL_SHADER_EVENT_RET_ABORT      0x400U
#define K22_MTL_PARAM_WORLD_VIEW_MASK       0x00000003U
#define K22_MTL_PARAM_WORLD_VIEW_PROJ       0x00000002U
#define K22_MTL_PARAM_WORLD_INV             0x00000004U
#define K22_MTL_PARAM_VIEW_INV              0x00000008U
#define K22_MTL_PARAM_ENT_SKILLS            0x00000010U
#define K22_MTL_PARAM_MTL_SKILLS            0x00000020U
#define K22_MTL_PARAM_VEC_CYCLE             0x00000040U
#define K22_MTL_PARAM_VEC_TIME              0x00000080U
#define K22_MTL_PARAM_VEC_LIGHT             0x00000100U
#define K22_MTL_PARAM_VEC_FOG               0x00000200U
#define K22_MTL_PARAM_MAT_MTL               0x00000400U
#define K22_MTL_PARAM_VEC_SKILLS            0x00000800U
#define K22_MTL_PARAM_MAT_WORLD_VIEW_PROJ   0x00001000U

#define K22_MTL_CACHE_TIME_BIT              0x00000001U
#define K22_MTL_CACHE_FOG_BIT               0x00000002U
#define K22_MTL_CACHE_LIGHT_COLOR_BIT       0x00000004U
#define K22_MTL_CACHE_LIGHT_POS_BIT         0x00000008U
#define K22_DYNAMIC_LIGHT_COUNT             8U

#define K22_ALPHA_4444_MAX_NIBBLE           15
#define K22_ALPHA_4444_SCALE_DIV_F          45.0f
#define K22_ALPHA_4444_RGB_MASK             0x0FFFU
#define K22_ALPHA_4444_SHIFT                12
#define K22_NIBBLE_MASK                     0x0F
#define K22_SHIFT_BITS_MASK                 0x1FU

/* Cross-module globals & helpers from symbol_addrs.txt */
extern s32 g_screen_width_px;
extern s32 g_screen_height_px;
extern s32 g_stat_surface_tex_bytes;
extern s32 g_stat_shadow_tex_bytes;
extern s32 g_stat_bmap_tex_bytes;
extern s32 g_stat_skin_tex_bytes;

void           Acknex_InsertTextureDescriptor(void *node, void **list_head, u32 type_tag);
void           Acknex_RemoveTextureDescriptor(void *node, void **list_head);
void *K22_FASTCALL Acknex_BmapDispatch_BmapPreload(AcknexTypesBMAP *bmap, s32 unused_flags);
void           CAcknexApp_CreateAndLoadD3DTexture2D(MaterialsShadersCoreK22D3dTexDesc *tex_desc, s32 format);
u32            CCScriptVM_ExecuteFunction(u32 func_ptr);

s32            CRenderEngine_GetEffectiveAmbientLight(void);
u32 K22_FASTCALL CRenderEngine_PackGammaRgbColor(s32 red, s32 green, s32 blue, s32 apply_gamma);
u32 K22_FASTCALL CRenderEngine_ComputeVertexLightingColor(s32 ambient, s32 apply_gamma);
void K22_FASTCALL CRenderEngine_UpdateActiveD3DLight(s32 albedo, s32 sun_light);
const K22Vec4f *K22_FASTCALL CRenderEngine_GetDynamicLightColor(s32 light_index);
void K22_FASTCALL CRenderEngine_AccumulateDynamicPointLightsAtPos(const f32 *pos_xyz, u32 light_mask);
void K22_COM_CALL CRenderEngine_InvokeCallbackNTimes(void *array_base, u32 stride, s32 count, void (K22_THISCALL *elem_ctor)(void *elem));
void           CRenderEngine_Set2DVertexFVFAndResetBuffer(void);
void K22_FASTCALL CRenderEngine_DrawDynamicTriangleStrip(s32 vertex_count, u32 vertex_stride);
void           CRenderEngine_AppendTransformedVertex2D(s32 x, s32 y, f32 u, f32 v);
void K22_FASTCALL CRenderEngine_ApplySamplerFilterState(u32 enable);
void           CRenderEngine_Setup2DPanelRenderStates(void);

f32 *K22_COM_CALL mw_proc_0047d309(f32 *out_mat, const f32 *mat_a, const f32 *mat_b);
f32 *K22_COM_CALL mw_proc_0047d82f(f32 *out_mat, f32 *out_det, const f32 *src_mat);

/* Module functions */
void                  CRenderEngine_ComputeNormalizedTextureUVOffsets(void);
MaterialsShadersCoreK22D3dTexDesc        *CRenderEngine_CreateTextureDescriptor(
                          const void *src_pixels,
                          const void *palette,
                          s32 width,
                          s32 height,
                          s32 bpp,
                          s32 pitch_pixels,
                          u32 flags,
                          MaterialsShadersCoreK22D3dTexDesc *tex_desc);
void                  CRenderEngine_PurgeUnreferencedTextures(void);
void                  CRenderEngine_SetupAlphaBlendRenderState(void);
void                  CRenderEngine_Draw2DTexturedScreenQuad(
                          MaterialsShadersCoreK22D3dTexDesc *tex_desc,
                          s32 x,
                          s32 y,
                          s32 width,
                          s32 height,
                          s32 src_x,
                          s32 src_y,
                          s32 src_w,
                          s32 src_h);
u32                   CRenderEngine_SetupEntityBlendStatesAndAlpha(void);
void                  CRenderEngine_AllocManagedTextureAndTrackBytes(
                          void **d3dtex_out,
                          const void *pixels,
                          s32 width,
                          s32 height,
                          s32 bpp_bits,
                          s32 pitch_width,
                          u32 flags);
void                  CRenderEngine_ReleaseD3DTexture(MaterialsShadersCoreK22D3dTexDesc *tex_desc);
void                  CRenderEngine_RenderFullscreenTexturedQuad(void);
void K22_FASTCALL     CRenderEngine_SetupHardwareMeshMaterialStates(AcknexTypesBMAP *bmap, u32 entity_flags);
s32                   CRenderEngine_BindD3DXEffectSkinsAndConstants(
                          MaterialsShadersCoreK22D3dTexDesc *ent_skin1,
                          MaterialsShadersCoreK22D3dTexDesc *ent_skin2);
void                  CRenderEngine_PurgeDeviceTextures(u32 texture_handle);
K22IDirect3DTexture9 *CRenderEngine_GetOrCreateDefaultTexture(s32 width, s32 height, s32 bpp);
MaterialsShadersCoreK22D3dTexDesc        *CRenderEngine_EnsureBmapD3DTextureAndAlpha(MaterialsShadersCoreK22D3dTexDesc *tex_desc, s32 alpha_mode);

#endif /* K22_RENDER_MATERIALS_SHADERS_OPS_H */
