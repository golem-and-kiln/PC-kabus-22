#ifndef K22_NETWORK_DPLAY_SESSION_H
#define K22_NETWORK_DPLAY_SESSION_H

/* =========================================================================
 * Kabus 22 DirectPlay8 Session Lifecycle, Connection & Stats Polling
 * ========================================================================= */

#include "engine_globals.h"
#include "network/dplay_packets_core.h"

#define K22_DPLAY_EVENT_CLIENT_LEFT     0x8400
#define K22_DPLAY_EVENT_DISCONNECT      0x5000
#define K22_DPLAY_HOST_NAME_MATCH_LEN   0x1FU
#define K22_DPLAY_HOSTNAME_BUF_LEN      0x100

#pragma pack(push, 4)

typedef struct K22NetClientRecord {
    char name[32];
    s32  client_id;
    u32  flags;
} K22NetClientRecord;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(K22NetClientRecord, client_id) == 0x20, "K22NetClientRecord.client_id mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(K22NetClientRecord, flags) == 0x24, "K22NetClientRecord.flags mismatch");

extern s32 g_render_freeze_flag;

/* Cross-module engine prototypes */
s32  CAcknexApp_InitializeCOM(void);
void CAcknexApp_PreventSystemSleep(void);
void Acknex_SendLogMessage(const char *fmt, ...);
void Acknex_SetStringValue(AcknexTypesSTRING *str_obj, const char *text);
void CCScriptVM_InvokeScriptCallbackDirect(void *callback);
u32  CCScriptVM_TriggerEntityEventCallback(void *callback, s32 event_type, s32 first_arg);
u32  CCScriptVM_TriggerEntityEventWithContext(void *callback, s32 first_arg, s32 second_arg, s32 event_type);

/* Module functions */
u32     CDPlayNetMgr_SetDirectPlayServerUserContext(K22DPlayServerMgr *server, u32 dpnid, u32 destroy_reason);
void    CDPlayNetMgr_StopDirectPlayServer(K22DPlayServerMgr *server);
void    CDPlayNetMgr_GetLocalHostIpAddress(char *hostname_out, char *ip_out);
void    CDPlayNetMgr_SendDirectPlayClientMessage(K22DPlayClientMgr *client, void *data, u32 size, u8 flags, u32 timeout_ms);
void    CDPlayNetMgr_CloseSession(K22DPlayClientMgr *client);
void    CDPlayNetMgr_CloseServerConnection(u32 dpnid);
s32     CDPlayNetMgr_HostNetworkSession(u32 port, s32 prevent_sleep, u32 sp_type);
void    CDPlayNetMgr_HandleClientDisconnect(K22NetClientRecord *client_rec);
u32     CDPlayNetMgr_PollDirectPlayConnectionStats(K22DPlayClientMgr *client);
u32     CDPlayNetMgr_UpdateConnectionStats(K22DPlayServerMgr *server, u32 dpnid);
u32     CDPlayNetMgr_GetDirectPlaySessionName(K22DPlayClientMgr *client);
u32     CDPlayNetMgr_ConnectToHost(K22DPlayClientMgr *client, s32 host_index);
u32     CDPlayNetMgr_InitMultiplayerServerOrClientSession(void);
HRESULT CDPlayNetMgr_HostDirectPlayServerSession(K22DPlayServerMgr *server, u32 thread_count);
u32     CDPlayNetMgr_ConnectDirectPlayClientToHost(K22DPlayClientMgr *client, const char *hostname);
u32     CDPlayNetMgr_JoinNetworkSession(u32 port, const char *hostname, u32 sp_type);

#endif /* K22_NETWORK_DPLAY_SESSION_H */
