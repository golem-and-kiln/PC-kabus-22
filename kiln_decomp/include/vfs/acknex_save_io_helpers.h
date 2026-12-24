#ifndef K22_VFS_ACKNEX_SAVE_IO_HELPERS_H
#define K22_VFS_ACKNEX_SAVE_IO_HELPERS_H

/* =========================================================================
 * Kabus 22 System Font/Sprite Init, Entity/Bmap Preload & WMB Lump Loaders
 * ========================================================================= */

#include "engine_globals.h"
#include "vfs/asset_strings.h"

#ifndef K22_FASTCALL
#if defined(__i386__) || defined(_M_IX86)
#define K22_FASTCALL __fastcall
#else
#define K22_FASTCALL
#endif
#endif

#define BMAP_MAX_TEX_TILES          8
#define BMAP_FLAG_ALPHA             0x00000100U
#define BMAP_FLAG_LOADED            0x00002000U
#define BMAP_FLAG_DDS               0x01000000U

#define ENT_PRELOAD_OK              0x00000400U
#define ENT_INTERNAL_MIP_FLAG       0x00001000U

#define TEXDESC_FLAG_UPLOADED       0x00000010U
#define TEX_ALLOC_ALPHA             0x00000020U
#define TEX_ALLOC_RENDERTARGET      0x00000200U
#define TEX_ALLOC_BMAP_BASE         0x00200000U
#define TEX_ALLOC_BMAP_DDS          0x01200000U

#define WMB_VERSION_32BIT_LUMPS     3
#define WMB_VERTEX_LUMP_ALIGN_MASK  0x0FU
#define WMB_ERR_BAD_LUMP_SIZE       0x044D
#define BMAP_ERR_TOO_MANY_TILES     0x0459
#define WMB_SURFACE_POLY_MARK       0x00080000U

#pragma pack(push, 4)

typedef struct K22Bmap {
    AcknexTypesBMAP   base;
    void  *d3dtex_extra[BMAP_MAX_TEX_TILES - 1];
    u32    pad_0x44[6];
    s32    ref_count;
} K22Bmap;

typedef struct AcknexSaveIoK22Font {
    AcknexTypesC_LINK  link;
    K22Bmap bmap;
    s32     char_dx;
    s32     char_dy;
    s32     char_num;
    s32     chars_per_line;
    char    type_name[64];
} AcknexSaveIoK22Font;

typedef struct K22SpriteData {
    u8       pad_0x00[0x0C];
    s32      frame_count;
    K22Bmap *frames[1];
} K22SpriteData;

typedef struct K22ModelData {
    u8  pad_0x00[0x20];
    s32 skin_offset;
} K22ModelData;

typedef struct K22Entity {
    AcknexTypesENTITY            base;
    u8                pad_0x258[0x230];
    K22AssetResource *asset;
    u8                pad_0x48C[0xF8];
    u32               internal_flags;
} K22Entity;

typedef struct K22TexDesc {
    void *d3d_texture;
    u8    pad_0x04[0x20];
    u32   flags;
} K22TexDesc;

typedef struct K22WmbLump {
    s32 offset;
    u32 size;
} K22WmbLump;

typedef struct K22WmbSurface {
    u8  pad_0x00[0x10];
    u32 flags;
    u8  pad_0x14[0x38];
} K22WmbSurface;

typedef struct K22WmbPolyVertex {
    s32 vert_index;
    s32 pad_0x04;
    s32 u;
    s32 v;
} K22WmbPolyVertex;

typedef struct K22WmbLevel {
    u8                pad_0x00[0x2C];
    u32               vertex_count;
    u8                pad_0x30[0x30];
    K22WmbSurface    *surfaces;
    u8                pad_0x64[0x08];
    s32               poly_vert_count;
    K22WmbPolyVertex *poly_verts;
    s32               poly_index_count;
    K22WmbSurface   **poly_surfaces;
    u8                pad_0x7C[0x2C];
    K22WmbPolyVertex *poly_verts_dup1;
    u32               mesh_vertex_count;
    u8                pad_0xB0[0x24];
    K22WmbPolyVertex *poly_verts_dup2;
    u32               hull_vertex_count;
    u8                pad_0xDC[0x70];
} K22WmbLevel;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22Bmap) == 0x60, "K22Bmap must be 0x60 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22Bmap, ref_count) == 0x5C, "K22Bmap.ref_count mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(AcknexSaveIoK22Font) == 0xBC, "K22Font must be 0xBC bytes");
K22_ASSERT_X86_LAYOUT(offsetof(AcknexSaveIoK22Font, bmap) == 0x0C, "K22Font.bmap mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22Entity, asset) == 0x488, "K22Entity.asset mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22Entity, internal_flags) == 0x584, "K22Entity.internal_flags mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbSurface) == 0x4C, "K22WmbSurface must be 0x4C bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbPolyVertex) == 0x10, "K22WmbPolyVertex must be 0x10 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22WmbLevel) == 0x14C, "K22WmbLevel must be 0x14C bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbLevel, surfaces) == 0x60, "K22WmbLevel.surfaces mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbLevel, poly_verts) == 0x70, "K22WmbLevel.poly_verts mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbLevel, poly_surfaces) == 0x78, "K22WmbLevel.poly_surfaces mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbLevel, poly_verts_dup1) == 0xA8, "K22WmbLevel.poly_verts_dup1 mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22WmbLevel, poly_verts_dup2) == 0xD4, "K22WmbLevel.poly_verts_dup2 mismatch");

/* Embedded 192x72 system font PCX buffer pointer at VA 0x00627310 */
extern const u8 *g_system_font_pcx_data;

u8   *Acknex_Thunk_FileLoadImpl(const char *filename, u32 *out_size);
void  Acknex_LoadSystemFontAndSprite(void);
u32   Acknex_EntPreloadImpl(AcknexTypesENTITY *entity);
void  Acknex_LoadWmbPolyIndexLump(const K22WmbLump *lump);
void  Acknex_LoadWmbVertexLump(const K22WmbLump *lump);
void *K22_FASTCALL Acknex_BmapDispatch_BmapPreload(AcknexTypesBMAP *bmap, s32 unused_flags);

/* Cross-module declarations used by acknex_save_io_helpers */
K22Bmap *Acknex_BmapCreateImpl(
    const char *filename,
    const char *name,
    s32 crop_x,
    s32 crop_y,
    s32 crop_w,
    s32 crop_h,
    s32 create_mode
);
AcknexSaveIoK22Font *Acknex_CreateBitmapFontAsset(
    const char *filename,
    const char *name,
    s32 char_dx,
    s32 char_dy
);
void CAssetLoader_UploadSpriteFrameTextureToD3D(K22AssetResource *asset, K22Bmap *bmap);
void CAssetLoader_UploadModelSkinTexturesToD3D(K22AssetResource *asset, u32 mip_flags);
void *CRenderEngine_AllocLevelMemory(u32 size_bytes);
void CRenderEngine_AllocManagedTextureAndTrackBytes(
    void **tex_slot_out,
    const void *pixels,
    s32 width,
    s32 height,
    s32 bpp,
    s32 pitch_width,
    u32 tex_flags
);
K22TexDesc *CRenderEngine_EnsureBmapD3DTextureAndAlpha(K22TexDesc *tex_desc, s32 alpha_mode);

#endif /* K22_VFS_ACKNEX_SAVE_IO_HELPERS_H */
