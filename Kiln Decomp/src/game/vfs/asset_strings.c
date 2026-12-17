/* Asset identifier string helpers, memory stream reader, 16-bit pixel conversion, and extension dispatch. */

#include "vfs/asset_strings.h"
#include <stdlib.h>
#include <string.h>

#define RGB565_BYTE_SHIFT         3U
#define RGB565_LOW_SHIFT          2U
#define RGB565_MID_SHIFT          3U
#define RGB565_FINAL_SHIFT        5U
#define RGB565_MID_BYTE_MASK      0xFF00U
#define RGB565_HIGH_WORD_MASK     0xFFFF0000U
#define ASSET_WARN_ERR_CODE       0x0515

/* Replaces characters below '@' with ASCII spaces in-place. */
void CAssetLoader_ReplaceNonAlphaWithSpace(char *str)
{
    while (*str != '\0') {
        if ((s8)*str < '@') {
            *str = ' ';
        }
        str += 1;
    }
}

/* Copies at most (max_len - 1) bytes from src to dst and always NUL-terminates dst. */
void CAssetLoader_CopyStringBounded(char *dst, const char *src, s32 max_len)
{
    char current = *src;

    if (current != '\0') {
        do {
            max_len -= 1;
            if (max_len == 0) {
                break;
            }
            *dst = current;
            src += 1;
            dst += 1;
            current = *src;
        } while (current != '\0');
    }
    *dst = '\0';
}

/* Converts a 24/32-bit pixel at src_rgb into packed 16-bit RGB565. */
void CAssetLoader_ConvertRgb888ToRgb565(u16 *dst_rgb565, const void *src_rgb)
{
    u32 pixel;
    u32 shifted;
    u8  low_byte;
    u16 mid_word;
    u32 combined;

    memcpy(&pixel, src_rgb, sizeof(pixel));
    shifted = pixel >> RGB565_BYTE_SHIFT;
    low_byte = (u8)((shifted & 0xFFU) << RGB565_LOW_SHIFT);
    mid_word = (u16)((((shifted & RGB565_MID_BYTE_MASK) | (u32)low_byte) << RGB565_MID_SHIFT) & 0xFFFFU);
    combined = (shifted & RGB565_HIGH_WORD_MASK) | (u32)mid_word;
    *dst_rgb565 = (u16)(combined >> RGB565_FINAL_SHIFT);
}

/* Reads byte_count bytes from an in-memory stream, returning 0 on bounds overrun. */
u32 CAssetLoader_MemoryStreamReadBytes(K22MemoryStream *stream, void *dst, u32 byte_count)
{
    const u8 *next_cursor = stream->cursor + byte_count;

    if (next_cursor > stream->end) {
        return 0U;
    }
    memcpy(dst, stream->cursor, byte_count);
    stream->cursor = next_cursor;
    return byte_count;
}

/* Copies filename into the shared 32-byte scratch buffer and replaces its first '.' with '_'. */
char *CAssetLoader_FormatAssetIdentifierReplaceDotWithUnderscore(const char *filename)
{
    const char *dot = strchr(filename, '.');
    char *scratch = (char *)(void *)&g_vfs_state_23;

    if (dot == NULL) {
        return NULL;
    }
    CAssetLoader_CopyStringBounded(scratch, filename, ASSET_NAME_MAX_LEN);
    scratch[(ptrdiff_t)(dot - filename)] = '_';
    return scratch;
}

