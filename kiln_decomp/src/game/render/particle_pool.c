/* Particle pool allocation, spawning, fixed-point simulation ticking, and BSP batch submission. */

#include "render/particle_pool.h"
#include <string.h>

static var fixed_mul_round(var lhs, var rhs)
{
    s64 product = (s64)lhs * (s64)rhs;
    s32 shifted = (s32)(product >> ACK_FIXED_SHIFT);
    s32 round_bit = (s32)(((u64)product >> (ACK_FIXED_SHIFT - 1)) & 1ULL);

    return shifted + round_bit;
}

static void update_particle_flag_bit(AcknexTypesPARTICLE *particle, u32 flag_mask, s32 enabled)
{
    if (enabled != 0) {
        particle->flags |= (s32)flag_mask;
    } else {
        particle->flags &= ~(s32)flag_mask;
    }
}

static void sync_particle_to_script_vars(const AcknexTypesPARTICLE *particle)
{
    g_ack_my_pos[0] = particle->x;
    g_ack_my_pos[1] = particle->y;
    g_ack_my_pos[2] = particle->z;

    g_ack_my_speed[0] = particle->vel_x;
    g_ack_my_speed[1] = particle->vel_y;
    g_ack_my_speed[2] = particle->vel_z;

    g_ack_my_color[2] = particle->red;
    g_ack_my_color[1] = particle->green;
    g_ack_my_color[0] = particle->blue;

    *g_ack_my_size = particle->size;
    *g_ack_my_alpha = particle->alpha;
    g_ren_state_65 = (u32)particle->skill_x;
    g_ren_state_66 = (u32)(uintptr_t)particle->event;

    g_bsp_state_4 = 0U;
    g_bsp_state_5 = 0U;

    *g_ack_my_flare = (var)(((u32)particle->flags >> K22_PARTICLE_FLAG_FLARE_SHIFT) & K22_PARTICLE_FLAG_SCRIPT_MASK);
    *g_ack_my_transparent = (var)((u32)particle->flags & K22_PARTICLE_FLAG_SCRIPT_MASK);
    *g_ack_my_bright = (var)(((u32)particle->flags >> K22_PARTICLE_FLAG_BRIGHT_SHIFT) & K22_PARTICLE_FLAG_SCRIPT_MASK);
}

static void sync_script_vars_to_particle(AcknexTypesPARTICLE *particle)
{
    particle->event = (EVENT)(uintptr_t)g_ren_state_66;
    particle->x = g_ack_my_pos[0];
    particle->y = g_ack_my_pos[1];
    particle->z = g_ack_my_pos[2];

    particle->vel_x = g_ack_my_speed[0];
    particle->vel_y = g_ack_my_speed[1];
    particle->vel_z = g_ack_my_speed[2];

    particle->red = g_ack_my_color[2];
    particle->green = g_ack_my_color[1];
    particle->blue = g_ack_my_color[0];

    particle->size = *g_ack_my_size;
    particle->alpha = *g_ack_my_alpha;
    particle->skill_x = (var)g_ren_state_65;

    update_particle_flag_bit(particle, K22_PARTICLE_FLAG_FLARE, *g_ack_my_flare);
    update_particle_flag_bit(particle, TRANSLUCENT, *g_ack_my_transparent);
    update_particle_flag_bit(particle, BRIGHT, *g_ack_my_bright);
}

static void integrate_particle_position(AcknexTypesPARTICLE *particle)
{
    var delta_time = *g_ack_time;

    particle->x += fixed_mul_round(particle->vel_x, delta_time);
    particle->y += fixed_mul_round(particle->vel_y, delta_time);
    particle->z += fixed_mul_round(particle->vel_z, delta_time);
}

