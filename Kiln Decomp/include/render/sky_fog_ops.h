#ifndef K22_RENDER_SKY_FOG_OPS_H
#define K22_RENDER_SKY_FOG_OPS_H

/* =========================================================================
 * Sky & Fog Operations: Sprite Orientation/Clipping & Panoramic Sky Draw
 * ========================================================================= */

#include "engine_globals.h"
#include "types/math.h"
#include "app/d3d9_device_core.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_FASTCALL __fastcall
#else
#define K22_FASTCALL
#endif

/* Direct3D 9 drawing constants */
#define K22_D3DTS_WORLD                          256U
#define K22_D3DPT_TRIANGLESTRIP                  5U
#define K22_D3DFVF_TLVERTEX_TEX1                 0x2C4U
#define K22_D3D_VERTEX_STRIDE                    0x28U

/* Sprite orientation, clipping & sky tile constants */
#define K22_SPRITE_EFLAGS2_KEEP_ANGLES           0x40U
#define K22_SPRITE_FLAG_ROT_DIRTY                0x00000020U
#define K22_SPRITE_FLAG_ORIENTED                 0x00001000U
#define K22_SPRITE_FLAG_FACING                   0x00002000U
#define K22_SPRITE_FLAG_ONE_SIDED                0x00400000U

#define K22_SPRITE_CLIP_PLANE_COUNT              4
#define K22_SPRITE_MAX_CLIP_VERTS                24
#define K22_SPRITE_DEG_TO_RAD                    0.017453292f
#define K22_SPRITE_MIN_VIEW_Z                    0.01f
#define K22_SPRITE_INIT_MAX_RHW                  (-999999.0f)
#define K22_SKY_TILE_BORDER_HALF                 0.5f

/* Minimal Direct3D 9 device COM vtable for sky_fog_ops */
typedef struct K22SkyOpsD3dDevice9 K22SkyOpsD3dDevice9;
typedef struct K22SkyOpsD3dDevice9Vtbl {
    void *reserved_0x00[44];
    s32  (K22_COM_CALL *SetTransform)(K22SkyOpsD3dDevice9 *self, u32 state, const K22Mat4x4 *matrix);
    void *reserved_0xB4[20];
    s32  (K22_COM_CALL *SetTexture)(K22SkyOpsD3dDevice9 *self, u32 stage, void *texture);
    void *reserved_0x108[17];
    s32  (K22_COM_CALL *DrawPrimitiveUP)(
        K22SkyOpsD3dDevice9 *self,
        u32 prim_type,
        u32 prim_count,
        const void *vert_data,
        u32 vert_stride);
    void *reserved_0x150[5];
    s32  (K22_COM_CALL *SetFVF)(K22SkyOpsD3dDevice9 *self, u32 fvf);
} K22SkyOpsD3dDevice9Vtbl;
struct K22SkyOpsD3dDevice9 {
    const K22SkyOpsD3dDevice9Vtbl *lpVtbl;
};

#pragma pack(push, 4)

typedef struct K22SkyOpsTexDesc {
    void *d3d_tex;
    s32   width;
    s32   height;
    u8    pad_0x0C[0x18];
    u32   flags;
} K22SkyOpsTexDesc;

typedef struct K22SkyOpsBmap {
    u8                pad_0x00[0x0C];
    s32               width;
    s32               height;
    u8                pad_0x14[0x10];
    K22SkyOpsTexDesc *tiles[2];
} K22SkyOpsBmap;

typedef struct K22SkyOpsSkinFrame {
    u8                pad_0x00[0x0C];
    s32               width;
    s32               height;
    u8                pad_0x14[0x10];
    K22SkyOpsTexDesc *d3d_tex_desc;
} K22SkyOpsSkinFrame;

typedef struct K22SkyOpsAssetDesc {
    u8  pad_0x00[0x30];
    void *skin_table;
} K22SkyOpsAssetDesc;

typedef struct K22SkyOpsEntity {
    u8        pad_0x00[0x64];
    u8        eflags2;
    u8        pad_0x65[0x42F];
    K22Vec3f  world_pos;
    K22Vec3f  angles_deg;
    K22Vec3f  scale;
    K22Mat3x3 rot_matrix;
    u8        pad_0x4DC[0xA8];
    u32       render_flags;
} K22SkyOpsEntity;

typedef struct K22SkyOpsClipWorldVert {
    K22Vec3f pos;
    f32      u;
    f32      v;
} K22SkyOpsClipWorldVert;