/* Converts an 8-bit paletted or 24/32-bit truecolor bitmap buffer in-place to 16-bit RGB565. */
u32 CAssetLoader_ConvertBitmapTo16BitFormat(
    u8 **pixels_io,
    s32 *out_byte_size,
    const u8 *palette_direct,
    u8 **palette_ptr_io,
    s32 width,
    s32 height,
    s32 *bytes_pp_io
)
{
    s32 pixel_count;
    s32 src_bpp;
    u8 *dst_buf;
    u16 *dst_cursor;

    if (pixels_io == NULL || *pixels_io == NULL ||
        width == 0 || height == 0 || bytes_pp_io == NULL) {
        return 0U;
    }
    if (*bytes_pp_io == 2) {
        return 1U;
    }

    pixel_count = width * height;
    src_bpp = *bytes_pp_io;
    dst_buf = *pixels_io;
    if (src_bpp < 2) {
        dst_buf = (u8 *)malloc((size_t)pixel_count * 2U);
        if (dst_buf == NULL) {
            return 0U;
        }
    }

    dst_cursor = (u16 *)dst_buf;
    if (src_bpp == 1) {
        const u8 *palette = (palette_ptr_io != NULL) ? *palette_ptr_io : palette_direct;
        const u8 *src_index = *pixels_io;
        s32 remaining = pixel_count;

        while (remaining > 0) {
            CAssetLoader_ConvertPaletteEntryToRgb565(dst_cursor, *src_index, palette);
            dst_cursor += 1;
            src_index += 1;
            remaining -= 1;
        }
    } else if (src_bpp == 3 || src_bpp == 4) {
        const u8 *src_pixel = *pixels_io;
        s32 remaining = pixel_count;

        while (remaining > 0) {
            CAssetLoader_ConvertRgb888ToRgb565(dst_cursor, src_pixel);
            dst_cursor += 1;
            src_pixel += src_bpp;
            remaining -= 1;
        }
    } else {
        if (dst_buf != NULL && *pixels_io != dst_buf) {
            free(dst_buf);
        }
        return 0U;
    }

    if (*pixels_io != dst_buf) {
        free(*pixels_io);
        *pixels_io = dst_buf;
    }
    if (palette_ptr_io != NULL) {
        free(*palette_ptr_io);
        *palette_ptr_io = NULL;
    }

    *bytes_pp_io = 2;
    if (out_byte_size != NULL) {
        *out_byte_size = pixel_count * 2;
    }
    return 1U;
}

/* Loads a level, model, terrain, or sprite asset into asset according to its extension. */
K22AssetResource *CAssetLoader_LoadEntityAssetByExtension(
    K22AssetResource *asset,
    const char *filename,
    u32 load_flags
)
{
    u32 file_size = 0U;
    u8 *file_data;

    if ((asset->flags & ASSET_FLAG_NEEDS_LOAD) == 0U) {
        return asset;
    }

    *(u8 *)(void *)&g_vfs_state_2 = ((load_flags & ASSET_LOAD_WARN_MASK) != 0U) ? 1U : 0U;
    *(u8 *)(void *)&g_vfs_state_1 = (u8)((load_flags >> 4U) & 1U);
    g_ren_state_627 = (u32)(uintptr_t)asset;
    *(u8 *)(void *)&g_ent_state_103 = (u8)((load_flags >> 2U) & 1U);

    if (*filename == '*') {
        CAssetLoader_LoadSpriteFramesFromImage(asset, (const u8 *)filename, 3);
        asset->flags &= ~ASSET_FLAG_NEEDS_LOAD;
        return asset;
    }

    if (((load_flags >> 2U) & 1U) != 0U && strstr(asset->name, ".WMB") == NULL) {
        CAssetLoader_ConstructEmptyWmbLevel(asset, filename);
        asset->flags &= ~ASSET_FLAG_NEEDS_LOAD;
        return asset;
    }

    file_data = Acknex_FileLoadImpl(filename, &file_size, NULL, 0);
    if (file_data == NULL) {
        u32 prev_missing = g_vfs_state_11;

        g_vfs_state_11 += 1U;
        if (prev_missing == 0U &&
            *(u8 *)(void *)&g_vfs_state_2 != 0U &&
            *g_ack_warn_level >= ACK_VAR_FROM_INT(1)) {
            Acknex_ErrorDispatch_Error(ASSET_WARN_ERR_CODE, asset->name, 0);
        }
        return NULL;
    }

    if (strstr(asset->name, ".WMB") != NULL) {
        CAssetLoader_LoadWmbLevelBspFile(asset, file_data);
    } else if (strstr(asset->name, ".MDL") != NULL) {
        CAssetLoader_LoadMdlOrHmpModelAsset(asset, file_data, load_flags);
    } else if (strstr(asset->name, ".HMP") != NULL) {
        CAssetLoader_LoadMdlOrHmpModelAsset(asset, file_data, load_flags | ASSET_LOAD_HMP_FLAG);
    } else {
        s32 image_format = -1;

        if (strstr(asset->name, ".BMP") != NULL) {
            image_format = 1;
        } else if (strstr(asset->name, ".PCX") != NULL) {
            image_format = 0;
        } else if (strstr(asset->name, ".TGA") != NULL) {
            image_format = 2;
        }

        if (image_format < 0) {
            if (file_size != 0U) {
                Acknex_StrForNumImpl(file_data);
            }
            return NULL;
        }
        CAssetLoader_LoadSpriteFramesFromImage(asset, file_data, image_format);
    }

    if (file_size != 0U) {
        Acknex_StrForNumImpl(file_data);
    }
    asset->flags &= ~ASSET_FLAG_NEEDS_LOAD;
    return asset;
}
