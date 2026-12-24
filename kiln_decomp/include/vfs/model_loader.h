#ifndef K22_VFS_MODEL_LOADER_H
#define K22_VFS_MODEL_LOADER_H

/* =========================================================================
 * Kabus 22 MDL / HMP / Sprite Model Asset Loader & Skin Uploader
 * ========================================================================= */

#include "engine_globals.h"

/* Asset descriptor flags (K22AssetDesc.flags) */
#define K22_ASSET_FLAG_NO_MIP         0x00000002U
#define K22_ASSET_FLAG_ALPHA_CHANNEL  0x00000004U
#define K22_ASSET_FLAG_WMB            0x00000010U
#define K22_ASSET_FLAG_MODEL          0x00000020U
#define K22_ASSET_FLAG_SPRITE         0x00000040U
#define K22_ASSET_FLAG_TERRAIN        0x00000080U
#define K22_ASSET_FLAG_FROM_BMAP      0x00000200U

/* LoadMdlOrHmpModelAsset mode flags */
#define K22_LOAD_MODE_TERRAIN         0x00000008U

/* Skin / Sprite bitmap flags (K22ModelBmap.flags) */
#define K22_BMAP_FLAG_ALPHA           0x00000100U
#define K22_BMAP_FLAG_COMPRESSED_DDS  0x00000400U
#define K22_BMAP_FLAG_MANAGED_TEX     0x00002000U

/* Texture upload flags passed to CRenderEngine_AllocManagedTextureAndTrackBytes */
#define K22_TEX_UPLOAD_ALPHA          0x00000020U
#define K22_TEX_UPLOAD_COMPRESSED     0x00000043U
#define K22_TEX_UPLOAD_MIPMAP         0x00000080U
#define K22_TEX_UPLOAD_NO_ALPHA       0x00000200U
#define K22_TEX_UPLOAD_NO_MIP         0x00200000U

/* Sky entity flags2 (ENTITY.flags2) */
#define K22_SKY_CUBE_FLAGS2           0x00130000U
#define K22_SKY_DOME_FLAGS2           0x00070000U

/* MDL7 skin format & encoding masks */
#define K22_MDL_SKIN_FMT_MASK         0x00000007U
#define K22_MDL_SKIN_DDS_FLAG         0x00000008U
#define K22_MDL7_SKIN_INVALID_MASK    0x000000C0U

/* Asset limits & constants */
#define K22_MAX_MODEL_VERTS           0x00010000
#define K22_MAX_MODEL_UV_ENTRIES      0x00010000
#define K22_MAX_MODEL_FRAMES          0x00001000
#define K22_MAX_MODEL_SKINS           0x00000100
#define K22_MAX_MODEL_BONES           0x00000400
#define K22_MAX_SKIN_VERTS_LEGACY     0x00008000
#define K22_MAX_NORMAL_INDEX          0x00A1U
#define K22_FRAME_NAME_LEN            16
#define K22_UV_HASH_CLEAR_DWORDS      0x00040000U
#define K22_MODEL_BOUNDS_INIT         1000000.0f
#define K22_HMP_HEIGHT_SCALE_MAX      65535.0f

#define K22_ERR_BAD_MODEL_DATA        0x0516
#define K22_ERR_BAD_TERRAIN_GRID      0x051B
#define K22_ERR_TOO_MANY_TRIS         0x051C

#pragma pack(push, 4)

typedef struct K22ModelBmap {
    u32   id_or_invalid;
    u32   pad_0x0004;
    void *owner_asset;
    s32   width;
    s32   height;
    s32   bytespp;
    void *ptr;
    u8   *pixels;
    u32   flags;
    void *d3dtex;
    u8    pad_0x0028[0x38];
} K22ModelBmap;

typedef struct K22InlineImageHeader {
    u8  pad_0x0000[0x10];
    s32 width;
    s32 height;
    s32 bytespp;
    u8  pad_0x001c[0x44];
    u8  pixels[1];
} K22InlineImageHeader;

