#ifndef K22_RENDER_MATERIALS_SHADERS_CORE_H
#define K22_RENDER_MATERIALS_SHADERS_CORE_H

/* =========================================================================
 * Render Engine Material, Texture Stage, Blend, Mipmap & Shader Core States
 * ========================================================================= */

#include "engine_globals.h"

#define WIN32_LEAN_AND_MEAN
#define NOGDI
#include "types/win32_compat.h"
#if defined(__i386__) || defined(_M_IX86)
#define K22_COM_CALL __stdcall
#define K22_THISCALL __thiscall
#define K22_FASTCALL __fastcall
#else
#define K22_COM_CALL
#define K22_THISCALL
#define K22_FASTCALL
#endif

/* Direct3D 9 error & render state constants */
#define K22_D3DERR_UNSUPPORTEDCOLOROP       ((s32)0x88760819)
#define K22_D3DERR_UNSUPPORTEDALPHAOP       ((s32)0x8876081B)

#define K22_D3DRS_ZENABLE                   7U
#define K22_D3DRS_ZWRITEENABLE              14U
#define K22_D3DRS_ALPHATESTENABLE           15U
#define K22_D3DRS_SRCBLEND                  19U
#define K22_D3DRS_DESTBLEND                 20U
#define K22_D3DRS_CULLMODE                  22U
#define K22_D3DRS_ALPHABLENDENABLE          27U
#define K22_D3DRS_FOGENABLE                 28U
#define K22_D3DRS_AMBIENT                   139U

#define K22_D3DTSS_COLOROP                  1U
#define K22_D3DTSS_COLORARG1                2U
#define K22_D3DTSS_ALPHAOP                  4U
#define K22_D3DTSS_ALPHAARG1                5U

#define K22_D3DTOP_DISABLE                  1
#define K22_D3DTOP_SELECTARG1               2
#define K22_D3DTOP_MODULATE                 3
#define K22_D3DTOP_MODULATE2X               4
#define K22_D3DTOP_MODULATE4X               5
#define K22_D3DTSS_NOCHANGE                 0x7FFFFFFF

#define K22_D3DTA_DIFFUSE                   0U
#define K22_D3DTA_TEXTURE                   2U

#define K22_D3DBLEND_ZERO                   1U
#define K22_D3DBLEND_ONE                    2U
#define K22_D3DBLEND_SRCALPHA               5U
#define K22_D3DBLEND_INVSRCALPHA            6U

#define K22_D3DSAMP_ADDRESSU                1U
#define K22_D3DSAMP_ADDRESSV                2U
#define K22_D3DSAMP_MIPFILTER               7U
#define K22_D3DSAMP_MIPMAPLODBIAS           8U

#define K22_D3DTEXF_NONE                    0U
#define K22_D3DTEXF_POINT                   1U
#define K22_D3DTEXF_LINEAR                  2U

#define K22_D3DFMT_A4R4G4B4                 0x1AU

/* Engine texture, material, entity & blend flags */
#define K22_TEX_STAGE_COUNT                 8
#define K22_TEX_HANDLE_POOL_MASK            0xFFF00000U
#define K22_TEX_HANDLE_TYPE_MASK            0xFEF00000U
#define K22_TEX_HANDLE_BMAP_TAG             0x08000000U
#define K22_TEX_HANDLE_MODEL_TAG            0x10000000U
#define K22_TEX_HANDLE_KEEP_BIT             0x01000000U
#define K22_TEX_DESC_FLAG_UPLOADED          0x00000010U
#define K22_TEX_DESC_FLAG_CLAMP             0x00000008U
#define K22_TEX_DESC_FLAG_AUTOMIP           0x00000040U
#define K22_TEX_DESC_FLAG_COLORKEY          0x00000200U
#define K22_TEX_DESC_FLAG_ALPHA             0x00000400U
#define K22_TEX_DESC_FLAG_RENDERTARGET      0x00000800U
#define K22_TEX_DESC_FLAG_KEEP_MASK         0x002C02A0U

