/* Implements render pipeline finalization, matrix setup, frustum plane transforms, ray tracing dispatch, and level pool allocation. */
#include "render/render_pipeline_ext.h"

#include <string.h>

static f32 read_state_f32(const void *slot)
{
    f32 value = 0.0f;
    memcpy(&value, slot, sizeof(value));
    return value;
}

/* Resets texture stage states, clears bound textures, and ends the current D3D scene pass. */
void CRenderEngine_FinishD3DScenePass(void)
{
    K22PipeD3dDevice9 *device;
    K22PipeD3dDevice9 *primary_device;

    if (g_bsp_state_2 == 0 || g_ren_state_624 == 0) {
        return;
    }

    primary_device = *(K22PipeD3dDevice9 **)(void *)&g_ren_state_34;
    if (primary_device == NULL) {
        return;
    }

    device = *(K22PipeD3dDevice9 **)(void *)&g_pD3DDevice;

    if (g_ren_state_212 != (s32)K22_D3DTOP_DISABLE) {
        g_ren_state_212 = (s32)K22_D3DTOP_DISABLE;
        device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_COLOROP, K22_D3DTOP_DISABLE);
    }
    if (g_ren_state_214 != (s32)K22_D3DTOP_DISABLE) {
        g_ren_state_214 = (s32)K22_D3DTOP_DISABLE;
        device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);
    }
    if (g_ren_state_213 != (s32)K22_D3DTOP_DISABLE) {
        g_ren_state_213 = (s32)K22_D3DTOP_DISABLE;
        device->lpVtbl->SetTextureStageState(device, 1U, K22_D3DTSS_COLOROP, K22_D3DTOP_DISABLE);
    }
    if (g_ren_state_215 != (s32)K22_D3DTOP_DISABLE) {
        g_ren_state_215 = (s32)K22_D3DTOP_DISABLE;
        device->lpVtbl->SetTextureStageState(device, 1U, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);
    }

    primary_device->lpVtbl->SetTexture(primary_device, 0U, NULL);
    primary_device->lpVtbl->SetTexture(primary_device, 1U, NULL);
    g_ren_state_252 = 0U;
    g_ren_state_251 = 0U;
    CAcknexApp_EndD3DScene();
}

