/* Dynamic light slot management, sun lighting, floor light/shadow tracing, vertex lighting, and stencil shadow volume dispatch. */

#include "render/lighting_shadows_core.h"
#include <math.h>
#include <string.h>

static f32 read_f32_bits(u32 raw_bits)
{
    f32 float_val = 0.0f;

    memcpy(&float_val, &raw_bits, sizeof(float_val));
    return float_val;
}

static void assign_d3d_light_color(K22D3DLight9 *light, f32 red, f32 green, f32 blue)
{
    light->diffuse_r = red;
    light->diffuse_g = green;
    light->diffuse_b = blue;
    light->specular_r = red;
    light->specular_g = green;
    light->specular_b = blue;
    light->specular_a = light->diffuse_a;
}

static u32 pack_grayscale_rgb(u32 channel)
{
    return (((channel << 8) | channel) << 8) | channel;
}

static f32 dot_vec3(const K22Vec3f *lhs, const K22Vec3f *rhs)
{
    return lhs->x * rhs->x + lhs->y * rhs->y + lhs->z * rhs->z;
}

static void record_nearest_light_if_closer(
    const LightingShadowsCoreK22LightSlot *slot,
    const LightingShadowsCoreK22LightSlot *sun_slot,
    const K22Vec3f *pos,
    f32 *best_dist_sq,
    LightingShadowsCoreK22LightSlot **best_slot)
{
    const K22RenderEntity *light_ent;
    f32 delta_x;
    f32 delta_y;
    f32 delta_z;
    f32 dist_sq;

    if (slot == sun_slot || slot->entity == NULL) {
        return;
    }
    if ((slot->flags & K22_LIGHT_SLOT_ACTIVE_BIT) == 0U) {
        return;
    }

    light_ent = (const K22RenderEntity *)slot->entity;
    delta_x = pos->x - light_ent->world_pos.x;
    delta_y = pos->y - light_ent->world_pos.y;
    delta_z = pos->z - light_ent->world_pos.z;
    dist_sq = delta_x * delta_x + delta_y * delta_y + delta_z * delta_z;

    if (dist_sq >= K22_MIN_LIGHT_DIST_SQ &&
        dist_sq <= slot->range_sq &&
        dist_sq <= *best_dist_sq) {
        *best_dist_sq = dist_sq;
        *best_slot = (LightingShadowsCoreK22LightSlot *)slot;
    }
}

s32 CRenderEngine_GetEffectiveAmbientLight(void)
{
    const K22RenderEntity *entity = (const K22RenderEntity *)(uintptr_t)g_bsp_state_43;
    s32 ambient = (s32)entity->effective_ambient;

    if ((entity->internal_flags & K22_RENDENT_FLAG_STATIC_LIT) == 0U) {
        return ambient + (s32)entity->floor_light;
    }
    if ((entity->internal_flags & K22_RENDENT_FLAG_BRIGHT_AMBIENT) != 0U) {
        ambient += K22_AMBIENT_BRIGHT_BOOST;
    }
    return ambient;
}

const K22Vec4f *K22_FASTCALL CRenderEngine_GetDynamicLightColor(s32 light_index)
{
    const K22RenderLightingState *ren = (const K22RenderLightingState *)&g_render_engine;
    LightingShadowsCoreK22LightSlot *slots = (LightingShadowsCoreK22LightSlot *)(uintptr_t)g_ren_state_89;
    LightingShadowsCoreK22LightSlot *slot = &slots[light_index];

    if (slot == ren->sun_light_slot || slot->entity == NULL) {
        return &ren->default_light_color;
    }

    slot->cached_pos_and_range.x = slot->d3d_light.position.x;
    slot->cached_pos_and_range.y = slot->d3d_light.position.y;
    slot->cached_pos_and_range.z = slot->d3d_light.position.z;
    slot->cached_pos_and_range.w = slot->d3d_light.range;
    return &slot->cached_pos_and_range;
}

void CRenderEngine_ClearAllDynamicLights(void)
{
    K22RenderLightingState *ren = (K22RenderLightingState *)&g_render_engine;
    LightingShadowsCoreK22LightSlot *slots = (LightingShadowsCoreK22LightSlot *)(uintptr_t)g_ren_state_89;
    K22LightD3dDevice9 *device = (K22LightD3dDevice9 *)(uintptr_t)g_ren_state_34;
    s32 max_lights = (s32)g_ren_state_21;
    s32 i;

    if (slots == NULL) {
        return;
    }

    for (i = 0; i < max_lights; i += 1) {
        if (*g_ack_d3d_transform != 0) {
            device->lpVtbl->LightEnable(device, (u32)i, 0);
        }
        memset(&slots[i], 0, (size_t)K22_LIGHT_SLOT_STRIDE_DWORDS * sizeof(u32));
    }

    ren->sun_light_slot = NULL;
    g_ren_state_3 = (u32)-1;
    g_ren_state_4 = (u32)-1;
}