#define K22_ENT_FLAG_TRANSLUCENT            0x00000400U
#define K22_ENT_FLAG_OVERLAY                0x00001000U
#define K22_ENT_FLAG_UNLIT                  0x00020000U
#define K22_ENT_FLAG_NOFOG                  0x00100000U
#define K22_ENT_FLAG_BRIGHT                 0x00200000U
#define K22_ENT_FLAG_PASSABLE_ALPHA         0x00008000U
#define K22_ENT_FLAG_NOFILTER               0x00010000U
#define K22_ENT_FLAG_UV_SCROLL_SCALED       0x00000800U
#define K22_ENT_FLAG_UNLIT_BYPASS           0x00000002U
#define K22_ENT_FLAG_NOFILTER_NOFOG_MASK    (K22_ENT_FLAG_NOFOG | K22_ENT_FLAG_UNLIT_BYPASS)
#define K22_ENT_FLAG_SPRITE_ANIM_BIT        0x01U

#define K22_MTL_FLAG_EVENT_ALLOC            0x01000000U
#define K22_MTL_FLAG_ENABLE_RENDER          0x00020000U

#define K22_BLEND_STATE_OPAQUE              0
#define K22_BLEND_STATE_ALPHA               2
#define K22_BLEND_STATE_ADDITIVE            3
#define K22_BLEND_STATE_UNTEXTURED          9

#define K22_ZSTATE_NONE                     0
#define K22_ZSTATE_WRITE                    1
#define K22_ZSTATE_READONLY                 2

#define K22_ALPHA_OPAQUE_BYTE               0xFF
#define K22_ALPHA_MASK_BYTE                 0xFFU
#define K22_ALPHA_SHIFT                     24
#define K22_COLOR_INV_255_F                 0.00392156886f
#define K22_SPRITE_CYCLE_SECONDS            0.083
#define K22_SPRITE_FPS_F                    12.0f
#define K22_MIP_BIAS_THRESHOLD_HIGH         0x800
#define K22_MIP_BIAS_THRESHOLD_LOW          0x400
#define K22_BSP_TRILINEAR_BIT               0x00000100U
#define K22_BSP_TEXFILTER_CAP_BIT           0x00000020U
#define K22_TEXTURE_STAGE_MAX_FILTER        5
#define K22_VERTEX_STRIDE_DWORDS            10
#define K22_VERTEX_TEX_OFFSET_STRIDE        40

#pragma pack(push, 4)

typedef struct MaterialsShadersCoreK22D3DSurfaceDesc {
    u32 format;
    u32 resource_type;
    u32 usage;
    u32 pool;
    u32 multisample_type;
    u32 multisample_quality;
    u32 width;
    u32 height;
} MaterialsShadersCoreK22D3DSurfaceDesc;

typedef struct MaterialsShadersCoreK22D3DLockedRect {
    s32   pitch;
    void *bits;
} MaterialsShadersCoreK22D3DLockedRect;

typedef struct K22D3DColorValue {
    f32 r;
    f32 g;
    f32 b;
    f32 a;
} K22D3DColorValue;

typedef struct K22D3DMaterial9 {
    K22D3DColorValue diffuse;
    K22D3DColorValue ambient;
    K22D3DColorValue specular;
    K22D3DColorValue emissive;
    f32              power;
} K22D3DMaterial9;

typedef struct MaterialsShadersCoreK22D3dTexDesc {
    K22IDirect3DTexture9 *d3d_tex;
    s32                   width;
    s32                   height;
    void                 *src_pixels;
    void                 *palette_ptr;
    s32                   src_width;
    s32                   src_height;
    s32                   src_pitch_pixels;
    s32                   bpp;
    u32                   flags;
    s32                   mip_levels;
    u32                   tex_state_2c;
    u32                   tex_state_30;
    u32                   bytes_per_pixel;
    u32                   d3d_format;
} MaterialsShadersCoreK22D3dTexDesc;

typedef struct K22D3dTexDescExt {
    MaterialsShadersCoreK22D3dTexDesc base;
    s32           alpha_mode;
} K22D3dTexDescExt;

typedef struct K22D3dTexListNode {
    AcknexTypesC_LINK           link;
    K22D3dTexDescExt desc;
} K22D3dTexListNode;

