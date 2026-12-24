/* Skeletal bone matrix evaluation, vertex skinning, model LOD rendering, and stencil shadow passes. */

#include "entity/entity_animation_core.h"
#include <string.h>

static f32 read_bits_f32(u32 bits)
{
    f32 result = 0.0f;

    memcpy(&result, &bits, sizeof(result));
    return result;
}

static u32 write_bits_f32(f32 value)
{
    u32 bits = 0U;

    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

/* Recursively computes world-space bone transform matrices from parent hierarchy. */
void CWorldEntityMgr_ComputeBoneWorldMatrix(K22BoneMatrixState *bone)
{
    f32 combined_mat[K22_BONE_MATRIX_FLOATS];

    if (bone->state == K22_BONE_STATE_WORLD_READY) {
        return;
    }

    if (bone->parent != NULL) {
        CWorldEntityMgr_ComputeBoneWorldMatrix(bone->parent);
        if (bone->state == K22_BONE_STATE_LOCAL_READY &&
            bone->parent->state == K22_BONE_STATE_WORLD_READY) {
            mw_proc_0047d309(
                combined_mat,
                &bone->local_mat.m[0][0],
                &bone->parent->world_mat.m[0][0]);
            memcpy(&bone->world_mat, combined_mat, sizeof(bone->world_mat));
            bone->state = K22_BONE_STATE_WORLD_READY;
            return;
        }
        if (bone->parent->state == K22_BONE_STATE_WORLD_READY) {
            memcpy(&bone->world_mat, &bone->parent->world_mat, sizeof(bone->world_mat));
            bone->state = K22_BONE_STATE_WORLD_READY;
            return;
        }
    }

    if (bone->state == K22_BONE_STATE_LOCAL_READY) {
        memcpy(&bone->world_mat, &bone->local_mat, sizeof(bone->world_mat));
        bone->state = K22_BONE_STATE_WORLD_READY;
    }
}

/* Renders extruded stencil shadow volume geometry in two-sided Z-fail passes. */
u32 CWorldEntityMgr_RenderStencilShadowVolume(
    K22StencilShadowBuffer *shadow_buf,
    K22AnimD3dDevice9 *d3d_dev)
{
    u32 tri_count = shadow_buf->vertex_count / 3U;

    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_STENCILENABLE, 1U);
    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_SHADEMODE, K22_D3DSHADE_FLAT);
    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_STENCILFUNC, K22_D3DCMP_ALWAYS);
    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_STENCILZFAIL, K22_D3DSTENCILOP_KEEP);
    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_STENCILFAIL, K22_D3DSTENCILOP_KEEP);
    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_STENCILREF, 1U);
    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_STENCILMASK, K22_SHADOW_MASK_ALL);
    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_STENCILWRITEMASK, K22_SHADOW_MASK_ALL);
    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_STENCILPASS, K22_D3DSTENCILOP_INCR);
    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_CULLMODE, K22_D3DCULL_CCW);
    d3d_dev->lpVtbl->SetFVF(d3d_dev, K22_D3DFVF_XYZ);
    d3d_dev->lpVtbl->DrawPrimitiveUP(
        d3d_dev,
        K22_D3DPT_TRIANGLELIST,
        tri_count,
        shadow_buf->vertices,
        sizeof(K22Vec3f));

    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_STENCILPASS, K22_D3DSTENCILOP_DECR);
    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_CULLMODE, K22_D3DCULL_CW);
    d3d_dev->lpVtbl->DrawPrimitiveUP(
        d3d_dev,
        K22_D3DPT_TRIANGLELIST,
        tri_count,
        shadow_buf->vertices,
        sizeof(K22Vec3f));

    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_SHADEMODE, K22_D3DSHADE_GOURAUD);
    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_STENCILENABLE, 0U);
    return 0U;
}

/* Composites a full-screen alpha quad where the stencil buffer indicates shadow. */
s32 CWorldEntityMgr_RenderStencilShadowQuad(
    K22AnimD3dDevice9 *d3d_dev,
    u32 shadow_color)
{
    K22IDirect3DVertexBuffer9 *quad_vb = (K22IDirect3DVertexBuffer9 *)(uintptr_t)g_ent_state_102;
    K22ShadowQuadVertex *quad_verts = NULL;
    f32 screen_w;
    f32 screen_h;

    if (quad_vb == NULL) {
        return K22_E_FAIL;
    }

    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_STENCILENABLE, 1U);
    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_STENCILREF, 1U);
    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_STENCILFUNC, K22_D3DCMP_LESSEQUAL);
    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_STENCILPASS, K22_D3DSTENCILOP_KEEP);
    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_CULLMODE, K22_D3DCULL_NONE);

    screen_w = (f32)g_screen_width_px;
    screen_h = (f32)g_screen_height_px;
    quad_vb->lpVtbl->Lock(quad_vb, 0U, 0U, (void **)&quad_verts, 0U);

    quad_verts[0].x = 0.0f;
    quad_verts[0].y = screen_h;
    quad_verts[0].z = 0.0f;
    quad_verts[0].rhw = 1.0f;
    quad_verts[0].color = shadow_color;

    quad_verts[1].x = 0.0f;
    quad_verts[1].y = 0.0f;
    quad_verts[1].z = 0.0f;
    quad_verts[1].rhw = 1.0f;
    quad_verts[1].color = shadow_color;

    quad_verts[2].x = screen_w;
    quad_verts[2].y = screen_h;
    quad_verts[2].z = 0.0f;
    quad_verts[2].rhw = 1.0f;
    quad_verts[2].color = shadow_color;

    quad_verts[3].x = screen_w;
    quad_verts[3].y = 0.0f;
    quad_verts[3].z = 0.0f;
    quad_verts[3].rhw = 1.0f;
    quad_verts[3].color = shadow_color;

    quad_vb->lpVtbl->Unlock(quad_vb);
    d3d_dev->lpVtbl->SetFVF(d3d_dev, K22_D3DFVF_SHADOW_QUAD);
    d3d_dev->lpVtbl->SetStreamSource(d3d_dev, 0U, quad_vb, 0U, sizeof(K22ShadowQuadVertex));
    d3d_dev->lpVtbl->DrawPrimitive(d3d_dev, K22_D3DPT_TRIANGLESTRIP, 0U, 2U);
    d3d_dev->lpVtbl->SetRenderState(d3d_dev, K22_D3DRS_STENCILENABLE, 0U);
    return K22_D3D_OK;
}

