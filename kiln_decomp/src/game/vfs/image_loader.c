/* PCX, BMP, TGA, and DDS image decoders, bitmap region extraction, and resource bitmap creation. */

#include "vfs/image_loader.h"
#include <stdlib.h>
#include <string.h>

#ifdef _MSC_VER
#define img_stricmp _stricmp
#else
#include <strings.h>
#define img_stricmp strcasecmp
#endif

static void init_memory_stream(K22MemoryStream *stream, const u8 *data, s32 data_size)
{
    stream->base = data;
    stream->cursor = data;
    stream->end = (data_size < 0)
        ? (const u8 *)(uintptr_t)0x7FFFFFFFU
        : (data + data_size);
}

static void parse_tga_header_fields(const u8 *data, K22TgaHeaderState *tga)
{
    tga->id_length = data[0];
    tga->color_map_type = data[1];
    tga->image_type = data[2];
    memcpy(&tga->color_map_origin, data + 3, sizeof(tga->color_map_origin));
    memcpy(&tga->color_map_length, data + 5, sizeof(tga->color_map_length));
    tga->color_map_depth = data[7];
    memcpy(&tga->x_origin, data + 8, sizeof(tga->x_origin));
    memcpy(&tga->y_origin, data + 10, sizeof(tga->y_origin));
    memcpy(&tga->width, data + 12, sizeof(tga->width));
    memcpy(&tga->height, data + 14, sizeof(tga->height));
    tga->pixel_depth = data[16];
    tga->image_descriptor = data[17];
    tga->pixel_cursor = data + 18;
}

static void write_tga_pixel(u8 **dst_io, s32 dst_bytes_pp, u8 blue, u8 green, u8 red, u8 alpha)
{
    u8 *dst = *dst_io;

    if (dst_bytes_pp == 2) {
        dst[0] = (u8)((green & TGA_ARGB4444_HI_MASK) | (blue >> 4U));
        dst[1] = (u8)((alpha & TGA_ARGB4444_HI_MASK) | (red >> 4U));
        *dst_io = dst + 2;
    } else {
        dst[0] = blue;
        dst[1] = green;
        dst[2] = red;
        if (dst_bytes_pp == 3) {
            *dst_io = dst + 3;
        } else {
            dst[3] = alpha;
            *dst_io = dst + 4;
        }
    }
}

/* Converts a 3-byte RGB palette entry at palette[palette_index * 3] into RGB565. */
void CAssetLoader_ConvertPaletteEntryToRgb565(u16 *dst_rgb565, u8 palette_index, const u8 *palette)
{
    u32 offset = (u32)palette_index * 3U;
    CAssetLoader_ConvertRgb888ToRgb565(dst_rgb565, palette + offset);
}

/* Copies row_count contiguous scanlines of row_bytes from src (with src_stride) to dst. */
void CAssetLoader_CopyImageScanlines(
    u8 *dst,
    const u8 *src,
    u32 row_bytes,
    s32 row_count,
    s32 src_stride
)
{
    s32 row;

    for (row = 0; row < row_count; ++row) {
        memcpy(dst, src, row_bytes);
        dst += row_bytes;
        src += src_stride;
    }
}

/* Computes dot(vertex, tex_vec.xyz) + tex_vec.w for surface texture/lightmap projection. */
f32 CAssetLoader_ProjectVertexOntoTexVector(const f32 *vertex, const f32 *tex_vec)
{
    f32 term_x = vertex[0] * tex_vec[0];
    f32 term_y = vertex[1] * tex_vec[1];
    f32 term_z = vertex[2] * tex_vec[2];
    f32 sum_xy = term_x + term_y;
    f32 sum_zw = term_z + tex_vec[3];

    return sum_xy + sum_zw;
}