void CRenderEngine_SetupDecalDepthBiasAndLighting(void)
{
    K22RenderLightingState *ren = (K22RenderLightingState *)&g_render_engine;
    f32 base_bias = read_f32_bits(g_ren_state_6);

    ren->decal_depth_bias = (g_portal_pass_active != 0)
        ? (base_bias - K22_PORTAL_DEPTH_BIAS_EPS)
        : base_bias;

    ren->decal_min_u = (s32)(ren->decal_origin_u / ren->lmap_atlas_tile_w);
    ren->decal_max_u = (s32)(((f64)ren->lmap_atlas_tile_h + (f64)ren->lmap_atlas_tile_w - 1.0) /
                             (f64)ren->lmap_atlas_tile_w);
    ren->decal_min_v = (s32)(ren->decal_origin_v / ren->decal_tex_height);
    ren->decal_max_v = (s32)(((f64)ren->lmap_atlas_tile_d + (f64)ren->decal_tex_height - 1.0) /
                             (f64)ren->decal_tex_height);
}

void CRenderEngine_AppendLightmappedVertex(
    f32 screen_x,
    f32 screen_y,
    f32 rhw,
    f32 fog_val,
    f32 u,
    f32 v,
    u32 specular,
    u32 diffuse)
{
    K22RenderLightingState *ren = (K22RenderLightingState *)&g_render_engine;
    K22SoftwareVertex *vertex = ren->lightmap_vb_cursor;

    vertex->sx = screen_x;
    vertex->sy = screen_y;
    vertex->fog = fog_val;
    vertex->rhw = rhw;
    vertex->color = ren->vertex_ambient_argb | specular;

    if (ren->vertex_alpha_override_enabled == 0) {
        vertex->specular = diffuse;
    } else {
        u32 fog_alpha = (u32)(s32)(ren->fog_factor * fog_val);
        if (fog_alpha > K22_BYTE_MASK) {
            fog_alpha = K22_BYTE_MASK;
        }
        vertex->specular = fog_alpha << K22_ALPHA_SHIFT;
    }

    vertex->u0 = ren->tex_uv_offset_u + u;
    vertex->v0 = ren->tex_uv_offset_v + v;
    if (ren->detail_uv_scale > 0.0f) {
        vertex->u1 = ren->detail_uv_scale * vertex->u0;
        vertex->v1 = ren->detail_uv_scale * vertex->v0;
    }

    ren->lightmap_vb_cursor = vertex + 1;
}

void K22_THISCALL CRenderEngine_SetupLightColorFromEntity(LightingShadowsCoreK22LightSlot *slot)
{
    const K22RenderLightingState *ren = (const K22RenderLightingState *)&g_render_engine;
    const AcknexTypesENTITY *light_entity = slot->entity;
    f32 color_sum;

    if (light_entity == NULL || slot == ren->sun_light_slot) {
        return;
    }

    slot->color_b = (f32)(light_entity->blue >> ACK_FIXED_SHIFT);
    slot->color_g = (f32)(light_entity->green >> ACK_FIXED_SHIFT);
    slot->color_r = (f32)(light_entity->red >> ACK_FIXED_SHIFT);
    color_sum = slot->color_r + slot->color_g + slot->color_b;
    slot->color_sum = color_sum;

    if (*g_ack_d3d_monochrome != 0) {
        f32 mono_level = color_sum * K22_LIGHT_MONO_WEIGHT;
        slot->color_r = mono_level;
        slot->color_g = mono_level;
        slot->color_b = mono_level;
    }

    if (slot->color_sum > (f32)K22_ALPHA_OPAQUE) {
        slot->color_sum = (f32)K22_ALPHA_OPAQUE;
    }

    if (*g_ack_d3d_transform != 0) {
        assign_d3d_light_color(
            &slot->d3d_light,
            slot->color_r * K22_INV_255_F,
            slot->color_g * K22_INV_255_F,
            slot->color_b * K22_INV_255_F);
    }
}