/* Evaluates and finalizes all world-space bone matrices for the active entity. */
void CWorldEntityMgr_UpdateSkeletonBoneMatrices(void)
{
    K22EntityAnimState *entity = (K22EntityAnimState *)(uintptr_t)g_bsp_state_43;
    const K22AnimModelData *model_data;
    K22BoneMatrixState *bone_buf;
    s32 bone_idx;

    if ((entity->internal_flags & K22_IFLAG_BONE_DIRTY) == 0U) {
        return;
    }

    model_data = (const K22AnimModelData *)(uintptr_t)g_ren_state_332;
    bone_buf = entity->bone_buffers[0];
    for (bone_idx = 0; bone_idx < model_data->num_bones; bone_idx += 1) {
        CWorldEntityMgr_ComputeBoneWorldMatrix(&bone_buf[bone_idx]);
        model_data = (const K22AnimModelData *)(uintptr_t)g_ren_state_332;
    }

    entity = (K22EntityAnimState *)(uintptr_t)g_bsp_state_43;
    bone_buf = entity->bone_buffers[0];
    for (bone_idx = 0; bone_idx < model_data->num_bones; bone_idx += 1) {
        if (bone_buf[bone_idx].state == K22_BONE_STATE_WORLD_READY) {
            bone_buf[bone_idx].state = K22_BONE_STATE_FINALIZED;
            model_data = (const K22AnimModelData *)(uintptr_t)g_ren_state_332;
            entity = (K22EntityAnimState *)(uintptr_t)g_bsp_state_43;
        }
    }

    entity->internal_flags &= ~K22_IFLAG_BONE_DIRTY;
}

/* Extracts silhouette edges facing light_dir and extrudes shadow volume quads. */
u32 CWorldEntityMgr_BuildMeshSilhouetteShadowEdges(
    K22StencilShadowBuffer *shadow_buf,
    K22ID3DXMesh *mesh,
    const u16 *indices,
    K22Vec3f light_dir)
{
    K22MeshHwVertex *mesh_verts = NULL;
    u32 num_faces;
    u32 num_edges = 0U;
    u32 face_idx;
    u32 edge_idx;

    mesh->lpVtbl->LockVertexBuffer(mesh, 0U, (void **)&mesh_verts);
    num_faces = mesh->lpVtbl->GetNumFaces(mesh);

    for (face_idx = 0U; face_idx < num_faces; face_idx += 1U) {
        u16 idx0 = indices[face_idx * 3U];
        u16 idx1 = indices[face_idx * 3U + 1U];
        u16 idx2 = indices[face_idx * 3U + 2U];
        const K22MeshHwVertex *vert0 = &mesh_verts[idx0];
        const K22MeshHwVertex *vert1 = &mesh_verts[idx1];
        const K22MeshHwVertex *vert2 = &mesh_verts[idx2];
        f32 edge1_x = vert1->x - vert0->x;
        f32 edge1_y = vert1->y - vert0->y;
        f32 edge1_z = vert1->z - vert0->z;
        f32 edge2_x = vert2->x - vert1->x;
        f32 edge2_y = vert2->y - vert1->y;
        f32 edge2_z = vert2->z - vert1->z;
        f32 norm_x = edge2_y * edge1_z - edge2_z * edge1_y;
        f32 norm_y = edge2_z * edge1_x - edge2_x * edge1_z;
        f32 norm_z = edge2_x * edge1_y - edge2_y * edge1_x;

        if (light_dir.z * norm_z + light_dir.y * norm_y + light_dir.x * norm_x >= 0.0f) {
            CWorldEntityMgr_AddOrRemoveSilhouetteEdge(shadow_buf->edges, &num_edges, idx0, idx1);
            CWorldEntityMgr_AddOrRemoveSilhouetteEdge(shadow_buf->edges, &num_edges, idx1, idx2);
            CWorldEntityMgr_AddOrRemoveSilhouetteEdge(shadow_buf->edges, &num_edges, idx2, idx0);
        }
    }

    if (num_edges > 0U) {
        f32 extrude_x = light_dir.x * K22_SHADOW_EXTRUDE_SCALE;
        f32 extrude_y = light_dir.y * K22_SHADOW_EXTRUDE_SCALE;
        f32 extrude_z = light_dir.z * K22_SHADOW_EXTRUDE_SCALE;

        for (edge_idx = 0U; edge_idx < num_edges; edge_idx += 1U) {
            const K22MeshHwVertex *vert1 = &mesh_verts[shadow_buf->edges[edge_idx].v0];
            const K22MeshHwVertex *vert2 = &mesh_verts[shadow_buf->edges[edge_idx].v1];
            K22Vec3f pos1;
            K22Vec3f pos2;
            K22Vec3f pos3;
            K22Vec3f pos4;

            pos1.x = vert1->x;
            pos1.y = vert1->y;
            pos1.z = vert1->z;
            pos2.x = vert2->x;
            pos2.y = vert2->y;
            pos2.z = vert2->z;
            pos3.x = pos1.x - extrude_x;
            pos3.y = pos1.y - extrude_y;
            pos3.z = pos1.z - extrude_z;
            pos4.x = pos2.x - extrude_x;
            pos4.y = pos2.y - extrude_y;
            pos4.z = pos2.z - extrude_z;

            shadow_buf->vertices[shadow_buf->vertex_count] = pos1;
            shadow_buf->vertex_count += 1U;
            shadow_buf->vertices[shadow_buf->vertex_count] = pos2;
            shadow_buf->vertex_count += 1U;
            shadow_buf->vertices[shadow_buf->vertex_count] = pos3;
            shadow_buf->vertex_count += 1U;
            shadow_buf->vertices[shadow_buf->vertex_count] = pos2;
            shadow_buf->vertex_count += 1U;
            shadow_buf->vertices[shadow_buf->vertex_count] = pos4;
            shadow_buf->vertex_count += 1U;
            shadow_buf->vertices[shadow_buf->vertex_count] = pos3;
            shadow_buf->vertex_count += 1U;
        }
    }

    mesh->lpVtbl->UnlockVertexBuffer(mesh);
    return 0U;
}

/* Updates an entity's BSP leaf visibility links or disables visibility when unlinked. */
void CWorldEntityMgr_SetEntityLODState(
    K22BspVisNode *vis_node,
    const s32 *bsp_root,
    const f32 *bounds_min,
    const f32 *bounds_max)
{
    if (vis_node->touched_leaf_count != K22_LOD_VIS_DISABLED) {
        if (bsp_root != NULL) {
            vis_node->touched_leaf_count = 0;
            CWorldEntityMgr_FindTouchedBspLeaves(vis_node, bsp_root, bounds_min, bounds_max);
            return;
        }
        vis_node->touched_leaf_count = K22_LOD_VIS_DISABLED;
    }
}

