/* DirectPlay8 service provider worker thread capability configuration for client and server. */

#include "network/dplay_packets_ops.h"

static const GUID k_clsid_dp8sp_tcpip = {
    0xEBFE7BA0U, 0x628DU, 0x11D2U, { 0xAEU, 0x0FU, 0x00U, 0x60U, 0x97U, 0xB0U, 0x14U, 0x11U }
};
static const GUID k_clsid_dp8sp_ipx = {
    0x8D3F9E5EU, 0xA3BDU, 0x475BU, { 0x9EU, 0x49U, 0xB0U, 0xE7U, 0x71U, 0x39U, 0x14U, 0x3CU }
};

/* Configures the DirectPlay8 client service provider worker thread count if within [1, 128]. */
void CDPlayNetMgr_ConfigureServiceProviderThreadCaps(K22DPlayClientMgr *client, u32 num_threads)
{
    K22DpnSpCaps sp_caps;
    const GUID *sp_guid;
    HRESULT com_result;

    sp_caps.dwSize = sizeof(sp_caps);
    sp_guid = (client->service_provider_type == 0) ? &k_clsid_dp8sp_tcpip : &k_clsid_dp8sp_ipx;
    com_result = client->dp8_client->lpVtbl->GetSPCaps(client->dp8_client, sp_guid, &sp_caps, 0U);
    if (com_result != 0) {
        CAcknexApp_ReportD3DError("GetSPCaps error.", K22_D3D_ERR_CATEGORY, com_result);
        return;
    }

    if (num_threads >= 1U && num_threads <= K22_DPLAY_MAX_THREADS) {
        sp_caps.dwNumThreads = num_threads;
        sp_guid = (client->service_provider_type == 0) ? &k_clsid_dp8sp_tcpip : &k_clsid_dp8sp_ipx;
        com_result = client->dp8_client->lpVtbl->SetSPCaps(client->dp8_client, sp_guid, &sp_caps, 0U);
        if (com_result != 0) {
            CAcknexApp_ReportD3DError("SetSPCaps error.", K22_D3D_ERR_CATEGORY, com_result);
        }
    }
}

/* Configures the DirectPlay8 server service provider worker thread count if within [1, 128]. */
void CDPlayNetMgr_SetServiceProviderCaps(K22DPlayServerMgr *server, u32 num_threads)
{
    K22DpnSpCaps sp_caps;
    const GUID *sp_guid;
    HRESULT com_result;

    sp_caps.dwSize = sizeof(sp_caps);
    sp_guid = (server->service_provider_type == 0) ? &k_clsid_dp8sp_tcpip : &k_clsid_dp8sp_ipx;
    com_result = server->dplay_server->lpVtbl->GetSPCaps(server->dplay_server, sp_guid, &sp_caps, 0U);
    if (com_result != 0) {
        CAcknexApp_ReportD3DError("GetSPCaps error.", K22_D3D_ERR_CATEGORY, com_result);
        return;
    }

    if (num_threads >= 1U && num_threads <= K22_DPLAY_MAX_THREADS) {
        sp_caps.dwNumThreads = num_threads;
        sp_guid = (server->service_provider_type == 0) ? &k_clsid_dp8sp_tcpip : &k_clsid_dp8sp_ipx;
        com_result = server->dplay_server->lpVtbl->SetSPCaps(server->dplay_server, sp_guid, &sp_caps, 0U);
        if (com_result != 0) {
            CAcknexApp_ReportD3DError("SetSPCaps error.", K22_D3D_ERR_CATEGORY, com_result);
        }
    }
}
