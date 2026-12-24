/* DirectPlay8 session hosting, client connection, host enumeration, and stats polling. */

#include "network/dplay_session.h"
#include "network/dplay_packets_ops.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#ifdef _MSC_VER
#define k22_strnicmp _strnicmp
#else
#include <strings.h>
#define k22_strnicmp strncasecmp
#endif

static size_t dplay_wide_str_len(const wchar_t *str)
{
    size_t len = 0U;

    while (str[len] != 0) {
        len += 1U;
    }
    return len;
}

static const CLSID k_clsid_dp8_server = {
    0xDA825E1BU, 0x6830U, 0x43D7U, { 0x83U, 0x5DU, 0x0BU, 0x5AU, 0xD8U, 0x29U, 0x56U, 0xA2U }
};
static const IID k_iid_idp8_server = {
    0x5102DACEU, 0x241BU, 0x11D3U, { 0xAEU, 0xA7U, 0x00U, 0x60U, 0x97U, 0xB0U, 0x14U, 0x11U }
};
static const CLSID k_clsid_dp8_address = {
    0x934A9523U, 0xA3CAU, 0x4BC5U, { 0xADU, 0xA0U, 0xD6U, 0xD9U, 0x5DU, 0x97U, 0x94U, 0x21U }
};
static const IID k_iid_idp8_address = {
    0x83783300U, 0x4063U, 0x4C8AU, { 0x9DU, 0xB3U, 0x82U, 0x83U, 0x0AU, 0x7FU, 0xEBU, 0x31U }
};
static const GUID k_clsid_dp8sp_tcpip = {
    0xEBFE7BA0U, 0x628DU, 0x11D2U, { 0xAEU, 0x0FU, 0x00U, 0x60U, 0x97U, 0xB0U, 0x14U, 0x11U }
};
static const GUID k_clsid_dp8sp_ipx = {
    0x8D3F9E5EU, 0xA3BDU, 0x475BU, { 0x9EU, 0x49U, 0xB0U, 0xE7U, 0x71U, 0x39U, 0x14U, 0x3CU }
};
static const GUID k_guid_k22_app = {
    0x20F4E5A0U, 0x1956U, 0x11D5U, { 0xA1U, 0xFDU, 0x00U, 0x50U, 0x0CU, 0x00U, 0x57U, 0x47U }
};

static char *session_cstr(void *storage)
{
    return (char *)storage;
}

static HRESULT K22_COM_CALL dplay_server_message_thunk(void *user_ctx, u32 msg_type, void *msg_data)
{
    return (HRESULT)CDPlayNetMgr_HandleNetworkMessage(
        (K22DPlayServerMgr *)user_ctx,
        (u32)(uintptr_t)user_ctx,
        msg_type,
        msg_data);
}

/* Disconnects a client DPNID on the DirectPlay8 server with an optional destroy payload. */
u32 CDPlayNetMgr_SetDirectPlayServerUserContext(K22DPlayServerMgr *server, u32 dpnid, u32 destroy_reason)
{
    if (server->dplay_server == NULL) {
        return 0U;
    }
    return (u32)server->dplay_server->lpVtbl->DestroyClient(
        server->dplay_server,
        dpnid,
        &destroy_reason,
        sizeof(destroy_reason),
        0U);
}

/* Closes and releases the active DirectPlay8 server COM interface. */
void CDPlayNetMgr_StopDirectPlayServer(K22DPlayServerMgr *server)
{
    if (server->dplay_server != NULL) {
        server->dplay_server->lpVtbl->Close(server->dplay_server, 0U);
    }
    if (server->dplay_server != NULL) {
        server->dplay_server->lpVtbl->Release(server->dplay_server);
        server->dplay_server = NULL;
    }
}

/* Resolves the local machine hostname and copies its primary IPv4 dotted-quad string. */
void CDPlayNetMgr_GetLocalHostIpAddress(char *hostname_out, char *ip_out)
{
    struct hostent *host_entry;
    char *ip_str;

    gethostname(hostname_out, K22_DPLAY_HOSTNAME_BUF_LEN);
    host_entry = gethostbyname(hostname_out);
    ip_str = inet_ntoa(*(struct in_addr *)host_entry->h_addr_list[0]);
    strcpy(ip_out, ip_str);
}