/* Assigns a model asset to an entity, allocating bone buffers and resetting pose state. */
void CWorldEntityMgr_SetEntityModelAsset(K22EntityAnimState *entity, K22EntityAssetDesc *asset)
{
    if (entity->asset == asset) {
        return;
    }

    if ((asset->flags & K22_ASSET_FLAG_ALPHA_CHANNEL) != 0U) {
        entity->base.flags |= K22_ENTITY_FLAG_ALPHA_SKIN;
    }

    Acknex_Thunk_StrForNumImpl(&entity->base);
    entity->base.type = (char *)asset;
    entity->asset = asset;

    if ((asset->flags & K22_ASSET_FLAG_MODEL) != 0U &&
        asset->model_data != NULL &&
        asset->model_data->num_bone_frames != 0 &&
        asset->model_data->num_bones != 0) {
        entity->bone_buffers[0] = CWorldEntityMgr_ComputeBoneHierarchicalOffsets(asset->model_data);
        Acknex_EntDispatch_EntAnimate(entity, 2);
    }

    if (asset->default_material != NULL) {
        entity->base.material = asset->default_material;
    }
}

/* Transforms model vertex positions and normals by finalized bone world matrices. */
void CWorldEntityMgr_SkinVerticesByBones(K22SkinnedVertex *verts)
{
    const K22AnimModelMetrics *metrics;
    K22EntityAnimState *entity;
    K22BoneMatrixState *bone_buf;
    s32 vert_idx;

    CWorldEntityMgr_UpdateSkeletonBoneMatrices();
    metrics = (const K22AnimModelMetrics *)(uintptr_t)g_ren_state_299;
    entity = (K22EntityAnimState *)(uintptr_t)g_bsp_state_43;
    bone_buf = entity->bone_buffers[0];

    for (vert_idx = 0; vert_idx < metrics->num_verts; vert_idx += 1) {
        s32 bone_idx = verts[vert_idx].bone_index;

        if (bone_idx >= 0) {
            const K22BoneMatrixState *bone = &bone_buf[bone_idx];

            if (bone != NULL && bone->state == K22_BONE_STATE_FINALIZED) {
                mw_proc_0047ca34(&verts[vert_idx].pos, &verts[vert_idx].pos, &bone->world_mat);
                mw_proc_0047cb47(&verts[vert_idx].normal, &verts[vert_idx].normal, &bone->world_mat);
            }
        }
        metrics = (const K22AnimModelMetrics *)(uintptr_t)g_ren_state_299;
        entity = (K22EntityAnimState *)(uintptr_t)g_bsp_state_43;
        bone_buf = entity->bone_buffers[0];
    }
}

/* Resolves active LOD, animates mesh vertices, and dispatches HW or SW model rendering. */
void CWorldEntityMgr_RenderModelEntity(void)
{
    K22EntityAssetDesc *lod_asset = Acknex_ResolveActiveEntityLODMesh();
    const u8 *model_bytes;
    const K22AnimModelData *model_data;
    const K22AnimModelMetrics *metrics;
    u32 scratch_addr;

    if (lod_asset == NULL) {
        return;
    }

    lod_asset = (K22EntityAssetDesc *)(uintptr_t)g_ren_state_482;
    model_data = lod_asset->model_data;
    g_ren_state_332 = (u32)(uintptr_t)model_data;
    model_bytes = (const u8 *)model_data;
    metrics = (const K22AnimModelMetrics *)&model_bytes[model_data->metrics_offset];
    g_ren_state_299 = (u32)(uintptr_t)metrics;

    scratch_addr = (u32)(uintptr_t)CRenderEngine_AllocRenderScratchBuffer(
        (u32)metrics->num_verts * K22_ALLOC_SCRATCH_VERTEX_BYTES);
    g_ren_state_277 = scratch_addr;
    g_ren_state_329 = scratch_addr + (u32)metrics->num_verts * K22_ALLOC_PROJ_VERTEX_BYTES;

    if (g_ren_state_330 == 0U) {
        *g_ack_num_visents += ACK_VAR_FROM_INT(1);
    }

    CRenderEngine_ComputeEntityShadingAndLightVectors();
    CWorldEntityMgr_ComputeMeshKeyframes();
    CWorldEntityMgr_BuildAndDrawAnimatedModelFrame();

    if (*g_ack_d3d_transform == 0 || g_ren_state_330 == K22_RENDER_MODE_SHADOW_PASS) {
        CRenderEngine_SetupEntityWorldTransformMatrix(K22_ENTITY_TRANSFORM_SW);
        lod_asset = (K22EntityAssetDesc *)(uintptr_t)g_ren_state_482;
        if ((lod_asset->flags & K22_ASSET_FLAG_TERRAIN) != 0U) {
            CRenderEngine_TransformAndRenderTerrainOrMesh();
            return;
        }
        CWorldEntityMgr_ProjectAndFogSpriteOrModelVertices();
        return;
    }

    CRenderEngine_SetupEntityWorldTransformMatrix(K22_ENTITY_TRANSFORM_HW);
    if (g_ren_state_330 != 0U) {
        CRenderEngine_DrawModelMesh();
        return;
    }
    CRenderEngine_RenderHardwareIndexedModelMesh();
}

/* Loads a model asset, resolves auto-material binding, and loads optional _1/_2/_3 LODs. */
K22EntityAssetDesc *CWorldEntityMgr_LoadModelAssetWithLODs(const char *filename, u32 load_flags)
{
    K22EntityAssetDesc *asset = CWorldEntityMgr_FindOrRegisterTexture(filename);
    char name_copy[K22_ASSET_NAME_MAX];
    char mat_name[K22_ASSET_NAME_MAX];
    char *lod_tag;

    if (CAssetLoader_LoadEntityAssetByExtension(asset, filename, load_flags) == NULL) {
        return NULL;
    }

    CAssetLoader_CopyStringBounded(name_copy, filename, K22_ASSET_NAME_MAX);
    if (*g_ack_d3d_automaterial > ACK_VAR_FROM_INT(1)) {
        char *dot;
        s32 copy_idx = 0;

        do {
            mat_name[copy_idx] = name_copy[copy_idx];
            copy_idx += 1;
        } while (name_copy[copy_idx - 1] != '\0');

        dot = strrchr(mat_name, '.');
        if (dot == NULL) {
            asset->default_material = (AcknexTypesMATERIAL *)(uintptr_t)g_ent_state_20;
        } else {
            *dot = '_';
            asset->default_material = Acknex_FindMaterialByName(mat_name);
        }
    }

    lod_tag = strstr(name_copy, "_0.");
    if (lod_tag != NULL) {
        s32 lod_idx;

        for (lod_idx = 0; lod_idx < K22_ENTITY_LOD_COUNT; lod_idx += 1) {
            K22EntityAssetDesc *lod_candidate;

            lod_tag[1] = (char)('1' + lod_idx);
            lod_candidate = CWorldEntityMgr_FindOrRegisterTexture(name_copy);
            asset->lod_assets[lod_idx] = CAssetLoader_LoadEntityAssetByExtension(
                lod_candidate,
                name_copy,
                0U);
        }

        if (asset->lod_assets[0] == NULL &&
            (asset->lod_assets[1] != NULL || asset->lod_assets[2] != NULL)) {
            asset->lod_assets[0] = asset;
        }
        if (asset->lod_assets[1] == NULL && asset->lod_assets[2] != NULL) {
            asset->lod_assets[1] = asset->lod_assets[0];
        }
    }

    return asset;
}