typedef struct K22D3dLightSlot {
    s32      active;
    u8       pad_0x04[0x24];
    K22Vec4f light_pos;
    u8       pad_0x38[0x64];
} K22D3dLightSlot;

typedef struct K22ShaderMaterial {
    AcknexTypesMATERIAL         base;
    K22D3DMaterial9  d3d_material;
    f32              scale_pair[2];
    K22Vec4f         vec_cycle;
    K22ID3DXEffect  *d3dx_effect;
    u8               pad_0x170[0x7C];
    const char      *vec_light_pos_handle;
    const char      *vec_light_color_handle;
} K22ShaderMaterial;

typedef struct K22ShaderEntity {
    AcknexTypesENTITY base;
    u8     pad_0x258[0x2E9];
    u8     fog_color_index;
    u8     alpha_byte;
    u8     pad_0x543[5];
    s16    ambient_s16;
    u8     pad_0x54A[6];
    s16    skin_frame_index;
    u8     pad_0x552[0x32];
    u32    render_flags;
    f32    anim_time_offset;
} K22ShaderEntity;

typedef struct K22ShaderBmapAnimNode {
    u8                           pad_0x00[0x44];
    s32                          total_duration;
    s32                          frame_start;
    s32                          frame_end;
    u32                          pad_0x50;
    struct K22ShaderBmapAnimNode *next;
    struct K22ShaderBmapAnimNode *alt_group;
} K22ShaderBmapAnimNode;

typedef struct K22ShaderSpriteSkinSet {
    u8             pad_0x00[0x0C];
    s32            frame_count;
    MaterialsShadersCoreK22D3dTexDesc *frames[1];
} K22ShaderSpriteSkinSet;

#pragma pack(pop)

/* COM vtable interfaces */
typedef struct MaterialsShadersCoreK22IDirect3DTexture9Vtbl {
    s32 (K22_COM_CALL *QueryInterface)(K22IDirect3DTexture9 *self, const void *riid, void **ppv);
    u32 (K22_COM_CALL *AddRef)(K22IDirect3DTexture9 *self);
    u32 (K22_COM_CALL *Release)(K22IDirect3DTexture9 *self);
    void *reserved_0c[14];
    s32 (K22_COM_CALL *GetLevelDesc)(K22IDirect3DTexture9 *self, u32 level, MaterialsShadersCoreK22D3DSurfaceDesc *out_desc);
    s32 (K22_COM_CALL *GetSurfaceLevel)(K22IDirect3DTexture9 *self, u32 level, K22IDirect3DSurface9 **out_surface);
    s32 (K22_COM_CALL *LockRect)(K22IDirect3DTexture9 *self, u32 level, MaterialsShadersCoreK22D3DLockedRect *out_locked, const K22Rect *rect, u32 flags);
    s32 (K22_COM_CALL *UnlockRect)(K22IDirect3DTexture9 *self, u32 level);
} MaterialsShadersCoreK22IDirect3DTexture9Vtbl;
struct MaterialsShadersCoreK22IDirect3DTexture9 {
    const MaterialsShadersCoreK22IDirect3DTexture9Vtbl *lpVtbl;
};

typedef struct MaterialsShadersCoreK22IDirect3DDevice9Vtbl {
    s32 (K22_COM_CALL *QueryInterface)(K22IDirect3DDevice9 *self, const void *riid, void **ppv);
    u32 (K22_COM_CALL *AddRef)(K22IDirect3DDevice9 *self);
    u32 (K22_COM_CALL *Release)(K22IDirect3DDevice9 *self);
    void *reserved_0c[46];
    s32 (K22_COM_CALL *SetMaterial)(K22IDirect3DDevice9 *self, const K22D3DMaterial9 *material);
    void *reserved_c8[7];
    s32 (K22_COM_CALL *SetRenderState)(K22IDirect3DDevice9 *self, u32 state, u32 value);
    void *reserved_e8[7];
    s32 (K22_COM_CALL *SetTexture)(K22IDirect3DDevice9 *self, u32 stage, K22IDirect3DTexture9 *texture);
    void *reserved_108;
    s32 (K22_COM_CALL *SetTextureStageState)(K22IDirect3DDevice9 *self, u32 stage, u32 type, u32 value);
    void *reserved_110;
    s32 (K22_COM_CALL *SetSamplerState)(K22IDirect3DDevice9 *self, u32 sampler, u32 type, u32 value);
    s32 (K22_COM_CALL *ValidateDevice)(K22IDirect3DDevice9 *self, u32 *num_passes);
} MaterialsShadersCoreK22IDirect3DDevice9Vtbl;
struct MaterialsShadersCoreK22IDirect3DDevice9 {
    const MaterialsShadersCoreK22IDirect3DDevice9Vtbl *lpVtbl;
};