/* Validates a 128-byte PCX header from stream and computes uncompressed pixel/palette byte counts. */
u32 CAssetLoader_ParsePcxHeader(K22MemoryStream *stream, s32 *out_pixel_bytes, s32 *out_palette_bytes)
{
    K22PcxHeader header;
    s32 width;
    s32 height;

    if (stream->cursor + sizeof(header) > stream->end) {
        return 0U;
    }

    memcpy(&header, stream->cursor, sizeof(header));
    stream->cursor += sizeof(header);

    if (header.manufacturer != PCX_MAGIC_BYTE ||
        header.version != PCX_VERSION_3_0 ||
        (header.encoding != 1U && header.encoding != 0U) ||
        header.bits_per_pixel != 8U) {
        return 0U;
    }
    if (header.encoding == 0U && header.color_planes != 1U) {
        return 0U;
    }
    if (header.color_planes != 1U && header.color_planes != 3U) {
        return 0U;
    }

    width = ((s32)header.xmax - (s32)header.xmin) + 1;
    if ((s32)header.bytes_per_line - width < 0) {
        return 0U;
    }

    if (out_pixel_bytes != NULL) {
        height = ((s32)header.ymax - (s32)header.ymin) + 1;
        *out_pixel_bytes = height * (s32)header.color_planes * width;
    }
    if (out_palette_bytes != NULL && header.color_planes == 1U) {
        *out_palette_bytes = PCX_PALETTE_BYTES;
    }
    return 1U;
}

/* Parses an 18-byte TGA header into global TGA state and returns pixel count (width * height). */
s32 CAssetLoader_ParseTgaHeader(const u8 *data, u32 *out_bytes_pp)
{
    K22TgaHeaderState *tga = (K22TgaHeaderState *)(void *)&g_vfs_state_12;

    parse_tga_header_fields(data, tga);
    *out_bytes_pp = (u32)(tga->pixel_depth >> 3U);
    return (s32)tga->height * (s32)tga->width;
}

/* Decodes an uncompressed 8-bit paletted or 24-bit BMP stream into top-down pixel and palette buffers. */
u32 CAssetLoader_DecodeBmpImageAndColorTable(
    K22MemoryStream *stream,
    u8 *out_pixels,
    u32 *out_pixel_bytes,
    u8 *out_palette,
    u32 *out_width,
    s32 *out_height,
    s32 *out_bytes_pp
)
{
    K22BmpFileHeader file_hdr;
    K22BmpInfoHeader info_hdr;
    s32 color_count = 0;
    u32 bytes_pp;
    u32 row_bytes;
    u32 padded_row;
    s32 row_pad;

    memset(&file_hdr, 0, sizeof(file_hdr));
    memset(&info_hdr, 0, sizeof(info_hdr));

    if (stream->cursor + sizeof(file_hdr) <= stream->end) {
        memcpy(&file_hdr, stream->cursor, sizeof(file_hdr));
        stream->cursor += sizeof(file_hdr);
    }
    if (stream->cursor + sizeof(info_hdr.size) <= stream->end) {
        memcpy(&info_hdr.size, stream->cursor, sizeof(info_hdr.size));
        stream->cursor += sizeof(info_hdr.size);
    }

    if (info_hdr.size >= sizeof(info_hdr.size)) {
        u32 remain_size = info_hdr.size - (u32)sizeof(info_hdr.size);

        if (remain_size <= sizeof(info_hdr) - sizeof(info_hdr.size) &&
            stream->cursor + remain_size <= stream->end) {
            memcpy(&info_hdr.width, stream->cursor, remain_size);
            stream->cursor += remain_size;
        }
    }

    if (info_hdr.clr_used != 0U) {
        color_count = (s32)info_hdr.clr_used;
    } else if (info_hdr.bit_count == 8U) {
        color_count = BMP_DEFAULT_PAL_COLORS;
    }

    if (out_palette != NULL && info_hdr.bit_count == 8U) {
        s32 color_idx;

        memset(out_palette, 0, BMP_PALETTE_BYTES);
        for (color_idx = 0; color_idx < color_count; ++color_idx) {
            u32 bgra;

            if (stream->cursor + sizeof(bgra) > stream->end) {
                return 0U;
            }
            memcpy(&bgra, stream->cursor, sizeof(bgra));
            stream->cursor += sizeof(bgra);

            out_palette[color_idx * 3 + 0] = (u8)((bgra >> 16U) & 0xFFU);
            out_palette[color_idx * 3 + 1] = (u8)((bgra >> 8U) & 0xFFU);
            out_palette[color_idx * 3 + 2] = (u8)(bgra & 0xFFU);
        }
    }

    bytes_pp = (u32)(info_hdr.bit_count >> 3U);
    row_bytes = (u32)info_hdr.width * bytes_pp;
    padded_row = (row_bytes + 3U) & ~3U;
    row_pad = (s32)(padded_row - row_bytes);

    if (out_pixels != NULL) {
        s32 row;

        stream->cursor = stream->base + file_hdr.off_bits;
        memset(out_pixels, 0, (size_t)info_hdr.height * row_bytes);

        for (row = info_hdr.height - 1; row >= 0; --row) {
            u8 *dst_row = out_pixels + ((size_t)row * row_bytes);

            if (stream->cursor + row_bytes > stream->end) {
                if (row_bytes != 0U) {
                    return 0U;
                }
            } else {
                memcpy(dst_row, stream->cursor, row_bytes);
                stream->cursor += row_bytes;
            }

            if (row_pad > 0) {
                s32 pad_idx;

                for (pad_idx = 0; pad_idx < row_pad; ++pad_idx) {
                    if (stream->cursor + 1 > stream->end) {
                        return 0U;
                    }
                    stream->cursor += 1;
                }
            }
        }
    }

    if (out_pixel_bytes != NULL) {
        *out_pixel_bytes = (u32)info_hdr.height * row_bytes;
    }
    if (out_width != NULL) {
        *out_width = (u32)info_hdr.width;
    }
    if (out_height != NULL) {
        *out_height = info_hdr.height;
    }
    if (out_bytes_pp != NULL) {
        *out_bytes_pp = (s32)bytes_pp;
    }
    return 1U;
}