/* Allocates an entity instance from a model asset and attaches it locally or globally. */
AcknexTypesENTITY *CWorldEntityMgr_CreateEntityFromModel(void *asset_desc, s32 is_local)
{
    u32 load_flags = (~(g_ren_state_86 >> K22_ENTITY_LOAD_MODE_SHIFT)) & K22_ENTITY_LOAD_DEFAULT_BIT;
    K22EntityAssetDesc *asset = CWorldEntityMgr_LoadModelAssetWithLODs(
        (const char *)asset_desc,
        load_flags);
    AcknexTypesENTITY *entity;
    s32 slot_index;

    if (asset == NULL) {
        return NULL;
    }

    entity = CCScriptVM_AllocateEntity(-1);
    slot_index = (s32)((ptrdiff_t)((u8 *)entity - (u8 *)(uintptr_t)g_ent_state_83)) / (s32)g_ent_state_85;

    if (is_local == 0) {
        entity->link.index = slot_index | K22_ENTITY_TEMP_HANDLE_TAG;
        CWorldEntityMgr_SetEntityModelAsset((K22EntityAnimState *)entity, asset);
        return entity;
    }

    CWorldEntityMgr_RegisterObjectHandle(
        (void *)(uintptr_t)g_ent_state_86,
        entity,
        (u32)slot_index | K22_ENTITY_LOCAL_HANDLE_TAG);
    CWorldEntityMgr_SetEntityModelAsset((K22EntityAnimState *)entity, asset);
    return entity;
}

/* Renders translucent, decal, and shadow-casting entities for the active scene view. */
void CWorldEntityMgr_RenderShadowAndAlphaEntities(void)
{
    K22EntityAnimState **entity_list;
    s32 entity_count;
    s32 entity_idx;

    if ((g_active_view->base.flags & K22_VIEW_FLAG_NO_ENTITIES) != 0U ||
        *g_ack_draw_entities == 0) {
        return;
    }

    entity_count = (s32)g_ent_state_71;
    if (entity_count <= 0) {
        return;
    }

    entity_list = (K22EntityAnimState **)(uintptr_t)g_ent_state_69;
    for (entity_idx = 0; entity_idx < (s32)g_ent_state_71; entity_idx += 1) {
        K22EntityAnimState *entity = entity_list[entity_idx];
        u32 asset_flags;

        g_bsp_state_43 = (u32)(uintptr_t)entity;
        g_bsp_state_41 = (u32)entity->base.link.index;
        CWorldEntityMgr_CalcEntityCameraVector();
        asset_flags = entity->render_asset->flags;

        if ((asset_flags & K22_ASSET_FLAG_SPRITE) != 0U) {
            if (CWorldEntityMgr_CullEntityFrustum() != K22_FRUSTUM_CULLED_OUT) {
                CRenderEngine_OrientClipAndRenderSpriteEntity();
            }
        } else if ((asset_flags & K22_ASSET_FLAG_MODEL_OR_TERRAIN) != 0U) {
            CWorldEntityMgr_UpdateEntityAmbientJitter();
            CRenderEngine_TraceEntityFloorHeightAndLight();
            entity = (K22EntityAnimState *)(uintptr_t)g_bsp_state_43;
            if ((entity->internal_flags & K22_IFLAG_SKIP_PASS_MASK) == 0U &&
                (entity->internal_flags & K22_IFLAG_ALPHA_OR_PASS_MASK) != 0U &&
                CRenderEngine_PrepareModelFrameBoundsAndLOD() != 0U) {
                CWorldEntityMgr_RenderModelEntity();
            }
            entity = (K22EntityAnimState *)(uintptr_t)g_bsp_state_43;
            if ((entity->internal_flags & K22_IFLAG_SHADOW_CAST) != 0U &&
                g_ent_state_97 == K22_RENDER_MODE_SHADOW_PASS) {
                g_ren_state_330 = K22_RENDER_MODE_SHADOW_PASS;
                if (CRenderEngine_PrepareModelFrameBoundsAndLOD() != 0U) {
                    CWorldEntityMgr_RenderModelEntity();
                }
                g_ren_state_330 = 0U;
            }
        } else if ((asset_flags & K22_ASSET_FLAG_SUBMODEL) != 0U) {
            CWorldEntityMgr_RenderPortalOrMirrorSubView();
        }
    }
}