/* Sends a packet from the DirectPlay8 client peer and accumulates transmitted byte count. */
void CDPlayNetMgr_SendDirectPlayClientMessage(
    K22DPlayClientMgr *client,
    void *data,
    u32 size,
    u8 flags,
    u32 timeout_ms)
{
    K22DpnBufferDesc buf_desc;
    u32 async_handle = (u32)flags;
    u32 send_flags = K22_DPNSEND_BASE_FLAGS;

    if (client->dp8_client == NULL) {
        return;
    }

    buf_desc.dwBufferSize = size;
    buf_desc.pBufferData = data;
    client->total_bytes_received_cb += size;
    if ((flags & SEND_UNRELIABLE) != 0U) {
        send_flags += K22_DPNSEND_UNRELIABLE_EXTRA;
    }

    client->dp8_client->lpVtbl->Send(
        client->dp8_client,
        &buf_desc,
        1U,
        timeout_ms,
        NULL,
        &async_handle,
        send_flags);
}

/* Releases all cached host/device addresses, cancels pending enum ops, and closes the client peer. */
void CDPlayNetMgr_CloseSession(K22DPlayClientMgr *client)
{
    s32 index;

    for (index = 0; index < K22_DPLAY_MAX_ENUM_HOSTS; ++index) {
        if (client->host_addrs[index] != NULL) {
            client->host_addrs[index]->lpVtbl->Release(client->host_addrs[index]);
            client->host_addrs[index] = NULL;
        }
        if (client->device_addrs[index] != NULL) {
            client->device_addrs[index]->lpVtbl->Release(client->device_addrs[index]);
            client->device_addrs[index] = NULL;
        }
    }

    if (client->enum_async_handle != 0U) {
        client->dp8_client->lpVtbl->CancelAsyncOperation(client->dp8_client, client->enum_async_handle, 0U);
        client->enum_async_handle = 0U;
    }

    if (client->dp8_client != NULL) {
        client->dp8_client->lpVtbl->Close(client->dp8_client, 0U);
    }
    if (client->dp8_client != NULL) {
        client->dp8_client->lpVtbl->Release(client->dp8_client);
        client->dp8_client = NULL;
    }

    client->host_count = 0;
    client->disconnected = 1;
}

/* Drops a connected client by DPNID when running in server mode. */
void CDPlayNetMgr_CloseServerConnection(u32 dpnid)
{
    K22DPlaySubsystemBlock *dplay_block = (K22DPlaySubsystemBlock *)&g_dplay_net_mgr;

    if (g_net_state_8 != 0U) {
        CDPlayNetMgr_SetDirectPlayServerUserContext(&dplay_block->server, dpnid, 0U);
    }
}

/* Initializes COM, optionally prevents sleep, and hosts a DirectPlay8 server session. */
s32 CDPlayNetMgr_HostNetworkSession(u32 port, s32 prevent_sleep, u32 sp_type)
{
    K22DPlaySubsystemBlock *dplay_block = (K22DPlaySubsystemBlock *)&g_dplay_net_mgr;
    HRESULT com_result;

    if (prevent_sleep != 0) {
        CAcknexApp_PreventSystemSleep();
    }
    CAcknexApp_InitializeCOM();

    dplay_block->server.service_provider_type = (s32)sp_type;
    dplay_block->server.server_port = port;
    dplay_block->server.session_name = (char *)&g_ent_state_30;

    com_result = CDPlayNetMgr_HostDirectPlayServerSession(&dplay_block->server, 0U);
    if (com_result < 0) {
        CDPlayNetMgr_StopDirectPlayServer(&dplay_block->server);
        return (s32)com_result;
    }

    g_net_state_2 = (u32)(uintptr_t)CDPlayNetMgr_SendEntityNetPacket;
    g_net_state_4 = (u32)(uintptr_t)dplay_block->server.dplay_server;
    dplay_block->server.callback_sink = (K22DPlayCallbackSink *)&g_net_state_26;
    g_net_state_8 = 1U;
    return 0;
}