/* Decodes an 8-bit paletted or 24-bit planar RLE/raw PCX stream and optional 256-color palette trailer. */
u32 CAssetLoader_DecodePcxRleImageAndPalette(
    K22MemoryStream *stream,
    u8 *out_pixels,
    u32 *out_pixel_bytes,
    u8 *out_palette,
    u32 *out_width,
    s32 *out_height,
    s32 *out_bytes_pp
)
{
    K22PcxHeader header;
    u32 bytes_per_chan;
    u32 width;
    s32 height;
    u32 plane_row_bytes;
    u32 pixel_row_bytes;
    u32 total_bytes;
    s32 scanline_pad;

    memset(&header, 0, sizeof(header));
    if (stream->cursor + sizeof(header) <= stream->end) {
        memcpy(&header, stream->cursor, sizeof(header));
        stream->cursor += sizeof(header);
    }

    bytes_per_chan = (u32)(header.bits_per_pixel >> 3U);
    width = ((u32)header.xmax - (u32)header.xmin) + 1U;
    height = ((s32)header.ymax - (s32)header.ymin) + 1;
    plane_row_bytes = width * bytes_per_chan;
    pixel_row_bytes = (u32)header.color_planes * plane_row_bytes;
    total_bytes = pixel_row_bytes * (u32)height;
    scanline_pad = (s32)header.bytes_per_line - (s32)plane_row_bytes;

    if (out_pixels != NULL) {
        memset(out_pixels, 0, total_bytes);
    }

    if (header.encoding == 1U) {
        s32 col_pos = 0;
        s32 written = 0;

        while (written < (s32)total_bytes) {
            u8 raw_byte;
            u8 run_count;
            u8 value_byte;

            if (stream->cursor + 1 > stream->end) {
                return 0U;
            }
            raw_byte = *stream->cursor;
            stream->cursor += 1;

            if ((raw_byte & PCX_RLE_FLAG_MASK) == PCX_RLE_FLAG_MASK) {
                run_count = (u8)(raw_byte & PCX_RLE_COUNT_MASK);
                if (stream->cursor + 1 > stream->end) {
                    return 0U;
                }
                value_byte = *stream->cursor;
                stream->cursor += 1;
            } else {
                run_count = 1U;
                value_byte = raw_byte;
            }

            while (run_count > 0U) {
                if (written < (s32)total_bytes) {
                    if (header.bytes_per_line == width) {
                        if (out_pixels != NULL) {
                            out_pixels[written] = value_byte;
                        }
                        written += 1;
                    } else {
                        col_pos += 1;
                        if (col_pos <= (s32)width) {
                            if (out_pixels != NULL) {
                                out_pixels[written] = value_byte;
                            }
                            written += 1;
                        } else if (col_pos >= (s32)header.bytes_per_line) {
                            col_pos = 0;
                        }
                    }
                }
                run_count -= 1U;
            }
        }

        if (out_pixels != NULL && header.color_planes == 3U) {
            u8 *row_buf = (u8 *)malloc(pixel_row_bytes);
            u8 *dst_row = out_pixels;
            const u8 *plane_r = out_pixels;
            const u8 *plane_g = out_pixels + plane_row_bytes;
            const u8 *plane_b = out_pixels + (plane_row_bytes * 2U);
            s32 row;

            if (row_buf == NULL) {
                return 0U;
            }

            for (row = 0; row < height; ++row) {
                u32 col;
                u8 *interleave = row_buf;

                for (col = 0; col < width; ++col) {
                    interleave[0] = plane_b[col];
                    interleave[1] = plane_g[col];
                    interleave[2] = plane_r[col];
                    interleave += 3;
                }
                memcpy(dst_row, row_buf, pixel_row_bytes);
                dst_row += pixel_row_bytes;
                plane_r += pixel_row_bytes;
                plane_g += pixel_row_bytes;
                plane_b += pixel_row_bytes;
            }
            free(row_buf);
        }
    } else {
        u8 *dst_row = out_pixels;
        s32 row;

        for (row = 0; row < height; ++row) {
            if (out_pixels == NULL) {
                if (stream->cursor + width > stream->end || stream->cursor == NULL) {
                    return 0U;
                }
                stream->cursor += width;
            } else if (stream->cursor + width > stream->end) {
                if (width != 0U) {
                    return 0U;
                }
            } else {
                memcpy(dst_row, stream->cursor, width);
                stream->cursor += width;
            }

            if (header.bytes_per_line != plane_row_bytes && scanline_pad > 0) {
                s32 pad_idx;

                for (pad_idx = 0; pad_idx < scanline_pad; ++pad_idx) {
                    if (stream->cursor + 1 > stream->end || stream->cursor == NULL) {
                        return 0U;
                    }
                    stream->cursor += 1;
                }
            }
            dst_row += width;
        }
    }

    if (header.bits_per_pixel == 8U && header.color_planes == 1U) {
        u8 palette_raw[PCX_PALETTE_BYTES];

        if (stream->cursor + 1 > stream->end) {
            return 0U;
        }
        stream->cursor += 1;

        if (stream->cursor + PCX_PALETTE_BYTES > stream->end) {
            return 0U;
        }
        memcpy(palette_raw, stream->cursor, PCX_PALETTE_BYTES);
        stream->cursor += PCX_PALETTE_BYTES;

        if (out_palette != NULL) {
            memcpy(out_palette, palette_raw, PCX_PALETTE_BYTES);
        }
    }

    if (out_pixel_bytes != NULL) {
        *out_pixel_bytes = total_bytes;
    }
    if (out_width != NULL) {
        *out_width = width;
    }
    if (out_height != NULL) {
        *out_height = height;
    }
    if (out_bytes_pp != NULL) {
        *out_bytes_pp = (s32)(header.color_planes * bytes_per_chan);
    }
    return 1U;
}

