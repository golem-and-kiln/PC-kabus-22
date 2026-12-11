#ifndef K22_TYPES_VFS_H
#define K22_TYPES_VFS_H

/* =========================================================================
 * WRS Resource Archive, Save-State & WMB/MDL Asset Loader Types
 * ========================================================================= */

#include "types/render.h"

#pragma pack(push, 4)

typedef struct K22WmbHeader {
    char magic[4];
    s32  lump_offsets[20];
    s32  lump_sizes[20];
} K22WmbHeader;

typedef struct K22MdlHeader {
    char magic[4];
    s32  version;
    f32  scale[3];
    f32  origin[3];
    f32  radius;
    s32  num_skins;
    s32  num_verts;
    s32  num_tris;
    s32  num_frames;
} K22MdlHeader;

#pragma pack(pop)

#endif /* K22_TYPES_VFS_H */