/* Configures modulated stage 0, clamped point sampler states, depth writes, and unculled rendering. */
void CRenderEngine_SetupPointSampledTexStates(void)
{
    K22PipeD3dDevice9 *device = *(K22PipeD3dDevice9 **)(void *)&g_pD3DDevice;

    if (g_ren_state_208 != K22_D3DTA_TEXTURE) {
        g_ren_state_208 = K22_D3DTA_TEXTURE;
        device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_COLORARG1, K22_D3DTA_TEXTURE);
    }
    if (g_ren_state_209 != K22_D3DTA_TEXTURE) {
        g_ren_state_209 = K22_D3DTA_TEXTURE;
        device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_ALPHAARG1, K22_D3DTA_TEXTURE);
    }
    if (g_ren_state_212 != (s32)K22_D3DTOP_MODULATE) {
        g_ren_state_212 = (s32)K22_D3DTOP_MODULATE;
        device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_COLOROP, K22_D3DTOP_MODULATE);
    }
    if (g_ren_state_214 != (s32)K22_D3DTOP_SELECTARG1) {
        g_ren_state_214 = (s32)K22_D3DTOP_SELECTARG1;
        device->lpVtbl->SetTextureStageState(device, 0U, K22_D3DTSS_ALPHAOP, K22_D3DTOP_SELECTARG1);
    }
    if (g_ren_state_213 != (s32)K22_D3DTOP_DISABLE) {
        g_ren_state_213 = (s32)K22_D3DTOP_DISABLE;
        device->lpVtbl->SetTextureStageState(device, 1U, K22_D3DTSS_COLOROP, K22_D3DTOP_DISABLE);
    }
    if (g_ren_state_215 != (s32)K22_D3DTOP_DISABLE) {
        g_ren_state_215 = (s32)K22_D3DTOP_DISABLE;
        device->lpVtbl->SetTextureStageState(device, 1U, K22_D3DTSS_ALPHAOP, K22_D3DTOP_DISABLE);
    }

    CRenderEngine_ApplySamplerFilterState(1U);

    if (g_ren_state_9 != 0) {
        g_ren_state_9 = 0;
        device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_ADDRESSU, K22_D3DTADDRESS_CLAMP);
        device->lpVtbl->SetSamplerState(device, 0U, K22_D3DSAMP_ADDRESSV, K22_D3DTADDRESS_CLAMP);
    }

    if (g_ren_state_203 != 0) {
        g_ren_state_203 = 0;
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ALPHABLENDENABLE, 0U);
    }
    if (g_ren_state_204 != 1) {
        g_ren_state_204 = 1;
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ZENABLE, 1U);
        device->lpVtbl->SetRenderState(device, K22_D3DRS_ZWRITEENABLE, 1U);
    }
    if (g_ren_state_207 != K22_PIPE_FOG_DISABLED_SENTINEL) {
        g_ren_state_207 = K22_PIPE_FOG_DISABLED_SENTINEL;
        device->lpVtbl->SetRenderState(device, K22_D3DRS_FOGENABLE, 0U);
    }
    if (*g_ack_d3d_transform == 0 && g_ren_state_202 != 0) {
        g_ren_state_202 = 0;
        device->lpVtbl->SetRenderState(device, K22_D3DRS_SPECULARENABLE, 0U);
    }

    device->lpVtbl->SetRenderState(device, K22_D3DRS_CULLMODE, K22_D3DCULL_NONE);
}

/* Transforms the 4 view-space frustum planes, far plane, and portal plane into world space. */
void CRenderEngine_TransformFrustumPlanesToWorldSpace(void)
{
    const K22PipeViewFrustumDir *view_planes = (const K22PipeViewFrustumDir *)(const void *)&g_ren_state_483;
    K22PipeWorldFrustumPlane *world_planes = (K22PipeWorldFrustumPlane *)(void *)&g_ren_state_405;
    const K22Mat3x3 *view_basis = (const K22Mat3x3 *)(const void *)&g_ren_state_134;
    const K22Vec3f *rel_eye_pos = (const K22Vec3f *)(const void *)&g_ren_state_475;
    const K22Vec3f *entity_pos = (const K22Vec3f *)(const void *)&g_ren_state_469;
    f32 clip_far = read_state_f32(&g_ren_state_597);
    K22Vec3f local_vec;
    K22Vec3f world_normal;
    K22Vec3f far_offset;
    s32 index;

    for (index = 0; index < K22_PIPE_FRUSTUM_VIEW_PLANE_COUNT; index++) {
        local_vec.x = view_planes[index].dir.z;
        local_vec.y = -view_planes[index].dir.x;
        local_vec.z = view_planes[index].dir.y;

        CBspCollisionTree_TransformVectorByMatrix3x3(&local_vec, view_basis, &world_normal);

        world_planes[index].normal = world_normal;
        world_planes[index].dist =
            rel_eye_pos->x * world_normal.x +
            rel_eye_pos->y * world_normal.y +
            rel_eye_pos->z * world_normal.z;
        world_planes[index].next = (index < K22_PIPE_FRUSTUM_VIEW_PLANE_COUNT - 1) ? &world_planes[index + 1] : NULL;
    }

    local_vec.x = view_planes[4].dir.z;
    local_vec.y = -view_planes[4].dir.x;
    local_vec.z = view_planes[4].dir.y;
    CBspCollisionTree_TransformVectorByMatrix3x3(&local_vec, view_basis, &world_normal);

    world_planes[4].normal = world_normal;

    far_offset.x = 0.0f;
    far_offset.y = 0.0f;
    far_offset.z = clip_far;
    local_vec.x = clip_far;
    local_vec.y = 0.0f;
    local_vec.z = 0.0f;
    CBspCollisionTree_TransformVectorByMatrix3x3(&local_vec, view_basis, &far_offset);

    world_planes[4].dist =
        (rel_eye_pos->x + far_offset.x) * world_normal.x +
        (rel_eye_pos->y + far_offset.y) * world_normal.y +
        (rel_eye_pos->z + far_offset.z) * world_normal.z;

    if (g_portal_pass_active != 0) {
        f32 portal_nx = read_state_f32(&g_ren_state_574);
        f32 portal_ny = read_state_f32(&g_ren_state_575);
        f32 portal_nz = read_state_f32(&g_ren_state_576);
        f32 portal_d = read_state_f32(&g_ren_state_577);

        world_planes[5].normal.x = portal_nx;
        world_planes[5].normal.y = portal_ny;
        world_planes[5].normal.z = portal_nz;
        world_planes[5].next = &world_planes[0];
        world_planes[5].dist = portal_d -
            (entity_pos->x * portal_nx + entity_pos->y * portal_ny + entity_pos->z * portal_nz);
    }
}