/* Decodes an uncompressed or RLE-compressed 24/32-bit TGA image into bottom-up-flipped pixels. */
u32 CAssetLoader_DecodeTgaImage24Or32Bit(
    const u8 *src_buf,
    u8 *dst_pixels,
    u32 *out_width,
    u32 *out_height,
    s32 dst_bytes_pp
)
{
    K22TgaHeaderState *tga = (K22TgaHeaderState *)(void *)&g_vfs_state_12;
    u32 width;
    s32 row;

    parse_tga_header_fields(src_buf, tga);

    if ((tga->image_type != TGA_TYPE_UNCOMPRESSED_RGB && tga->image_type != TGA_TYPE_RLE_RGB) ||
        tga->color_map_type != 0U ||
        (tga->pixel_depth != 32U && tga->pixel_depth != 24U)) {
        return 0U;
    }

    width = (u32)tga->width;
    *out_width = width;
    *out_height = (u32)tga->height;

    if (tga->id_length != 0U) {
        tga->pixel_cursor += tga->id_length;
    }

    if (tga->image_type == TGA_TYPE_UNCOMPRESSED_RGB) {
        for (row = (s32)tga->height - 1; row >= 0; --row) {
            u8 *dst_row = dst_pixels + ((size_t)row * width * (size_t)dst_bytes_pp);
            u32 col;

            for (col = 0U; col < width; ++col) {
                u8 blue = tga->pixel_cursor[0];
                u8 green = tga->pixel_cursor[1];
                u8 red = tga->pixel_cursor[2];
                u8 alpha = 0xFFU;

                if (tga->pixel_depth == 32U) {
                    alpha = tga->pixel_cursor[3];
                    tga->pixel_cursor += 4;
                } else {
                    tga->pixel_cursor += 3;
                }
                write_tga_pixel(&dst_row, dst_bytes_pp, blue, green, red, alpha);
            }
        }
        return 1U;
    }

    row = (s32)tga->height - 1;
    while (row >= 0) {
        u8 *dst_row = dst_pixels + ((size_t)row * width * (size_t)dst_bytes_pp);
        u32 col = 0U;

        while (col < width) {
            u8 packet = *tga->pixel_cursor;
            s32 run_len = (s32)(packet & TGA_RLE_COUNT_MASK) + 1;
            s32 step;

            tga->pixel_cursor += 1;

            if ((s8)packet < 0) {
                u8 blue = tga->pixel_cursor[0];
                u8 green = tga->pixel_cursor[1];
                u8 red = tga->pixel_cursor[2];
                u8 alpha = 0xFFU;

                if (tga->pixel_depth == 32U) {
                    alpha = tga->pixel_cursor[3];
                    tga->pixel_cursor += 4;
                } else {
                    tga->pixel_cursor += 3;
                }

                for (step = 0; step < run_len; ++step) {
                    write_tga_pixel(&dst_row, dst_bytes_pp, blue, green, red, alpha);
                    col += 1U;
                    if (col == width) {
                        col = 0U;
                        if (row < 1) {
                            return 1U;
                        }
                        row -= 1;
                        dst_row = dst_pixels + ((size_t)row * width * (size_t)dst_bytes_pp);
                    }
                }
            } else {
                for (step = 0; step < run_len; ++step) {
                    u8 blue = tga->pixel_cursor[0];
                    u8 green = tga->pixel_cursor[1];
                    u8 red = tga->pixel_cursor[2];
                    u8 alpha = 0xFFU;

                    if (tga->pixel_depth == 32U) {
                        alpha = tga->pixel_cursor[3];
                        tga->pixel_cursor += 4;
                    } else {
                        tga->pixel_cursor += 3;
                    }

                    write_tga_pixel(&dst_row, dst_bytes_pp, blue, green, red, alpha);
                    col += 1U;
                    if (col == width) {
                        col = 0U;
                        if (row < 1) {
                            return 1U;
                        }
                        row -= 1;
                        dst_row = dst_pixels + ((size_t)row * width * (size_t)dst_bytes_pp);
                    }
                }
            }
        }
        row -= 1;
    }

    return 1U;
}