void CRenderEngine_UpdateSceneLightingParameters(void)
{
    K22RenderLightingState *ren = (K22RenderLightingState *)&g_render_engine;
    f32 fog_control = read_f32_bits(g_ren_state_551);
    f32 shadow_dist;

    ren->ambient_light_level = (s32)g_ren_state_549 + K22_AMBIENT_BASE_BIAS;

    if (fog_control < K22_FOG_NEAR_ZERO_THRESHOLD) {
        ren->fog_factor = K22_FOG_NEAR_CLAMP_FACTOR;
    } else if (fog_control <= K22_FOG_LOW_THRESHOLD) {
        ren->fog_factor = (f32)(K22_FOG_LOW_NUMERATOR / (f64)fog_control);
    } else {
        f64 delta = K22_FOG_HIGH_BASE - (f64)fog_control;
        ren->fog_factor = (f32)(delta * delta * K22_FOG_HIGH_SCALE);
    }

    ren->global_fog_color_idx = *g_ack_fog_color >> ACK_FIXED_SHIFT;
    if (ren->global_fog_color_idx < K22_FOG_INDEX_MIN) {
        ren->global_fog_color_idx = K22_FOG_INDEX_MIN;
    } else if (ren->global_fog_color_idx > K22_FOG_INDEX_MAX) {
        ren->global_fog_color_idx = K22_FOG_INDEX_MAX;
    }

    ren->shadow_threshold = *g_ack_shadow_threshold >> ACK_FIXED_SHIFT;
    shadow_dist = ((f32)(*g_ack_shadow_range) / ACKNEX_FIXED_SCALE_F) *
                  read_f32_bits(g_ren_state_597) *
                  K22_SHADOW_RANGE_SCALE_F;
    ren->stencil_shadow_range_sq = shadow_dist * shadow_dist;
}

s32 K22_FASTCALL CRenderEngine_ComputeAmbientLightIntensity(
    const K22SurfaceTexInfo *texinfo,
    const K22Vec3f *normal,
    s32 negate_normal)
{
    const K22RenderLightingState *ren = (const K22RenderLightingState *)&g_render_engine;
    s32 intensity = texinfo->anim_a + ren->ambient_light_level;

    if (normal != NULL) {
        s32 fog_idx;
        s32 scale_factor;

        if (g_ren_state_481 == 0U) {
            fog_idx = texinfo->anim_b;
            scale_factor = texinfo->anim_b;
        } else {
            const K22RenderEntity *entity = (const K22RenderEntity *)(uintptr_t)g_bsp_state_43;
            fog_idx = (s32)entity->fog_color_idx;
            scale_factor = ((s32)entity->packed_albedo * texinfo->anim_b) >> 5;
        }

        if (fog_idx < 1 || fog_idx > K22_TEXINFO_MAX_FOG_INDEX) {
            f32 light_dot = dot_vec3(&ren->entity_light_dir, normal);
            s32 directional = (s32)((f32)scale_factor * light_dot);

            intensity += (negate_normal != 0) ? -directional : directional;
            if (intensity < 0) {
                intensity += (-intensity) >> 1;
            } else if (intensity > K22_ALPHA_OPAQUE) {
                intensity -= (intensity - K22_ALPHA_OPAQUE) >> 1;
            }
        }
    }

    if (intensity < 0) {
        return 0;
    }
    if (intensity > K22_ALPHA_OPAQUE) {
        return K22_ALPHA_OPAQUE;
    }
    return intensity;
}

void K22_FASTCALL CRenderEngine_TagBspSurfacesInLightRadius(
    const LightingShadowsCoreK22LightSlot *slot,
    u32 light_bitmask,
    const K22LightBspNode *node,
    K22LightmappedSurface *surfaces)
{
    const K22RenderLightingState *ren = (const K22RenderLightingState *)&g_render_engine;
    const K22RenderEntity *light_ent = (const K22RenderEntity *)slot->entity;
    const K22LightBspNode *cursor = node;

    while (cursor->contents >= 0) {
        const K22LightBspPlane *plane = cursor->plane;
        f32 dist = dot_vec3(&light_ent->world_pos, &plane->normal) - plane->dist;
        const K22LightBspNode *next_node;

        if (dist > slot->range) {
            next_node = cursor->children[0];
        } else {
            if (dist >= -slot->range) {
                s32 face_idx;
                for (face_idx = 0; face_idx < cursor->numfaces; face_idx += 1) {
                    K22LightmappedSurface *surface = &surfaces[cursor->firstface + face_idx];
                    bool faces_light = ((surface->flags & K22_SURF_MIRROR_OR_FLIP) != 0U)
                        ? (dist <= 0.0f)
                        : (dist >= 0.0f);

                    if (faces_light) {
                        if (surface->light_frame_tag != ren->light_frame_counter) {
                            surface->dynamic_light_mask = 0U;
                            surface->light_frame_tag = ren->light_frame_counter;
                        }
                        surface->dynamic_light_mask |= light_bitmask;
                    }
                }
                CRenderEngine_TagBspSurfacesInLightRadius(slot, light_bitmask, cursor->children[0], surfaces);
            }
            next_node = cursor->children[1];
        }
        cursor = next_node;
    }
}