typedef struct K22SpriteSet {
    s32           asset_type;
    s32           frame_width;
    s32           frame_height;
    s32           frame_count;
    K22ModelBmap *frames[1];
} K22SpriteSet;

typedef struct K22AssetDesc {
    char  name[32];
    u32   flags;
    u8    pad_0x0024[0x0C];
    void *data;
    s32   num_frames;
    f32   min_x;
    f32   min_y;
    f32   min_z;
    f32   max_x;
    f32   max_y;
    f32   max_z;
} K22AssetDesc;

typedef struct K22ModelVertex {
    f32 x;
    f32 y;
    f32 z;
    u16 normal_idx;
    u16 bone_idx;
    f32 nx;
    f32 ny;
    f32 nz;
    u32 pad_0x001c;
} K22ModelVertex;

typedef struct K22ModelBoneTransform {
    s32 bone_index;
    f32 matrix[16];
} K22ModelBoneTransform;

typedef struct K22ModelAnimFrame {
    s32            next_offset;
    s32            bone_count;
    s32            pose_id;
    f32            min_x;
    f32            min_y;
    f32            min_z;
    f32            max_x;
    f32            max_y;
    f32            max_z;
    char           name[16];
    s32            pad_0x0034;
    K22ModelVertex verts[1];
} K22ModelAnimFrame;

typedef struct K22ModelTri {
    u16 vert_indices[3];
    u16 pad_0x0006;
    f32 u[3];
    f32 v[3];
} K22ModelTri;

typedef struct K22ModelUvEntry {
    f32 u;
    f32 v;
    u32 next_dup_idx;
    u32 tri_corner_tag;
} K22ModelUvEntry;

typedef struct K22ModelBone {
    s32  parent_index;
    f32  x;
    f32  y;
    s32  flags;
    char name[20];
} K22ModelBone;

typedef struct K22ModelMetrics {
    s32 pad_0x0000[2];
    f32 scale[3];
    f32 origin[3];
    f32 radius;
    s32 skin_width;
    s32 skin_height;
    f32 pad_0x002c;
    s32 num_skins;
    s32 primary_skin_width;
    s32 primary_skin_height;
    s32 num_verts;
    s32 num_tris;
    s32 num_frames;
    u8  pad_0x0048[12];
} K22ModelMetrics;

typedef struct ModelLoaderK22ModelData {
    s32             metrics_offset;
    s32             first_frame_offset;
    s32             num_frames;
    s32             second_frame_offset;
    s32             first_bone_frame_offset;
    s32             num_bone_frames;
    s32             bones_offset;
    s32             num_bones;
    s32             skins_offset;
    s32             num_skins;
    s32             terrain_verts_x;
    s32             terrain_verts_y;
    s32             num_uv_verts;
    s32             tris_offset;
    s32             reserved_0x0038;
    u16            *uv_remap_indices;
    u16            *orig_indices;
    K22ModelUvEntry *uv_entries;
    u8              pad_0x0048[8];
    K22ModelMetrics info;
} ModelLoaderK22ModelData;

typedef struct K22MdlFileHeader {
    char magic[4];
    s32  version;
    f32  scale[3];
    f32  origin[3];
    f32  radius;
    f32  terrain_params[3];
    s32  num_skins;
    s32  skin_width;
    s32  skin_height;
    s32  num_verts;
    s32  num_tris;
    s32  num_frames;
    s32  num_texverts;
    s32  synctype;
    s32  flags;
} K22MdlFileHeader;

typedef struct K22Mdl8BitVertex {
    u8 x;
    u8 y;
    u8 z;
    u8 normal_idx;
} K22Mdl8BitVertex;

typedef struct K22Mdl16BitVertex {
    u16 x;
    u16 y;
    u16 z;
    u16 normal_idx;
} K22Mdl16BitVertex;