/* Builds rotation, scale, shadow-projection, and world-view matrices for the active entity. */
void CRenderEngine_SetupEntityWorldTransformMatrix(s32 mode)
{
    K22PipeEntityDesc *entity = (K22PipeEntityDesc *)(uintptr_t)g_bsp_state_43;
    const K22PipeAssetDesc *asset = (const K22PipeAssetDesc *)(uintptr_t)g_ren_state_482;
    K22Mat3x3 *cached_rot = (K22Mat3x3 *)(void *)&g_ren_state_278;
    K22Mat4x3 *out_world_view = (K22Mat4x3 *)(void *)&g_ren_state_287;
    K22Mat4x3 *scratch_mat = (K22Mat4x3 *)(void *)&g_ren_state_304;
    K22Mat4x3 *world_mat = (K22Mat4x3 *)(void *)&g_ren_state_331;
    K22Mat4x3 *scale_mat = (K22Mat4x3 *)(void *)&g_ren_state_353;
    K22Mat4x3 *view_mat = (K22Mat4x3 *)(void *)&g_ren_state_359;
    const K22Mat3x3 *view_basis = (const K22Mat3x3 *)(const void *)&g_ren_state_134;
    const K22Vec3f *rel_eye_pos = (const K22Vec3f *)(const void *)&g_ren_state_475;
    const K22Vec3f *cam_pos = (const K22Vec3f *)(const void *)&g_ren_state_458;
    const K22Vec3f *view_angles = (const K22Vec3f *)(const void *)&g_bsp_state_17;
    const K22Vec3f *entity_pos = (const K22Vec3f *)(const void *)&g_ren_state_469;
    K22PipeRenderEngineExt *engine_ext = (K22PipeRenderEngineExt *)(void *)&g_render_engine;

    if ((entity->render_flags & K22_PIPE_ENT_FLAG_ROT_DIRTY) != 0U) {
        const K22Vec3f *angles = ((asset->flags & K22_PIPE_ASSET_FLAG_VIEW_ALIGNED) != 0U)
            ? view_angles
            : &entity->angles_deg;

        Acknex_BuildRotationMatrix3x3FromEulerDeg(angles, cached_rot);
        CWorldEntityMgr_CopyMatrix3x3(cached_rot, &entity->rot_matrix);
        entity->render_flags &= ~K22_PIPE_ENT_FLAG_ROT_DIRTY;
    } else {
        CWorldEntityMgr_CopyMatrix3x3(&entity->rot_matrix, cached_rot);
    }

    if (mode == K22_PIPE_MAT_MODE_D3D_WORLD_DIRECT) {
        K22PipeD3dDevice9 *primary_device = *(K22PipeD3dDevice9 **)(void *)&g_ren_state_34;
        const K22Vec3f *angles = ((asset->flags & K22_PIPE_ASSET_FLAG_VIEW_ALIGNED) != 0U)
            ? view_angles
            : &entity->angles_deg;
        const K22Mat4x4 *d3d_world = CRenderEngine_BuildWorldMatrixFromPosAnglesScale(
            entity_pos,
            angles,
            &entity->scale,
            0);

        primary_device->lpVtbl->SetTransform(primary_device, K22_D3DTS_WORLD, d3d_world);
        return;
    }

    if (mode == K22_PIPE_MAT_MODE_ROTATION_ONLY) {
        out_world_view->m[0][0] = cached_rot->m[0][0];
        out_world_view->m[0][1] = cached_rot->m[1][0];
        out_world_view->m[0][2] = cached_rot->m[2][0];
        out_world_view->m[0][3] = 0.0f;
        out_world_view->m[1][0] = cached_rot->m[0][1];
        out_world_view->m[1][1] = cached_rot->m[1][1];
        out_world_view->m[1][2] = cached_rot->m[2][1];
        out_world_view->m[1][3] = 0.0f;
        out_world_view->m[2][0] = cached_rot->m[0][2];
        out_world_view->m[2][1] = cached_rot->m[1][2];
        out_world_view->m[2][2] = cached_rot->m[2][2];
        out_world_view->m[2][3] = 0.0f;
        return;
    }

    scale_mat->m[0][0] = entity->scale.x;
    scale_mat->m[1][1] = entity->scale.y;
    scale_mat->m[2][2] = entity->scale.z;
    scale_mat->m[0][3] = 0.0f;
    scale_mat->m[1][3] = 0.0f;
    scale_mat->m[2][3] = 0.0f;

    scratch_mat->m[0][0] = cached_rot->m[0][0];
    scratch_mat->m[0][1] = cached_rot->m[1][0];
    scratch_mat->m[0][2] = cached_rot->m[2][0];
    scratch_mat->m[1][0] = cached_rot->m[0][1];
    scratch_mat->m[1][1] = cached_rot->m[1][1];
    scratch_mat->m[1][2] = cached_rot->m[2][1];
    scratch_mat->m[2][0] = cached_rot->m[0][2];
    scratch_mat->m[2][1] = cached_rot->m[1][2];
    scratch_mat->m[2][2] = cached_rot->m[2][2];

    if (mode == K22_PIPE_MAT_MODE_OBJECT_WORLD) {
        scratch_mat->m[0][3] = entity->world_pos.x;
        scratch_mat->m[1][3] = entity->world_pos.y;
        scratch_mat->m[2][3] = entity->world_pos.z;
        CMath_MultiplyMatrix3x4(scratch_mat, scale_mat, out_world_view);
        return;
    }

    scratch_mat->m[0][3] = -rel_eye_pos->x;
    scratch_mat->m[1][3] = -rel_eye_pos->y;
    scratch_mat->m[2][3] = -rel_eye_pos->z;
    CMath_MultiplyMatrix3x4(scratch_mat, scale_mat, world_mat);

    if (g_ren_state_330 != 0) {
        K22Mat4x3 shadow_proj;
        f32 shadow_height = entity->shadow_z - cam_pos->z;
        f32 slope_x = entity->shadow_slope_x;
        f32 slope_y = entity->shadow_slope_y;
        f32 rel_ent_x = entity->world_pos.x - cam_pos->x;
        f32 rel_ent_y = entity->world_pos.y - cam_pos->y;
        f32 sun_dx = engine_ext->shadow_sun_dir_x;
        f32 sun_dy = engine_ext->shadow_sun_dir_y;

        scratch_mat->m[0][0] = 1.0f;
        scratch_mat->m[0][1] = 0.0f;
        scratch_mat->m[0][2] = -sun_dx;
        scratch_mat->m[0][3] = sun_dx * shadow_height;
        scratch_mat->m[1][0] = 0.0f;
        scratch_mat->m[1][1] = 1.0f;
        scratch_mat->m[1][2] = -sun_dy;
        scratch_mat->m[1][3] = sun_dy * shadow_height;
        scratch_mat->m[2][0] = slope_x;
        scratch_mat->m[2][1] = slope_y;
        scratch_mat->m[2][2] = -(sun_dx * slope_x) - (sun_dy * slope_y);
        scratch_mat->m[2][3] =
            (engine_ext->shadow_sun_height + shadow_height) -
            (rel_ent_x - scratch_mat->m[0][3]) * slope_x -
            (rel_ent_y - scratch_mat->m[1][3]) * slope_y;

        CMath_MultiplyMatrix3x4(scratch_mat, world_mat, &shadow_proj);
        *world_mat = shadow_proj;
    }

    view_mat->m[0][0] = -view_basis->m[1][0];
    view_mat->m[0][1] = -view_basis->m[1][1];
    view_mat->m[0][2] = -view_basis->m[1][2];
    view_mat->m[0][3] = 0.0f;
    view_mat->m[1][0] = -view_basis->m[2][0];
    view_mat->m[1][1] = -view_basis->m[2][1];
    view_mat->m[1][2] = -view_basis->m[2][2];
    view_mat->m[1][3] = 0.0f;
    view_mat->m[2][0] = view_basis->m[0][0];
    view_mat->m[2][1] = view_basis->m[0][1];
    view_mat->m[2][2] = view_basis->m[0][2];
    view_mat->m[2][3] = 0.0f;

    CMath_MultiplyMatrix3x4(view_mat, world_mat, out_world_view);

    if (mode == K22_PIPE_MAT_MODE_PROJECTED_BILLBOARD) {
        f32 scale_x = read_state_f32(&g_ren_state_563);
        f32 scale_y = read_state_f32(&g_ren_state_564);

        out_world_view->m[0][0] *= scale_x;
        out_world_view->m[0][1] *= scale_x;
        out_world_view->m[0][2] *= scale_x;
        out_world_view->m[0][3] *= scale_x;
        out_world_view->m[1][0] *= scale_y;
        out_world_view->m[1][1] *= scale_y;
        out_world_view->m[1][2] *= scale_y;
        out_world_view->m[1][3] *= scale_y;
    }
}

