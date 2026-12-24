#ifndef K22_VFS_IMAGE_LOADER_H
#define K22_VFS_IMAGE_LOADER_H

/* =========================================================================
 * Kabus 22 PCX / BMP / TGA / DDS Image Decoders & Bitmap Region Loader
 * ========================================================================= */

#include "engine_globals.h"
#include "vfs/asset_strings.h"
#include "vfs/acknex_save_io_helpers.h"

#define PCX_MAGIC_BYTE             0x0AU
#define PCX_VERSION_3_0            0x05U
#define PCX_RLE_FLAG_MASK          0xC0U
#define PCX_RLE_COUNT_MASK         0x3FU
#define PCX_PALETTE_BYTES          0x300
#define PCX_PALETTE_COLORS         256

#define BMP_FILE_SIGNATURE         0x4D42U
#define BMP_MAX_INFO_SIZE          0x28U
#define BMP_PALETTE_BYTES          0x300
#define BMP_DEFAULT_PAL_COLORS     256

#define TGA_TYPE_UNCOMPRESSED_RGB  2U
#define TGA_TYPE_RLE_RGB           10U
#define TGA_RLE_COUNT_MASK         0x7FU
#define TGA_ARGB4444_HI_MASK       0xF0U

#define IMAGE_MAX_ALLOC_BYTES      0x20000000
#define IMAGE_ERR_BAD_TGA          0x045B
#define IMAGE_CACHE_NAME_LEN       32

#pragma pack(push, 1)

typedef struct K22PcxHeader {
    u8  manufacturer;
    u8  version;
    u8  encoding;
    u8  bits_per_pixel;
    u16 xmin;
    u16 ymin;
    u16 xmax;
    u16 ymax;
    u8  pad_0x0C[0x34];
    u8  reserved;
    u8  color_planes;
    u16 bytes_per_line;
    u8  pad_0x44[0x3C];
} K22PcxHeader;

typedef struct K22BmpFileHeader {
    u16 type;
    u32 size;
    u16 reserved1;
    u16 reserved2;
    u32 off_bits;
} K22BmpFileHeader;

typedef struct K22BmpInfoHeader {
    u32 size;
    s32 width;
    s32 height;
    u16 planes;
    u16 bit_count;
    u32 compression;
    u32 size_image;
    s32 x_pels_per_meter;
    s32 y_pels_per_meter;
    u32 clr_used;
    u32 clr_important;
} K22BmpInfoHeader;

typedef struct K22TgaHeaderState {
    u8        id_length;
    u8        color_map_type;
    u8        image_type;
    u8        pad_0x03;
    u16       color_map_origin;
    u16       color_map_length;
    u8        color_map_depth;
    u8        pad_0x09;
    u16       x_origin;
    u16       y_origin;
    u16       width;
    u16       height;
    u8        pixel_depth;
    u8        image_descriptor;
    const u8 *pixel_cursor;
} K22TgaHeaderState;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22PcxHeader) == 0x80, "K22PcxHeader must be 0x80 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22PcxHeader, color_planes) == 0x41, "K22PcxHeader.color_planes mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22PcxHeader, bytes_per_line) == 0x42, "K22PcxHeader.bytes_per_line mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22BmpFileHeader) == 0x0E, "K22BmpFileHeader must be 0x0E bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22BmpInfoHeader) == 0x28, "K22BmpInfoHeader must be 0x28 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22TgaHeaderState, pixel_cursor) == 0x14, "K22TgaHeaderState.pixel_cursor mismatch");

void CAssetLoader_ConvertPaletteEntryToRgb565(u16 *dst_rgb565, u8 palette_index, const u8 *palette);
void CAssetLoader_CopyImageScanlines(
    u8 *dst,
    const u8 *src,
    u32 row_bytes,
    s32 row_count,
    s32 src_stride
);
f32  CAssetLoader_ProjectVertexOntoTexVector(const f32 *vertex, const f32 *tex_vec);
u32  CAssetLoader_ParsePcxHeader(K22MemoryStream *stream, s32 *out_pixel_bytes, s32 *out_palette_bytes);
s32  CAssetLoader_ParseTgaHeader(const u8 *data, u32 *out_bytes_pp);
u32  CAssetLoader_DecodeBmpImageAndColorTable(
    K22MemoryStream *stream,
    u8 *out_pixels,
    u32 *out_pixel_bytes,
    u8 *out_palette,
    u32 *out_width,
    s32 *out_height,
    s32 *out_bytes_pp
);
u32  CAssetLoader_DecodePcxRleImageAndPalette(
    K22MemoryStream *stream,
    u8 *out_pixels,
    u32 *out_pixel_bytes,
    u8 *out_palette,
    u32 *out_width,
    s32 *out_height,
    s32 *out_bytes_pp
);
u32  CAssetLoader_DecodeTgaImage24Or32Bit(
    const u8 *src_buf,
    u8 *dst_pixels,
    u32 *out_width,
    u32 *out_height,
    s32 dst_bytes_pp
);
u32  CAssetLoader_CalculatePcxImageSize(const u8 *data, s32 data_size);
u32  CAssetLoader_DecodePcxImage(
    const u8 *data,
    s32 data_size,
    u8 *out_pixels,
    u32 *out_pixel_bytes,
    u8 *out_palette,
    u32 *out_width,
    s32 *out_height,
    s32 *out_bytes_pp
);
u32  CAssetLoader_ParseBmpHeader(K22MemoryStream *stream, s32 *out_pixel_bytes, s32 *out_palette_bytes);
u32  CAssetLoader_CalculateBmpImageSize(const u8 *data, s32 data_size);
u32  CAssetLoader_DecodeBmpImage(
    const u8 *data,
    s32 data_size,
    u8 *out_pixels,
    u32 *out_pixel_bytes,
    u8 *out_palette,
    u32 *out_width,
    s32 *out_height,
    s32 *out_bytes_pp
);
u8  *CAssetLoader_LoadImageBufferFromPcxBmpTgaDds(
    const char *filename,
    u32 *out_width,
    u32 *out_height,
    s32 *out_bytes_pp,
    u32 *out_flags
);
void CAssetLoader_LoadBmapRegionFromImageFile(
    AcknexTypesBMAP *bmap,
    const char *filename,
    s32 src_x,
    s32 src_y,
    s32 width,
    s32 height
);
void *CAssetLoader_CreateBmapFromResource(const char *filename);

/* Cross-module declarations used by image_loader */
void *Acknex_EngineAllocAligned(u32 size_bytes);
const char *Acknex_Thunk_strrchr(const char *str);
void  Acknex_BmapPurgeImpl(AcknexTypesBMAP *bmap);
void  Acknex_SendDebugLogNotification(void);
void *Acknex_ResolveSymbolObject(const char *name, u32 symbol_type, s32 report_missing);
void  CScriptCompiler_ReportScriptError(
    const char *msg,
    const char *arg1,
    const char *arg2,
    const char *arg3,
    const char *err_code
);

#endif /* K22_VFS_IMAGE_LOADER_H */