/* Cleans up a disconnected client slot, fires script callbacks, and notifies owned entities. */
void CDPlayNetMgr_HandleClientDisconnect(K22NetClientRecord *client_rec)
{
    AcknexTypesENTITY *entity;

    if (client_rec == NULL || (client_rec->flags & K22_CLIENT_REC_ACTIVE) == 0U) {
        return;
    }

    client_rec->flags = 0U;
    Acknex_DiagImpl("\n%s left", client_rec->name);
    Acknex_SetStringValue((AcknexTypesSTRING *)(uintptr_t)g_ent_state_27, client_rec->name);
    CCScriptVM_TriggerEntityEventCallback(
        (void *)(uintptr_t)g_ent_state_13,
        K22_DPLAY_EVENT_CLIENT_LEFT,
        (s32)g_ent_state_27);
    CCScriptVM_InvokeScriptCallbackDirect((void *)(uintptr_t)g_net_state_1);

    for (entity = g_pEntityListHead; entity != NULL; entity = (AcknexTypesENTITY *)entity->link.next) {
        if ((entity->eflags & K22_EFLAG_NET_CLIENT) != 0 &&
            entity->client_id == client_rec->client_id &&
            (entity->emask & ENABLE_DISCONNECT) != 0) {
            CCScriptVM_TriggerEntityEventWithContext(
                entity->event,
                (s32)(intptr_t)entity,
                0,
                K22_DPLAY_EVENT_DISCONNECT);
        }
    }
}

/* Samples DirectPlay8 client connection throughput, packet rate, and send-queue depths. */
u32 CDPlayNetMgr_PollDirectPlayConnectionStats(K22DPlayClientMgr *client)
{
    f32 current_time;
    f32 elapsed;

    if (client->dp8_client == NULL) {
        return K22_HR_E_FAIL;
    }

    current_time = Acknex_TimerImpl(K22_DPLAY_TIMER_GETAPPTIME);
    elapsed = current_time - client->last_stats_poll_time;
    if (elapsed > K22_DPLAY_STATS_POLL_INTERVAL) {
        u32 total_packets;

        memset(&client->conn_info, 0, sizeof(client->conn_info));
        client->conn_info.dwSize = sizeof(client->conn_info);
        client->dp8_client->lpVtbl->GetConnectionInfo(client->dp8_client, &client->conn_info, 0U);

        client->bytes_sent_per_sec = (f32)(u32)(client->conn_info.stat_bytes_sent - g_net_state_33) / elapsed;
        g_net_state_33 = client->conn_info.stat_bytes_sent;

        client->bytes_received_per_sec = (f32)(u32)(client->conn_info.stat_bytes_recv - g_net_state_32) / elapsed;
        g_net_state_32 = client->conn_info.stat_bytes_recv;

        total_packets = client->conn_info.stat_pkts_a + client->conn_info.stat_pkts_b;
        client->packets_sent_per_sec = (f32)(u32)(total_packets - g_net_state_31) / elapsed;
        g_net_state_31 = total_packets;

        client->dp8_client->lpVtbl->GetSendQueueInfo(
            client->dp8_client,
            &client->queue_high_msgs,
            &client->queue_high_bytes,
            2U);
        client->dp8_client->lpVtbl->GetSendQueueInfo(
            client->dp8_client,
            &client->queue_norm_msgs,
            &client->queue_norm_bytes,
            1U);
        client->dp8_client->lpVtbl->GetSendQueueInfo(
            client->dp8_client,
            &client->queue_low_msgs,
            &client->queue_low_bytes,
            4U);
        client->last_stats_poll_time = current_time;
    }

    return 0U;
}