AcknexTypesPARTICLE *CParticlePoolMgr_FreeParticleToPool(CParticlePoolMgr *pool, AcknexTypesPARTICLE *prev, AcknexTypesPARTICLE *particle)
{
    AcknexTypesPARTICLE *next_particle = (AcknexTypesPARTICLE *)particle->link.next;

    pool->active_particle_count -= 1;
    if (prev == NULL) {
        pool->active_list_head = next_particle;
    } else {
        prev->link.next = (AcknexTypesC_LINK *)next_particle;
    }

    particle->link.next = (AcknexTypesC_LINK *)pool->free_list_head;
    pool->free_list_head = particle;
    return next_particle;
}

void CParticlePoolMgr_ResetParticlePoolSlots(CParticlePoolMgr *pool)
{
    u8 *base_bytes = (u8 *)pool->buffer_base;
    s32 remaining;
    AcknexTypesC_LINK *cursor;

    if (base_bytes == NULL) {
        return;
    }

    remaining = pool->capacity - 1;
    pool->active_particle_count = 0;
    pool->buffer_end = base_bytes + (pool->particle_stride * pool->capacity);
    pool->free_list_head = (AcknexTypesPARTICLE *)base_bytes;
    pool->active_list_head = NULL;

    cursor = (AcknexTypesC_LINK *)base_bytes;
    while (remaining > 0) {
        AcknexTypesC_LINK *next_slot = (AcknexTypesC_LINK *)((u8 *)cursor + pool->particle_stride);
        cursor->next = next_slot;
        cursor = next_slot;
        remaining -= 1;
    }
    cursor->next = NULL;

    if (pool->aux_particle_data != NULL) {
        memset(pool->aux_particle_data, 0, (size_t)pool->capacity * K22_PARTICLE_AUX_STRIDE_BYTES);
    }
}

void CParticlePoolMgr_AllocAndInitParticlePool(void)
{
    const var *max_particles_var = (const var *)(uintptr_t)g_ren_state_59;
    s32 capacity = *max_particles_var >> ACK_FIXED_SHIFT;
    u32 alloc_bytes;

    g_particle_pool_mgr.capacity = capacity;
    g_particle_pool_mgr.particle_stride = (s32)sizeof(AcknexTypesPARTICLE);
    alloc_bytes = (u32)(capacity + K22_PARTICLE_POOL_EXTRA_SLOTS) * (u32)sizeof(AcknexTypesPARTICLE);
    g_particle_pool_mgr.buffer_base = CRenderEngine_AllocLevelMemory(alloc_bytes);
    CParticlePoolMgr_ResetParticlePoolSlots(&g_particle_pool_mgr);
}

void CParticlePoolMgr_SpawnParticles(
    void *effect_fn,
    s32 count,
    const K22Vec3f *pos,
    const AcknexTypesVECTOR *vel,
    void *particle_mgr_param)
{
    AcknexTypesPARTICLE *recycle_cursor;
    s32 spawn_count;
    s32 max_spawn;

    if (pos == NULL || effect_fn == NULL) {
        return;
    }

    recycle_cursor = g_particle_pool_mgr.active_list_head;
    spawn_count = (count < 0) ? -count : count;
    max_spawn = g_particle_pool_mgr.capacity - K22_PARTICLE_POOL_RESERVE_SLOTS;
    if (spawn_count > max_spawn) {
        spawn_count = max_spawn;
    }

    while (spawn_count > 0) {
        AcknexTypesPARTICLE *particle = (AcknexTypesPARTICLE *)CWorldEntityMgr_AllocatePoolNode(&g_particle_pool_mgr);
        if (particle == NULL) {
            if (recycle_cursor == NULL) {
                break;
            }
            particle = recycle_cursor;
            recycle_cursor = (AcknexTypesPARTICLE *)recycle_cursor->link.next;
        }

        particle->creator = (AcknexTypesENTITY *)particle_mgr_param;
        particle->alpha = K22_PARTICLE_DEFAULT_ALPHA;
        particle->event = (EVENT)effect_fn;
        particle->skill_x = 0;
        particle->gravity = 0;

        if (count > 0) {
            particle->blue = K22_PARTICLE_COLOR_FULL;
            particle->green = K22_PARTICLE_COLOR_FULL;
            particle->red = K22_PARTICLE_COLOR_FULL;
            particle->flags = (s32)K22_PARTICLE_FLAG_NEW;
            particle->lifespan = *g_ack_total_ticks;
            particle->size = K22_PARTICLE_DEFAULT_SIZE;
        } else {
            var color_val = (((u8)g_bsp_state_3 & K22_PARTICLE_BSP_HW_LIGHT_FLAG) != 0U)
                ? K22_PARTICLE_COLOR_HALF
                : K22_PARTICLE_COLOR_FULL;
            particle->blue = color_val;
            particle->green = color_val;
            particle->red = color_val;
            particle->flags = (s32)(K22_PARTICLE_FLAG_NEW | K22_PARTICLE_FLAG_TIMED);
            particle->lifespan = K22_PARTICLE_TIMED_LIFESPAN;
            particle->size = K22_PARTICLE_SMALL_SIZE;
        }

        CMath_GenerateRandomVector(pos, &particle->x);
        particle->vel_x = vel->x;
        particle->vel_y = vel->y;
        particle->vel_z = vel->z;
        spawn_count -= 1;
    }

    *g_ack_num_particles = ACK_VAR_FROM_INT(g_particle_pool_mgr.active_particle_count);
}