/* Computes the uncompressed pixel buffer size in bytes for an in-memory PCX image. */
u32 CAssetLoader_CalculatePcxImageSize(const u8 *data, s32 data_size)
{
    K22MemoryStream stream;
    s32 pixel_bytes = 0;
    s32 palette_bytes = data_size;

    init_memory_stream(&stream, data, data_size);
    if (CAssetLoader_ParsePcxHeader(&stream, &pixel_bytes, &palette_bytes) == 0U) {
        return 0U;
    }
    return (u32)pixel_bytes;
}

/* Parses and decodes an in-memory PCX image into out_pixels and optional metadata outputs. */
u32 CAssetLoader_DecodePcxImage(
    const u8 *data,
    s32 data_size,
    u8 *out_pixels,
    u32 *out_pixel_bytes,
    u8 *out_palette,
    u32 *out_width,
    s32 *out_height,
    s32 *out_bytes_pp
)
{
    K22MemoryStream stream;
    s32 pixel_bytes = 0;
    s32 palette_bytes = data_size;
    u32 parsed;

    init_memory_stream(&stream, data, data_size);
    parsed = CAssetLoader_ParsePcxHeader(&stream, &pixel_bytes, &palette_bytes);
    if (parsed != 0U && pixel_bytes != 0) {
        stream.cursor = stream.base;
        return CAssetLoader_DecodePcxRleImageAndPalette(
            &stream,
            out_pixels,
            out_pixel_bytes,
            out_palette,
            out_width,
            out_height,
            out_bytes_pp
        );
    }
    return parsed;
}