/* Samples DirectPlay8 server connection throughput, packet rate, and send-queue depths for a client. */
u32 CDPlayNetMgr_UpdateConnectionStats(K22DPlayServerMgr *server, u32 dpnid)
{
    f32 current_time;
    f32 elapsed;

    if (server->dplay_server == NULL) {
        return K22_HR_E_FAIL;
    }

    current_time = Acknex_TimerImpl(K22_DPLAY_TIMER_GETAPPTIME);
    elapsed = current_time - server->last_stats_poll_time;
    if (elapsed > K22_DPLAY_STATS_POLL_INTERVAL) {
        u32 total_packets;

        memset(&server->conn_info, 0, sizeof(server->conn_info));
        server->conn_info.dwSize = sizeof(server->conn_info);
        server->dplay_server->lpVtbl->GetConnectionInfo(server->dplay_server, dpnid, &server->conn_info, 0U);

        server->bytes_sent_per_sec = (f32)(u32)(server->conn_info.stat_bytes_sent - g_net_state_36) / elapsed;
        g_net_state_36 = server->conn_info.stat_bytes_sent;

        server->bytes_received_per_sec = (f32)(u32)(server->conn_info.stat_bytes_recv - g_net_state_35) / elapsed;
        g_net_state_35 = server->conn_info.stat_bytes_recv;

        total_packets = server->conn_info.stat_pkts_a + server->conn_info.stat_pkts_b;
        server->packets_sent_per_sec = (f32)(u32)(total_packets - g_net_state_34) / elapsed;
        g_net_state_34 = total_packets;

        server->dplay_server->lpVtbl->GetSendQueueInfo(
            server->dplay_server,
            dpnid,
            &server->queue_high_msgs,
            &server->queue_high_bytes,
            2U);
        server->dplay_server->lpVtbl->GetSendQueueInfo(
            server->dplay_server,
            dpnid,
            &server->queue_norm_msgs,
            &server->queue_norm_bytes,
            1U);
        server->dplay_server->lpVtbl->GetSendQueueInfo(
            server->dplay_server,
            dpnid,
            &server->queue_low_msgs,
            &server->queue_low_bytes,
            4U);
        server->last_stats_poll_time = current_time;
    }

    return 0U;
}

/* Refreshes client DirectPlay8 statistics and returns the current round-trip latency in ms. */
u32 CDPlayNetMgr_GetDirectPlaySessionName(K22DPlayClientMgr *client)
{
    CDPlayNetMgr_PollDirectPlayConnectionStats(client);
    return client->conn_info.dwRoundTripLatencyMS;
}

/* Connects the DirectPlay8 client peer to the enumerated host at host_index. */
u32 CDPlayNetMgr_ConnectToHost(K22DPlayClientMgr *client, s32 host_index)
{
    K22DpnApplicationDesc app_desc;
    K22IDirectPlay8Address *host_addr;
    K22IDirectPlay8Address *device_addr;
    HRESULT com_result;

    if (client->dp8_client == NULL) {
        return K22_HR_E_FAIL;
    }

    memset(&app_desc, 0, sizeof(app_desc));
    app_desc.dwSize = sizeof(app_desc);
    app_desc.guidApplication = k_guid_k22_app;
    app_desc.guidInstance = client->host_descs[host_index].guidInstance;

    EnterCriticalSection((LPCRITICAL_SECTION)&client->host_list_lock);
    host_addr = client->host_addrs[host_index];
    host_addr->lpVtbl->AddRef(host_addr);
    device_addr = client->device_addrs[host_index];
    device_addr->lpVtbl->AddRef(device_addr);
    LeaveCriticalSection((LPCRITICAL_SECTION)&client->host_list_lock);

    com_result = client->dp8_client->lpVtbl->Connect(
        client->dp8_client,
        &app_desc,
        host_addr,
        device_addr,
        NULL,
        NULL,
        NULL,
        0U,
        NULL,
        NULL,
        K22_DPNCONNECT_SYNC);
    if (com_result >= 0) {
        client->disconnected = 0;
        CDPlayNetMgr_PollDirectPlayConnectionStats(client);
        client->last_stats_poll_time = Acknex_TimerImpl(K22_DPLAY_TIMER_GETAPPTIME);
    }

    host_addr->lpVtbl->Release(host_addr);
    device_addr->lpVtbl->Release(device_addr);
    return (u32)com_result;
}

