#ifndef K22_TYPES_NETWORK_H
#define K22_TYPES_NETWORK_H

/* =========================================================================
 * CDPlayNetMgr Singleton (VA 0x006BB678 — DirectPlay8 Session Manager)
 * ========================================================================= */

#include "types/win32_d3d.h"

#pragma pack(push, 1)

typedef struct CDPlayNetMgr {
    u8                 pad_0x0000[0x4];
    u32                server_port;
    char              *session_name;
    void              *dplay_server;
    u8                 pad_0x0010[0x3C];
    u32                total_bytes_sent;
    u8                 pad_0x0050[0x4];
    u32                total_bytes_received;
    u8                 pad_0x0058[0x8];
    f32                bytes_sent_per_sec;
    f32                bytes_received_per_sec;
    f32                packets_sent_per_sec;
    s32                service_provider_type;
    u8                 pad_0x0070[0x4];
    u32                remote_port;
    void              *dp8_peer;
    u8                 pad_0x007C[0x8];
    s32                disconnected;
    u8                 pad_0x0088[0xC];
    K22CriticalSection dplay_lock1;
    u8                 pad_0x00AC[0x10];
    f32                last_stats_poll_time;
    u8                 pad_0x00C0[0x18];
    s32                connect_status;
    u8                 pad_0x00DC[0x9400];
    K22CriticalSection dplay_lock2;
    s32                connect_op;
} CDPlayNetMgr;

#pragma pack(pop)

K22_ASSERT_X86_LAYOUT(offsetof(CDPlayNetMgr, server_port) == 0x4, "CDPlayNetMgr.server_port mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CDPlayNetMgr, total_bytes_sent) == 0x4C, "CDPlayNetMgr.total_bytes_sent mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CDPlayNetMgr, dp8_peer) == 0x78, "CDPlayNetMgr.dp8_peer mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CDPlayNetMgr, dplay_lock1) == 0x94, "CDPlayNetMgr.dplay_lock1 mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CDPlayNetMgr, connect_status) == 0xD8, "CDPlayNetMgr.connect_status mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CDPlayNetMgr, dplay_lock2) == 0x94DC, "CDPlayNetMgr.dplay_lock2 mismatch");
K22_ASSERT_X86_LAYOUT(offsetof(CDPlayNetMgr, connect_op) == 0x94F4, "CDPlayNetMgr.connect_op mismatch");

#endif /* K22_TYPES_NETWORK_H */
