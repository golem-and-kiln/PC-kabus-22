/* Entity shading/light vectors, dynamic light scene sync, particle light pass, and lightmapped BSP surface drawing. */

#include "render/lighting_shadows_ops.h"
#include <string.h>

static f32 read_f32_bits(u32 raw_bits)
{
    f32 float_val = 0.0f;

    memcpy(&float_val, &raw_bits, sizeof(float_val));
    return float_val;
}

static void set_render_state(K22BspD3dDevice9 *device, u32 state, u32 value)
{
    device->lpVtbl->SetRenderState(device, state, value);
}

static void set_tss_cached(K22BspD3dDevice9 *device, s32 *cached, u32 stage, u32 type, s32 value)
{
    if (*cached != value) {
        *cached = value;
        device->lpVtbl->SetTextureStageState(device, stage, type, (u32)value);
    }
}

static void set_tss_colorop_modulate2x(
    K22BspD3dDevice9 *device,
    K22RenderLightingState *ren,
    u32 stage,
    s32 *cached_colorop)
{
    s32 cap_flag = (s32)g_ren_state_8;

    if (*cached_colorop == (s32)K22_D3DTOP_MODULATE2X) {
        return;
    }

    *cached_colorop = (s32)K22_D3DTOP_MODULATE2X;
    if (cap_flag < 0) {
        device->lpVtbl->SetTextureStageState(device, stage, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE2X);
        if (device->lpVtbl->ValidateDevice(device, &ren->validate_device_passes) != K22_D3DERR_UNSUPPORTEDCOLOROP) {
            g_bsp_state_3 |= K22_BSP_HARDWARE_LIGHT_FLAG;
            g_ren_state_8 = 1U;
            device->lpVtbl->SetTextureStageState(device, stage, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE2X);
            return;
        }
        g_bsp_state_3 &= ~K22_BSP_HARDWARE_LIGHT_FLAG;
        g_ren_state_8 = 0U;
        device->lpVtbl->SetTextureStageState(device, stage, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE);
    } else if (cap_flag != 0) {
        device->lpVtbl->SetTextureStageState(device, stage, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE2X);
    } else {
        device->lpVtbl->SetTextureStageState(device, stage, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE);
    }
}

static void set_tss_alphaop_modulate(
    K22BspD3dDevice9 *device,
    K22RenderLightingState *ren,
    u32 stage,
    s32 *cached_alphaop)
{
    s32 cap_flag = (s32)g_ren_state_7;

    if (*cached_alphaop == (s32)K22_D3DTOP_MODULATE) {
        return;
    }

    *cached_alphaop = (s32)K22_D3DTOP_MODULATE;
    if (cap_flag < 0) {
        device->lpVtbl->SetTextureStageState(device, stage, K22_D3DTSS_ALPHAOP, K22_D3DTOP_MODULATE);
        if (device->lpVtbl->ValidateDevice(device, &ren->validate_device_passes) != K22_D3DERR_UNSUPPORTEDALPHAOP) {
            g_ren_state_7 = 1U;
            device->lpVtbl->SetTextureStageState(device, stage, K22_D3DTSS_ALPHAOP, K22_D3DTOP_MODULATE);
            return;
        }
        g_ren_state_7 = 0U;
        device->lpVtbl->SetTextureStageState(device, stage, K22_D3DTSS_ALPHAOP, K22_D3DTOP_SELECTARG2);
    } else if (cap_flag != 0) {
        device->lpVtbl->SetTextureStageState(device, stage, K22_D3DTSS_ALPHAOP, K22_D3DTOP_MODULATE);
    } else {
        device->lpVtbl->SetTextureStageState(device, stage, K22_D3DTSS_ALPHAOP, K22_D3DTOP_SELECTARG2);
    }
}

static void set_alpha_blend_and_z_states(
    K22BspD3dDevice9 *device,
    K22RenderLightingState *ren,
    bool preserve_z_write)
{
    if (ren->cached_alpha_blend_mode != 2) {
        ren->cached_alpha_blend_mode = 2;
        set_render_state(device, K22_D3DRS_ALPHABLENDENABLE, 1U);
        set_render_state(device, K22_D3DRS_SRCBLEND, K22_D3DBLEND_SRCALPHA);
        set_render_state(device, K22_D3DRS_DESTBLEND, K22_D3DBLEND_INVSRCALPHA);
    }

    if (preserve_z_write) {
        if (ren->cached_z_mode != 1) {
            ren->cached_z_mode = 1;
            set_render_state(device, K22_D3DRS_ZENABLE, 1U);
            set_render_state(device, K22_D3DRS_ZWRITEENABLE, 1U);
        }
    } else if (ren->cached_z_mode != 2) {
        ren->cached_z_mode = 2;
        set_render_state(device, K22_D3DRS_ZENABLE, 1U);
        set_render_state(device, K22_D3DRS_ZWRITEENABLE, 0U);
    }
}

