#ifndef K22_ENGINE_API_H
#define K22_ENGINE_API_H

/* =========================================================================
 * Kabus 22 (Acknex A6.31) Shared Engine Globals & Cross-Subsystem APIs
 * ========================================================================= */

#include "common.h"
#include "acknex_types.h"
#include "types/math.h"
#include "types/win32_d3d.h"
#include "types/app.h"
#include "types/render.h"
#include "types/entity.h"
#include "types/script.h"
#include "types/collision.h"
#include "types/physics.h"
#include "types/audio.h"
#include "types/network.h"
#include "types/vfs.h"

/* Singleton globals */
extern CDPlayNetMgr        g_dplay_net_mgr;
extern CAcknexApp          g_acknex_app;
extern CCScriptVM          g_cscript_vm;
extern CWorldEntityMgr     g_world_entity_mgr;
extern CRenderEngine       g_render_engine;
extern CParticlePoolMgr    g_particle_pool_mgr;
extern CBspCollisionTree   g_bsp_collision_tree;
extern CPhysicsAndAssetMgr g_physics_and_asset_mgr;

/* Core runtime & memory management */
void *Acknex_AllocZeroMemory(u32 size_bytes);
u32   Acknex_StrForNumImpl(void *block);
void  Acknex_ErrorDispatch_Error(s32 error_code, const char *detail_a, s32 detail_b);
s32   Acknex_DiagImpl(const char *fmt, ...);

#endif /* K22_ENGINE_API_H */