/* Projects software-transformed model vertices to screen space, computes fog/lighting, and draws. */
void CWorldEntityMgr_ProjectAndFogSpriteOrModelVertices(void)
{
    K22EntityAnimState *entity = (K22EntityAnimState *)(uintptr_t)g_bsp_state_43;
    K22ProjectedVertex *proj_verts = (K22ProjectedVertex *)(uintptr_t)g_ren_state_277;
    const K22SkinnedVertex *src_verts = (const K22SkinnedVertex *)(uintptr_t)g_ren_state_329;
    const K22AnimModelMetrics *metrics = (const K22AnimModelMetrics *)(uintptr_t)g_ren_state_299;
    f32 depth_scale;
    f32 depth_bias;
    f32 m00 = read_bits_f32(g_ren_state_287);
    f32 m01 = read_bits_f32(g_ren_state_288);
    f32 m02 = read_bits_f32(g_ren_state_289);
    f32 m03 = read_bits_f32(g_ren_state_290);
    f32 m10 = read_bits_f32(g_ren_state_291);
    f32 m11 = read_bits_f32(g_ren_state_292);
    f32 m12 = read_bits_f32(g_ren_state_293);
    f32 m13 = read_bits_f32(g_ren_state_294);
    f32 m20 = read_bits_f32(g_ren_state_295);
    f32 m21 = read_bits_f32(g_ren_state_296);
    f32 m22 = read_bits_f32(g_ren_state_297);
    f32 m23 = read_bits_f32(g_ren_state_298);
    f32 vp_x = read_bits_f32(g_ren_state_561);
    f32 vp_y = read_bits_f32(g_ren_state_562);
    f32 clip_min_x = read_bits_f32(g_ren_state_531);
    f32 clip_max_x = read_bits_f32(g_ren_state_532);
    f32 clip_min_y = read_bits_f32(g_ren_state_533);
    f32 clip_max_y = read_bits_f32(g_ren_state_534);
    s32 vert_idx;

    if ((entity->internal_flags & K22_IFLAG_DEPTH_RANGE_OVERRIDE) == 0U) {
        CRenderEngine_ComputeDepthScaleCoefficients(0.0f);
    } else {
        g_ren_state_599 = write_bits_f32((f32)g_ack_d3d_near[0] / ACKNEX_FIXED_SCALE_F);
        g_ren_state_598 = write_bits_f32((f32)g_ack_d3d_near[1] / ACKNEX_FIXED_SCALE_F);
    }

    depth_scale = read_bits_f32(g_ren_state_599);
    depth_bias = read_bits_f32(g_ren_state_598);

    for (vert_idx = 0; vert_idx < metrics->num_verts; vert_idx += 1) {
        const K22SkinnedVertex *src = &src_verts[vert_idx];
        K22ProjectedVertex *dst = &proj_verts[vert_idx];
        f32 view_w = m20 * src->pos.x + m21 * src->pos.y + m22 * src->pos.z + m23;
        f32 inv_w;

        dst->clip_flags = 0U;
        if ((f64)view_w >= K22_PROJ_NEAR_W) {
            inv_w = (f32)(1.0 / (f64)view_w);
        } else {
            dst->clip_flags = K22_PROJ_CLIP_NEAR;
            if ((f64)view_w > K22_PROJ_MIN_ABS_W) {
                inv_w = (f32)(1.0 / (f64)view_w);
            } else if ((f64)view_w <= -K22_PROJ_MIN_ABS_W) {
                inv_w = (f32)(-1.0 / (f64)view_w);
            } else {
                inv_w = K22_PROJ_INV_W_CLAMP;
            }
        }

        dst->rhw = inv_w;
        dst->fog = depth_scale - depth_bias * inv_w;
        dst->sx = (m00 * src->pos.x + m01 * src->pos.y + m02 * src->pos.z + m03) * inv_w + vp_x;
        dst->sy = (m10 * src->pos.x + m11 * src->pos.y + m12 * src->pos.z + m13) * inv_w + vp_y;

        if (g_ren_state_330 == 0U) {
            CRenderEngine_CalculateVertexDiffuseAndSpecular(dst, &src->normal);
        }

        if (dst->sx < clip_min_x) {
            dst->clip_flags |= K22_PROJ_CLIP_LEFT;
        } else if (dst->sx > clip_max_x) {
            dst->clip_flags |= K22_PROJ_CLIP_RIGHT;
        }

        if (dst->sy < clip_min_y) {
            dst->clip_flags |= K22_PROJ_CLIP_TOP;
        } else if (dst->sy > clip_max_y) {
            dst->clip_flags |= K22_PROJ_CLIP_BOTTOM;
        }

        metrics = (const K22AnimModelMetrics *)(uintptr_t)g_ren_state_299;
    }

    if (g_ren_state_330 == 0U) {
        CRenderEngine_RenderProjectedMeshTriangles();
        return;
    }
    CRenderEngine_RenderModelTrianglesImmediate();
}

