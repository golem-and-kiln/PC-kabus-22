#ifndef K22_NETWORK_DPLAY_PACKETS_CORE_H
#define K22_NETWORK_DPLAY_PACKETS_CORE_H

/* =========================================================================
 * Kabus 22 DirectPlay8 Core Packet Dispatch, Message Handler & Manager Types
 * ========================================================================= */

#include "engine_globals.h"

#define WIN32_LEAN_AND_MEAN
#define NOGDI
#include <winsock2.h>
#include <windows.h>
#include <mmsystem.h>
#include <objbase.h>

#if defined(__i386__) || defined(_M_IX86)
#define K22_COM_CALL __stdcall
#else
#define K22_COM_CALL
#endif

/* DirectPlay8 constants & error codes */
#define K22_CLSCTX_DP8                  7U
#define K22_D3D_ERR_CATEGORY            0x1E0
#define K22_DPLAY_MAX_ENUM_HOSTS        256
#define K22_DPLAY_HOST_NAME_LEN         64
#define K22_DPLAY_MAX_THREADS           0x80U
#define K22_DPLAY_MAX_BUFFER_SIZE       0xFA000U
#define K22_DPLAY_STATS_POLL_INTERVAL   0.5f
#define K22_DPLAY_CB_SMOOTH_DIVISOR     8.0f
#define K22_DPLAY_TIMEOUT_SCALE         0x3E
#define K22_DPLAY_TIMER_GETAPPTIME      5

#define K22_DPNSEND_BASE_FLAGS          0x22U
#define K22_DPNSEND_UNRELIABLE_EXTRA    0x06U
#define K22_DPNSESSION_CLIENT_SERVER    1U
#define K22_DPNENUMHOSTS_SYNC           0x80000000U
#define K22_DPNCONNECT_SYNC             0x80000000U
#define K22_DPNA_DATATYPE_STRING        1U
#define K22_DPNA_DATATYPE_DWORD         2U
#define K22_DPN_ENUM_COUNT              4U

#define K22_DPN_MSGID_CREATE_PLAYER     0xFFFF0007U
#define K22_DPN_MSGID_DESTROY_PLAYER    0xFFFF0009U
#define K22_DPN_MSGID_ENUM_HOSTS_RESP   0xFFFF000BU
#define K22_DPN_MSGID_RECEIVE           0xFFFF0011U
#define K22_DPN_MSGID_TERMINATE_SESSION 0xFFFF0016U

#define K22_HR_E_FAIL                   0x80004005U
#define K22_HR_E_INVALIDARG             0x80070057U

#define K22_EFLAG_NET_CLIENT            0x10
#define K22_CLIENT_REC_ACTIVE           1U

#pragma pack(push, 4)

typedef struct K22DpnBufferDesc {
    u32   dwBufferSize;
    void *pBufferData;
} K22DpnBufferDesc;

typedef struct K22DpnSpCaps {
    u32 dwSize;
    u32 dwFlags;
    u32 dwNumThreads;
    u32 dwDefaultEnumCount;
    u32 dwDefaultEnumRetryInterval;
    u32 dwDefaultEnumTimeout;
    u32 dwMaxEnumPayloadSize;
    u32 dwBuffersPerThread;
    u32 dwSystemBufferSize;
} K22DpnSpCaps;

typedef struct K22DpnConnectionInfo {
    u32 dwSize;
    u32 dwRoundTripLatencyMS;
    u32 dwThroughputBPS;
    u32 dwPeakThroughputBPS;
    u32 reserved_0x10[7];
    u32 stat_pkts_a;
    u32 reserved_0x30[3];
    u32 stat_pkts_b;
    u32 reserved_0x40[2];
    u32 stat_bytes_sent;
    u32 reserved_0x4c;
    u32 stat_bytes_recv;
    u32 reserved_0x54[2];
} K22DpnConnectionInfo;

typedef struct K22DpnApplicationDesc {
    u32      dwSize;
    u32      dwFlags;
    GUID     guidInstance;
    GUID     guidApplication;
    u32      dwMaxPlayers;
    u32      dwCurrentPlayers;
    wchar_t *pwszSessionName;
    wchar_t *pwszPassword;
    void    *pvReservedData;
    u32      dwReservedDataSize;
    void    *pvApplicationReservedData;
    u32      dwApplicationReservedDataSize;
} K22DpnApplicationDesc;