static void update_turbulent_water_texture(K22BspTexHeader *tex, K22BspTexDesc *tex_desc)
{
    s32 width = tex->width;
    s32 height = tex->height;
    u32 mask_w = (u32)(width - 1);
    u32 mask_h = (u32)(height - 1);
    s32 log2_w = CMath_CalcLog2(width);
    f64 width_f = (f64)width;
    s32 phase = (s32)(width_f * ((f32)*g_ack_turb_speed / ACKNEX_FIXED_SCALE_F) * g_sim_clock_seconds);
    u32 phase_masked = (u32)phase & mask_w;
    f32 amplitude = (f32)(width_f * ((f32)*g_ack_turb_range / ACKNEX_FIXED_SCALE_F) * K22_TURB_AMP_SCALE);
    f32 freq = (f32)(K22_TURB_TWO_PI / (f64)(s32)mask_w);
    u16 *locked_pixels;
    s32 i;

    tex->turb_stamp = g_ren_state_17;
    for (i = 0; i < width; i += 1) {
        f32 wave = CMath_MathCos((f32)((u32)i + phase_masked) * freq) + 1.0f;
        g_render_trig_lut[i] = (u32)(s32)(wave * amplitude);
    }

    locked_pixels = (u16 *)CRenderEngine_LockTextureLevel(tex_desc, 0U);
    if (locked_pixels != NULL && tex->bytespp == 2) {
        const u8 *tex_bytes = (const u8 *)tex;
        const u16 *src_pixels = (const u16 *)(tex_bytes + tex->mip_offsets[0]);
        s32 row;

        for (row = 0; row < width; row += 1) {
            s32 col;
            for (col = 0; col < height; col += 1) {
                u32 src_x = (g_render_trig_lut[col] + (u32)row) & mask_w;
                u32 src_y = (g_render_trig_lut[row] + (u32)col) & mask_h;
                *locked_pixels = src_pixels[src_x + (src_y << ((u32)log2_w & K22_LIGHT_BIT_SHIFT_MASK))];
                locked_pixels += 1;
            }
        }
    }

    CRenderEngine_ResetRenderTargetSurface(tex_desc);
}

static void build_bsp_surface_mesh_vertices(
    K22RenderLightingState *ren,
    K22LightmappedSurface *surface,
    const K22SurfaceTexInfo *texinfo,
    f32 tex_w,
    f32 tex_h,
    bool has_lightmap_pass)
{
    s32 vert_count = (s32)g_ren_state_395;
    bool use_center_fan = (surface->flags & K22_SURF_FLAG_CENTER_FAN) != 0U;
    K22BspMeshVertex *base_verts;
    K22BspMeshVertex *out_vert;
    const K22BspCornerVertex *corner;
    f32 norm_x = read_f32_bits(g_ren_state_398);
    f32 norm_y = read_f32_bits(g_ren_state_400);
    f32 norm_z = read_f32_bits(g_ren_state_399);
    u8 shift_idx = surface->lightmap_shift;
    f32 lm_scale = ren->lmap_uv_scale[shift_idx];
    f32 lm_bias = ren->lmap_uv_bias[shift_idx];
    f32 lm_trim = ren->lmap_uv_trim[shift_idx];
    const K22BspMaterial *mat;
    s32 i;

    if (surface->mesh_verts == NULL) {
        s32 alloc_verts = use_center_fan ? (vert_count + 2) : vert_count;
        surface->mesh_verts = CRenderEngine_AllocLevelMemory((u32)alloc_verts * (u32)sizeof(K22BspMeshVertex));
    }

    base_verts = (K22BspMeshVertex *)surface->mesh_verts;
    out_vert = base_verts;
    if (use_center_fan) {
        memset(base_verts, 0, sizeof(K22BspMeshVertex));
        out_vert = base_verts + 1;
    }

    corner = (const K22BspCornerVertex *)(uintptr_t)g_ren_state_402;
    for (i = 0; i < vert_count; i += 1) {
        f32 base_u = corner->pos.x * texinfo->vecs[0][0] +
                     corner->pos.y * texinfo->vecs[0][1] +
                     corner->pos.z * texinfo->vecs[0][2] +
                     texinfo->vecs[0][3];
        f32 base_v = corner->pos.x * texinfo->vecs[1][0] +
                     corner->pos.y * texinfo->vecs[1][1] +
                     corner->pos.z * texinfo->vecs[1][2] +
                     texinfo->vecs[1][3];
        f32 offset_u = base_u;
        f32 offset_v = base_v;

        out_vert->pos.x = corner->pos.x;
        out_vert->pos.y = corner->pos.z;
        out_vert->pos.z = corner->pos.y;
        out_vert->normal.x = norm_x;
        out_vert->normal.y = norm_y;
        out_vert->normal.z = norm_z;

        if (g_ren_state_481 != 0U) {
            offset_u += ren->tex_uv_offset_u;
            offset_v += ren->tex_uv_offset_v;
        }

        if (has_lightmap_pass) {
            f32 lm_u = base_u - (f32)(surface->tex_mins[0] - (s32)surface->lightmap_x);
            f32 lm_v = base_v - (f32)(surface->tex_mins[1] - (s32)surface->lightmap_y);
            out_vert->u1 = offset_u / tex_w;
            out_vert->v1 = offset_v / tex_h;
            out_vert->u0 = ((lm_u - lm_u * lm_trim) + lm_bias) / lm_scale;
            out_vert->v0 = ((lm_v - lm_v * lm_trim) + lm_bias) / lm_scale;
        } else {
            out_vert->u0 = offset_u / tex_w;
            out_vert->v0 = offset_v / tex_h;
        }

        if (use_center_fan) {
            base_verts->pos.x += out_vert->pos.x;
            base_verts->pos.y += out_vert->pos.y;
            base_verts->pos.z += out_vert->pos.z;
            base_verts->u0 += out_vert->u0;
            base_verts->v0 += out_vert->v0;
            base_verts->u1 += out_vert->u1;
            base_verts->v1 += out_vert->v1;
        }

        out_vert += 1;
        corner += 1;
    }

    mat = (const K22BspMaterial *)(uintptr_t)g_ren_state_31;
    if (!use_center_fan) {
        if (((u32)mat->base.flags & (u32)TANGENT) != 0U) {
            CRenderEngine_ComputePolygonVertexNormals(base_verts, (u32)vert_count);
        }
        return;
    }

    {
        f32 inv_count = 1.0f / (f32)vert_count;
        base_verts->pos.x *= inv_count;
        base_verts->pos.y *= inv_count;
        base_verts->pos.z *= inv_count;
        base_verts->u0 *= inv_count;
        base_verts->v0 *= inv_count;
        base_verts->u1 *= inv_count;
        base_verts->v1 *= inv_count;
        base_verts->normal.x = norm_x;
        base_verts->normal.y = norm_y;
        base_verts->normal.z = norm_z;

        if (((u32)mat->base.flags & (u32)TANGENT) != 0U) {
            CRenderEngine_ComputePolygonVertexNormals(base_verts, (u32)(vert_count + 1));
        }
        *out_vert = base_verts[1];
    }
}