/* Interpolates frame vertices, skins bones, and populates the D3DX hardware vertex buffer. */
void CWorldEntityMgr_BuildAndDrawAnimatedModelFrame(void)
{
    K22AnimModelData *model_data = (K22AnimModelData *)(uintptr_t)g_ren_state_332;
    const K22AnimModelMetrics *metrics = (const K22AnimModelMetrics *)(uintptr_t)g_ren_state_299;
    K22EntityAssetDesc *lod_asset = (K22EntityAssetDesc *)(uintptr_t)g_ren_state_482;
    K22EntityAnimState *entity = (K22EntityAnimState *)(uintptr_t)g_bsp_state_43;
    const u8 *model_bytes = (const u8 *)model_data;
    K22SkinnedVertex *skinned_verts = (K22SkinnedVertex *)(uintptr_t)g_ren_state_329;
    s32 next_frame_idx;
    const K22AnimModelVertex *cur_frame_verts;
    s32 vert_idx;

    g_ren_state_303 = g_ren_state_277;
    g_ren_state_302 = (u32)(uintptr_t)&model_bytes[model_data->tris_offset];
    g_ren_state_300 = (u32)metrics->num_tris;

    if (*g_ack_d3d_transform != 0 &&
        g_ren_state_330 != K22_RENDER_MODE_SHADOW_PASS &&
        (lod_asset->flags & K22_ASSET_FLAG_DYNAMIC_DIRTY) == 0U &&
        entity->base.frame == model_data->cached_frame &&
        entity->base.nextframe == model_data->cached_nextframe &&
        entity->base.intern1[0] == 0 &&
        entity->base.intern1[1] == 0 &&
        (entity->internal_flags & K22_IFLAG_BONE_DIRTY) == 0U &&
        model_data->cached_mesh_slot != NULL) {
        K22ID3DXMesh *cached_mesh = model_data->cached_mesh_slot->d3dx_mesh;
        void *unused_locked = NULL;

        g_ren_state_30 = (u32)(uintptr_t)cached_mesh;
        cached_mesh->lpVtbl->LockVertexBuffer(cached_mesh, 0U, &unused_locked);
        cached_mesh->lpVtbl->UnlockVertexBuffer(cached_mesh);
        return;
    }

    if (entity->frame_next == 0) {
        next_frame_idx = (s32)entity->frame_curr + 1;
    } else {
        next_frame_idx = (s32)entity->frame_next - 1;
    }
    if (next_frame_idx > lod_asset->num_frames - 1) {
        next_frame_idx = 0;
    }

    cur_frame_verts = (const K22AnimModelVertex *)(const void *)&model_bytes[
        model_data->first_frame_offset +
        (s32)entity->frame_curr * model_data->frame_stride +
        0x38];

    if (next_frame_idx == (s32)entity->frame_curr) {
        for (vert_idx = 0; vert_idx < metrics->num_verts; vert_idx += 1) {
            skinned_verts[vert_idx].pos.x = cur_frame_verts[vert_idx].x;
            skinned_verts[vert_idx].pos.y = cur_frame_verts[vert_idx].y;
            skinned_verts[vert_idx].pos.z = cur_frame_verts[vert_idx].z;
            skinned_verts[vert_idx].normal.x = cur_frame_verts[vert_idx].nx;
            skinned_verts[vert_idx].normal.y = cur_frame_verts[vert_idx].ny;
            skinned_verts[vert_idx].normal.z = cur_frame_verts[vert_idx].nz;
            skinned_verts[vert_idx].bone_index = (s32)cur_frame_verts[vert_idx].bone_idx;
        }
    } else {
        f32 frac = entity->frame_frac;
        f32 inv_frac = 1.0f - frac;
        const K22AnimModelVertex *next_frame_verts = (const K22AnimModelVertex *)(const void *)&model_bytes[
            model_data->first_frame_offset +
            next_frame_idx * model_data->frame_stride +
            0x38];

        for (vert_idx = 0; vert_idx < metrics->num_verts; vert_idx += 1) {
            skinned_verts[vert_idx].pos.x = inv_frac * cur_frame_verts[vert_idx].x + frac * next_frame_verts[vert_idx].x;
            skinned_verts[vert_idx].pos.y = inv_frac * cur_frame_verts[vert_idx].y + frac * next_frame_verts[vert_idx].y;
            skinned_verts[vert_idx].pos.z = inv_frac * cur_frame_verts[vert_idx].z + frac * next_frame_verts[vert_idx].z;
            skinned_verts[vert_idx].normal.x = inv_frac * cur_frame_verts[vert_idx].nx + frac * next_frame_verts[vert_idx].nx;
            skinned_verts[vert_idx].normal.y = inv_frac * cur_frame_verts[vert_idx].ny + frac * next_frame_verts[vert_idx].ny;
            skinned_verts[vert_idx].normal.z = inv_frac * cur_frame_verts[vert_idx].nz + frac * next_frame_verts[vert_idx].nz;
            skinned_verts[vert_idx].bone_index = (s32)cur_frame_verts[vert_idx].bone_idx;
        }
    }

    if (entity->bone_buffers[0] != NULL && model_data->num_bones != 0) {
        CWorldEntityMgr_SkinVerticesByBones(skinned_verts);
        model_data = (K22AnimModelData *)(uintptr_t)g_ren_state_332;
        entity = (K22EntityAnimState *)(uintptr_t)g_bsp_state_43;
    }

    if (*g_ack_d3d_transform != 0 && g_ren_state_330 != K22_RENDER_MODE_SHADOW_PASS) {
        K22ID3DXMesh *mesh;
        K22MeshHwVertex *hw_verts = NULL;
        const K22AnimD3dTexSlot *tex_slot;
        const K22AnimBmap *detail_bmap;
        const K22MaterialExt *mat;
        f32 uv_u_shift;
        f32 uv_v_shift;
        f32 detail_uv_scale = 0.0f;

        model_data->cached_frame = entity->base.frame;
        model_data->cached_nextframe = entity->base.nextframe;
        mesh = CWorldEntityMgr_BuildMeshVertexBuffer();
        mesh->lpVtbl->LockVertexBuffer(mesh, 0U, (void **)&hw_verts);

        tex_slot = (const K22AnimD3dTexSlot *)Acknex_BmapDispatch_BmapPreload(
            (AcknexTypesBMAP *)(uintptr_t)g_ren_state_26,
            0);
        entity = (K22EntityAnimState *)(uintptr_t)g_bsp_state_43;
        if ((entity->internal_flags & K22_IFLAG_UV_PIXEL_SPEED) == 0U) {
            uv_u_shift = ((f32)entity->base.intern1[0] / ACKNEX_FIXED_SCALE_F) / (f32)tex_slot->width;
            uv_v_shift = ((f32)entity->base.intern1[1] / ACKNEX_FIXED_SCALE_F) / (f32)tex_slot->height;
        } else {
            f32 time_step = read_bits_f32(g_ren_state_87);
            uv_u_shift = ((f32)entity->base.intern1[0] * time_step) / (f32)tex_slot->width;
            uv_v_shift = ((f32)entity->base.intern1[1] * time_step) / (f32)tex_slot->height;
        }

        detail_bmap = (const K22AnimBmap *)(uintptr_t)g_ren_state_301;
        if (detail_bmap != NULL) {
            detail_uv_scale = (((f32)*g_ack_detail_size / ACKNEX_FIXED_SCALE_F) * (f32)tex_slot->width) /
                              (f32)detail_bmap->width;
        }

        mat = (const K22MaterialExt *)entity->base.material;
        if (mat == NULL) {
            mat = (const K22MaterialExt *)(uintptr_t)g_ren_state_33;
        }

        metrics = (const K22AnimModelMetrics *)(uintptr_t)g_ren_state_299;
        for (vert_idx = 0; vert_idx < metrics->num_verts; vert_idx += 1) {
            const K22SkinnedVertex *src = &skinned_verts[vert_idx];
            K22MeshHwVertex *dst = &hw_verts[vert_idx];
            const K22AnimUvEntry *uv_entry = &model_data->uv_entries[vert_idx];

            dst->x = src->pos.x;
            dst->y = src->pos.z;
            dst->z = src->pos.y;
            dst->nx = src->normal.x;
            dst->ny = src->normal.z;
            dst->nz = src->normal.y;

            while (1) {
                f32 u_coord = uv_u_shift + uv_entry->u;
                f32 v_coord = uv_v_shift + uv_entry->v;

                if (mat->base.scale1 != 0) {
                    u_coord *= mat->scale1_f;
                    v_coord *= mat->scale1_f;
                }
                dst->u0 = u_coord;
                dst->u1 = u_coord;
                dst->v0 = v_coord;
                dst->v1 = v_coord;

                if (detail_uv_scale != 0.0f) {
                    dst->u1 = detail_uv_scale * dst->u0;
                    dst->v1 = detail_uv_scale * dst->v0;
                } else if (mat->base.scale2 != 0) {
                    dst->u1 = (uv_u_shift + uv_entry->u) * mat->scale2_f;
                    dst->v1 = (uv_v_shift + uv_entry->v) * mat->scale2_f;
                }

                if (uv_entry->next_dup_idx == 0U) {
                    break;
                }

                {
                    K22MeshHwVertex *next_dst = &hw_verts[uv_entry->next_dup_idx];

                    uv_entry = &model_data->uv_entries[uv_entry->next_dup_idx];
                    next_dst->x = dst->x;
                    next_dst->y = dst->y;
                    next_dst->z = dst->z;
                    next_dst->nx = dst->nx;
                    next_dst->ny = dst->ny;
                    next_dst->nz = dst->nz;
                    dst = next_dst;
                }
            }
            metrics = (const K22AnimModelMetrics *)(uintptr_t)g_ren_state_299;
        }

        if ((mat->base.flags & K22_MATERIAL_FLAG_TANGENT) != 0U) {
            CWorldEntityMgr_ComputeMeshVertexNormals(mesh, hw_verts);
            lod_asset = (K22EntityAssetDesc *)(uintptr_t)g_ren_state_482;
            lod_asset->flags |= K22_ASSET_FLAG_TANGENTS_READY;
        } else {
            lod_asset = (K22EntityAssetDesc *)(uintptr_t)g_ren_state_482;
        }

        mesh->lpVtbl->UnlockVertexBuffer(mesh);
        g_ren_state_30 = (u32)(uintptr_t)mesh;
        lod_asset->flags &= ~K22_ASSET_FLAG_DYNAMIC_DIRTY;
    }
}

