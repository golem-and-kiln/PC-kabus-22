#ifndef K22_VFS_ASSET_STRINGS_H
#define K22_VFS_ASSET_STRINGS_H

/* =========================================================================
 * Kabus 22 Asset Resource Strings, Memory Stream & Pixel Conversion Helpers
 * ========================================================================= */

#include "engine_globals.h"

#define ASSET_NAME_MAX_LEN         32
#define ASSET_FLAG_NEEDS_LOAD      0x00000001U
#define ASSET_FLAG_MODEL_MASK      0x000000A0U
#define ASSET_FLAG_SPRITE          0x00000040U
#define ASSET_LOAD_WARN_MASK       0x00000005U
#define ASSET_LOAD_HMP_FLAG        0x00000008U

#pragma pack(push, 4)

typedef struct K22MemoryStream {
    const u8 *base;
    const u8 *end;
    const u8 *cursor;
} K22MemoryStream;

typedef struct K22AssetResource {
    char  name[ASSET_NAME_MAX_LEN];
    u32   flags;
    u8    pad_0x24[0x0C];
    void *data;
} K22AssetResource;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22AssetResource, flags) == 0x20, "K22AssetResource.flags mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22AssetResource, data) == 0x30, "K22AssetResource.data mismatch");

void CAssetLoader_ReplaceNonAlphaWithSpace(char *str);
void CAssetLoader_CopyStringBounded(char *dst, const char *src, s32 max_len);
void CAssetLoader_ConvertRgb888ToRgb565(u16 *dst_rgb565, const void *src_rgb);
u32  CAssetLoader_MemoryStreamReadBytes(K22MemoryStream *stream, void *dst, u32 byte_count);
char *CAssetLoader_FormatAssetIdentifierReplaceDotWithUnderscore(const char *filename);
u32  CAssetLoader_ConvertBitmapTo16BitFormat(
    u8 **pixels_io,
    s32 *out_byte_size,
    const u8 *palette_direct,
    u8 **palette_ptr_io,
    s32 width,
    s32 height,
    s32 *bytes_pp_io
);
K22AssetResource *CAssetLoader_LoadEntityAssetByExtension(
    K22AssetResource *asset,
    const char *filename,
    u32 load_flags
);

/* Cross-module declarations used by asset_strings */
u8  *Acknex_FileLoadImpl(const char *filename, u32 *out_size, void *dst_buf, s32 report_error);
void CAssetLoader_ConvertPaletteEntryToRgb565(u16 *dst_rgb565, u8 palette_index, const u8 *palette);
void CAssetLoader_LoadSpriteFramesFromImage(K22AssetResource *asset, const u8 *image_data, s32 format_kind);
void CAssetLoader_LoadMdlOrHmpModelAsset(K22AssetResource *asset, const u8 *model_data, u32 load_flags);
void CAssetLoader_ConstructEmptyWmbLevel(K22AssetResource *asset, const char *filename);
void CAssetLoader_LoadWmbLevelBspFile(K22AssetResource *asset, const u8 *wmb_data);

#endif /* K22_VFS_ASSET_STRINGS_H */