static void draw_bsp_triangle_fan(
    K22BspD3dDevice9 *device,
    const K22RenderLightingState *ren,
    const K22LightmappedSurface *surface,
    s32 vert_count)
{
    const K22BspMeshVertex *verts = (const K22BspMeshVertex *)surface->mesh_verts;
    s32 prim_count;

    if ((surface->flags & K22_SURF_FLAG_CENTER_FAN) != 0U && ren->hw_point_or_spot_active != 0) {
        prim_count = vert_count;
    } else {
        if ((surface->flags & K22_SURF_FLAG_CENTER_FAN) != 0U) {
            verts += 1;
        }
        prim_count = vert_count - 2;
    }

    g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
        device,
        K22_D3DPT_TRIANGLEFAN,
        (u32)prim_count,
        verts,
        (u32)sizeof(K22BspMeshVertex));
}

s32 CRenderEngine_ComputeEntityShadingAndLightVectors(void)
{
    K22RenderLightingState *ren = (K22RenderLightingState *)&g_render_engine;
    const K22RenderEntity *entity = (const K22RenderEntity *)(uintptr_t)g_bsp_state_43;
    s32 ambient;
    s32 albedo_ambient;
    K22Vec3f view_dir;
    K22Vec3f half_dir;

    if (ren->unlit_override_flag != 0) {
        ambient = K22_DEFAULT_UNLIT_AMBIENT;
        ren->entity_diffuse_scale = 0.0f;
    } else if ((entity->internal_flags & K22_RENDENT_FLAG_UNLIT_DYNAMIC) == 0U) {
        ambient = CRenderEngine_ComputeEntityAmbientBrightness();
        if ((entity->internal_flags & K22_RENDENT_FLAG_STATIC_LIT) == 0U) {
            ambient += (s32)entity->floor_light;
        } else if ((entity->internal_flags & K22_RENDENT_FLAG_BRIGHT_AMBIENT) != 0U) {
            ambient += K22_AMBIENT_BRIGHT_BOOST;
        }

        if (ren->global_fog_color_idx != 0) {
            ren->entity_fog_mode = (u32)ren->global_fog_color_idx;
        } else {
            u8 fog_idx = entity->fog_color_idx;
            ren->entity_fog_mode = (fog_idx == 0U || fog_idx > K22_TEXINFO_MAX_FOG_INDEX)
                ? 0U
                : (u32)fog_idx;
        }

        if ((entity->internal_flags & K22_RENDENT_FLAG_UNLIT_DYNAMIC) == 0U) {
            CRenderEngine_AccumulateDynamicPointLightsAtPos(&entity->world_pos.x, ren->active_sw_light_mask);
        }
    } else {
        if (((u32)entity->base.flags2 & K22_ENT_FLAG2_UNLIT_NOLIGHT) != 0U) {
            ren->entity_diffuse_scale = 0.0f;
            ren->entity_ambient_bias = 0;
            ren->entity_fog_mode = 0U;
            return 0;
        }
        ambient = (s32)entity->packed_ambient;
        ren->entity_fog_mode = 0U;
    }

    albedo_ambient = (s32)entity->packed_albedo * ambient;
    if ((g_bsp_state_3 & K22_BSP_HARDWARE_LIGHT_FLAG) == 0U) {
        ren->entity_diffuse_scale = (f32)((f64)albedo_ambient * K22_SW_SHADE_SCALE_F);
        if ((f32)ambient + ren->entity_diffuse_scale > (f32)K22_SW_SHADE_MAX_TOTAL) {
            ren->entity_diffuse_scale = (f32)(K22_SW_SHADE_MAX_TOTAL - ambient);
        }
    } else {
        ren->entity_diffuse_scale = (f32)((f64)albedo_ambient * K22_HW_SHADE_SCALE_F);
        if (ambient > K22_HW_AMBIENT_SOFT_LIMIT) {
            ambient -= (ambient - K22_HW_AMBIENT_SOFT_LIMIT) >> 1;
            if (ambient > K22_HW_AMBIENT_HARD_LIMIT) {
                ambient = K22_HW_AMBIENT_HARD_LIMIT;
            }
        }
        if ((f32)ambient + ren->entity_diffuse_scale > (f32)K22_HW_SHADE_MAX_TOTAL) {
            ren->entity_diffuse_scale = (f32)(K22_HW_SHADE_MAX_TOTAL - ambient);
        }
    }

    CMath_TransformVectorByMatrix3x3(&ren->entity_light_dir_world, &ren->entity_rot_mat, &ren->entity_light_dir);
    if ((entity->internal_flags & K22_RENDENT_FLAG_SPECULAR_MASK) == 0U) {
        ren->entity_specular_intensity = 0.0f;
    } else {
        ren->entity_specular_intensity = ren->entity_diffuse_scale;
        ren->entity_diffuse_scale = (f32)((f64)ren->entity_diffuse_scale * K22_SPECULAR_ATTEN_FACTOR);
    }

    if (entity->packed_albedo <= K22_SPECULAR_ALBEDO_THRESHOLD) {
        ren->entity_specular_power = 0.0f;
    } else {
        f32 spec_step = (f32)((f64)(s32)(entity->packed_albedo - K22_SPECULAR_ALBEDO_THRESHOLD) *
                              (f64)K22_SPECULAR_POWER_STEP_F);
        ren->entity_specular_power = spec_step + K22_SPECULAR_POWER_BASE_F;
        ren->entity_specular_intensity += spec_step;
    }

    view_dir.x = read_f32_bits(g_ren_state_458) - entity->world_pos.x;
    view_dir.y = read_f32_bits(g_ren_state_459) - entity->world_pos.y;
    view_dir.z = read_f32_bits(g_ren_state_460) - entity->world_pos.z;
    CMath_VecNormalize(&view_dir);

    half_dir.x = view_dir.x - ren->sun_dir.x;
    half_dir.y = view_dir.y - ren->sun_dir.y;
    half_dir.z = view_dir.z - ren->sun_dir.z;
    CMath_VecNormalize(&half_dir);
    CMath_TransformVectorByMatrix3x3(&half_dir, &ren->entity_rot_mat, &ren->entity_specular_half_dir);

    ren->entity_ambient_bias = ambient;
    return ambient;
}