/* Restores point-sampled render states and resets depth-scale coefficients to zero. */
void CRenderEngine_RestoreDefaultRenderStates(void)
{
    CRenderEngine_SetupPointSampledTexStates();
    CRenderEngine_ComputeDepthScaleCoefficients(0.0f);
}

/* Unprojects screen coordinates to a normalized sky ray, computes panoramic UVs, and returns Z. */
f32 K22_FASTCALL CRenderEngine_ScreenToWorldPoint(f32 *out_u, f32 *out_v, f32 screen_x, f32 screen_y)
{
    K22Vec3f ray_dir;
    f32 local_x = screen_x - (f32)(s32)g_ren_state_580;
    f32 local_y = screen_y - (f32)(s32)g_ren_state_581;
    f32 base_x = read_state_f32(&g_ren_state_586);
    f32 base_y = read_state_f32(&g_ren_state_587);
    f32 base_z = read_state_f32(&g_ren_state_588);
    f32 step_xx = read_state_f32(&g_ren_state_589);
    f32 step_xy = read_state_f32(&g_ren_state_590);
    f32 step_xz = read_state_f32(&g_ren_state_591);
    f32 step_yx = read_state_f32(&g_ren_state_592);
    f32 step_yy = read_state_f32(&g_ren_state_593);
    f32 step_yz = read_state_f32(&g_ren_state_594);
    f32 uv_scale = read_state_f32(&g_ren_state_184);
    f32 uv_offset_u = read_state_f32(&g_ren_state_182);
    f32 uv_offset_v = read_state_f32(&g_ren_state_183);

    ray_dir.x = (base_x - step_xx * local_x) - step_yx * local_y;
    ray_dir.y = (base_y - step_xy * local_x) - step_yy * local_y;
    ray_dir.z = (base_z - step_xz * local_x) - step_yz * local_y;
    CMath_VecNormalize(&ray_dir);

    *out_u = uv_scale * ray_dir.x + uv_offset_u;
    *out_v = uv_scale * ray_dir.y + uv_offset_v;
    return ray_dir.z;
}