/* Executes the full scene render pass for the active view (BSP, entities, shadows, sky, lights). */
void CWorldEntityMgr_RenderAllViewsAndSceneFrame(void)
{
    g_ren_state_17 += 1U;
    CRenderEngine_SetupCameraViewAndProjection();
    CWorldEntityMgr_ExecuteEntityRenderEvents();

    if (g_view_cursor_hover_active != 0) {
        CCollisionBsp_InitMousePickRay();
    }

    g_ent_state_99 = (u32)(uintptr_t)CCollisionBsp_FindBspLeafForPointInModel(
        &g_ren_state_458,
        g_level_render_ready);
    CWorldEntityMgr_MarkPvsVisibleEntities();
    CRenderEngine_SetupSceneViewFrustumContext();

    if (g_ent_state_10 != 0U) {
        CCScriptVM_ExecuteFunction(g_ent_state_10);
    }

    CRenderEngine_InitDefaultD3DRenderStates();
    CRenderEngine_RenderWorldBspSurfaces();

    if (g_ent_state_11 != 0U) {
        CCScriptVM_ExecuteFunction(g_ent_state_11);
    }

    CRenderEngine_InitDefaultD3DRenderStates();

    if (g_ent_state_97 == K22_RENDER_MODE_STENCIL_PASS) {
        const K22ShadowAlphaState *shadow_cfg = (const K22ShadowAlphaState *)(uintptr_t)g_core_state_38;
        s32 alpha_byte;

        CWorldEntityMgr_RenderVisibleEntitiesByPass(1);
        CWorldEntityMgr_RenderVisibleEntitiesByPass(2);
        CRenderEngine_Set2DOverlayRenderState();

        alpha_byte = (s32)((((f32)shadow_cfg->shadow_alpha / ACKNEX_FIXED_SCALE_F) *
                            K22_SHADOW_ALPHA_SCALE) *
                           (f32)(s32)g_ren_state_550);
        CWorldEntityMgr_RenderStencilShadowQuad(
            (K22AnimD3dDevice9 *)(uintptr_t)g_ren_state_34,
            (u32)alpha_byte << K22_SHADOW_ALPHA_SHIFT);

        if ((g_active_view->base.flags & K22_VIEW_FLAG_NO_ENTITIES) == 0U &&
            *g_ack_draw_entities != 0 &&
            (s32)g_ent_state_70 > 0) {
            K22EntityAnimState **entity_list = (K22EntityAnimState **)(uintptr_t)g_ent_state_68;
            s32 entity_idx;

            for (entity_idx = 0; entity_idx < (s32)g_ent_state_70; entity_idx += 1) {
                K22EntityAnimState *entity = entity_list[entity_idx];

                g_bsp_state_43 = (u32)(uintptr_t)entity;
                if ((entity->internal_flags & K22_IFLAG_OVERLAY_PASS) != 0U) {
                    u32 asset_flags;

                    g_bsp_state_41 = (u32)entity->base.link.index;
                    CWorldEntityMgr_CalcEntityCameraVector();
                    asset_flags = entity->render_asset->flags;

                    if ((asset_flags & K22_ASSET_FLAG_SPRITE) != 0U) {
                        if (CWorldEntityMgr_CullEntityFrustum() != K22_FRUSTUM_CULLED_OUT) {
                            CRenderEngine_OrientClipAndRenderSpriteEntity();
                        }
                    } else if ((asset_flags & K22_ASSET_FLAG_MODEL_OR_TERRAIN) != 0U) {
                        CWorldEntityMgr_UpdateEntityAmbientJitter();
                        CRenderEngine_TraceEntityFloorHeightAndLight();
                        entity = (K22EntityAnimState *)(uintptr_t)g_bsp_state_43;
                        if ((entity->internal_flags & K22_IFLAG_SKIP_PASS_MASK) == 0U &&
                            CRenderEngine_PrepareModelFrameBoundsAndLOD() != 0U) {
                            CWorldEntityMgr_RenderModelEntity();
                        }
                    } else if ((asset_flags & K22_ASSET_FLAG_SUBMODEL) != 0U) {
                        CWorldEntityMgr_RenderPortalOrMirrorSubView();
                    }
                }
            }
        }
    } else {
        CWorldEntityMgr_RenderVisibleEntitiesByPass(0);
    }

    if (g_tex_filter_flags != 0 &&
        (g_active_view->base.flags & K22_VIEW_FLAG_NO_ENTITIES) == 0U) {
        AcknexTypesENTITY *sky_ent;

        if (g_portal_pass_active != 0 && *g_ack_d3d_transform != 0) {
            CRenderEngine_ApplyViewportMode(K22_VIEWPORT_MODE_PORTAL);
        }

        sky_ent = (AcknexTypesENTITY *)(uintptr_t)g_ren_state_24;
        if (sky_ent != NULL || (sky_ent = (AcknexTypesENTITY *)(uintptr_t)g_ren_state_25) != NULL) {
            CRenderEngine_RenderSkyEntityLayers(sky_ent, 0);
        }

        CWorldEntityMgr_RenderPortalViews();
        if (g_portal_pass_active != 0 && *g_ack_d3d_transform != 0) {
            CRenderEngine_ApplyViewportMode(K22_VIEWPORT_MODE_PRIMARY);
        }
    }

    CWorldEntityMgr_RenderShadowAndAlphaEntities();

    if ((g_active_view->base.flags & K22_VIEW_FLAG_NO_LIGHTS) == 0U) {
        if (g_portal_pass_active != 0 && *g_ack_d3d_transform != 0) {
            CRenderEngine_ApplyViewportMode(K22_VIEWPORT_MODE_PORTAL);
        }
        CRenderEngine_RenderDynamicSceneLights();
    }

    if (g_ent_state_12 != 0U) {
        CCScriptVM_ExecuteFunction(g_ent_state_12);
    }

    CRenderEngine_InitDefaultD3DRenderStates();
}