void CRenderEngine_RenderDynamicSceneLights(void)
{
    K22RenderLightingState *ren = (K22RenderLightingState *)&g_render_engine;
    K22Vec3f saved_axis_u;
    K22Vec3f saved_axis_v;
    AcknexTypesPARTICLE *particle;

    CRenderEngine_RestoreDefaultRenderStates();
    saved_axis_u = ren->particle_axis_u;
    saved_axis_v = ren->particle_axis_v;

    CMath_VecScale(&ren->particle_axis_u, &ren->particle_axis_u, read_f32_bits(g_ren_state_563));
    CMath_VecScale(&ren->particle_axis_v, &ren->particle_axis_v, read_f32_bits(g_ren_state_564));

    for (particle = g_particle_pool_mgr.active_list_head;
         particle != NULL;
         particle = (AcknexTypesPARTICLE *)particle->link.next) {
        if (particle->size != 0 && ((u32)particle->flags & K22_PARTICLE_FLAG_INVISIBLE) == 0U) {
            CRenderEngine_RenderParticleOrBeamQuad(particle);
        }
    }

    ren->particle_axis_u = saved_axis_u;
    ren->particle_axis_v = saved_axis_v;
    Acknex_NoOpPortalHook(NULL, NULL);
}

void CRenderEngine_SyncSceneLightsToD3DDevice(void)
{
    K22RenderLightingState *ren = (K22RenderLightingState *)&g_render_engine;
    K22LightD3dDevice9 *device = (K22LightD3dDevice9 *)(uintptr_t)g_ren_state_34;
    LightingShadowsCoreK22LightSlot *sun_slot;
    LightingShadowsCoreK22LightSlot *slots;
    s32 max_lights = (s32)g_ren_state_21;
    s32 i;

    CRenderEngine_UpdateSunLightDirectionAndColor();
    ren->light_frame_counter += 1U;
    ren->active_sw_light_mask = 0U;

    sun_slot = ren->sun_light_slot;
    if (*g_ack_d3d_transform != 0 && *g_ack_sun_light != 0) {
        if (sun_slot == NULL) {
            sun_slot = CWorldEntityMgr_FindOrAllocEntityMaterialSlot((AcknexTypesENTITY *)(uintptr_t)g_ren_state_2);
            ren->sun_light_slot = sun_slot;
            if (sun_slot != NULL) {
                sun_slot->d3d_light.type = K22_LIGHT_TYPE_DIRECTIONAL;
                sun_slot->range = 1.0f;
            }
        }
    } else if (sun_slot != NULL) {
        CWorldEntityMgr_ReleaseEntityRenderSlot((AcknexTypesENTITY *)(uintptr_t)g_ren_state_2);
        sun_slot = NULL;
        ren->sun_light_slot = NULL;
        g_ren_state_3 = (u32)-1;
    }

    ren->hw_point_or_spot_active = 0;
    if (max_lights <= 0) {
        ren->force_reenable_d3d_lights = 0;
        return;
    }

    slots = (LightingShadowsCoreK22LightSlot *)(uintptr_t)g_ren_state_89;
    for (i = 0; i < max_lights; i += 1) {
        LightingShadowsCoreK22LightSlot *slot = &slots[i];

        if (slot->entity == NULL) {
            continue;
        }

        if (slot != sun_slot) {
            CRenderEngine_SetupLightAttenuationAndRange(slot);
            CRenderEngine_SetupLightColorFromEntity(slot);
        }

        if (*g_ack_d3d_transform == 0) {
            u32 light_bit = 1U << ((u32)i & K22_LIGHT_BIT_SHIFT_MASK);
            const K22BspLevelPtrs *bsp_level = (const K22BspLevelPtrs *)(uintptr_t)g_bsp_state_14;
            ren->active_sw_light_mask |= light_bit;
            CRenderEngine_TagBspSurfacesInLightRadius(slot, light_bit, bsp_level->bsp_nodes, bsp_level->surfaces);
            continue;
        }

        if (slot == sun_slot) {
            f32 sun_intensity = ((f32)*g_ack_sun_light / ACKNEX_FIXED_SCALE_F) * K22_SUN_COLOR_SCALE_F;

            slot->d3d_light.direction.x = ren->sun_dir.x;
            slot->d3d_light.direction.y = ren->sun_dir.z;
            slot->d3d_light.direction.z = ren->sun_dir.y;
            slot->d3d_light.attenuation0 = 0.0f;
            slot->d3d_light.attenuation1 = 0.0f;
            slot->d3d_light.range = 1.0f;
            g_ren_state_3 = (u32)i;

            slot->d3d_light.diffuse_r = sun_intensity;
            slot->d3d_light.diffuse_g = sun_intensity;
            slot->d3d_light.diffuse_b = sun_intensity;
            slot->d3d_light.specular_r = sun_intensity;
            slot->d3d_light.specular_g = sun_intensity;
            slot->d3d_light.specular_b = sun_intensity;
            slot->d3d_light.ambient_r = sun_intensity;
            slot->d3d_light.ambient_g = sun_intensity;
            slot->d3d_light.ambient_b = sun_intensity;
            slot->d3d_light.ambient_a = sun_intensity;
            slot->d3d_light.specular_a = slot->d3d_light.diffuse_a;
        } else {
            const K22RenderEntity *light_ent = (const K22RenderEntity *)slot->entity;
            s32 light_type = slot->d3d_light.type;

            if (light_type == K22_LIGHT_TYPE_DIRECTIONAL || light_type == K22_LIGHT_TYPE_SPOT) {
                K22Vec3f light_dir;
                CMath_AnglesToDirectionVector(&light_dir, light_ent->world_angles.x, light_ent->world_angles.y);
                slot->d3d_light.direction.x = light_dir.x;
                slot->d3d_light.direction.y = light_dir.z;
                slot->d3d_light.direction.z = light_dir.y;
            }

            if (light_type == K22_LIGHT_TYPE_POINT || light_type == K22_LIGHT_TYPE_SPOT) {
                if (*g_ack_d3d_lightres != 0 || light_type == K22_LIGHT_TYPE_SPOT) {
                    ren->hw_point_or_spot_active = 1;
                } else {
                    ren->hw_point_or_spot_active = 0;
                }
                slot->d3d_light.position.x = light_ent->world_pos.x;
                slot->d3d_light.position.y = light_ent->world_pos.z;
                slot->d3d_light.position.z = light_ent->world_pos.y;
            }
        }

        if (ren->force_reenable_d3d_lights != 0 || (slot->flags & K22_LIGHT_SLOT_ENABLED) == 0U) {
            g_ren_state_68 = (u32)device->lpVtbl->LightEnable(device, (u32)i, 1);
            slot->flags |= K22_LIGHT_SLOT_ENABLED;
        }
        g_ren_state_68 = (u32)device->lpVtbl->SetLight(device, (u32)i, &slot->d3d_light);
        sun_slot = ren->sun_light_slot;
    }

    ren->force_reenable_d3d_lights = 0;
}