/* Releases the cached shared index buffer texture resource if allocated. */
void CRenderEngine_ReleaseSharedIndexBuffer(void)
{
    if (g_ren_state_253 != 0U) {
        CRenderEngine_ReleaseD3DTexture((void *)(uintptr_t)g_ren_state_253);
    }
    g_ren_state_253 = 0U;
}

/* Releases shared index buffer textures and the dynamic vertex scratch buffer. */
void CRenderEngine_ReleaseDynamicBuffers(void)
{
    if (g_ren_state_253 != 0U) {
        CRenderEngine_ReleaseD3DTexture((void *)(uintptr_t)g_ren_state_253);
    }
    g_ren_state_253 = 0U;

    if (g_bsp_state_2 != 0 && g_ren_state_249 != 0U) {
        Acknex_StrForNumImpl((void *)(uintptr_t)g_ren_state_249);
        g_ren_state_249 = 0U;
    }
}

/* Routes trace ray queries through either AcknexApi_Trace or Acknex_CTraceImpl depending on trace_floor. */
var K22_FASTCALL CRenderEngine_DispatchTraceRay(const AcknexTypesVECTOR *from_pos, const AcknexTypesVECTOR *to_pos, var trace_mode)
{
    if (*g_ack_trace_floor <= K22_PIPE_TRACE_FLOOR_FAST_LIMIT) {
        *g_ack_trace_mode = (s32)trace_mode;
        return AcknexApi_Trace(from_pos, to_pos);
    }

    return Acknex_CTraceImpl(from_pos, to_pos, trace_mode);
}