/* Executes dynamic ray/swept-collider BSP & submodel collision for shadow/decal placement. */
void CWorldEntityMgr_UpdateEntityDynamicShadowAndDecal(
    K22RayTraceContext *trace,
    f32 ray_length)
{
    EntityAnimationCoreK22SweptTraceWork work;
    K22Vec3f ray_diff;
    K22Vec3f local_point;
    K22BspModelTree *bsp_tree;

    if (trace->trace_active == 0U) {
        return;
    }

    if (g_bsp_state_13 != 0U && trace->bsp_leaf != NULL && trace->hit_entity == NULL) {
        void *ode_ray;

        if (trace->use_swept_collider == 0U) {
            CCollisionBsp_SampleBspFaceTextureAtHitPoint(trace);
            return;
        }

        CWorldEntityMgr_InitFields(&work, trace);
        work.use_entity_hull = 0U;
        CWorldEntityMgr_Vec3Subtract(&ray_diff, &trace->ray_end, &trace->ray_start);
        work.ray_dir = ray_diff;
        CMath_NormalizeVector3(&work.ray_dir);

        ode_ray = mw_proc_0058e300(NULL, ray_length);
        mw_proc_0058c4a0(
            ode_ray,
            trace->ray_start.x,
            trace->ray_start.y,
            trace->ray_start.z,
            work.ray_dir.x,
            work.ray_dir.y,
            work.ray_dir.z);
        CPhysicsOde_ResetGlobalTraceHitState();
        CCollisionBsp_CollideSweptTraceAgainstBspPvs(&work);
        mw_proc_00585030(ode_ray);
        CPhysicsOde_ResolveClosestTraceHit(&work);
        return;
    }

    if (trace->target_node == NULL) {
        return;
    }

    bsp_tree = trace->target_node->bsp_tree;
    if (bsp_tree->lpVtbl->get_type(bsp_tree) != K22_BSP_SUBMODEL_TYPE) {
        trace->hit_asset = trace->hit_entity->asset;
        return;
    }

    if (trace->use_swept_collider == 0U) {
        s32 *found_leaf;

        CWorldEntityMgr_Vec3Subtract(&ray_diff, &trace->ray_end, &trace->ray_origin_offset);
        bsp_tree->lpVtbl->world_to_local(bsp_tree, &local_point, &ray_diff);
        found_leaf = CCollisionBsp_FindBspLeafForPoint(bsp_tree, &local_point, trace);
        if (found_leaf == NULL || *found_leaf == K22_BSP_SOLID_LEAF) {
            return;
        }
        trace->bsp_leaf = found_leaf;
        CWorldEntityMgr_TestRayAgainstBspLeafPolygons(bsp_tree, &local_point, trace);
        return;
    }

    {
        K22Vec3f seg_diff;
        f32 seg_len;
        void *ode_ray;

        CWorldEntityMgr_InitFields(&work, trace);
        work.use_entity_hull = 0U;
        CWorldEntityMgr_Vec3Subtract(&ray_diff, &trace->ray_end, &trace->ray_start);
        work.ray_dir = ray_diff;
        CMath_NormalizeVector3(&work.ray_dir);
        CWorldEntityMgr_Vec3Subtract(&seg_diff, &trace->ray_start, &trace->ray_bounds_ref);
        seg_len = AcknexApi_Vector3Length(&seg_diff);

        ode_ray = mw_proc_0058e300(NULL, seg_len + seg_len);
        mw_proc_0058c4a0(
            ode_ray,
            trace->ray_start.x,
            trace->ray_start.y,
            trace->ray_start.z,
            work.ray_dir.x,
            work.ray_dir.y,
            work.ray_dir.z);
        CPhysicsOde_ResetGlobalTraceHitState();
        CCollisionBsp_TestSweptColliderAgainstEntity(&work, ray_length, work.target_node);
        mw_proc_00585030(ode_ray);
        CPhysicsOde_ResolveClosestTraceHit(&work);

        if (work.hit_found == 0U) {
            return;
        }

        bsp_tree->lpVtbl->world_to_local(bsp_tree, &local_point, &work.ray_end);
        if (work.bsp_leaf == NULL) {
            return;
        }
        CWorldEntityMgr_TestRayAgainstBspLeafPolygons(bsp_tree, &local_point, trace);
    }
}

/* Returns or lazily allocates the hierarchical bone state buffer for the entity's pose slot. */
K22BoneMatrixState *CWorldEntityMgr_GetOrBuildEntityBoneBuffer(K22EntityAnimState *entity)
{
    s32 slot_idx;
    K22BoneMatrixState *bone_buf;

    if (entity->base.pose == 0) {
        return entity->bone_buffers[0];
    }

    slot_idx = (entity->base.pose >> ACK_FIXED_SHIFT) - 1;
    if (slot_idx < 0) {
        slot_idx = 0;
    } else if (slot_idx >= K22_BONE_BUFFER_SLOTS) {
        slot_idx = K22_BONE_BUFFER_SLOTS - 1;
    }

    bone_buf = entity->bone_buffers[slot_idx];
    if (bone_buf == NULL) {
        bone_buf = CWorldEntityMgr_ComputeBoneHierarchicalOffsets(entity->asset->model_data);
        entity->bone_buffers[slot_idx] = bone_buf;
    }
    return bone_buf;
}

/* Allocates bone runtime state and accumulates parent-chain pivot offsets per bone. */
K22BoneMatrixState *CWorldEntityMgr_ComputeBoneHierarchicalOffsets(const K22AnimModelData *model_data)
{
    const u8 *model_bytes = (const u8 *)model_data;
    const K22AnimSkeletonBone *bones = (const K22AnimSkeletonBone *)(const void *)&model_bytes[model_data->bones_offset];
    K22BoneMatrixState *bone_states = (K22BoneMatrixState *)Acknex_AllocZeroMemory(
        (u32)model_data->num_bones * (u32)sizeof(K22BoneMatrixState));
    s32 bone_idx;

    for (bone_idx = 0; bone_idx < model_data->num_bones; bone_idx += 1) {
        K22BoneMatrixState *state = &bone_states[bone_idx];
        s32 parent_idx = bones[bone_idx].parent_index;

        state->pivot_offset.x = bones[bone_idx].x;
        state->pivot_offset.y = bones[bone_idx].y;
        state->pivot_offset.z = bones[bone_idx].z;

        if (parent_idx >= 0) {
            state->parent = &bone_states[parent_idx];
            while (parent_idx >= 0) {
                state->pivot_offset.x += bones[parent_idx].x;
                state->pivot_offset.y += bones[parent_idx].y;
                state->pivot_offset.z += bones[parent_idx].z;
                parent_idx = bones[parent_idx].parent_index;
            }
        }
    }

    return bone_states;
}