typedef struct K22DpnMsgCreatePlayer {
    u32   dwSize;
    u32   dpnid_player;
    void *player_context;
} K22DpnMsgCreatePlayer;

typedef struct K22DpnMsgDestroyPlayer {
    u32   dwSize;
    u32   dpnid_player;
    void *player_context;
    u32   reason;
} K22DpnMsgDestroyPlayer;

typedef struct K22DpnMsgReceive {
    u32   dwSize;
    u32   dpnid_sender;
    void *player_context;
    void *receive_data;
    u32   receive_data_size;
    u32   buffer_handle;
} K22DpnMsgReceive;

typedef struct K22DpnMsgTerminateSession {
    u32   dwSize;
    HRESULT result_code;
    void *terminate_data;
    u32   terminate_data_size;
} K22DpnMsgTerminateSession;

typedef struct K22DPlayCallbackSink K22DPlayCallbackSink;
typedef struct K22DPlayCallbackSinkVtbl {
    void *(K22_COM_CALL *Destruct)(K22DPlayCallbackSink *self, u8 flags);
    void  (K22_COM_CALL *OnReceive)(K22DPlayCallbackSink *self, u32 dpnid_sender, void *data, u32 size);
    void  (K22_COM_CALL *OnCreateOrTerminate)(K22DPlayCallbackSink *self, u32 context_value);
    void  (K22_COM_CALL *OnDestroyPlayer)(K22DPlayCallbackSink *self, u32 dpnid_player);
    void  (K22_COM_CALL *OnServerTerminate)(K22DPlayCallbackSink *self, u32 context_value);
} K22DPlayCallbackSinkVtbl;

struct K22DPlayCallbackSink {
    const K22DPlayCallbackSinkVtbl *lpVtbl;
};

typedef struct K22DPlayCallbackBase {
    const void *const *vtable;
    u32                reserved_04;
    u32                ref_count_or_flag;
    void              *handler_obj;
} K22DPlayCallbackBase;

typedef struct K22IDirectPlay8Address K22IDirectPlay8Address;
typedef struct K22IDirectPlay8AddressVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IDirectPlay8Address *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IDirectPlay8Address *self);
    ULONG   (K22_COM_CALL *Release)(K22IDirectPlay8Address *self);
    void   *reserved_0c[10];
    HRESULT (K22_COM_CALL *SetSP)(K22IDirectPlay8Address *self, const GUID *guid_sp);
    void   *reserved_38[4];
    HRESULT (K22_COM_CALL *AddComponent)(K22IDirectPlay8Address *self, const wchar_t *name, const void *data, u32 data_size, u32 data_type);
} K22IDirectPlay8AddressVtbl;

struct K22IDirectPlay8Address {
    const K22IDirectPlay8AddressVtbl *lpVtbl;
};

typedef struct K22DpnMsgEnumHostsResponse {
    u32                      dwSize;
    K22IDirectPlay8Address  *address_sender;
    K22IDirectPlay8Address  *address_device;
    K22DpnApplicationDesc   *application_desc;
} K22DpnMsgEnumHostsResponse;

typedef struct K22IDirectPlay8Client K22IDirectPlay8Client;
typedef HRESULT (K22_COM_CALL *K22PfnDpnMessageHandler)(void *user_ctx, u32 msg_type, void *msg_data);