void CParticlePoolMgr_TickAllParticlesAndEvents(void)
{
    AcknexTypesPARTICLE *particle = g_particle_pool_mgr.active_list_head;
    AcknexTypesPARTICLE *prev = NULL;

    if (*g_ack_debug_mode > 0) {
        return;
    }

    while (particle != NULL) {
        if (((u32)particle->flags & K22_PARTICLE_FLAG_TIMED) == 0U) {
            if (((u32)particle->flags & K22_PARTICLE_FLAG_NEW) != 0U) {
                *g_ack_my_age = 0;
                particle->flags &= ~(s32)K22_PARTICLE_FLAG_NEW;
            } else {
                *g_ack_my_age = *g_ack_total_ticks - particle->lifespan;
            }

            sync_particle_to_script_vars(particle);
            CCScriptVM_ExecuteFunction((u32)(uintptr_t)particle->event);
            if (g_ren_state_66 == 0U) {
                particle = CParticlePoolMgr_FreeParticleToPool(&g_particle_pool_mgr, prev, particle);
                continue;
            }

            sync_script_vars_to_particle(particle);
            integrate_particle_position(particle);
        } else {
            particle->flags &= ~(s32)K22_PARTICLE_FLAG_NEW;
            if (particle->event != NULL) {
                g_bsp_state_4 = (u32)(uintptr_t)particle;
                *g_ack__arg1 = (var)(uintptr_t)particle;
                g_bsp_state_5 = (u32)(uintptr_t)particle->creator;
                CCScriptVM_ExecuteFunction((u32)(uintptr_t)particle->event);
            }

            if (particle->lifespan <= 0) {
                particle = CParticlePoolMgr_FreeParticleToPool(&g_particle_pool_mgr, prev, particle);
                continue;
            }

            particle->lifespan -= *g_ack_time;
            if (((u32)particle->flags & (u32)MOVE) != 0U) {
                integrate_particle_position(particle);
                if (particle->gravity != 0) {
                    particle->vel_z -= fixed_mul_round(particle->gravity, *g_ack_time);
                }
            }
        }

        prev = particle;
        particle = (AcknexTypesPARTICLE *)particle->link.next;
    }

    *g_ack_num_particles = ACK_VAR_FROM_INT(g_particle_pool_mgr.active_particle_count);
}

void CParticlePoolMgr_RenderParticleBatches(void *asset_ptr)
{
    const K22ParticleAssetDesc *asset = (const K22ParticleAssetDesc *)asset_ptr;
    const K22ParticleBspData *bsp_data = asset->bsp_data;
    s32 surface_count = bsp_data->num_surfaces;
    K22ParticleBspSurface *surface = bsp_data->surfaces;
    s32 i;

    for (i = 0; i < surface_count; i += 1) {
        Acknex_RenderBspSurfacePolygon(&surface[i]);
    }
}