void K22_FASTCALL CRenderEngine_UpdateActiveD3DLight(s32 tex_ambient, s32 surface_intensity)
{
    K22RenderLightingState *ren = (K22RenderLightingState *)&g_render_engine;
    LightingShadowsCoreK22LightSlot *sun_slot = ren->sun_light_slot;
    s32 sun_index = (s32)g_ren_state_3;
    K22LightD3dDevice9 *device = (K22LightD3dDevice9 *)(uintptr_t)g_ren_state_34;
    f32 scale;

    if (sun_slot == NULL || sun_index < 0) {
        ren->active_sun_d3dlight_ptr = NULL;
        return;
    }

    ren->active_sun_d3dlight_ptr = &sun_slot->d3d_light;
    if (tex_ambient == 0) {
        if ((sun_slot->flags & K22_LIGHT_SLOT_ENABLED) != 0U) {
            g_ren_state_68 = (u32)device->lpVtbl->LightEnable(device, (u32)sun_index, 0);
            sun_slot->flags &= ~K22_LIGHT_SLOT_ENABLED;
        }
        return;
    }

    if ((sun_slot->flags & K22_LIGHT_SLOT_ENABLED) == 0U) {
        g_ren_state_68 = (u32)device->lpVtbl->LightEnable(device, (u32)sun_index, 1);
        sun_slot->flags |= K22_LIGHT_SLOT_ENABLED;
    }

    scale = (f32)(((tex_ambient * 2) >> ACK_FIXED_SHIFT) - K22_LIGHT_INTENSITY_BIAS + surface_intensity) /
            (f32)K22_ALPHA_OPAQUE;
    if (scale < 0.0f) {
        scale = 0.0f;
    } else if (scale > 1.0f) {
        scale = 1.0f;
    }

    assign_d3d_light_color(
        &sun_slot->d3d_light,
        scale * sun_slot->color_r,
        scale * sun_slot->color_g,
        scale * sun_slot->color_b);
    g_ren_state_68 = (u32)device->lpVtbl->SetLight(device, (u32)sun_index, &sun_slot->d3d_light);
}

void K22_THISCALL CRenderEngine_SetupLightAttenuationAndRange(LightingShadowsCoreK22LightSlot *slot)
{
    const K22RenderLightingState *ren = (const K22RenderLightingState *)&g_render_engine;
    const AcknexTypesENTITY *light_entity = slot->entity;
    f32 range;
    var atten_const;

    if (light_entity == NULL || slot == ren->sun_light_slot) {
        return;
    }

    range = (f32)light_entity->lightrange / ACKNEX_FIXED_SCALE_F;
    slot->range = range;
    slot->range_sq = range * range;

    if (*g_ack_d3d_transform == 0) {
        return;
    }

    if (((u32)light_entity->flags2 & K22_ENT_FLAG2_SPOTLIGHT) == 0U) {
        slot->d3d_light.type = K22_LIGHT_TYPE_POINT;
        slot->d3d_light.attenuation0 = (f32)g_ack_d3d_pointlightfalloff[2] / ACKNEX_FIXED_SCALE_F;
        slot->d3d_light.attenuation1 = ((f32)g_ack_d3d_pointlightfalloff[1] / ACKNEX_FIXED_SCALE_F) / slot->range;
        atten_const = g_ack_d3d_pointlightfalloff[0];
    } else {
        f32 inner_cone = ((f32)g_ack_d3d_spotlightcone[0] / ACKNEX_FIXED_SCALE_F) * K22_DEG_TO_RAD_F;
        slot->d3d_light.type = K22_LIGHT_TYPE_SPOT;
        slot->d3d_light.theta = inner_cone;
        slot->d3d_light.phi = ((f32)g_ack_d3d_spotlightcone[1] / ACKNEX_FIXED_SCALE_F) * K22_DEG_TO_RAD_F + inner_cone;
        slot->d3d_light.falloff = (f32)g_ack_d3d_spotlightcone[2] / ACKNEX_FIXED_SCALE_F + 1.0f;
        slot->d3d_light.attenuation0 = (f32)g_ack_d3d_spotlightfalloff[2] / ACKNEX_FIXED_SCALE_F;
        slot->d3d_light.attenuation1 = ((f32)g_ack_d3d_spotlightfalloff[1] / ACKNEX_FIXED_SCALE_F) / slot->range;
        atten_const = g_ack_d3d_spotlightfalloff[0];
    }

    slot->d3d_light.attenuation2 = ((f32)atten_const / ACKNEX_FIXED_SCALE_F) / slot->range_sq;
    slot->d3d_light.range = slot->range + K22_SPOT_RANGE_PADDING_F;
}