typedef struct K22IDirectPlay8ClientVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IDirectPlay8Client *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IDirectPlay8Client *self);
    ULONG   (K22_COM_CALL *Release)(K22IDirectPlay8Client *self);
    HRESULT (K22_COM_CALL *Initialize)(K22IDirectPlay8Client *self, void *user_ctx, K22PfnDpnMessageHandler handler, u32 flags);
    void   *reserved_10;
    HRESULT (K22_COM_CALL *EnumHosts)(
        K22IDirectPlay8Client *self,
        K22DpnApplicationDesc *app_desc,
        K22IDirectPlay8Address *host_addr,
        K22IDirectPlay8Address *device_addr,
        void *user_enum_data,
        u32 user_enum_data_size,
        u32 enum_count,
        u32 retry_interval,
        u32 timeout,
        void *async_ctx,
        u32 *async_handle,
        u32 flags);
    HRESULT (K22_COM_CALL *CancelAsyncOperation)(K22IDirectPlay8Client *self, u32 async_handle, u32 flags);
    HRESULT (K22_COM_CALL *Connect)(
        K22IDirectPlay8Client *self,
        K22DpnApplicationDesc *app_desc,
        K22IDirectPlay8Address *host_addr,
        K22IDirectPlay8Address *device_addr,
        void *security,
        void *credentials,
        void *user_connect_data,
        u32 user_connect_data_size,
        void *async_ctx,
        u32 *async_handle,
        u32 flags);
    HRESULT (K22_COM_CALL *Send)(
        K22IDirectPlay8Client *self,
        const K22DpnBufferDesc *buf_desc,
        u32 buf_count,
        u32 timeout,
        void *async_ctx,
        u32 *async_handle,
        u32 flags);
    HRESULT (K22_COM_CALL *GetSendQueueInfo)(K22IDirectPlay8Client *self, u32 *num_msgs, u32 *num_bytes, u32 flags);
    void   *reserved_28[4];
    HRESULT (K22_COM_CALL *Close)(K22IDirectPlay8Client *self, u32 flags);
    void   *reserved_3c[3];
    HRESULT (K22_COM_CALL *SetSPCaps)(K22IDirectPlay8Client *self, const GUID *guid_sp, const K22DpnSpCaps *sp_caps, u32 flags);
    HRESULT (K22_COM_CALL *GetSPCaps)(K22IDirectPlay8Client *self, const GUID *guid_sp, K22DpnSpCaps *sp_caps, u32 flags);
    HRESULT (K22_COM_CALL *GetConnectionInfo)(K22IDirectPlay8Client *self, K22DpnConnectionInfo *conn_info, u32 flags);
} K22IDirectPlay8ClientVtbl;

struct K22IDirectPlay8Client {
    const K22IDirectPlay8ClientVtbl *lpVtbl;
};

typedef struct K22IDirectPlay8Server K22IDirectPlay8Server;
typedef struct K22IDirectPlay8ServerVtbl {
    HRESULT (K22_COM_CALL *QueryInterface)(K22IDirectPlay8Server *self, const IID *riid, void **ppv);
    ULONG   (K22_COM_CALL *AddRef)(K22IDirectPlay8Server *self);
    ULONG   (K22_COM_CALL *Release)(K22IDirectPlay8Server *self);
    HRESULT (K22_COM_CALL *Initialize)(K22IDirectPlay8Server *self, void *user_ctx, K22PfnDpnMessageHandler handler, u32 flags);
    void   *reserved_10[2];
    HRESULT (K22_COM_CALL *GetSendQueueInfo)(K22IDirectPlay8Server *self, u32 dpnid, u32 *num_msgs, u32 *num_bytes, u32 flags);
    void   *reserved_1c[6];
    HRESULT (K22_COM_CALL *Host)(
        K22IDirectPlay8Server *self,
        K22DpnApplicationDesc *app_desc,
        K22IDirectPlay8Address **device_addrs,
        u32 device_count,
        void *security,
        void *credentials,
        void *player_ctx,
        u32 flags);
    HRESULT (K22_COM_CALL *SendTo)(
        K22IDirectPlay8Server *self,
        u32 dpnid,
        const K22DpnBufferDesc *buf_desc,
        u32 buf_count,
        u32 timeout,
        void *async_ctx,
        u32 *async_handle,
        u32 flags);
    void   *reserved_3c[8];
    HRESULT (K22_COM_CALL *Close)(K22IDirectPlay8Server *self, u32 flags);
    HRESULT (K22_COM_CALL *DestroyClient)(K22IDirectPlay8Server *self, u32 dpnid, const void *destroy_data, u32 destroy_data_size, u32 flags);
    void   *reserved_64[5];
    HRESULT (K22_COM_CALL *SetSPCaps)(K22IDirectPlay8Server *self, const GUID *guid_sp, const K22DpnSpCaps *sp_caps, u32 flags);
    HRESULT (K22_COM_CALL *GetSPCaps)(K22IDirectPlay8Server *self, const GUID *guid_sp, K22DpnSpCaps *sp_caps, u32 flags);
    HRESULT (K22_COM_CALL *GetConnectionInfo)(K22IDirectPlay8Server *self, u32 dpnid, K22DpnConnectionInfo *conn_info, u32 flags);
} K22IDirectPlay8ServerVtbl;

