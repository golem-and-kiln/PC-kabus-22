/* DirectPlay8 core packet sending, message handler dispatch, peer creation, and host registration. */

#include "network/dplay_packets_core.h"
#include "network/dplay_packets_ops.h"
#include "network/dplay_session.h"

#include <stdlib.h>
#include <string.h>

static const CLSID k_clsid_dp8_client = {
    0x743F1DC6U, 0x5ABAU, 0x429FU, { 0x8BU, 0xDFU, 0xC5U, 0x4DU, 0x03U, 0x25U, 0x3DU, 0xC2U }
};
static const IID k_iid_idp8_client = {
    0x5102DACDU, 0x241BU, 0x11D3U, { 0xAEU, 0xA7U, 0x00U, 0x60U, 0x97U, 0xB0U, 0x14U, 0x11U }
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

static const void *const s_dplay_callback_base_vtbl[3] = {
    (const void *)(uintptr_t)CDPlayNetMgr_ScalarDeletingDtor,
    NULL,
    NULL
};

static const void *const s_dplay_server_sink_vtbl[5] = {
    (const void *)(uintptr_t)Acknex_ScalarDeletingDtor_BaseComObject,
    NULL,
    NULL,
    NULL,
    NULL
};

static const void *const s_dplay_client_sink_vtbl[3] = {
    (const void *)(uintptr_t)CDPlayNetMgr_ScalarDeletingDtor,
    NULL,
    NULL
};

static const void *const s_dplay_client_mgr_vtbl[6] = {
    (const void *)(uintptr_t)CDPlayNetMgr_SendDirectPlayClientMessage,
    NULL,
    (const void *)(uintptr_t)CDPlayNetMgr_GetDirectPlaySessionName,
    NULL,
    NULL,
    NULL
};

static HRESULT K22_COM_CALL dplay_client_message_thunk(void *user_ctx, u32 msg_type, void *msg_data)
{
    return (HRESULT)CDPlayNetMgr_DirectPlayMessageHandler(
        (K22DPlayClientMgr *)user_ctx,
        (u32)(uintptr_t)user_ctx,
        msg_type,
        msg_data);
}

/* Resets the base DirectPlay callback sink vtable pointer during destruction. */
void CDPlayNetMgr_ResetVtblForDtor(K22DPlayCallbackBase *self)
{
    self->vtable = s_dplay_callback_base_vtbl;
}

/* Initializes a client DirectPlay callback sink vtable pointer. */
K22DPlayCallbackBase *CDPlayNetMgr_InitVtbl(K22DPlayCallbackBase *self)
{
    self->vtable = s_dplay_client_sink_vtbl;
    return self;
}

/* Constructs a base DirectPlay callback sink object with cleared state fields. */
K22DPlayCallbackBase *CDPlayNetMgr_ConstructBaseComObject(K22DPlayCallbackBase *self)
{
    self->vtable = s_dplay_server_sink_vtbl;
    self->handler_obj = NULL;
    self->ref_count_or_flag = 0U;
    return self;
}

/* Deletes both DirectPlay8 client manager critical sections on teardown. */
void CDPlayNetMgr_DeleteDirectPlayCriticalSections(K22DPlayClientMgr *client)
{
    client->vtable = s_dplay_client_mgr_vtbl;
    DeleteCriticalSection((LPCRITICAL_SECTION)&client->host_list_lock);
    DeleteCriticalSection((LPCRITICAL_SECTION)&client->stats_lock);
}

/* Sends a packet from the DirectPlay8 server to a target player or broadcast DPNID. */
void CDPlayNetMgr_SendNetworkPacket(
    K22DPlayServerMgr *server,
    u32 dpnid,
    void *data,
    u32 size,
    u8 flags,
    u32 timeout_ms)
{
    K22DpnBufferDesc buf_desc;
    u32 async_handle = (u32)flags;
    u32 send_flags = K22_DPNSEND_BASE_FLAGS;

    buf_desc.dwBufferSize = size;
    buf_desc.pBufferData = data;
    if ((flags & SEND_UNRELIABLE) != 0U) {
        send_flags += K22_DPNSEND_UNRELIABLE_EXTRA;
    }

    server->dplay_server->lpVtbl->SendTo(
        server->dplay_server,
        dpnid,
        &buf_desc,
        1U,
        timeout_ms,
        NULL,
        &async_handle,
        send_flags);
}

/* Converts a NUL-terminated ANSI string into a bounded wide-character buffer. */
u32 CDPlayNetMgr_AnsiToWideChar(wchar_t *wide_dst, const char *ansi_src, s32 wide_cap)
{
    int converted;

    if (wide_dst == NULL || ansi_src == NULL || wide_cap < 1) {
        return K22_HR_E_INVALIDARG;
    }
    converted = MultiByteToWideChar(CP_ACP, 0, ansi_src, -1, wide_dst, wide_cap);
    wide_dst[wide_cap - 1] = L'\0';
    return (converted != 0) ? 0U : K22_HR_E_FAIL;
}

/* Converts a NUL-terminated wide-character string into a bounded ANSI buffer. */
u32 CDPlayNetMgr_WideCharToAnsi(char *ansi_dst, const wchar_t *wide_src, s32 ansi_cap)
{
    int converted;

    if (ansi_dst == NULL || wide_src == NULL || ansi_cap < 1) {
        return K22_HR_E_INVALIDARG;
    }
    converted = WideCharToMultiByte(CP_ACP, 0, wide_src, -1, ansi_dst, ansi_cap, NULL, NULL);
    ansi_dst[ansi_cap - 1] = '\0';
    return (converted != 0) ? 0U : K22_HR_E_FAIL;
}

/* Initializes the DirectPlay8 client manager fields, address tables, and critical sections. */
K22DPlayClientMgr *CDPlayNetMgr_InitNetwork(K22DPlayClientMgr *client)
{
    s32 index;

    client->vtable = s_dplay_client_mgr_vtbl;
    client->host_count = 0;
    client->active_cb_count = 0U;
    client->max_cb_count = 0U;
    client->smoothed_cb_count = 0.0f;
    client->smoothed_cb_duration = 0.0f;
    client->max_cb_duration = 0.0f;
    client->callback_sink = NULL;
    client->dp8_client = NULL;
    client->enum_async_handle = 0U;
    client->disconnected = 1;
    client->terminate_reason = 0U;

    for (index = 0; index < K22_DPLAY_MAX_ENUM_HOSTS; ++index) {
        client->host_addrs[index] = NULL;
        client->device_addrs[index] = NULL;
    }

    InitializeCriticalSection((LPCRITICAL_SECTION)&client->host_list_lock);
    InitializeCriticalSection((LPCRITICAL_SECTION)&client->stats_lock);
    client->remote_port = 0U;
    client->service_provider_type = 0;
    return client;
}

/* Dispatches DirectPlay8 server callback messages to the Acknex server sink. */
u32 K22_COM_CALL CDPlayNetMgr_HandleNetworkMessage(
    K22DPlayServerMgr *server,
    u32 unused_ctx,
    u32 msg_type,
    void *msg_data)
{
    (void)unused_ctx;

    switch (msg_type) {
    case K22_DPN_MSGID_CREATE_PLAYER: {
        const K22DpnMsgCreatePlayer *create_msg = (const K22DpnMsgCreatePlayer *)msg_data;
        if (create_msg->player_context == NULL) {
            server->callback_sink->lpVtbl->OnCreateOrTerminate(server->callback_sink, create_msg->dpnid_player);
        }
        break;
    }
    case K22_DPN_MSGID_DESTROY_PLAYER: {
        const K22DpnMsgDestroyPlayer *destroy_msg = (const K22DpnMsgDestroyPlayer *)msg_data;
        if (destroy_msg->player_context == NULL) {
            server->callback_sink->lpVtbl->OnDestroyPlayer(server->callback_sink, destroy_msg->dpnid_player);
        }
        break;
    }
    case K22_DPN_MSGID_RECEIVE: {
        const K22DpnMsgReceive *recv_msg = (const K22DpnMsgReceive *)msg_data;
        server->callback_sink->lpVtbl->OnReceive(
            server->callback_sink,
            recv_msg->dpnid_sender,
            recv_msg->receive_data,
            recv_msg->receive_data_size);
        break;
    }
    case K22_DPN_MSGID_TERMINATE_SESSION:
        server->callback_sink->lpVtbl->OnServerTerminate(server->callback_sink, 0U);
        break;
    default:
        break;
    }
    return 0U;
}

/* Scalar deleting destructor for the DirectPlay callback sink object. */
void *CDPlayNetMgr_ScalarDeletingDtor(K22DPlayCallbackBase *self, u8 flags)
{
    CDPlayNetMgr_ResetVtblForDtor(self);
    if ((flags & 1U) != 0U) {
        free(self);
    }
    return self;
}

/* Validates arguments and converts an ANSI string to wide characters. */
u32 CDPlayNetMgr_ValidateAndConvertToUnicode(wchar_t *wide_dst, const char *ansi_src, s32 wide_cap)
{
    if (wide_dst == NULL || ansi_src == NULL || wide_cap < 1) {
        return K22_HR_E_INVALIDARG;
    }
    return CDPlayNetMgr_AnsiToWideChar(wide_dst, ansi_src, wide_cap);
}

/* Validates arguments and converts a wide-character string to ANSI. */
u32 CDPlayNetMgr_Thunk_WideCharToAnsi(char *ansi_dst, const wchar_t *wide_src, s32 ansi_cap)
{
    if (ansi_dst == NULL || wide_src == NULL || ansi_cap < 1) {
        return K22_HR_E_INVALIDARG;
    }
    return CDPlayNetMgr_WideCharToAnsi(ansi_dst, wide_src, ansi_cap);
}

/* Routes an entity network packet through either the DirectPlay8 server or client transport. */
void CDPlayNetMgr_SendEntityNetPacket(u32 dpnid, void *data, u32 size, u8 flags)
{
    K22DPlaySubsystemBlock *dplay_block = (K22DPlaySubsystemBlock *)&g_dplay_net_mgr;
    u8 effective_flags = flags & SEND_UNRELIABLE;
    s32 timeout_ms = (*g_ack_dplay_timeout * K22_DPLAY_TIMEOUT_SCALE) >> ACK_FIXED_SHIFT;

    if (*g_ack_dplay_unreliable > 0) {
        effective_flags &= (u8)(~SEND_UNRELIABLE);
    } else if (*g_ack_dplay_unreliable < 0) {
        effective_flags |= SEND_UNRELIABLE;
    }

    if ((effective_flags & SEND_UNRELIABLE) != 0U) {
        timeout_ms = 0;
    }

    if (g_net_state_8 != 0U) {
        CDPlayNetMgr_SendNetworkPacket(&dplay_block->server, dpnid, data, size, effective_flags, (u32)timeout_ms);
    } else {
        CDPlayNetMgr_SendDirectPlayClientMessage(&dplay_block->client, data, size, effective_flags, (u32)timeout_ms);
    }
}

/* Creates and initializes the DirectPlay8 client peer COM object and applies SP caps. */
u32 CDPlayNetMgr_CreateDirectPlayPeer(K22DPlayClientMgr *client, u32 thread_count, u32 buffer_size)
{
    HRESULT com_result;

    CDPlayNetMgr_CloseSession(client);
    com_result = CoCreateInstance(
        &k_clsid_dp8_client,
        NULL,
        K22_CLSCTX_DP8,
        &k_iid_idp8_client,
        (void **)&client->dp8_client);
    if (com_result < 0) {
        return (u32)CAcknexApp_ReportD3DError("CoCreateInstance", K22_D3D_ERR_CATEGORY, com_result);
    }

    com_result = client->dp8_client->lpVtbl->Initialize(
        client->dp8_client,
        client,
        dplay_client_message_thunk,
        0U);
    if (com_result < 0) {
        return (u32)CAcknexApp_ReportD3DError("Initialize", K22_D3D_ERR_CATEGORY, com_result);
    }

    if (thread_count >= 1U && thread_count <= K22_DPLAY_MAX_THREADS) {
        CDPlayNetMgr_ConfigureServiceProviderThreadCaps(client, thread_count);
    }
    if (buffer_size > 0U && buffer_size <= K22_DPLAY_MAX_BUFFER_SIZE) {
        CDPlayNetMgr_ConfigureServiceProviderBufferCaps(client, buffer_size);
    }

    client->last_stats_poll_time = Acknex_TimerImpl(K22_DPLAY_TIMER_GETAPPTIME);
    client->disconnected = 1;
    client->host_count = 0;
    return 0U;
}

/* Polls DirectPlay8 connection statistics and updates Acknex dplay_* diagnostic cvars. */
void CDPlayNetMgr_PollDPlayStatistics(void)
{
    K22DPlaySubsystemBlock *dplay_block = (K22DPlaySubsystemBlock *)&g_dplay_net_mgr;

    if (g_net_state_8 == 0U) {
        CDPlayNetMgr_PollDirectPlayConnectionStats(&dplay_block->client);
        *g_ack_dplay_latency = (var)(dplay_block->client.conn_info.dwRoundTripLatencyMS << ACK_FIXED_SHIFT);
        *g_ack_dplay_bps = (var)(dplay_block->client.conn_info.dwThroughputBPS << ACK_FIXED_SHIFT);
        *g_ack_dplay_bpspeak = (var)(dplay_block->client.conn_info.dwPeakThroughputBPS << ACK_FIXED_SHIFT);
        *g_ack_dplay_bpsreliable = (var)(dplay_block->client.bytes_sent_per_sec * ACKNEX_FIXED_SCALE_F);
        *g_ack_dplay_bpsunreliable = (var)(dplay_block->client.bytes_received_per_sec * ACKNEX_FIXED_SCALE_F);
        *g_ack_dplay_dropped = (var)(dplay_block->client.packets_sent_per_sec * ACKNEX_FIXED_SCALE_F);
        return;
    }

    if (g_net_state_27 != 0U) {
        CDPlayNetMgr_UpdateConnectionStats(&dplay_block->server, g_net_state_27);
        *g_ack_dplay_latency = (var)(dplay_block->server.conn_info.dwRoundTripLatencyMS << ACK_FIXED_SHIFT);
        *g_ack_dplay_bps = (var)(dplay_block->server.conn_info.dwThroughputBPS << ACK_FIXED_SHIFT);
        *g_ack_dplay_bpspeak = (var)(dplay_block->server.conn_info.dwPeakThroughputBPS << ACK_FIXED_SHIFT);
        *g_ack_dplay_bpsreliable = (var)(dplay_block->server.bytes_sent_per_sec * ACKNEX_FIXED_SCALE_F);
        *g_ack_dplay_bpsunreliable = (var)(dplay_block->server.bytes_received_per_sec * ACKNEX_FIXED_SCALE_F);
        *g_ack_dplay_dropped = (var)(dplay_block->server.packets_sent_per_sec * ACKNEX_FIXED_SCALE_F);
    }
}

/* Records or updates a discovered DirectPlay8 host entry and its address interfaces. */
u32 CDPlayNetMgr_RegisterDirectPlayServiceProvider(
    K22DPlayClientMgr *client,
    const K22DpnApplicationDesc *app_desc,
    K22IDirectPlay8Address *host_addr,
    K22IDirectPlay8Address *device_addr)
{
    s32 host_index;

    if (client->dp8_client == NULL) {
        return 0U;
    }

    EnterCriticalSection((LPCRITICAL_SECTION)&client->host_list_lock);
    if (client->host_count < K22_DPLAY_MAX_ENUM_HOSTS) {
        for (host_index = 0; host_index < client->host_count; ++host_index) {
            if (memcmp(&client->host_descs[host_index].guidInstance, &app_desc->guidInstance, sizeof(GUID)) == 0) {
                break;
            }
        }

        memcpy(&client->host_descs[host_index], app_desc, sizeof(K22DpnApplicationDesc));

        if (client->host_addrs[host_index] != NULL) {
            client->host_addrs[host_index]->lpVtbl->Release(client->host_addrs[host_index]);
            client->host_addrs[host_index] = NULL;
        }
        host_addr->lpVtbl->QueryInterface(host_addr, &k_iid_idp8_address, (void **)&client->host_addrs[host_index]);

        if (client->device_addrs[host_index] != NULL) {
            client->device_addrs[host_index]->lpVtbl->Release(client->device_addrs[host_index]);
            client->device_addrs[host_index] = NULL;
        }
        device_addr->lpVtbl->QueryInterface(device_addr, &k_iid_idp8_address, (void **)&client->device_addrs[host_index]);

        if (app_desc->pwszSessionName != NULL) {
            CDPlayNetMgr_Thunk_WideCharToAnsi(client->host_names[host_index], app_desc->pwszSessionName, K22_DPLAY_HOST_NAME_LEN);
        } else {
            strcpy(client->host_names[host_index], "Untitled");
        }

        if (client->host_count == host_index) {
            client->host_count += 1;
        }
    }
    LeaveCriticalSection((LPCRITICAL_SECTION)&client->host_list_lock);
    return 0U;
}

/* Handles DirectPlay8 client callbacks while tracking callback concurrency and latency stats. */
u32 K22_COM_CALL CDPlayNetMgr_DirectPlayMessageHandler(
    K22DPlayClientMgr *client,
    u32 unused_ctx,
    u32 msg_type,
    void *msg_data)
{
    f32 duration_delta;
    u16 active_count;

    (void)unused_ctx;

    EnterCriticalSection((LPCRITICAL_SECTION)&client->stats_lock);
    client->callback_enter_time = Acknex_TimerImpl(K22_DPLAY_TIMER_GETAPPTIME);
    client->active_cb_count += 1U;
    active_count = client->active_cb_count;
    if (client->max_cb_count < active_count) {
        client->max_cb_count = active_count;
    }
    client->smoothed_cb_count += ((f32)active_count - client->smoothed_cb_count) / K22_DPLAY_CB_SMOOTH_DIVISOR;
    LeaveCriticalSection((LPCRITICAL_SECTION)&client->stats_lock);

    if (msg_type == K22_DPN_MSGID_ENUM_HOSTS_RESP) {
        const K22DpnMsgEnumHostsResponse *resp_msg = (const K22DpnMsgEnumHostsResponse *)msg_data;
        CDPlayNetMgr_RegisterDirectPlayServiceProvider(
            client,
            resp_msg->application_desc,
            resp_msg->address_sender,
            resp_msg->address_device);
    } else if (msg_type == K22_DPN_MSGID_RECEIVE) {
        const K22DpnMsgReceive *recv_msg = (const K22DpnMsgReceive *)msg_data;
        client->total_bytes_received_cb += recv_msg->receive_data_size;
        if (client->callback_sink != NULL) {
            client->callback_sink->lpVtbl->OnReceive(
                client->callback_sink,
                recv_msg->dpnid_sender,
                recv_msg->receive_data,
                recv_msg->receive_data_size);
        }
    } else if (msg_type == K22_DPN_MSGID_TERMINATE_SESSION) {
        const K22DpnMsgTerminateSession *term_msg = (const K22DpnMsgTerminateSession *)msg_data;
        client->terminate_reason = 0U;
        if (term_msg->terminate_data != NULL) {
            client->terminate_reason = *(const u32 *)term_msg->terminate_data;
        }
        if (client->callback_sink != NULL) {
            client->callback_sink->lpVtbl->OnCreateOrTerminate(client->callback_sink, client->terminate_reason);
        }
        client->disconnected = 1;
    }

    EnterCriticalSection((LPCRITICAL_SECTION)&client->stats_lock);
    client->active_cb_count -= 1U;
    duration_delta = (Acknex_TimerImpl(K22_DPLAY_TIMER_GETAPPTIME) - client->callback_enter_time) - client->smoothed_cb_duration;
    client->smoothed_cb_duration += duration_delta / K22_DPLAY_CB_SMOOTH_DIVISOR;
    if (client->max_cb_duration < duration_delta) {
        client->max_cb_duration = duration_delta;
    }
    LeaveCriticalSection((LPCRITICAL_SECTION)&client->stats_lock);
    return 0U;
}

/* Queries and clamps the DirectPlay8 client service provider system buffer size capability. */
void CDPlayNetMgr_ConfigureServiceProviderBufferCaps(K22DPlayClientMgr *client, u32 buffer_size)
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

    if (buffer_size <= K22_DPLAY_MAX_BUFFER_SIZE) {
        sp_caps.dwSystemBufferSize = buffer_size;
    }

    sp_guid = (client->service_provider_type == 0) ? &k_clsid_dp8sp_tcpip : &k_clsid_dp8sp_ipx;
    com_result = client->dp8_client->lpVtbl->SetSPCaps(client->dp8_client, sp_guid, &sp_caps, 0U);
    if (com_result != 0) {
        CAcknexApp_ReportD3DError("SetSPCaps error.", K22_D3D_ERR_CATEGORY, com_result);
    }
}