/* Validates a BMP file and info header from stream and outputs uncompressed pixel/palette sizes. */
u32 CAssetLoader_ParseBmpHeader(K22MemoryStream *stream, s32 *out_pixel_bytes, s32 *out_palette_bytes)
{
    K22BmpFileHeader file_hdr;
    K22BmpInfoHeader info_hdr;
    const u8 *start_cursor;
    s32 remaining_stream;

    memset(&info_hdr, 0, sizeof(info_hdr));
    if (*out_pixel_bytes != 0) {
        *out_pixel_bytes = 0;
    }
    if (*out_palette_bytes != 0) {
        *out_palette_bytes = 0;
    }

    start_cursor = stream->cursor;
    if (start_cursor + sizeof(file_hdr) > stream->end) {
        return 0U;
    }

    remaining_stream = (s32)(stream->end - start_cursor);
    memcpy(&file_hdr, start_cursor, sizeof(file_hdr));
    stream->cursor = start_cursor + sizeof(file_hdr);

    if (file_hdr.type != BMP_FILE_SIGNATURE || (s32)file_hdr.size > remaining_stream) {
        return 0U;
    }
    if (CAssetLoader_MemoryStreamReadBytes(stream, &info_hdr.size, sizeof(info_hdr.size)) != sizeof(info_hdr.size)) {
        return 0U;
    }
    if (info_hdr.size > BMP_MAX_INFO_SIZE) {
        return 0U;
    }
    if (CAssetLoader_MemoryStreamReadBytes(
            stream,
            &info_hdr.width,
            info_hdr.size - (u32)sizeof(info_hdr.size)
        ) != info_hdr.size - (u32)sizeof(info_hdr.size)) {
        return 0U;
    }
    if (info_hdr.planes != 1U || info_hdr.compression != 0U) {
        return 0U;
    }

    if (info_hdr.bit_count == 8U) {
        *out_palette_bytes = BMP_PALETTE_BYTES;
    } else if (info_hdr.bit_count != 24U) {
        return 0U;
    }

    *out_pixel_bytes = (s32)(info_hdr.bit_count >> 3U) * info_hdr.height * info_hdr.width;
    return 1U;
}

/* Computes the uncompressed pixel buffer size in bytes for an in-memory BMP image. */
u32 CAssetLoader_CalculateBmpImageSize(const u8 *data, s32 data_size)
{
    K22MemoryStream stream;
    s32 pixel_bytes = 0;
    s32 palette_bytes = 0;

    init_memory_stream(&stream, data, data_size);
    if (CAssetLoader_ParseBmpHeader(&stream, &pixel_bytes, &palette_bytes) == 0U) {
        return 0U;
    }
    return (u32)pixel_bytes;
}

/* Parses and decodes an in-memory BMP image into out_pixels and optional metadata outputs. */
u32 CAssetLoader_DecodeBmpImage(
    const u8 *data,
    s32 data_size,
    u8 *out_pixels,
    u32 *out_pixel_bytes,
    u8 *out_palette,
    u32 *out_width,
    s32 *out_height,
    s32 *out_bytes_pp
)
{
    K22MemoryStream stream;
    s32 pixel_bytes = 0;
    s32 palette_bytes = 0;
    u32 parsed;

    init_memory_stream(&stream, data, data_size);
    parsed = CAssetLoader_ParseBmpHeader(&stream, &pixel_bytes, &palette_bytes);
    if (parsed != 0U && pixel_bytes != 0) {
        stream.cursor = stream.base;
        return CAssetLoader_DecodeBmpImageAndColorTable(
            &stream,
            out_pixels,
            out_pixel_bytes,
            out_palette,
            out_width,
            out_height,
            out_bytes_pp
        );
    }
    return parsed;
}