void K22_FASTCALL CRenderEngine_AccumulateDynamicPointLightsAtPos(const f32 *pos_xyz, u32 light_mask)
{
    K22RenderLightingState *ren = (K22RenderLightingState *)&g_render_engine;
    const K22RenderEntity *entity = (const K22RenderEntity *)(uintptr_t)g_bsp_state_43;
    const LightingShadowsCoreK22LightSlot *slots = (const LightingShadowsCoreK22LightSlot *)(uintptr_t)g_ren_state_89;
    s32 max_lights = (s32)g_ren_state_21;

    ren->accum_light_red = (s32)entity->light_red;
    ren->accum_light_green = (s32)entity->light_green;
    ren->accum_light_blue = (s32)entity->light_blue;

    if (light_mask != 0U && (entity->internal_flags & K22_RENDENT_FLAG_STATIC_LIT) == 0U) {
        s32 i;
        for (i = 0; i < max_lights; i += 1) {
            if ((light_mask & (1U << ((u32)i & K22_LIGHT_BIT_SHIFT_MASK))) != 0U) {
                const LightingShadowsCoreK22LightSlot *slot = &slots[i];
                const K22RenderEntity *light_ent = (const K22RenderEntity *)slot->entity;
                f32 delta_x = light_ent->world_pos.x - pos_xyz[0];
                f32 delta_y = light_ent->world_pos.y - pos_xyz[1];
                f32 delta_z = light_ent->world_pos.z - pos_xyz[2];
                f32 dist_sq = delta_x * delta_x + delta_y * delta_y + delta_z * delta_z;

                if (dist_sq <= slot->range_sq) {
                    f32 dist = sqrtf(dist_sq);
                    f32 weight = (slot->range - dist) / slot->range;

                    ren->accum_light_red = (s32)(weight * slot->color_r * 2.0f + (f32)ren->accum_light_red);
                    ren->accum_light_green = (s32)(weight * slot->color_g * 2.0f + (f32)ren->accum_light_green);
                    ren->accum_light_blue = (s32)(weight * slot->color_b * 2.0f + (f32)ren->accum_light_blue);
                }
            }
        }
    }

    if ((entity->internal_flags & K22_RENDENT_FLAG_TINT_MASK) == K22_RENDENT_FLAG_DYNAMIC_TINT) {
        ren->accum_light_red += (s32)entity->tint_red;
        ren->accum_light_green += (s32)entity->tint_green;
        ren->accum_light_blue += (s32)entity->tint_blue;
    }
}

const K22Vec4f *K22_THISCALL CRenderEngine_FindNearestDynamicLightVector(const K22Vec3f *pos)
{
    K22RenderLightingState *ren = (K22RenderLightingState *)&g_render_engine;
    const LightingShadowsCoreK22LightSlot *slots = (const LightingShadowsCoreK22LightSlot *)(uintptr_t)g_ren_state_89;
    LightingShadowsCoreK22LightSlot *sun_slot = ren->sun_light_slot;
    LightingShadowsCoreK22LightSlot *best_slot = sun_slot;
    f32 best_dist_sq = K22_MAX_LIGHT_SEARCH_DIST_SQ;
    s32 max_lights = (s32)g_ren_state_21;
    s32 i;

    ren->nearest_dyn_light = sun_slot;
    for (i = 0; i < max_lights; i += 1) {
        record_nearest_light_if_closer(&slots[i], sun_slot, pos, &best_dist_sq, &best_slot);
    }
    ren->nearest_dyn_light = best_slot;

    if (best_slot == sun_slot) {
        return &ren->sun_pos_and_range;
    }

    ren->nearest_light_flags |= K22_LIGHT_SLOT_ENABLED;
    {
        const K22RenderEntity *light_ent = (const K22RenderEntity *)best_slot->entity;
        ren->nearest_light_vec.x = light_ent->world_pos.x;
        ren->nearest_light_vec.y = light_ent->world_pos.z;
        ren->nearest_light_vec.z = light_ent->world_pos.y;
        ren->nearest_light_vec.w = 0.0f;
    }
    return &ren->nearest_light_vec;
}

