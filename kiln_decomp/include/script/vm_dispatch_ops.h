#ifndef K22_SCRIPT_VM_DISPATCH_OPS_H
#define K22_SCRIPT_VM_DISPATCH_OPS_H

/* =========================================================================
 * C-Script VM Saved Game Entity Deserialization
 * ========================================================================= */

#include "engine_globals.h"
#include "script/vm_dispatch_core.h"
#include "vfs/save_lzss.h"

#define K22_ENTITY_TYPE_NAME_BYTES     0x20U
#define K22_ENTITY_CORE_SLICE_BYTES    0x023CU
#define K22_ENTITY_TAIL_SLICE_BYTES    0x0018U
#define K22_ENTITY_ATTACH_NAME_BYTES   0x20U

/* Module functions */
s32 CCScriptVM_DeserializeGameEntities(void);

/* Cross-module engine prototypes */
void    CPhysicsOde_ShutdownPhysicsWorld(void);
void    CPhysicsOde_InitializePhysicsWorld(void);
void    CPhysicsOde_RegisterEntityCollider(AcknexTypesENTITY *entity);
AcknexTypesENTITY *CWorldEntityMgr_FindEntityById(s32 id);
AcknexTypesENTITY *CWorldEntityMgr_ResolveEntityHandle(s32 entity_handle);
AcknexTypesSTRING *Acknex_FindScriptStringById(u32 id);
void    CWorldEntityMgr_InitLoadedEntity(AcknexTypesENTITY *entity);

#endif /* K22_SCRIPT_VM_DISPATCH_OPS_H */