/* Initializes default session/client names and starts either a multiplayer server or client. */
u32 CDPlayNetMgr_InitMultiplayerServerOrClientSession(void)
{
    u32 connect_mode;

    if (g_render_freeze_flag == 0) {
        g_render_freeze_flag = CONNECT_CLIENT;
    }
    connect_mode = (u32)g_render_freeze_flag;

    if (session_cstr(&g_ent_state_30)[0] == '\0') {
        strcpy(session_cstr(&g_ent_state_30), session_cstr(&g_bsp_state_12));
    }

    if (session_cstr(&g_ent_state_32)[0] == '\0') {
        if ((connect_mode & CONNECT_SERVER) != 0U) {
            sprintf(session_cstr(&g_ent_state_32), "LocalClient");
        } else {
            sprintf(session_cstr(&g_ent_state_32), "Client%d", (int)timeGetTime());
        }
        connect_mode = (u32)g_render_freeze_flag;
    }

    if ((connect_mode & CONNECT_SERVER) != 0U) {
        s32 host_status;

        Acknex_SendLogMessage("\nStarting server... ");
        host_status = CDPlayNetMgr_HostNetworkSession(
            g_net_state_7,
            (g_render_freeze_flag == CONNECT_SERVER) ? 1 : 0,
            g_net_state_5);
        if (host_status < 0) {
            Acknex_SendLogMessage("failed");
            *g_ack_connection = 0;
            g_net_state_6 = 1U;
            g_render_freeze_flag = 0;
            return 1U;
        }
        CDPlayNetMgr_GetLocalHostIpAddress((char *)&g_net_state_29, (char *)&g_net_state_30);
        Acknex_SendLogMessage("%s %s initialized", (const char *)&g_net_state_29, (const char *)&g_net_state_30);
        *g_ack_connection = ACK_VAR_FROM_INT(g_render_freeze_flag);
        g_net_state_6 = 1U;
        return 1U;
    }

    if (connect_mode == CONNECT_CLIENT) {
        const char *target_host;
        s32 join_status;

        Acknex_SendLogMessage("\nSearching for servers... ");
        target_host = (((char *)&g_net_state_29)[0] == '\0') ? NULL : (const char *)&g_net_state_29;
        join_status = (s32)CDPlayNetMgr_JoinNetworkSession(g_net_state_7, target_host, g_net_state_5);
        if (join_status < 0) {
            Acknex_SendLogMessage("no server found");
            g_render_freeze_flag = 0;
        } else {
            Acknex_SendLogMessage("session %s found", (const char *)&g_ent_state_30);
        }
        *g_ack_connection = 0;
    }

    g_net_state_6 = 1U;
    return 1U;
}

/* Creates the DirectPlay8 server COM object, configures local address/port, and starts hosting. */
HRESULT CDPlayNetMgr_HostDirectPlayServerSession(K22DPlayServerMgr *server, u32 thread_count)
{
    K22IDirectPlay8Address *device_addr = NULL;
    const char *error_stage = NULL;
    HRESULT com_result;

    com_result = CoCreateInstance(
        &k_clsid_dp8_server,
        NULL,
        K22_CLSCTX_DP8,
        &k_iid_idp8_server,
        (void **)&server->dplay_server);
    if (com_result < 0) {
        error_stage = "CoCreateInstance";
    } else {
        com_result = server->dplay_server->lpVtbl->Initialize(
            server->dplay_server,
            server,
            dplay_server_message_thunk,
            0U);
        if (com_result < 0) {
            error_stage = "Initialize";
        } else {
            com_result = CoCreateInstance(
                &k_clsid_dp8_address,
                NULL,
                K22_CLSCTX_DP8,
                &k_iid_idp8_address,
                (void **)&device_addr);
            if (com_result < 0) {
                error_stage = "CoCreateInstance";
            } else {
                const GUID *sp_guid = (server->service_provider_type == 0) ? &k_clsid_dp8sp_tcpip : &k_clsid_dp8sp_ipx;
                com_result = device_addr->lpVtbl->SetSP(device_addr, sp_guid);
                if (com_result < 0) {
                    error_stage = "BuildLocalAddress";
                } else if (server->server_port != 0U) {
                    com_result = device_addr->lpVtbl->AddComponent(
                        device_addr,
                        L"port",
                        &server->server_port,
                        sizeof(server->server_port),
                        K22_DPNA_DATATYPE_DWORD);
                    if (com_result < 0) {
                        error_stage = "SetPort";
                    }
                }
            }
        }
    }

    if (error_stage == NULL) {
        K22DpnApplicationDesc app_desc;
        wchar_t wide_session_name[128];

        if (thread_count >= 1U && thread_count <= K22_DPLAY_MAX_THREADS) {
            CDPlayNetMgr_SetServiceProviderCaps(server, thread_count);
        }

        memset(&app_desc, 0, sizeof(app_desc));
        app_desc.dwSize = sizeof(app_desc);
        app_desc.dwFlags = K22_DPNSESSION_CLIENT_SERVER;
        app_desc.guidApplication = k_guid_k22_app;
        app_desc.pwszSessionName = wide_session_name;
        CDPlayNetMgr_ValidateAndConvertToUnicode(wide_session_name, server->session_name, 128);

        com_result = server->dplay_server->lpVtbl->Host(
            server->dplay_server,
            &app_desc,
            &device_addr,
            1U,
            NULL,
            NULL,
            (void *)(uintptr_t)1U,
            0U);
        if (com_result < 0) {
            error_stage = "Host";
        }
    }

    if (error_stage != NULL) {
        CAcknexApp_ReportD3DError(error_stage, K22_D3D_ERR_CATEGORY, com_result);
    }
    if (device_addr != NULL) {
        device_addr->lpVtbl->Release(device_addr);
    }
    return com_result;
}

