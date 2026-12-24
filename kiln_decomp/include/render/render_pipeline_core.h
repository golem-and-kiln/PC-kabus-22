#ifndef K22_RENDER_RENDER_PIPELINE_CORE_H
#define K22_RENDER_RENDER_PIPELINE_CORE_H

/* =========================================================================
 * Core Render Pipeline Buffers, State Hooks, Entity Visual Defaults & LOD
 * ========================================================================= */

#include "engine_globals.h"
#include "app/d3d9_device_core.h"

#if defined(__i386__) || defined(_M_IX86)
#define K22_FASTCALL __fastcall
#else
#define K22_FASTCALL
#endif

/* Direct3D 9 primitive, FVF & font/entity default constants */
#define K22_D3DPT_TRIANGLELIST            4U
#define K22_D3DPT_TRIANGLESTRIP           5U
#define K22_D3DFVF_PARTICLE_VERTEX        0x2C4U
#define K22_DYNAMIC_VERTEX_STRIDE         0x28U

#define K22_FONT_TRUETYPE_CPL             (-1)
#define K22_PANEL_DEFAULT_ALPHA           ACK_VAR_FROM_INT(50)
#define K22_PANEL_DEFAULT_SCALE           ACK_VAR_FROM_INT(1)
#define K22_PANEL_DEFAULT_COLOR           ACK_VAR_FROM_INT(255)
#define K22_PANEL_PREV_COORD_UNSET        0x7FFFFFFF

#define K22_ENT_SLOT_AMBIENT_DEFAULT      0x32U
#define K22_ENT_SLOT_ALPHA_DEFAULT        0x80U
#define K22_ENT_SLOT_ALBEDO_DEFAULT       0x32U
#define K22_ENT_SLOT_BLUE_DEFAULT         0x7FU
#define K22_ENT_SLOT_FLAGS_DEFAULT        0x60U
#define K22_ENT_PHASE_RAND_SCALE          0.1

#define K22_ENUM_DEFAULT_WIDTH            640U
#define K22_ENUM_DEFAULT_HEIGHT           480U
#define K22_ENUM_DEFAULT_COLOR_BITS       5U
#define K22_ENUM_DEFAULT_DEPTH_BITS       15U

#define K22_DEPTH_NEAR_CLIP_THRESHOLD     0.075
#define K22_DEPTH_SCALE_HIGH              0.2875f
#define K22_DEPTH_BIAS_HIGH               0.5f
#define K22_DEPTH_SCALE_LOW               1.0f
#define K22_DEPTH_BIAS_LOW                10.0f

#define K22_BYTE_FLAG_SET                 1U
#define K22_BYTE_FLAG_CLEAR               0U

/* Minimal COM interfaces used by render_pipeline_core */
typedef struct K22RenderD3dDevice9 K22RenderD3dDevice9;
typedef struct K22RenderD3dDevice9Vtbl {
    void *pad_0x0000[83];
    s32  (K22_COM_CALL *DrawPrimitiveUP)(
        K22RenderD3dDevice9 *self,
        u32 prim_type,
        u32 prim_count,
        const void *vert_data,
        u32 vert_stride);
    void *pad_0x0150[5];
    s32  (K22_COM_CALL *SetFVF)(K22RenderD3dDevice9 *self, u32 fvf);
} K22RenderD3dDevice9Vtbl;
struct K22RenderD3dDevice9 {
    const K22RenderD3dDevice9Vtbl *lpVtbl;
};

typedef struct K22RenderD3dxFont K22RenderD3dxFont;
typedef struct K22RenderD3dxFontVtbl {
    void *pad_0x0000[16];
    s32  (K22_COM_CALL *OnLostDevice)(K22RenderD3dxFont *self);
    s32  (K22_COM_CALL *OnResetDevice)(K22RenderD3dxFont *self);
} K22RenderD3dxFontVtbl;
struct K22RenderD3dxFont {
    const K22RenderD3dxFontVtbl *lpVtbl;
};

typedef struct K22RenderD3dxEffect K22RenderD3dxEffect;
typedef struct K22RenderD3dxEffectVtbl {
    void *pad_0x0000[71];
    s32  (K22_COM_CALL *OnLostDevice)(K22RenderD3dxEffect *self);
    s32  (K22_COM_CALL *OnResetDevice)(K22RenderD3dxEffect *self);
} K22RenderD3dxEffectVtbl;
struct K22RenderD3dxEffect {
    const K22RenderD3dxEffectVtbl *lpVtbl;
};

#pragma pack(push, 4)

typedef struct K22RenderFont {
    AcknexTypesC_LINK link;
    AcknexTypesBMAP   bmap;
    u8     pad_0x0034[0x38];
    s32    dx;
    s32    dy;
    s32    num;
    s32    cpl;
} K22RenderFont;

typedef struct K22RenderMaterialNode {
    AcknexTypesC_LINK                       link;
    u8                           pad_0x000C[0x160];
    K22RenderD3dxEffect         *effect;
} K22RenderMaterialNode;