/* Allocates and resets the contiguous level memory arena, reporting megabytes on failure. */
void CRenderEngine_InitLevelMemoryPool(s32 size_bytes)
{
    void *pool_mem = Acknex_EngineAllocAligned((u32)size_bytes);

    *(void **)(void *)&g_ren_state_148 = pool_mem;
    if (pool_mem == NULL) {
        Acknex_ErrorDispatch_Error(ACKNEX_ERR_OUT_OF_MEMORY, NULL, size_bytes >> 20);
    }

    g_ren_state_146 = size_bytes;
    g_ren_state_143 = 0;
    g_ren_state_147 = 0;
    *g_ack_nexus = 0;
}

/* Allocates 16-byte aligned zeroed memory from the level arena with an 8-byte guard header. */
void *CRenderEngine_AllocLevelMemory(u32 size_bytes)
{
    u32 aligned_size;
    u32 *header;
    u8 *pool_base;
    s32 free_bytes;

    if (size_bytes == 0U) {
        return NULL;
    }

    aligned_size = ((size_bytes + 0x0FU) & K22_PIPE_ALIGN16_MASK) + 8U;
    free_bytes = (g_ren_state_146 - g_ren_state_147) - g_ren_state_143;
    if (free_bytes < (s32)aligned_size) {
        Acknex_ErrorDispatch_Error(K22_PIPE_ERR_LEVEL_MEM_OVERFLOW, NULL, (s32)(aligned_size >> 10));
    }

    pool_base = *(u8 **)(void *)&g_ren_state_148;
    header = (u32 *)(void *)&pool_base[g_ren_state_143];
    g_ren_state_143 += (s32)aligned_size;
    *g_ack_nexus = g_ren_state_147 + g_ren_state_143;

    memset(header, 0, aligned_size);
    header[0] = K22_PIPE_LEVEL_ALLOC_MAGIC;
    header[1] = aligned_size;
    return &header[2];
}