typedef struct K22SkyOpsClipScreenVert {
    f32 x;
    f32 y;
    f32 z;
    f32 sx;
    f32 sy;
    f32 u;
    f32 v;
    f32 rhw;
} K22SkyOpsClipScreenVert;

typedef struct K22SkyOpsD3dVertex {
    f32 sx;
    f32 sy;
    f32 sz;
    f32 rhw;
    u32 diffuse;
    u32 specular;
    f32 tu0;
    f32 tv0;
    f32 tu1;
    f32 tv1;
} K22SkyOpsD3dVertex;

typedef struct K22SkyOpsFrustumPlane {
    K22Vec3f                       normal;
    f32                            dist;
    struct K22SkyOpsFrustumPlane  *next;
    u32                            pad_0x14;
} K22SkyOpsFrustumPlane;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22SkyOpsBmap, width) == 0x0C, "K22SkyOpsBmap.width mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyOpsBmap, height) == 0x10, "K22SkyOpsBmap.height mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyOpsBmap, tiles) == 0x24, "K22SkyOpsBmap.tiles mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyOpsSkinFrame, d3d_tex_desc) == 0x24, "K22SkyOpsSkinFrame.d3d_tex_desc mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyOpsEntity, eflags2) == 0x64, "K22SkyOpsEntity.eflags2 mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyOpsEntity, world_pos) == 0x494, "K22SkyOpsEntity.world_pos mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyOpsEntity, angles_deg) == 0x4A0, "K22SkyOpsEntity.angles_deg mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyOpsEntity, scale) == 0x4AC, "K22SkyOpsEntity.scale mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyOpsEntity, rot_matrix) == 0x4B8, "K22SkyOpsEntity.rot_matrix mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22SkyOpsEntity, render_flags) == 0x584, "K22SkyOpsEntity.render_flags mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22SkyOpsClipWorldVert) == 0x14, "K22SkyOpsClipWorldVert size mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22SkyOpsClipScreenVert) == 0x20, "K22SkyOpsClipScreenVert size mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22SkyOpsD3dVertex) == 0x28, "K22SkyOpsD3dVertex size mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22SkyOpsFrustumPlane) == 0x18, "K22SkyOpsFrustumPlane size mismatch");

/* Cross-module globals & prototypes from symbol_addrs.txt */
extern s32 g_view_eye_dir[3];

void               *Acknex_ResolveActiveEntityLODMesh(void);
K22SkyOpsSkinFrame *CRenderEngine_SelectSkinFrameTexture(const void *skin_table);
void                CAssetLoader_UploadSpriteFrameTextureToD3D(void *asset, void *bmap);
s32                 CRenderEngine_ComputeEntityAmbientBrightness(void);
void                CRenderEngine_RenderHardwareSpriteQuad(void);
void                CRenderEngine_RenderClippedSpritePolygon(void);
void                CRenderEngine_AppendTransformedSpriteVertex(f32 u, f32 v, f32 tex_u, f32 tex_v);
void *K22_FASTCALL  Acknex_BmapDispatch_BmapPreload(void *bmap, s32 unused_flags);
void                Acknex_BuildRotationMatrix3x3FromEulerDeg(const K22Vec3f *angles_deg, K22Mat3x3 *out_mat);
s32                 Acknex_ClipPolygonVerticesAgainstPlane(s32 vert_count, const K22Plane *plane);
void                CMath_TransformVectorToViewSpace(const K22Vec3f *world_vec, K22Vec3f *view_vec);
void                CMath_VecNormalize(K22Vec3f *vec);
void                CMath_VecScale(const K22Vec3f *src, K22Vec3f *dst, f32 scale);
f32                 CMath_GetRandomSignedAngleDeg(f32 angle_deg);
f32                 CMath_MathCos(f32 angle_rad);
f32                 CMath_MathSin(f32 angle_rad);
K22Mat4x4          *CRenderEngine_BuildWorldMatrixFromPosAnglesScale(
    const K22Vec3f *pos,
    const K22Vec3f *angles,
    const K22Vec3f *scale,
    s32 unused_flags);

/* Module functions (2) */
void CRenderEngine_OrientClipAndRenderSpriteEntity(void);
void CRenderEngine_RenderPanoramicSkyBackdrop(K22SkyOpsBmap *bmap, s32 alpha);

#endif /* K22_RENDER_SKY_FOG_OPS_H */