void CRenderEngine_RenderLightmappedBspSurface(void)
{
    K22RenderLightingState *ren = (K22RenderLightingState *)&g_render_engine;
    K22BspD3dDevice9 *device = (K22BspD3dDevice9 *)ren->d3d_device;
    K22LightmappedSurface *surface = (K22LightmappedSurface *)(uintptr_t)g_ren_state_401;
    K22SurfaceTexInfo *texinfo;
    K22RenderEntity *entity;
    s32 vert_count;
    s32 surface_alpha;
    bool has_alpha_channel = false;
    bool unlit_mode = false;
    bool has_lightmap_pass = false;
    K22BspTexHeader *tex;
    K22BspTexDesc *tex_desc;
    f32 tex_w;
    f32 tex_h;
    K22BspTexDesc *lightmap_tex = NULL;

    if ((surface->flags & K22_SURF_FLAG_SKIP_SHADOW) != 0U) {
        return;
    }

    *g_ack_num_vismappolys += ACK_VAR_FROM_INT(1);
    vert_count = (s32)g_ren_state_395;
    *g_ack_num_vistriangles += ACK_VAR_FROM_INT(vert_count);

    entity = (K22RenderEntity *)(uintptr_t)g_ren_state_481;
    texinfo = surface->texinfo;
    if (texinfo->texture == NULL) {
        return;
    }

    surface_alpha = (s32)g_ren_state_550;
    if ((texinfo->flags & K22_TEXINFO_FLAG_TRANSLUCENT) != 0U) {
        if (g_portal_pass_active != 0) {
            return;
        }
        if (g_active_view->base.portal != NULL) {
            s32 fade_val = (entity != NULL)
                ? (s32)((f64)entity->packed_albedo * (f64)texinfo->anim_b * K22_MIRROR_ALPHA_ENT_SCALE)
                : (s32)((f64)texinfo->anim_b * K22_MIRROR_ALPHA_BSP_SCALE);
            surface_alpha = K22_ALPHA_OPAQUE - fade_val;
        }
    }

    if ((surface->flags & K22_SURF_FLAG_SKIP_PASS_MASK) != 0U) {
        return;
    }

    if (entity == NULL) {
        ren->ambient_light_level = (s32)g_ren_state_549 + K22_AMBIENT_BASE_BIAS;
        CRenderEngine_ApplySamplerFilterState(1U);
        CRenderEngine_SetTextureFilterMode(texinfo->anim_b);
        CRenderEngine_SetFogEnableState(ren->current_fog_mode);
    } else {
        K22RenderEntity *bsp_ent = (K22RenderEntity *)(uintptr_t)g_bsp_state_43;
        if (ren->last_uv_entity != (AcknexTypesENTITY *)bsp_ent) {
            CMath_TransformVectorToViewSpace((const K22Vec3f *)&g_ren_state_475, &ren->camera_view_pos);
            bsp_ent = (K22RenderEntity *)(uintptr_t)g_bsp_state_43;
        }
        if (bsp_ent->base.skill[48] == 0 && bsp_ent->base.skill[49] == 0) {
            ren->tex_uv_offset_u = 0.0f;
            ren->tex_uv_offset_v = 0.0f;
        } else {
            CRenderEngine_CalculateMaterialTextureUVOffsets();
            surface->flags &= ~K22_SURF_FLAG_LIGHT_DIRTY;
        }
        ren->ambient_light_level = CRenderEngine_GetEffectiveAmbientLight();
        CRenderEngine_ApplySamplerFilterState((~(u32)bsp_ent->internal_flags_hi) & 1U);
        has_alpha_channel = ((bsp_ent->internal_flags & K22_BSP_STENCIL_SHADOW_FLAG) != 0U);
        if ((bsp_ent->internal_flags & K22_RENDENT_FLAG_ALPHA_OVERRIDE) != 0U &&
            (u32)surface_alpha >= (u32)bsp_ent->packed_alpha) {
            surface_alpha = (s32)bsp_ent->packed_alpha;
        }
        CRenderEngine_ApplyMaterialTextureFilterState();
    }

    ren->last_uv_entity = (AcknexTypesENTITY *)(uintptr_t)g_bsp_state_43;
    tex = CRenderEngine_SelectTextureVariationFrame(texinfo->texture);
    if (tex->d3d_tex_descs[0] == NULL) {
        CWorldEntityMgr_CreateTextureMipmaps(tex);
    }

    if ((surface->flags & K22_SURF_FLAG_TURB_RIPPLE) != 0U) {
        CRenderEngine_ApplyMipmapLodBias(0, *g_ack_mip_shaded);
    } else {
        var mip_bias = ((surface->flags & K22_SURF_FLAG_UNLIT_SURFACE) != 0U)
            ? *g_ack_mip_flat
            : *g_ack_mip_shaded;
        CRenderEngine_ApplyMipmapLodBias(*g_ack_d3d_mipmapping, mip_bias);
    }

    tex_desc = (K22BspTexDesc *)tex->d3d_tex_descs[0];
    ren->current_tex_desc = tex_desc;
    if (tex_desc == NULL) {
        return;
    }

    tex_w = (f32)tex_desc->src_width;
    tex_h = (f32)tex_desc->src_height;

    if ((surface->flags & K22_SURF_FLAG_TURB_RIPPLE) != 0U && tex->turb_stamp != g_ren_state_17) {
        update_turbulent_water_texture(tex, tex_desc);
    }

    if ((texinfo->flags & K22_SURF_FLAG_UNLIT_SURFACE) != 0U) {
        has_alpha_channel = true;
    }
    if (has_alpha_channel && (tex_desc->flags & K22_TEXDESC_FLAG_HAS_ALPHA) == 0U) {
        CRenderEngine_EnsureBmapD3DTextureAndAlpha(tex_desc, 1);
    }

    if ((surface->flags & K22_SURF_FLAG_UNLIT_SURFACE) == 0U && !has_alpha_channel) {
        K22BspMaterial *mat = (K22BspMaterial *)CRenderEngine_NullRenderStateHook(tex, (AcknexTypesMATERIAL *)(uintptr_t)g_core_state_36);
        g_ren_state_31 = (u32)(uintptr_t)mat;
        ren->vertex_ambient_argb = (u32)CRenderEngine_ComputeAmbientLightIntensity(texinfo, NULL, 0);
        unlit_mode = true;
        lightmap_tex = (K22BspTexDesc *)surface->lightmap_d3dtex;

        if (lightmap_tex == NULL) {
            ren->vertex_ambient_argb += (u32)g_ren_state_397;
            set_tss_colorop_modulate2x(device, ren, 0U, &ren->cached_tss0_colorop);
            set_tss_cached(device, &ren->cached_tss0_alphaop, 0U, K22_D3DTSS_ALPHAOP, (s32)K22_D3DTOP_DISABLE);
            set_tss_cached(device, &ren->cached_tss1_colorop, 1U, K22_D3DTSS_COLOROP, (s32)K22_D3DTOP_DISABLE);
            set_tss_cached(device, &ren->cached_tss1_alphaop, 1U, K22_D3DTSS_ALPHAOP, (s32)K22_D3DTOP_DISABLE);
            CRenderEngine_SetTextureStage0Ops(2, 2);
            CRenderEngine_SetCachedTextureStage(0, tex_desc);
        } else {
            has_lightmap_pass = true;
            set_tss_cached(device, &ren->cached_tss0_colorop, 0U, K22_D3DTSS_COLOROP, (s32)K22_D3DTOP_MODULATEALPHA_ADDCOLOR);
            set_tss_cached(device, &ren->cached_tss0_alphaop, 0U, K22_D3DTSS_ALPHAOP, (s32)K22_D3DTOP_DISABLE);
            set_tss_colorop_modulate2x(device, ren, 1U, &ren->cached_tss1_colorop);
            set_tss_cached(device, &ren->cached_tss1_alphaop, 1U, K22_D3DTSS_ALPHAOP, (s32)K22_D3DTOP_DISABLE);
            CRenderEngine_SetTextureStage0Ops(2, 2);
            CRenderEngine_SetCachedTextureStage(0, lightmap_tex);
            CRenderEngine_SetCachedTextureStage(1, tex_desc);
        }
    } else {
        K22BspMaterial *mat = NULL;
        if (entity != NULL) {
            const K22RenderEntity *bsp_ent = (const K22RenderEntity *)(uintptr_t)g_bsp_state_43;
            mat = (K22BspMaterial *)bsp_ent->base.material;
        }
        if (mat == NULL) {
            mat = (K22BspMaterial *)tex->material;
        }
        if (mat == NULL) {
            mat = (K22BspMaterial *)(uintptr_t)g_ren_state_32;
        }
        g_ren_state_31 = (u32)(uintptr_t)mat;
        ren->vertex_ambient_argb = (u32)CRenderEngine_ComputeAmbientLightIntensity(texinfo, NULL, 0);

        set_tss_cached(device, &ren->cached_tss1_colorop, 1U, K22_D3DTSS_COLOROP, (s32)K22_D3DTOP_DISABLE);
        set_tss_cached(device, &ren->cached_tss1_alphaop, 1U, K22_D3DTSS_ALPHAOP, (s32)K22_D3DTOP_DISABLE);
        set_tss_cached(device, &ren->cached_tss0_colorop, 0U, K22_D3DTSS_COLOROP, (s32)K22_D3DTOP_MODULATE);
        set_tss_cached(device, &ren->cached_tss0_alphaop, 0U, K22_D3DTSS_ALPHAOP, (s32)K22_D3DTOP_DISABLE);
        CRenderEngine_SetTextureStage0Ops(2, 2);
        if (ren->cached_stage_textures[0] != tex_desc) {
            ren->cached_stage_textures[0] = tex_desc;
            g_ren_state_68 = (u32)device->lpVtbl->SetTexture(device, 0U, tex_desc->d3d_texture);
        }
    }

    if (ren->cached_alpha_blend_mode != 0) {
        ren->cached_alpha_blend_mode = 0;
        set_render_state(device, K22_D3DRS_ALPHABLENDENABLE, 0U);
    }
    if (ren->cached_z_mode != 1) {
        ren->cached_z_mode = 1;
        set_render_state(device, K22_D3DRS_ZENABLE, 1U);
        set_render_state(device, K22_D3DRS_ZWRITEENABLE, 1U);
    }
    CRenderEngine_SetFogEnableState(ren->current_fog_mode);

    if (surface_alpha < K22_ALPHA_OPAQUE) {
        bool preserve_z_write = (surface_alpha == (s32)g_ren_state_550) ||
                                ((texinfo->flags & K22_TEXINFO_FLAG_TRANSLUCENT) != 0U);
        if (ren->cached_alpha_test != 0) {
            ren->cached_alpha_test = 0;
            set_render_state(device, K22_D3DRS_ALPHATESTENABLE, 0U);
        }
        set_tss_alphaop_modulate(device, ren, 0U, &ren->cached_tss0_alphaop);
        set_tss_alphaop_modulate(device, ren, 1U, &ren->cached_tss1_alphaop);
        set_alpha_blend_and_z_states(device, ren, preserve_z_write);
    } else if (has_alpha_channel) {
        if (ren->cached_alpha_test != 1) {
            ren->cached_alpha_test = 1;
            set_render_state(device, K22_D3DRS_ALPHATESTENABLE, 1U);
        }
        set_tss_cached(device, &ren->cached_tss0_colorop, 0U, K22_D3DTSS_COLOROP, (s32)K22_D3DTOP_MODULATE);
        set_tss_cached(device, &ren->cached_tss0_alphaop, 0U, K22_D3DTSS_ALPHAOP, (s32)K22_D3DTOP_SELECTARG1);
    } else if (ren->cached_alpha_test != 0) {
        ren->cached_alpha_test = 0;
        set_render_state(device, K22_D3DRS_ALPHATESTENABLE, 0U);
    }

    CRenderEngine_ValidateDirect3DDevice();

    {
        s32 ambient_val = (s32)ren->vertex_ambient_argb;
        u32 packed_ambient;

        if (unlit_mode) {
            ambient_val -= K22_AMBIENT_BASE_BIAS;
        }
        if (ambient_val < 0) {
            ambient_val = 0;
        } else if (ambient_val > K22_ALPHA_OPAQUE) {
            ambient_val = K22_ALPHA_OPAQUE;
        }

        if (entity == NULL) {
            u32 gray = (u32)ambient_val & K22_BYTE_MASK;
            packed_ambient = ((((u32)surface_alpha << 8) | gray) << 8 | gray) << 8 | gray;
        } else {
            const K22RenderEntity *bsp_ent = (const K22RenderEntity *)(uintptr_t)g_bsp_state_43;
            CRenderEngine_AccumulateDynamicPointLightsAtPos(&bsp_ent->world_pos.x, ren->active_sw_light_mask);
            packed_ambient = CRenderEngine_ComputeVertexLightingColor(ambient_val, 0) |
                             ((u32)surface_alpha << K22_ALPHA_SHIFT);
        }

        ren->vertex_ambient_argb = packed_ambient;
        if (packed_ambient != ren->cached_ambient_color) {
            ren->cached_ambient_color = packed_ambient;
            set_render_state(device, K22_D3DRS_AMBIENT, packed_ambient);
        }
    }

    {
        K22BspMaterial *mat = (K22BspMaterial *)(uintptr_t)g_ren_state_31;
        ren->active_effect = mat->d3dx_effect;
        ren->active_d3d_material = mat->d3d_material_floats;
        mat->d3d_material_floats[3] = (f32)surface_alpha * K22_INV_255_F;
        device->lpVtbl->SetMaterial(device, ren->active_d3d_material);
        CRenderEngine_UpdateActiveD3DLight((s32)mat->base.sun_albedo, K22_DEFAULT_SURFACE_LIGHT_INTENSITY);
    }

    if ((surface->flags & K22_SURF_FLAG_LIGHT_DIRTY) == 0U) {
        surface->flags |= K22_SURF_FLAG_LIGHT_DIRTY;
        build_bsp_surface_mesh_vertices(ren, surface, texinfo, tex_w, tex_h, has_lightmap_pass);
    }

    device->lpVtbl->SetFVF(device, K22_D3DFVF_BSP_MESH);
    if (((u32)g_active_view->base.flags & K22_VIEW_FLAG_WIREFRAME_OVERLAY) == 0U) {
        const K22BspMeshVertex *pick_verts = (const K22BspMeshVertex *)surface->mesh_verts;
        bool drew_effect = false;

        if ((surface->flags & K22_SURF_FLAG_CENTER_FAN) != 0U) {
            pick_verts += 1;
        }
        CCollisionBsp_TestPickRayPolygonFan(pick_verts, vert_count - 2);

        if (ren->active_effect != NULL) {
            s32 bind_status = CRenderEngine_BindD3DXEffectSkinsAndConstants(tex_desc, lightmap_tex);
            if (bind_status == 1) {
                return;
            }
            if (bind_status >= 0) {
                K22BspD3dxEffect *effect = (K22BspD3dxEffect *)ren->active_effect;
                u32 pass_idx;

                g_ren_state_68 = (u32)effect->lpVtbl->Begin(effect, &ren->effect_pass_count, 0U);
                for (pass_idx = 0U; pass_idx < ren->effect_pass_count; pass_idx += 1U) {
                    effect->lpVtbl->BeginPass(effect, pass_idx);
                    draw_bsp_triangle_fan(device, ren, surface, vert_count);
                    effect->lpVtbl->EndPass(effect);
                }
                effect->lpVtbl->End(effect);
                drew_effect = true;
            }
        }
        if (!drew_effect) {
            draw_bsp_triangle_fan(device, ren, surface, vert_count);
        }
    }

    if (*g_ack_d3d_lines != 0 || ((u32)g_active_view->base.flags & K22_VIEW_FLAG_WIREFRAME_OVERLAY) != 0U) {
        const K22BspMeshVertex *line_verts = (const K22BspMeshVertex *)surface->mesh_verts;
        s32 line_prim_count = vert_count - 1;

        CRenderEngine_SetOpaqueNoZWriteRenderState();
        if (ren->cached_ambient_color != K22_WIREFRAME_DEBUG_COLOR) {
            ren->cached_ambient_color = K22_WIREFRAME_DEBUG_COLOR;
            set_render_state(device, K22_D3DRS_AMBIENT, K22_WIREFRAME_DEBUG_COLOR);
        }
        if ((surface->flags & K22_SURF_FLAG_CENTER_FAN) != 0U) {
            line_verts += 1;
            line_prim_count = vert_count;
        }
        g_ren_state_68 = (u32)device->lpVtbl->DrawPrimitiveUP(
            device,
            K22_D3DPT_LINESTRIP,
            (u32)line_prim_count,
            line_verts,
            (u32)sizeof(K22BspMeshVertex));
    }
}

s32 CRenderEngine_ComputeEntityAmbientBrightness(void)
{
    K22RenderEntity *entity = (K22RenderEntity *)(uintptr_t)g_bsp_state_43;
    s32 ambient = (s32)entity->packed_ambient;

    if ((entity->internal_flags & K22_RENDENT_FLAG_UNLIT_DYNAMIC) == 0U) {
        CRenderEngine_TraceEntityFloorHeightAndLight();
        ambient += (s32)g_ren_state_549;
    }

    if (ambient < K22_FALLBACK_COLOR_DEFAULT) {
        entity->effective_ambient = K22_FALLBACK_COLOR_DEFAULT;
        return K22_FALLBACK_COLOR_DEFAULT;
    }
    if (ambient > K22_FALLBACK_COLOR_MAX) {
        ambient = K22_FALLBACK_COLOR_MAX;
    }
    entity->effective_ambient = (s16)ambient;
    return ambient;
}
