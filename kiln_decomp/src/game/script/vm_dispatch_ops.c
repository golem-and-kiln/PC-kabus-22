/* C-Script VM saved-game entity list teardown, physics reset, and entity deserialization. */

#include "script/vm_dispatch_ops.h"

/* Purges active entities, resets ODE physics colliders, and restores saved dynamic entities. */
s32 CCScriptVM_DeserializeGameEntities(void)
{
    AcknexTypesENTITY *entity;
    s32 entity_id;

    CCScriptVM_PurgeAllEntities();
    CPhysicsOde_ShutdownPhysicsWorld();
    CPhysicsOde_InitializePhysicsWorld();

    for (entity = g_pEntityListHead; entity != NULL; entity = (AcknexTypesENTITY *)entity->link.next) {
        if (entity->emask == 0 && CCScriptVM_IsEntityRenderable(entity) != 0U) {
            CPhysicsOde_RegisterEntityCollider(entity);
        }
    }

    entity_id = (s32)CSaveSystem_ReadBufferDword();
    while (entity_id != -1) {
        SaveLzssK22Entity *loaded = (SaveLzssK22Entity *)CCScriptVM_AllocateAndInitSavedEntity((u32)entity_id);
        s32 event_id;

        Acknex_ReadFromSaveBuffer(&loaded->base.type, K22_ENTITY_CORE_SLICE_BYTES);
        Acknex_ReadFromSaveBuffer(&g_scr_state_168, K22_ENTITY_TYPE_NAME_BYTES);
        loaded->base.type = (char *)&g_scr_state_168;

        event_id = (s32)CSaveSystem_ReadBufferDword();
        if (event_id == -1) {
            loaded->base.event = NULL;
        } else if (event_id != 0) {
            loaded->base.event = (EVENT)CWorldEntityMgr_FindEntityById(event_id);
        }

        loaded->parent_entity = CWorldEntityMgr_ResolveEntityHandle((s32)CSaveSystem_ReadBufferDword());
        loaded->base.string1 = (char *)Acknex_FindScriptStringById(CSaveSystem_ReadBufferDword());
        loaded->base.string2 = (char *)Acknex_FindScriptStringById(CSaveSystem_ReadBufferDword());
        loaded->ui_obj_a = CCScriptVM_FindUiObjectByLinkId((s32)CSaveSystem_ReadBufferDword());
        loaded->ui_obj_b = CCScriptVM_FindUiObjectByLinkId((s32)CSaveSystem_ReadBufferDword());
        loaded->script_func_a = CWorldEntityMgr_FindEntityById((s32)CSaveSystem_ReadBufferDword());
        loaded->script_func_b = CWorldEntityMgr_FindEntityById((s32)CSaveSystem_ReadBufferDword());
        loaded->state_flags = CSaveSystem_ReadBufferDword();

        Acknex_ReadFromSaveBuffer(&loaded->base.material, K22_ENTITY_TAIL_SLICE_BYTES);
        if (loaded->base.attachname != NULL) {
            Acknex_ReadFromSaveBuffer(&g_scr_state_167, K22_ENTITY_ATTACH_NAME_BYTES);
            loaded->base.attachname = (char *)&g_scr_state_167;
        }

        loaded->base.material = CCScriptVM_FindMaterialByLinkHandle((s32)CSaveSystem_ReadBufferDword());
        CWorldEntityMgr_InitLoadedEntity(&loaded->base);

        entity_id = (s32)CSaveSystem_ReadBufferDword();
    }

    return 0;
}