u32 K22_FASTCALL CRenderEngine_ComputeVertexLightingColor(s32 base_intensity, s32 apply_gamma)
{
    const K22RenderLightingState *ren = (const K22RenderLightingState *)&g_render_engine;
    s32 red = ren->accum_light_red + base_intensity;
    s32 green = ren->accum_light_green + base_intensity;
    s32 blue = ren->accum_light_blue + base_intensity;
    s32 max_channel = red;

    if (green > max_channel) {
        max_channel = green;
    }
    if (blue > max_channel) {
        max_channel = blue;
    }

    if (max_channel > K22_ALPHA_OPAQUE) {
        f32 scale = (f32)((f64)K22_ALPHA_OPAQUE / (f64)max_channel);
        red = (s32)((f32)red * scale);
        green = (s32)((f32)green * scale);
        blue = (s32)((f32)blue * scale);
    }

    return CRenderEngine_PackGammaRgbColor(red, green, blue, apply_gamma);
}

void CRenderEngine_TraceEntityFloorHeightAndLight(void)
{
    const K22RenderLightingState *ren = (const K22RenderLightingState *)&g_render_engine;
    K22RenderEntity *entity = (K22RenderEntity *)(uintptr_t)g_bsp_state_43;

    if (*g_ack_trace_floor != 0 &&
        (entity->internal_flags & K22_RENDENT_FLAG_TRACE_FLOOR) != 0U &&
        ((u32)entity->base.flags & K22_ENT_SHADOW_SKIP_MASK) != K22_ENT_SHADOW_SKIP_UNLIT) {
        K22Vec3f center_world;
        AcknexTypesVECTOR start_fixed;
        AcknexTypesVECTOR end_fixed;
        u32 base_mode;
        s32 hit_dist = 0;

        CWorldEntityMgr_GetEntityBoundingBoxCenter(entity, &center_world);
        CMath_GenerateRandomVector(&center_world, &start_fixed.x);
        end_fixed.x = start_fixed.x;
        end_fixed.y = start_fixed.y;
        end_fixed.z = start_fixed.z - *g_ack_floor_range;

        g_bsp_state_4 = (u32)(uintptr_t)entity;
        g_bsp_state_5 = 0U;
        base_mode = (u32)(*g_ack_shadow_mode) | K22_TRACE_FLOOR_BASE_FLAGS;

        if (((u32)entity->base.flags & K22_ENT_SHADOW_CAST_MASK) == 0U ||
            entity->camera_dist_sq >= ren->stencil_shadow_range_sq) {
            hit_dist = CRenderEngine_DispatchTraceRay(
                (const K22Vec3f *)&start_fixed,
                (const K22Vec3f *)&end_fixed,
                base_mode | K22_TRACE_FLOOR_LIGHT_PASS);
        } else {
            hit_dist = CRenderEngine_DispatchTraceRay(
                (const K22Vec3f *)&start_fixed,
                (const K22Vec3f *)&end_fixed,
                base_mode | K22_TRACE_FLOOR_SHADOW_PASS);
            if (hit_dist > 0) {
                entity->shadow_floor_z = (f32)g_ack_target[2] / ACKNEX_FIXED_SCALE_F;
                entity->shadow_floor_normal.x = -((f32)g_ack_normal[0] / ACKNEX_FIXED_SCALE_F);
                entity->shadow_floor_normal.y = -((f32)g_ack_normal[1] / ACKNEX_FIXED_SCALE_F);
                entity->shadow_floor_normal.z = -((f32)g_ack_normal[2] / ACKNEX_FIXED_SCALE_F);
            }
            if (g_bsp_state_5 != 0U) {
                hit_dist = CRenderEngine_DispatchTraceRay(
                    (const K22Vec3f *)&start_fixed,
                    (const K22Vec3f *)&end_fixed,
                    base_mode | K22_TRACE_FLOOR_BOTH_PASSES | K22_TRACE_FLOOR_LIGHT_PASS);
            }
        }

        if (hit_dist <= 0) {
            entity->base.floor_dist = (var)K22_TRACE_RAY_Z_FAILURE;
            CRenderEngine_ResetRenderTargetParams(entity->render_slot);
            entity->internal_flags &= ~K22_RENDENT_FLAG_HAS_FLOOR_HIT;
        } else {
            s32 avg_color;
            entity->base.floor_dist = (var)hit_dist;
            entity->floor_light = (s16)(*g_ack_tex_light >> ACK_FIXED_SHIFT);
            entity->fog_color_idx = (u8)(*g_ack_tex_fog >> ACK_FIXED_SHIFT);
            avg_color = (g_ack_tex_color[2] + g_ack_tex_color[1] + g_ack_tex_color[0]) / 3;
            entity->light_blue = (s16)((g_ack_tex_color[0] - avg_color) >> ACK_FIXED_SHIFT);
            entity->light_green = (s16)((g_ack_tex_color[1] - avg_color) >> ACK_FIXED_SHIFT);
            entity->light_red = (s16)((g_ack_tex_color[2] - avg_color) >> ACK_FIXED_SHIFT);
            entity->internal_flags |= K22_RENDENT_FLAG_HAS_FLOOR_HIT;
        }
    }

    if (((u32)entity->base.flags & K22_ENT_SHADOW_CAST_MASK) != 0U &&
        (entity->internal_flags & K22_RENDENT_FLAG_HAS_FLOOR_HIT) != 0U &&
        (s32)entity->floor_light > ren->shadow_threshold &&
        entity->camera_dist_sq < ren->stencil_shadow_range_sq) {
        entity->internal_flags |= K22_RENDENT_FLAG_CAST_STENCIL;
    } else if (*g_ack_shadow_stencil == 0) {
        entity->internal_flags &= ~K22_RENDENT_FLAG_CAST_STENCIL;
    }

    entity->internal_flags &= ~K22_RENDENT_FLAG_TRACE_FLOOR;
}