/* Builds DirectPlay8 device and host addresses and synchronously enumerates available hosts. */
u32 CDPlayNetMgr_ConnectDirectPlayClientToHost(K22DPlayClientMgr *client, const char *hostname)
{
    K22IDirectPlay8Address *host_addr = NULL;
    K22IDirectPlay8Address *device_addr = NULL;
    wchar_t *wide_host = NULL;
    HRESULT com_result;
    const GUID *sp_guid;

    if (client->dp8_client == NULL) {
        return K22_HR_E_FAIL;
    }

    client->host_count = 0;
    if (client->enum_async_handle != 0U) {
        client->dp8_client->lpVtbl->CancelAsyncOperation(client->dp8_client, client->enum_async_handle, 0U);
        client->enum_async_handle = 0U;
    }

    com_result = CoCreateInstance(
        &k_clsid_dp8_address,
        NULL,
        K22_CLSCTX_DP8,
        &k_iid_idp8_address,
        (void **)&device_addr);
    if (com_result < 0) {
        CAcknexApp_ReportD3DError("CoCreateInstance", K22_D3D_ERR_CATEGORY, com_result);
    } else {
        sp_guid = (client->service_provider_type == 0) ? &k_clsid_dp8sp_tcpip : &k_clsid_dp8sp_ipx;
        com_result = device_addr->lpVtbl->SetSP(device_addr, sp_guid);
        if (com_result < 0) {
            CAcknexApp_ReportD3DError("SetSP", K22_D3D_ERR_CATEGORY, com_result);
        } else {
            com_result = CoCreateInstance(
                &k_clsid_dp8_address,
                NULL,
                K22_CLSCTX_DP8,
                &k_iid_idp8_address,
                (void **)&host_addr);
            if (com_result < 0) {
                CAcknexApp_ReportD3DError("CoCreateInstance", K22_D3D_ERR_CATEGORY, com_result);
            } else {
                sp_guid = (client->service_provider_type == 0) ? &k_clsid_dp8sp_tcpip : &k_clsid_dp8sp_ipx;
                com_result = host_addr->lpVtbl->SetSP(host_addr, sp_guid);
                if (com_result < 0) {
                    CAcknexApp_ReportD3DError("SetSP", K22_D3D_ERR_CATEGORY, com_result);
                } else {
                    s32 port_ok = 1;
                    s32 host_ok = 1;

                    if (client->remote_port != 0U) {
                        com_result = host_addr->lpVtbl->AddComponent(
                            host_addr,
                            L"port",
                            &client->remote_port,
                            sizeof(client->remote_port),
                            K22_DPNA_DATATYPE_DWORD);
                        if (com_result < 0) {
                            CAcknexApp_ReportD3DError("SetPort", K22_D3D_ERR_CATEGORY, com_result);
                            port_ok = 0;
                        }
                    }

                    if (port_ok != 0 && hostname != NULL && hostname[0] != '\0') {
                        size_t host_len = strlen(hostname);
                        wide_host = (wchar_t *)malloc((host_len + 1U) * sizeof(wchar_t));
                        if (wide_host != NULL) {
                            size_t wide_bytes;
                            CDPlayNetMgr_ValidateAndConvertToUnicode(wide_host, hostname, (s32)(host_len + 1U));
                            wide_bytes = (dplay_wide_str_len(wide_host) + 1U) * sizeof(wchar_t);
                            com_result = host_addr->lpVtbl->AddComponent(
                                host_addr,
                                L"hostname",
                                wide_host,
                                (u32)wide_bytes,
                                K22_DPNA_DATATYPE_STRING);
                            if (com_result < 0) {
                                CAcknexApp_ReportD3DError("AddComponent", K22_D3D_ERR_CATEGORY, com_result);
                                host_ok = 0;
                            }
                        }
                    }

                    if (port_ok != 0 && host_ok != 0) {
                        K22DpnApplicationDesc app_desc;
                        memset(&app_desc, 0, sizeof(app_desc));
                        app_desc.dwSize = sizeof(app_desc);
                        app_desc.guidApplication = k_guid_k22_app;
                        com_result = client->dp8_client->lpVtbl->EnumHosts(
                            client->dp8_client,
                            &app_desc,
                            host_addr,
                            device_addr,
                            NULL,
                            0U,
                            K22_DPN_ENUM_COUNT,
                            0U,
                            0U,
                            NULL,
                            NULL,
                            K22_DPNENUMHOSTS_SYNC);
                    }
                }
            }
        }
    }

    if (host_addr != NULL) {
        host_addr->lpVtbl->Release(host_addr);
        host_addr = NULL;
    }
    if (device_addr != NULL) {
        device_addr->lpVtbl->Release(device_addr);
        device_addr = NULL;
    }
    if (wide_host != NULL) {
        free(wide_host);
    }
    return (u32)com_result;
}

