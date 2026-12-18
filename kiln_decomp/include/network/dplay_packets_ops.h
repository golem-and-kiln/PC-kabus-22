#ifndef K22_NETWORK_DPLAY_PACKETS_OPS_H
#define K22_NETWORK_DPLAY_PACKETS_OPS_H

/* =========================================================================
 * Kabus 22 DirectPlay8 Service Provider Thread & Caps Configuration
 * ========================================================================= */

#include "engine_globals.h"
#include "network/dplay_packets_core.h"

void CDPlayNetMgr_ConfigureServiceProviderThreadCaps(K22DPlayClientMgr *client, u32 num_threads);
void CDPlayNetMgr_SetServiceProviderCaps(K22DPlayServerMgr *server, u32 num_threads);

#endif /* K22_NETWORK_DPLAY_PACKETS_OPS_H */