typedef struct K22ID3DXEffectVtbl {
    s32 (K22_COM_CALL *QueryInterface)(K22ID3DXEffect *self, const void *riid, void **ppv);
    u32 (K22_COM_CALL *AddRef)(K22ID3DXEffect *self);
    u32 (K22_COM_CALL *Release)(K22ID3DXEffect *self);
    void *reserved_0c[23];
    s32 (K22_COM_CALL *SetInt)(K22ID3DXEffect *self, const char *param, s32 value);
    void *reserved_6c[7];
    s32 (K22_COM_CALL *SetVector)(K22ID3DXEffect *self, const char *param, const void *vec4);
    void *reserved_8c;
    s32 (K22_COM_CALL *SetVectorArray)(K22ID3DXEffect *self, const char *param, const void *vec4_array, u32 count);
    void *reserved_94;
    s32 (K22_COM_CALL *SetMatrix)(K22ID3DXEffect *self, const char *param, const void *mat4x4);
    void *reserved_9c[13];
    s32 (K22_COM_CALL *SetTexture)(K22ID3DXEffect *self, const char *param, K22IDirect3DTexture9 *texture);
    void *reserved_d4[7];
    s32 (K22_COM_CALL *SetTechnique)(K22ID3DXEffect *self, const char *technique);
    void *reserved_f4[2];
    s32 (K22_COM_CALL *FindNextValidTechnique)(K22ID3DXEffect *self, const char *technique, const char **out_technique);
} K22ID3DXEffectVtbl;
struct K22ID3DXEffect {
    const K22ID3DXEffectVtbl *lpVtbl;
};

K22_ASSERT_X86_LAYOUT(sizeof(K22D3DMaterial9) == 0x44, "K22D3DMaterial9 must be 0x44 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(MaterialsShadersCoreK22D3dTexDesc) == 0x3C, "K22D3dTexDesc must be 0x3C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22D3dTexDescExt) == 0x40, "K22D3dTexDescExt must be 0x40 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22D3dTexListNode) == 0x4C, "K22D3dTexListNode must be 0x4C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22D3dLightSlot) == 0x9C, "K22D3dLightSlot must be 0x9C bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ShaderMaterial, d3d_material) == 0x110, "K22ShaderMaterial.d3d_material mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ShaderMaterial, d3dx_effect) == 0x16C, "K22ShaderMaterial.d3dx_effect mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ShaderMaterial, vec_light_pos_handle) == 0x1EC, "K22ShaderMaterial.vec_light_pos_handle mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ShaderMaterial, vec_light_color_handle) == 0x1F0, "K22ShaderMaterial.vec_light_color_handle mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ShaderEntity, fog_color_index) == 0x541, "K22ShaderEntity.fog_color_index mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ShaderEntity, alpha_byte) == 0x542, "K22ShaderEntity.alpha_byte mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ShaderEntity, ambient_s16) == 0x548, "K22ShaderEntity.ambient_s16 mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ShaderEntity, skin_frame_index) == 0x550, "K22ShaderEntity.skin_frame_index mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ShaderEntity, render_flags) == 0x584, "K22ShaderEntity.render_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ShaderEntity, anim_time_offset) == 0x588, "K22ShaderEntity.anim_time_offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(MaterialsShadersCoreK22IDirect3DTexture9Vtbl, LockRect) == 0x4C, "IDirect3DTexture9.LockRect mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(MaterialsShadersCoreK22IDirect3DDevice9Vtbl, SetMaterial) == 0xC4, "IDirect3DDevice9.SetMaterial mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(MaterialsShadersCoreK22IDirect3DDevice9Vtbl, SetRenderState) == 0xE4, "IDirect3DDevice9.SetRenderState mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(MaterialsShadersCoreK22IDirect3DDevice9Vtbl, SetTexture) == 0x104, "IDirect3DDevice9.SetTexture mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(MaterialsShadersCoreK22IDirect3DDevice9Vtbl, SetTextureStageState) == 0x10C, "IDirect3DDevice9.SetTextureStageState mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(MaterialsShadersCoreK22IDirect3DDevice9Vtbl, SetSamplerState) == 0x114, "IDirect3DDevice9.SetSamplerState mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(MaterialsShadersCoreK22IDirect3DDevice9Vtbl, ValidateDevice) == 0x118, "IDirect3DDevice9.ValidateDevice mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ID3DXEffectVtbl, SetInt) == 0x68, "ID3DXEffect.SetInt mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ID3DXEffectVtbl, SetVector) == 0x88, "ID3DXEffect.SetVector mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ID3DXEffectVtbl, SetVectorArray) == 0x90, "ID3DXEffect.SetVectorArray mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ID3DXEffectVtbl, SetMatrix) == 0x98, "ID3DXEffect.SetMatrix mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ID3DXEffectVtbl, SetTexture) == 0xD0, "ID3DXEffect.SetTexture mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ID3DXEffectVtbl, SetTechnique) == 0xF0, "ID3DXEffect.SetTechnique mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ID3DXEffectVtbl, FindNextValidTechnique) == 0xFC, "ID3DXEffect.FindNextValidTechnique mismatch");