/* Enumerates DirectPlay8 servers and connects to the first session matching the configured name. */
u32 CDPlayNetMgr_JoinNetworkSession(u32 port, const char *hostname, u32 sp_type)
{
    K22DPlaySubsystemBlock *dplay_block = (K22DPlaySubsystemBlock *)&g_dplay_net_mgr;
    s32 status;
    s32 host_index;

    CAcknexApp_InitializeCOM();
    g_net_state_8 = 0U;
    dplay_block->client.service_provider_type = (s32)sp_type;

    status = (s32)CDPlayNetMgr_CreateDirectPlayPeer(&dplay_block->client, 0U, 0U);
    if (status < 0) {
        CDPlayNetMgr_CloseSession(&dplay_block->client);
        return (u32)status;
    }

    g_net_state_3 = (u32)(uintptr_t)dplay_block->client.dp8_client;
    g_net_state_2 = (u32)(uintptr_t)CDPlayNetMgr_SendEntityNetPacket;
    dplay_block->client.remote_port = port;
    status = (s32)CDPlayNetMgr_ConnectDirectPlayClientToHost(&dplay_block->client, hostname);

    if (dplay_block->client.host_count == 0) {
        return K22_HR_E_FAIL;
    }

    dplay_block->client.callback_sink = (K22DPlayCallbackSink *)&g_net_state_28;
    for (host_index = 0; host_index < dplay_block->client.host_count; ++host_index) {
        if (k22_strnicmp((const char *)&g_ent_state_30, dplay_block->client.host_names[host_index], K22_DPLAY_HOST_NAME_MATCH_LEN) == 0) {
            status = (s32)CDPlayNetMgr_ConnectToHost(&dplay_block->client, host_index);
            if (status >= 0) {
                return 0U;
            }
        }
    }

    return (u32)status;
}
