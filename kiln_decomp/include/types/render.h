#ifndef K22_TYPES_RENDER_H
#define K22_TYPES_RENDER_H

/* =========================================================================
 * Rendering, Particle Pool, Extended View & WRS Directory Types
 * ========================================================================= */

#include "acknex_types.h"
#include "types/math.h"
#include "types/win32_d3d.h"

#pragma pack(push, 4)

/* Extended VIEW layout inside K22.exe: SDK VIEW (0x94) + portal scissor cache (+0x94..+0xA8) */
typedef struct K22View {
    AcknexTypesVIEW base;
    s32  portal_left;
    s32  portal_top;
    s32  portal_right;
    s32  portal_bottom;
    s32  portal_origin_x;
    s32  portal_origin_y;
} K22View;

/* Conitec WRS / WRS2 archive directory entry (0x30-byte stride) */
typedef struct WrsDirEntry {
    char name[32];
    s32  archive_slot;
    s32  data_offset;
    u32  packed_size;
    u32  uncompressed_size;
} WrsDirEntry;

#pragma pack(pop)

#pragma pack(push, 1)

/* CParticlePoolMgr Singleton (VA 0x006C9B50) */
typedef struct CParticlePoolMgr {
    AcknexTypesPARTICLE *free_list_head;
    AcknexTypesPARTICLE *active_list_head;
    void     *buffer_base;
    void     *buffer_end;
    s32       active_particle_count;
    s32       capacity;
    s32       particle_stride;
    void     *aux_particle_data;
} CParticlePoolMgr;

/* CRenderEngine Singleton (VA 0x006C8CB0) */
typedef struct CRenderEngine {
    AcknexTypesENTITY              *entity_list_head;
    u8                   pad_0x0004[0x1FC];
    K22IDirect3DDevice9 *d3d_device;
    u8                   pad_0x0204[0x154];
    u32                  clip_poly_2d_state;
    u8                   pad_0x035C[0x39C];
    u32                  sky_lod_table_primary;
    u8                   pad_0x06FC[0x50];
    u32                  sky_lod_table_secondary;
    u8                   pad_0x0750[0x50C];
    s32                  device_lost;
    void                *device_reset_callback1;
    void                *device_reset_callback2;
} CRenderEngine;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22View, portal_left) == 0x94, "K22View.portal_left mismatch");
K22_ASSERT_X86_LAYOUT(sizeof(K22View) == 0xAC, "K22View must be 0xAC bytes");
K22_ASSERT_X86_LAYOUT(sizeof(WrsDirEntry) == 0x30, "WrsDirEntry must be 0x30 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(CParticlePoolMgr) == 0x20, "CParticlePoolMgr must be 0x20 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(CRenderEngine, d3d_device) == 0x200, "CRenderEngine.d3d_device mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CRenderEngine, clip_poly_2d_state) == 0x358, "CRenderEngine.clip_poly_2d_state mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CRenderEngine, sky_lod_table_primary) == 0x6F8, "CRenderEngine.sky_lod_table_primary mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CRenderEngine, sky_lod_table_secondary) == 0x74C, "CRenderEngine.sky_lod_table_secondary mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CRenderEngine, device_lost) == 0xC5C, "CRenderEngine.device_lost mismatch");

#endif /* K22_TYPES_RENDER_H */