struct K22IDirectPlay8Server {
    const K22IDirectPlay8ServerVtbl *lpVtbl;
};

#pragma pack(pop)

#pragma pack(push, 1)

typedef struct K22DPlayServerMgr {
    u32                   reserved_00;
    u32                   server_port;
    char                 *session_name;
    K22IDirectPlay8Server *dplay_server;
    K22DpnConnectionInfo  conn_info;
    f32                   bytes_sent_per_sec;
    f32                   bytes_received_per_sec;
    f32                   packets_sent_per_sec;
    s32                   service_provider_type;
    K22DPlayCallbackSink *callback_sink;
    f32                   last_stats_poll_time;
    u32                   queue_high_msgs;
    u32                   queue_high_bytes;
    u32                   queue_norm_msgs;
    u32                   queue_norm_bytes;
    u32                   queue_low_msgs;
    u32                   queue_low_bytes;
    u32                   reserved_9c;
} K22DPlayServerMgr;

typedef struct K22DPlayClientMgr {
    const void *const      *vtable;
    K22DpnConnectionInfo    conn_info;
    f32                     bytes_sent_per_sec;
    f32                     bytes_received_per_sec;
    f32                     packets_sent_per_sec;
    s32                     service_provider_type;
    f32                     callback_enter_time;
    u32                     remote_port;
    K22IDirectPlay8Client  *dp8_client;
    void                   *reserved_7c;
    K22DPlayCallbackSink   *callback_sink;
    s32                     disconnected;
    u32                     terminate_reason;
    f32                     reserved_8c;
    u32                     total_bytes_received_cb;
    K22CriticalSection      stats_lock;
    u16                     active_cb_count;
    u16                     max_cb_count;
    f32                     smoothed_cb_count;
    f32                     smoothed_cb_duration;
    f32                     max_cb_duration;
    f32                     last_stats_poll_time;
    u32                     queue_high_msgs;
    u32                     queue_high_bytes;
    u32                     queue_norm_msgs;
    u32                     queue_norm_bytes;
    u32                     queue_low_msgs;
    u32                     queue_low_bytes;
    s32                     host_count;
    K22DpnApplicationDesc   host_descs[K22_DPLAY_MAX_ENUM_HOSTS];
    K22IDirectPlay8Address *host_addrs[K22_DPLAY_MAX_ENUM_HOSTS];
    K22IDirectPlay8Address *device_addrs[K22_DPLAY_MAX_ENUM_HOSTS];
    char                    host_names[K22_DPLAY_MAX_ENUM_HOSTS][K22_DPLAY_HOST_NAME_LEN];
    u8                      reserved_90dc[0x400];
    K22CriticalSection      host_list_lock;
    u32                     enum_async_handle;
} K22DPlayClientMgr;