typedef struct K22HmpGridVertex {
    u16 z;
    u8  normal_idx;
    u8  pad_0x0003;
} K22HmpGridVertex;

typedef struct K22MdlLegacyTexVert {
    s32 onseam;
    s32 s;
    s32 t;
} K22MdlLegacyTexVert;

typedef struct K22MdlLegacyTri {
    s32 facesfront;
    s32 vert_indices[3];
} K22MdlLegacyTri;

typedef struct K22Mdl5TexCoord {
    s16 s;
    s16 t;
} K22Mdl5TexCoord;

typedef struct K22Mdl5Tri {
    u16 vert_indices[3];
    u16 uv_indices[3];
} K22Mdl5Tri;

typedef struct K22Mdl7Reader {
    u32 raw_state[15];
} K22Mdl7Reader;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22ModelBmap) == 0x60, "K22ModelBmap must be 0x60 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ModelBmap, pixels) == 0x1C, "K22ModelBmap.pixels mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ModelBmap, d3dtex) == 0x24, "K22ModelBmap.d3dtex mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AssetDesc, flags) == 0x20, "K22AssetDesc.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AssetDesc, data) == 0x30, "K22AssetDesc.data mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AssetDesc, max_z) == 0x4C, "K22AssetDesc.max_z mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22ModelVertex) == 0x20, "K22ModelVertex must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22ModelBoneTransform) == 0x44, "K22ModelBoneTransform must be 0x44 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ModelAnimFrame, verts) == 0x38, "K22ModelAnimFrame.verts mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22ModelTri) == 0x20, "K22ModelTri must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22ModelUvEntry) == 0x10, "K22ModelUvEntry must be 0x10 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22ModelBone) == 0x24, "K22ModelBone must be 0x24 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22ModelMetrics) == 0x54, "K22ModelMetrics must be 0x54 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(ModelLoaderK22ModelData) == 0xA4, "K22ModelData must be 0xA4 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22MdlFileHeader) == 0x54, "K22MdlFileHeader must be 0x54 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22Mdl7Reader) == 0x3C, "K22Mdl7Reader must be 0x3C bytes");

/* Module functions */
void        CAssetLoader_CreateSpriteFrameFromImage(K22ModelBmap **frame_out, s32 width, s32 height, s32 bytespp, u32 flags, const u8 *src_pixels, s32 src_stride);
void        CAssetLoader_LinkModelAnimationFrame(K22ModelAnimFrame *frame);
void        CAssetLoader_LoadSpriteFramesFromImage(K22AssetDesc *asset, const void *image_arg, s32 asset_type);
const u8   *CAssetLoader_DecompressMdl8BitVertexFrame(const u8 *frame_data, s32 vert_count);
const u8   *CAssetLoader_DecompressMdl16BitVertexFrame(const u8 *frame_data, s32 vert_count);
const u8   *CAssetLoader_BuildHmpTerrainGridVertices(const u8 *frame_data, s32 width_verts, s32 height_verts);
void        CAssetLoader_LoadMdlOrHmpModelAsset(K22AssetDesc *asset, const void *file_data, u32 load_flags);
K22ModelAnimFrame *CAssetLoader_AllocModelAnimationFrameBuffer(s32 vert_count);
void        CAssetLoader_UploadSpriteFrameTextureToD3D(K22AssetDesc *asset, K22ModelBmap *bmap);
const u8   *CAssetLoader_LoadModelSkinPixelBuffer(const u8 *src_pixels, K22ModelBmap *skin);
void        CAssetLoader_UploadModelSkinTexturesToD3D(K22AssetDesc *asset, s32 force_no_alpha_flag);
void        CAssetLoader_CreateSkyEntityFromLevelSkins(K22ModelBmap *sky_bmap);