void CRenderEngine_RenderModelStencilShadowVolume(
    void *d3d_dev,
    void *mesh,
    const u16 *indices,
    const K22Vec3f *light_pos)
{
    K22Mat4x4 inv_world;
    K22Vec3f local_light_dir;
    K22StencilShadowState *shadow_buf;

    if (g_bsp_state_2 == 0U || (g_bsp_state_3 & K22_BSP_STENCIL_SHADOW_FLAG) == 0U) {
        return;
    }

    if (g_ren_state_618 == 0U) {
        CWorldEntityMgr_CreateQuadVertexBuffer((void *)(uintptr_t)g_ren_state_34);
    }

    mw_proc_0047d82f(&inv_world.m[0][0], NULL, (const f32 *)(uintptr_t)&g_bsp_state_46);
    shadow_buf = (K22StencilShadowState *)(uintptr_t)g_ren_state_618;

    local_light_dir.x = inv_world.m[0][0] * light_pos->x +
                        inv_world.m[1][0] * light_pos->y +
                        inv_world.m[2][0] * light_pos->z +
                        inv_world.m[3][0];
    local_light_dir.y = inv_world.m[0][1] * light_pos->x +
                        inv_world.m[1][1] * light_pos->y +
                        inv_world.m[2][1] * light_pos->z +
                        inv_world.m[3][1];
    local_light_dir.z = inv_world.m[0][2] * light_pos->x +
                        inv_world.m[1][2] * light_pos->y +
                        inv_world.m[2][2] * light_pos->z +
                        inv_world.m[3][2];

    shadow_buf->edge_count = 0U;
    CWorldEntityMgr_BuildMeshSilhouetteShadowEdges(shadow_buf, mesh, indices, local_light_dir);
    CWorldEntityMgr_RenderStencilShadowVolume(shadow_buf, d3d_dev);
}

void CRenderEngine_CalculateVertexDiffuseAndSpecular(
    K22LightProjectedVertex *out_vert,
    const K22Vec3f *normal)
{
    const K22RenderLightingState *ren = (const K22RenderLightingState *)&g_render_engine;
    const K22RenderEntity *entity = (const K22RenderEntity *)(uintptr_t)g_bsp_state_43;
    s32 diffuse_level;
    f32 spec_dot;
    f32 spec_val;
    u32 spec_byte;

    if (((u32)entity->base.flags2 & K22_ENT_FLAG2_UNLIT_NOLIGHT) != 0U) {
        out_vert->diffuse = CRenderEngine_ComputeVertexLightingColor(0, 1);
        out_vert->specular = 0U;
        return;
    }

    diffuse_level = (s32)(ren->entity_diffuse_scale * dot_vec3(&ren->entity_light_dir, normal));
    diffuse_level += ren->entity_ambient_bias;
    if (diffuse_level < 0) {
        diffuse_level = 0;
    } else if (diffuse_level > K22_ALPHA_OPAQUE) {
        diffuse_level = K22_ALPHA_OPAQUE;
    }

    out_vert->diffuse = CRenderEngine_ComputeVertexLightingColor(diffuse_level, 1);
    if (ren->entity_specular_intensity <= 0.0f) {
        out_vert->specular = 0U;
        return;
    }

    spec_dot = dot_vec3(&ren->entity_specular_half_dir, normal);
    if (spec_dot <= 0.0f) {
        return;
    }

    if (ren->entity_specular_power == 0.0f) {
        spec_val = ren->entity_specular_intensity * spec_dot * spec_dot;
    } else {
        spec_val = powf(spec_dot, ren->entity_specular_power) * ren->entity_specular_intensity;
    }

    spec_byte = (u32)(s32)spec_val;
    if ((s32)spec_byte > K22_ALPHA_OPAQUE) {
        spec_byte = K22_ALPHA_OPAQUE;
    }
    out_vert->specular = pack_grayscale_rgb(spec_byte);
}