typedef struct K22DPlaySubsystemBlock {
    K22DPlayServerMgr server;
    K22DPlayClientMgr client;
} K22DPlaySubsystemBlock;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(sizeof(K22DpnSpCaps) == 0x24, "K22DpnSpCaps must be 36 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22DpnConnectionInfo) == 0x5C, "K22DpnConnectionInfo must be 92 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22DpnApplicationDesc) == 0x48, "K22DpnApplicationDesc must be 72 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22DPlayServerMgr) == 0xA0, "K22DPlayServerMgr must be 0xA0 bytes");
K22_ASSERT_X86_LAYOUT(sizeof(K22DPlayClientMgr) == 0x94F8, "K22DPlayClientMgr must be 0x94F8 bytes");
K22_ASSERT_X86_LAYOUT(offsetof(K22DPlayServerMgr, dplay_server) == 0x0C, "K22DPlayServerMgr.dplay_server mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22DPlayServerMgr, conn_info) == 0x10, "K22DPlayServerMgr.conn_info mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22DPlayServerMgr, service_provider_type) == 0x78, "K22DPlayServerMgr.service_provider_type mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22DPlayServerMgr, callback_sink) == 0x7C, "K22DPlayServerMgr.callback_sink mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22DPlayServerMgr, last_stats_poll_time) == 0x80, "K22DPlayServerMgr.last_stats_poll_time mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22DPlayClientMgr, dp8_client) == 0x78, "K22DPlayClientMgr.dp8_client mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22DPlayClientMgr, stats_lock) == 0x94, "K22DPlayClientMgr.stats_lock mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22DPlayClientMgr, host_count) == 0xD8, "K22DPlayClientMgr.host_count mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22DPlayClientMgr, host_addrs) == 0x48DC, "K22DPlayClientMgr.host_addrs mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22DPlayClientMgr, device_addrs) == 0x4CDC, "K22DPlayClientMgr.device_addrs mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22DPlayClientMgr, host_names) == 0x50DC, "K22DPlayClientMgr.host_names mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22DPlayClientMgr, host_list_lock) == 0x94DC, "K22DPlayClientMgr.host_list_lock mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22DPlayClientMgr, enum_async_handle) == 0x94F4, "K22DPlayClientMgr.enum_async_handle mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22DPlaySubsystemBlock, client) == 0xA0, "K22DPlaySubsystemBlock.client mismatch");

/* Cross-module engine prototypes */
f32     Acknex_TimerImpl(s32 timer_cmd);
HRESULT CAcknexApp_ReportD3DError(const char *err_msg, s32 err_type, HRESULT error_code);
void   *Acknex_ScalarDeletingDtor_BaseComObject(void *self, u8 flags);

/* Module functions */
void                  CDPlayNetMgr_ResetVtblForDtor(K22DPlayCallbackBase *self);
K22DPlayCallbackBase *CDPlayNetMgr_InitVtbl(K22DPlayCallbackBase *self);
K22DPlayCallbackBase *CDPlayNetMgr_ConstructBaseComObject(K22DPlayCallbackBase *self);
void                  CDPlayNetMgr_DeleteDirectPlayCriticalSections(K22DPlayClientMgr *client);
void                  CDPlayNetMgr_SendNetworkPacket(K22DPlayServerMgr *server, u32 dpnid, void *data, u32 size, u8 flags, u32 timeout_ms);
u32                   CDPlayNetMgr_AnsiToWideChar(wchar_t *wide_dst, const char *ansi_src, s32 wide_cap);
u32                   CDPlayNetMgr_WideCharToAnsi(char *ansi_dst, const wchar_t *wide_src, s32 ansi_cap);
K22DPlayClientMgr    *CDPlayNetMgr_InitNetwork(K22DPlayClientMgr *client);
u32 K22_COM_CALL      CDPlayNetMgr_HandleNetworkMessage(K22DPlayServerMgr *server, u32 unused_ctx, u32 msg_type, void *msg_data);
void                 *CDPlayNetMgr_ScalarDeletingDtor(K22DPlayCallbackBase *self, u8 flags);
u32                   CDPlayNetMgr_ValidateAndConvertToUnicode(wchar_t *wide_dst, const char *ansi_src, s32 wide_cap);
u32                   CDPlayNetMgr_Thunk_WideCharToAnsi(char *ansi_dst, const wchar_t *wide_src, s32 ansi_cap);
void                  CDPlayNetMgr_SendEntityNetPacket(u32 dpnid, void *data, u32 size, u8 flags);
u32                   CDPlayNetMgr_CreateDirectPlayPeer(K22DPlayClientMgr *client, u32 thread_count, u32 buffer_size);
void                  CDPlayNetMgr_PollDPlayStatistics(void);
u32                   CDPlayNetMgr_RegisterDirectPlayServiceProvider(K22DPlayClientMgr *client, const K22DpnApplicationDesc *app_desc, K22IDirectPlay8Address *host_addr, K22IDirectPlay8Address *device_addr);
u32 K22_COM_CALL      CDPlayNetMgr_DirectPlayMessageHandler(K22DPlayClientMgr *client, u32 unused_ctx, u32 msg_type, void *msg_data);
void                  CDPlayNetMgr_ConfigureServiceProviderBufferCaps(K22DPlayClientMgr *client, u32 buffer_size);

#endif /* K22_NETWORK_DPLAY_PACKETS_CORE_H */