/* Cross-module engine functions */
void   *CRenderEngine_AllocLevelMemory(u32 size_bytes);
s32     CRenderEngine_GetDynamicBufferSize(void);
void   *CRenderEngine_AllocRenderScratchBuffer(u32 size_bytes);
void    CRenderEngine_ComputeModelFrameVertexNormals(K22AssetDesc *asset, s32 frame_index);
void    CRenderEngine_AllocManagedTextureAndTrackBytes(void **d3dtex_out, const u8 *pixels, s32 width, s32 height, s32 bpp_bits, s32 unused_zero, u32 flags);
s32     CAcknexApp_RoundUpPowerOfTwo(s32 value);
u8     *CAssetLoader_LoadImageBufferFromPcxBmpTgaDds(const char *filename, s32 *width_out, s32 *height_out, s32 *bytespp_out, u32 *flags_out);
void    CAssetLoader_CopyImageScanlines(u8 *dst, const u8 *src, s32 row_bytes, s32 height, s32 src_stride);
void    CAssetLoader_CopyStringBounded(char *dst, const char *src, s32 max_bytes);
void    CAssetLoader_ReplaceNonAlphaWithSpace(char *str);
AcknexTypesENTITY *CWorldEntityMgr_CreateEntityFromModel(void *asset_desc, s32 is_local);

/* MDL7 reader static-library functions (quarantined in symbol_addrs.txt) */
void crt_proc_005b64e0(K22Mdl7Reader *reader);
s32  crt_proc_005b6580(K22Mdl7Reader *reader, const void *file_data);
u32  crt_proc_005b65d0(K22Mdl7Reader *reader);
u32  crt_proc_005b6630(K22Mdl7Reader *reader, s32 *num_bones_out, void **mesh_list_out, s32 *mesh_count_out, void **extra_a_out, void **extra_b_out);
u8   crt_proc_005b6680(K22Mdl7Reader *reader, s32 *parent_idx_out, f32 *x_out, f32 *y_out, s32 *flags_out, char *name_out);
u8   crt_proc_005b6730(K22Mdl7Reader *reader, u8 *mesh_type_out, u32 *mesh_hdr_out, char *mesh_name_out);
u32  crt_proc_005b67a0(K22Mdl7Reader *reader, s32 *num_skins_out, s32 *num_texverts_out, s32 *num_tris_out, s32 *num_verts_out, s32 *num_frames_out);
u8   crt_proc_005b67f0(K22Mdl7Reader *reader, u8 *skin_type_out, char *skin_name_out);
u8   crt_proc_005b6860(K22Mdl7Reader *reader, s32 *width_out, s32 *height_out, s32 *fmt_out, u8 *has_mips_out);
u8   crt_proc_005b6920(K22Mdl7Reader *reader, const u8 **mip0_out, const u8 **mip1_out, const u8 **mip2_out, const u8 **mip3_out);
u8   crt_proc_005b6a30(K22Mdl7Reader *reader, f32 *u_out, f32 *v_out);
u8   crt_proc_005b6a80(K22Mdl7Reader *reader, u32 *v0_out, u32 *v1_out, u32 *v2_out, s32 *uv0_out, s32 *uv1_out, s32 *uv2_out);
u8   crt_proc_005b6b10(K22Mdl7Reader *reader, f32 *x_out, f32 *y_out, f32 *z_out, u32 *bone_idx_out, u32 *normal_idx_out);
u8   crt_proc_005b6bb0(K22Mdl7Reader *reader, s32 *vert_delta_count_out, s32 *bone_count_out, char *frame_name_out);
u8   crt_proc_005b6c30(K22Mdl7Reader *reader, s32 *vert_idx_out, f32 *x_out, f32 *y_out, f32 *z_out, u32 *normal_idx_out);
u8   crt_proc_005b6ce0(K22Mdl7Reader *reader, s32 *bone_idx_out, f32 *matrix_out);

#endif /* K22_VFS_MODEL_LOADER_H */