void CRenderEngine_UpdateSunLightDirectionAndColor(void)
{
    K22RenderLightingState *ren = (K22RenderLightingState *)&g_render_engine;
    f32 sun_pan = (f32)g_ack_sun_angle[0] / ACKNEX_FIXED_SCALE_F;
    f32 sun_tilt = (f32)g_ack_sun_angle[1] / ACKNEX_FIXED_SCALE_F;
    f32 sun_dist = (f32)g_ack_sun_angle[2] / ACKNEX_FIXED_SCALE_F;
    f32 sun_r = (f32)g_ack_sun_light[0] / ACKNEX_FIXED_SCALE_F;
    f32 sun_g = (f32)g_ack_sun_light[1] / ACKNEX_FIXED_SCALE_F;
    f32 sun_b = (f32)g_ack_sun_light[2] / ACKNEX_FIXED_SCALE_F;
    f32 max_rg = (sun_r > sun_g) ? sun_r : sun_g;
    f32 max_rgb = (sun_b >= max_rg) ? sun_b : max_rg;
    K22Vec3f sun_color_rgb;
    f32 tan_tilt;
    f32 shadow_height_scale;

    ren->sun_color_scale = max_rgb * K22_SUN_COLOR_SCALE_F;
    CMath_AnglesToDirectionVector(&ren->sun_pos_temp, sun_pan, sun_tilt);
    CMath_VecScale(&ren->sun_pos_temp, &ren->entity_light_dir_world, ren->sun_color_scale);

    ren->sun_dir.x = ren->sun_target_pos.x - ren->sun_pos_temp.x;
    ren->sun_dir.y = ren->sun_target_pos.y - ren->sun_pos_temp.y;
    ren->sun_dir.z = ren->sun_target_pos.z - ren->sun_pos_temp.z;
    CMath_VecNormalize(&ren->sun_dir);

    ren->sun_dir_packed.x = ren->sun_dir.x;
    ren->sun_dir_packed.y = ren->sun_dir.z;
    ren->sun_dir_packed.z = ren->sun_dir.y;
    ren->sun_dir_packed.w = 0.0f;

    sun_color_rgb.x = ren->sun_dir.x;
    sun_color_rgb.y = ren->sun_dir.y;
    sun_color_rgb.z = ren->sun_dir.z;
    ren->sun_packed_color = CMath_GenerateRandomDword(&sun_color_rgb, 0.0f);

    ren->sun_shadow_offset_dir = ren->sun_pos_temp;
    tan_tilt = tanf(sun_tilt * K22_DEG_TO_RAD_F);
    if (tan_tilt < K22_SUN_TAN_MIN) {
        tan_tilt = K22_SUN_TAN_MIN;
    }

    shadow_height_scale = (f32)(K22_SUN_SHADOW_HEIGHT_NUM / (f64)tan_tilt);
    CMath_VecScale(&ren->sun_shadow_offset_dir, &ren->sun_shadow_offset_dir, shadow_height_scale);
    ren->shadow_offset = (f32)(*g_ack_shadow_offset) / ACKNEX_FIXED_SCALE_F;

    CMath_VecScale(&ren->sun_pos_temp, &ren->sun_pos_temp, sun_dist);
    CMath_GenerateRandomVector(&ren->sun_pos_temp, g_ack_sun_pos);

    ren->sun_pos_and_range.x = ren->sun_pos_temp.x;
    ren->sun_pos_and_range.y = ren->sun_pos_temp.z;
    ren->sun_pos_and_range.z = ren->sun_pos_temp.y;
    ren->sun_pos_and_range.w = 0.0f;
}