/* Cross-module globals & helpers from symbol_addrs.txt */
extern f64 g_sim_clock_seconds;

void K22_FASTCALL CRenderEngine_SetFogEnableState(s32 fog_color);

/* Module functions */
const K22Vec4f        *K22_FASTCALL CRenderEngine_GetSkinTexturePtr(s32 light_index);
void                   K22_FASTCALL CRenderEngine_SetCachedTextureStage(s32 stage, MaterialsShadersCoreK22D3dTexDesc *tex_desc);
void                   K22_FASTCALL CRenderEngine_SetAlphaTestEnable(s32 enable);
u8                    *CRenderEngine_LockTextureLevel(MaterialsShadersCoreK22D3dTexDesc *tex_desc, u32 level);
void                   CRenderEngine_ReleaseDefaultPoolTextures(void);
void                   K22_FASTCALL CRenderEngine_SetTextureStage0Ops(s32 color_arg1, s32 alpha_arg1);
u32                    CRenderEngine_SetTextureFilterMode(s32 fog_index);
K22ShaderBmapAnimNode *CRenderEngine_SelectTextureVariationFrame(K22ShaderBmapAnimNode *anim_node);
void                   CRenderEngine_CalculateMaterialTextureUVOffsets(void);
void                   CRenderEngine_ResetTextureStage(s32 stage);
void                   CRenderEngine_AppendTexturedVertex(f32 x, f32 y, f32 rhw, f32 z, f32 u, f32 v, u32 diffuse_rgb, u32 specular);
MaterialsShadersCoreK22D3dTexDesc         *CRenderEngine_SelectSkinFrameTexture(const K22ShaderSpriteSkinSet *skin_set);
void                   K22_FASTCALL CRenderEngine_SetAlphaOrAdditiveBlendState(s32 is_bright);
void                   K22_FASTCALL CRenderEngine_ApplyMipmapLodBias(s32 mipmapping_mode, s32 lod_bias_fixed);
void                   K22_FASTCALL CRenderEngine_SetTextureFilteringState(s32 stage, s32 color_op, s32 alpha_op);
void                   CRenderEngine_SetupUntexturedColorRenderStates(void);
u32                    CRenderEngine_ApplyMaterialTextureFilterState(void);
void                   CRenderEngine_ReleaseEntitySkinResources(K22ShaderMaterial *material);

#endif /* K22_RENDER_MATERIALS_SHADERS_CORE_H */
