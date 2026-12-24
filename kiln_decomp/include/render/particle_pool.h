#ifndef K22_RENDER_PARTICLE_POOL_H
#define K22_RENDER_PARTICLE_POOL_H

/* =========================================================================
 * Kabus 22 Particle Pool Allocation, Lifecycle & Batch Rendering
 * ========================================================================= */

#include "engine_globals.h"

/* Particle flags & fixed-point defaults */
#define K22_PARTICLE_FLAG_NEW            0x01000000U
#define K22_PARTICLE_FLAG_TIMED          0x02000000U
#define K22_PARTICLE_FLAG_FLARE          0x00008000U
#define K22_PARTICLE_FLAG_FLARE_SHIFT    5U
#define K22_PARTICLE_FLAG_BRIGHT_SHIFT   11U
#define K22_PARTICLE_FLAG_SCRIPT_MASK    0x00000400U
#define K22_PARTICLE_BSP_HW_LIGHT_FLAG   0x20U

#define K22_PARTICLE_POOL_EXTRA_SLOTS    14
#define K22_PARTICLE_POOL_RESERVE_SLOTS  10
#define K22_PARTICLE_DEFAULT_ALPHA       0x0000C800  /* 50.0 in 22.10 fixed-point */
#define K22_PARTICLE_COLOR_FULL          0x0003FC00  /* 255.0 in 22.10 fixed-point */
#define K22_PARTICLE_COLOR_HALF          0x00020000  /* 128.0 in 22.10 fixed-point */
#define K22_PARTICLE_DEFAULT_SIZE        0x00019000  /* 100.0 in 22.10 fixed-point */
#define K22_PARTICLE_TIMED_LIFESPAN      0x00014000  /* 80.0 in 22.10 fixed-point */
#define K22_PARTICLE_SMALL_SIZE          0x00001000  /* 4.0 in 22.10 fixed-point */
#define K22_PARTICLE_AUX_STRIDE_BYTES    4U

#pragma pack(push, 4)

typedef struct K22ParticleBspSurface {
    u8 bytes[0x4C];
} K22ParticleBspSurface;

typedef struct K22ParticleBspData {
    u8                     pad_0x00[0x5C];
    s32                    num_surfaces;
    K22ParticleBspSurface *surfaces;
} K22ParticleBspData;

typedef struct K22ParticleAssetDesc {
    u8                  pad_0x00[0x30];
    K22ParticleBspData *bsp_data;
} K22ParticleAssetDesc;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22ParticleBspSurface) == 0x4C, "K22ParticleBspSurface must be 0x4C bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22ParticleBspData, num_surfaces) == 0x5C, "K22ParticleBspData.num_surfaces mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ParticleBspData, surfaces) == 0x60, "K22ParticleBspData.surfaces mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22ParticleAssetDesc, bsp_data) == 0x30, "K22ParticleAssetDesc.bsp_data mismatch");

/* Module functions */
AcknexTypesPARTICLE *CParticlePoolMgr_FreeParticleToPool(CParticlePoolMgr *pool, AcknexTypesPARTICLE *prev, AcknexTypesPARTICLE *particle);
void      CParticlePoolMgr_ResetParticlePoolSlots(CParticlePoolMgr *pool);
void      CParticlePoolMgr_AllocAndInitParticlePool(void);
void      CParticlePoolMgr_SpawnParticles(
    void *effect_fn,
    s32 count,
    const K22Vec3f *pos,
    const AcknexTypesVECTOR *vel,
    void *particle_mgr_param);
void      CParticlePoolMgr_TickAllParticlesAndEvents(void);
void      CParticlePoolMgr_RenderParticleBatches(void *asset_ptr);

/* Cross-module engine functions */
void   *CRenderEngine_AllocLevelMemory(u32 size_bytes);
AcknexTypesENTITY *CWorldEntityMgr_AllocatePoolNode(void *pool_mgr);
void    CMath_GenerateRandomVector(const K22Vec3f *src_vec, var *dst_var_vec);
u32     CCScriptVM_ExecuteFunction(u32 func_ptr);
void    Acknex_RenderBspSurfacePolygon(K22ParticleBspSurface *surface);

#endif /* K22_RENDER_PARTICLE_POOL_H */