typedef struct K22RenderPanel {
    AcknexTypesPANEL base;
    u32   reserved_48;
    var   prev_pos_x;
    var   prev_pos_y;
    u32   reserved_54[9];
} K22RenderPanel;

typedef struct K22EntityRenderSlot {
    u8       pad_0x0000[0x20];
    K22Vec3f scale;
    u8       pad_0x002C[0x89];
    u8       ambient_byte;
    u8       alpha_byte;
    u8       albedo_byte;
    u8       pad_0x00B8[4];
    u16      color_blue;
    u16      color_green;
    u16      color_red;
    u16      light_extra;
    u8       pad_0x00C4[0x34];
    u32      internal_flags;
    f32      phase_offset;
} K22EntityRenderSlot;

typedef struct K22BspSurfaceMatSlot {
    u8        pad_0x0000[0x5C];
    AcknexTypesMATERIAL *material;
} K22BspSurfaceMatSlot;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22RenderD3dDevice9Vtbl, DrawPrimitiveUP) == 0x14C, "DrawPrimitiveUP vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderD3dDevice9Vtbl, SetFVF) == 0x164, "SetFVF vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderD3dxFontVtbl, OnLostDevice) == 0x40, "Font OnLostDevice vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderD3dxFontVtbl, OnResetDevice) == 0x44, "Font OnResetDevice vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderD3dxEffectVtbl, OnLostDevice) == 0x11C, "Effect OnLostDevice vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderD3dxEffectVtbl, OnResetDevice) == 0x120, "Effect OnResetDevice vtbl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderFont, bmap) == 0x0C, "K22RenderFont.bmap mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderFont, cpl) == 0x78, "K22RenderFont.cpl mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderMaterialNode, effect) == 0x16C, "K22RenderMaterialNode.effect mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22RenderPanel) == 0x78, "K22RenderPanel must be 0x78 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderPanel, prev_pos_x) == 0x4C, "K22RenderPanel.prev_pos_x mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22RenderPanel, prev_pos_y) == 0x50, "K22RenderPanel.prev_pos_y mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityRenderSlot, scale) == 0x20, "K22EntityRenderSlot.scale mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityRenderSlot, ambient_byte) == 0xB5, "K22EntityRenderSlot.ambient_byte mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityRenderSlot, color_blue) == 0xBC, "K22EntityRenderSlot.color_blue mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityRenderSlot, internal_flags) == 0xF8, "K22EntityRenderSlot.internal_flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22EntityRenderSlot, phase_offset) == 0xFC, "K22EntityRenderSlot.phase_offset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22BspSurfaceMatSlot, material) == 0x5C, "K22BspSurfaceMatSlot.material mismatch");

/* Cross-module globals declared in render/view_render.h (present in symbol_addrs.txt) */
extern s32 g_stat_skin_tex_bytes;
extern s32 g_stat_shadow_tex_bytes;
extern s32 g_stat_surface_tex_bytes;

/* Module functions (18) */
s32       CRenderEngine_GetDynamicBufferSize(void);
void      CRenderEngine_ResetRenderCounters(void);
AcknexTypesMATERIAL *K22_FASTCALL CRenderEngine_NullRenderStateHook(const K22BspSurfaceMatSlot *surface, AcknexTypesMATERIAL *fallback_mat);
void      K22_FASTCALL CRenderEngine_DrawDynamicTriangleStrip(s32 vertex_count, u32 vertex_stride);
void      CRenderEngine_BroadcastDeviceLost(void);
void      CRenderEngine_BroadcastDeviceReset(void);
void      CRenderEngine_ResetRenderTargetParams(void *render_slot);
void      CRenderEngine_FlushDrawPrimitiveUP(void);
void      K22_COM_CALL CRenderEngine_InvokeCallbackNTimes(
    void *array_base,
    u32 elem_stride,
    s32 count,
    void (K22_THISCALL *elem_fn)(void *));
void      CRenderEngine_InitRenderTargetSize640x480(K22D3DEnumeration *enumeration);
void      CRenderEngine_BroadcastDeviceStateChange(s32 state);
void      CRenderEngine_InitializeDefaultRenderParams(K22RenderPanel *panel);
void      CRenderEngine_ResetDynamicBufferPosition(s32 buffer_pos);
u32       K22_THISCALL CRenderEngine_SelectLodIndex(const f32 *lod_thresholds, f32 distance);
void      CRenderEngine_FlushPrimitiveBatchIfFull(void);
void      CRenderEngine_FreeTempMemory(s32 target_offset);
void      CRenderEngine_InitEntityVisualProperties(void *render_slot);
void      K22_COM_CALL CRenderEngine_ComputeDepthScaleCoefficients(f32 depth_arg);

#endif /* K22_RENDER_RENDER_PIPELINE_CORE_H */