/* Loads and decodes a PCX, BMP, TGA, or DDS image file (or embedded PCX buffer) into a pixel buffer. */
u8 *CAssetLoader_LoadImageBufferFromPcxBmpTgaDds(
    const char *filename,
    u32 *out_width,
    u32 *out_height,
    s32 *out_bytes_pp,
    u32 *out_flags
)
{
    u32 file_size = 0U;
    s32 decoded_size = 0;
    u8 *out_pixels = NULL;
    u32 pixel_bytes = 0U;
    s32 is_tga = 0;
    u32 decode_ok = 0U;

    if (out_width == NULL) {
        out_width = &g_ren_state_42;
        out_height = &g_ren_state_40;
        out_bytes_pp = (s32 *)(void *)&g_ren_state_41;
        out_flags = &g_ren_state_43;
    }

    *out_flags = 0U;

    if (*filename == '\n') {
        u32 alloc_bytes = CAssetLoader_CalculatePcxImageSize((const u8 *)filename, -1);

        out_pixels = (u8 *)Acknex_EngineAllocAligned(alloc_bytes);
        decode_ok = CAssetLoader_DecodePcxImage(
            (const u8 *)filename,
            -1,
            out_pixels,
            &pixel_bytes,
            NULL,
            out_width,
            (s32 *)out_height,
            out_bytes_pp
        );
    } else {
        u8 *file_data = Acknex_Thunk_FileLoadImpl(filename, &file_size);
        const char *ext;

        if (file_data == NULL) {
            return NULL;
        }

        decoded_size = (s32)file_size;
        ext = Acknex_Thunk_strrchr(filename);

        if (img_stricmp(ext, "PCX") == 0) {
            decoded_size = (s32)CAssetLoader_CalculatePcxImageSize(file_data, -1);
            if (decoded_size > 0 && decoded_size <= IMAGE_MAX_ALLOC_BYTES) {
                out_pixels = (u8 *)Acknex_EngineAllocAligned((u32)(decoded_size + 4));
                decode_ok = CAssetLoader_DecodePcxImage(
                    file_data,
                    -1,
                    out_pixels,
                    &pixel_bytes,
                    NULL,
                    out_width,
                    (s32 *)out_height,
                    out_bytes_pp
                );
            }
        } else if (img_stricmp(ext, "BMP") == 0) {
            decoded_size = (s32)CAssetLoader_CalculateBmpImageSize(file_data, -1);
            if (decoded_size > 0 && decoded_size <= IMAGE_MAX_ALLOC_BYTES) {
                out_pixels = (u8 *)Acknex_EngineAllocAligned((u32)(decoded_size + 4));
                decode_ok = CAssetLoader_DecodeBmpImage(
                    file_data,
                    -1,
                    out_pixels,
                    &pixel_bytes,
                    NULL,
                    out_width,
                    (s32 *)out_height,
                    out_bytes_pp
                );
            }
        } else if (img_stricmp(ext, "TGA") == 0) {
            is_tga = 1;
            decoded_size = CAssetLoader_ParseTgaHeader(file_data, (u32 *)out_bytes_pp);
            if (decoded_size > 0 && decoded_size <= IMAGE_MAX_ALLOC_BYTES) {
                if (*out_bytes_pp == 4) {
                    if (*g_ack_d3d_alphadepth <= ACK_VAR_FROM_INT(16)) {
                        out_pixels = (u8 *)Acknex_EngineAllocAligned((u32)(decoded_size * 2 + 2));
                        decode_ok = CAssetLoader_DecodeTgaImage24Or32Bit(
                            file_data,
                            out_pixels,
                            out_width,
                            out_height,
                            2
                        );
                        *out_bytes_pp = 2;
                    } else {
                        out_pixels = (u8 *)Acknex_EngineAllocAligned((u32)(decoded_size * 4 + 4));
                        decode_ok = CAssetLoader_DecodeTgaImage24Or32Bit(
                            file_data,
                            out_pixels,
                            out_width,
                            out_height,
                            4
                        );
                    }
                    *out_flags |= BMAP_FLAG_ALPHA;
                } else {
                    out_pixels = (u8 *)Acknex_EngineAllocAligned((u32)(decoded_size * 3 + 3));
                    decode_ok = CAssetLoader_DecodeTgaImage24Or32Bit(
                        file_data,
                        out_pixels,
                        out_width,
                        out_height,
                        3
                    );
                    *out_bytes_pp = 3;
                }

                if (decode_ok == 0U) {
                    Acknex_ErrorDispatch_Error(IMAGE_ERR_BAD_TGA, filename, 0);
                }
            }
        } else if (img_stricmp(ext, "DDS") == 0) {
            *out_width = (u32)decoded_size;
            *out_height = 0U;
            *out_bytes_pp = 0;
            *out_flags |= BMAP_FLAG_DDS;
            out_pixels = file_data;
            decode_ok = 1U;
        }

        if (decoded_size != 0) {
            Acknex_StrForNumImpl(file_data);
        }
    }

    if (decode_ok == 0U) {
        if (out_pixels != NULL) {
            Acknex_StrForNumImpl(out_pixels);
        }
        return NULL;
    }

    if (*out_bytes_pp > 2 && (is_tga == 0 || *g_ack_d3d_alphadepth <= ACK_VAR_FROM_INT(16))) {
        CAssetLoader_ConvertBitmapTo16BitFormat(
            &out_pixels,
            (s32 *)&pixel_bytes,
            NULL,
            NULL,
            (s32)*out_width,
            (s32)*out_height,
            out_bytes_pp
        );
    }

    return out_pixels;
}

/* Loads an image file (with single-file caching) and copies a full or cropped region into bmap. */
void CAssetLoader_LoadBmapRegionFromImageFile(
    AcknexTypesBMAP *bmap,
    const char *filename,
    s32 src_x,
    s32 src_y,
    s32 width,
    s32 height
)
{
    char *cached_name = (char *)(void *)&g_ren_state_44;

    if (filename == NULL || *filename == '\0' || bmap == NULL) {
        CScriptCompiler_ReportScriptError("Bad or missing parameter", NULL, NULL, NULL, "169");
        return;
    }

    if (g_ren_state_45 == 0U) {
        cached_name[0] = '\0';
    }
    if (img_stricmp(cached_name, filename) != 0) {
        strncpy(cached_name, filename, IMAGE_CACHE_NAME_LEN);
        if (g_ren_state_45 != 0U) {
            Acknex_StrForNumImpl((void *)(uintptr_t)g_ren_state_45);
        }
        g_ren_state_45 = 0U;
        g_ren_state_1 = 1U;
        g_ren_state_45 = (u32)(uintptr_t)CAssetLoader_LoadImageBufferFromPcxBmpTgaDds(
            filename,
            NULL,
            NULL,
            NULL,
            NULL
        );
        Acknex_SendDebugLogNotification();
    }

    if (g_ren_state_45 == 0U) {
        if ((g_ren_state_57 & 1U) == 0U) {
            CScriptCompiler_ReportScriptError("Can't open", filename, NULL, NULL, "171");
        }
        return;
    }

    bmap->bytespp = (s32)g_ren_state_41;
    bmap->flags = (s32)((g_ren_state_43 & (BMAP_FLAG_ALPHA | BMAP_FLAG_DDS)) | BMAP_FLAG_LOADED);

    if ((g_ren_state_43 & BMAP_FLAG_DDS) != 0U) {
        bmap->pixels = (u8 *)Acknex_EngineAllocAligned(g_ren_state_42);
        memcpy(bmap->pixels, (const void *)(uintptr_t)g_ren_state_45, g_ren_state_42);
        bmap->width = (s32)g_ren_state_42;
    } else if (width == 0 || height == 0) {
        u32 total_bytes = g_ren_state_40 * g_ren_state_42 * g_ren_state_41;

        bmap->width = (s32)g_ren_state_42;
        bmap->height = (s32)g_ren_state_40;
        bmap->pixels = (u8 *)Acknex_EngineAllocAligned(total_bytes);
        memcpy(bmap->pixels, (const void *)(uintptr_t)g_ren_state_45, total_bytes);
    } else {
        s32 bpp = (s32)g_ren_state_41;
        s32 src_stride = (s32)g_ren_state_42 * bpp;
        const u8 *src_origin;
        u8 *dst_row;
        s32 row;

        if ((s32)g_ren_state_40 < src_y + height || (s32)g_ren_state_42 < src_x + width) {
            CScriptCompiler_ReportScriptError("Range over/underrun", filename, NULL, NULL, "172");
            Acknex_StrForNumImpl((void *)(uintptr_t)g_ren_state_45);
            g_ren_state_45 = 0U;
            return;
        }

        bmap->width = width;
        bmap->height = height;
        bmap->pixels = (u8 *)Acknex_EngineAllocAligned((u32)(bpp * width * height));

        src_origin = (const u8 *)(uintptr_t)g_ren_state_45 +
            (src_y * src_stride) + (src_x * bpp);
        dst_row = bmap->pixels;
        for (row = 0; row < height; ++row) {
            memcpy(dst_row, src_origin + (row * src_stride), (size_t)(width * bpp));
            dst_row += width * bpp;
        }
    }

    if (bmap->d3dtex != NULL) {
        Acknex_BmapPurgeImpl(bmap);
    }
}

/* Creates a BMAP symbol named after filename (with '.' replaced by '_') or resolves an existing one. */
void *CAssetLoader_CreateBmapFromResource(const char *filename)
{
    char *bmap_name = CAssetLoader_FormatAssetIdentifierReplaceDotWithUnderscore(filename);

    if (bmap_name == NULL) {
        return Acknex_ResolveSymbolObject(filename, HBYTE_ENTITY_LAYER, 1);
    }

    K22Bmap *bmap = Acknex_BmapCreateImpl(filename, bmap_name, 0, 0, 0, 0, 0);
    bmap->ref_count += 1;
    return bmap;
}
