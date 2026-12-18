/*****************************************************************************
**
** ESP32 firmware emulation for the SM-X WiFi.
** Copyright (C) 2026 Hesoten
** See https://github.com/Hesoten/blueMSX-plus for change history.
**
** This program is free software; you can redistribute it and/or modify
** it under the terms of the GNU General Public License as published by
** the Free Software Foundation; either version 2 of the License, or
** (at your option) any later version.
**
** This program is distributed in the hope that it will be useful,
** but WITHOUT ANY WARRANTY; without even the implied warranty of
** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
** GNU General Public License for more details.
**
** You should have received a copy of the GNU General Public License
** along with this program; if not, write to the Free Software
** Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
**
******************************************************************************
*/
#include "ArchSmxWifi.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <mswsock.h>
#include <windows.h>
#include <iptypes.h>
#include <stdlib.h>
#include <string.h>
#include "Properties.h"
#include "Emulator.h"
#include "Board.h"
#include "ArchTimer.h"
#include "Win32SmxWifiTls.h"

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "iphlpapi.lib")

/* Declared here: iphlpapi.h does not compile against the older ntddndis.h on the include path. */
ULONG WINAPI GetAdaptersAddresses(ULONG family, ULONG flags, PVOID reserved, PIP_ADAPTER_ADDRESSES addresses,
                                  PULONG size);

#define CONN_MAX        4
#define DATA_MAX        2147    /* longest command data the module takes */
#define BLOCK_MAX       2048    /* longest data in one TCP or UDP answer */
#define DGRAM_MAX       2020    /* longest data UDP_SEND takes */
#define ANSWER_MAX      (4 + 6 + BLOCK_MAX)
#define QUEUE_SIZE      4096
#define PART_TIMEOUT_MS 250
#define IPINFO_CACHE_MS 2000
#define DNS_TIMEOUT_MS  12000   /* inside the 15 s the ROM waits for a lookup */
#define CLOSE_DRAIN_MS  2000    /* the longest a close waits to send what a partial send left */
#define HANDSHAKE_MS    45000   /* emulated ms, inside the 60 s the ROM waits for TCP_OPEN */
#define PACE_LEAD_MS    100     /* how far emulated time may run ahead of host time */
#define PACE_WAIT_MS    20      /* one wait covers at least this, or the time since the last call, up to PACE_LEAD_MS */
#define FLAG_PASSIVE    0x01
#define FLAG_RESIDENT   0x02
#define FLAG_TLS        0x04
#define FLAG_VERIFY     0x08
#define TCP_LISTEN      1
#define TCP_ESTABLISHED 4
#define TCP_CLOSE_WAIT  7
#define ANSWERED        (-1)    /* a command handler has sent its answer */

enum { CMD_GET_CAPAB = 1, CMD_GET_IPINFO, CMD_NET_STATE, CMD_DNS_Q = 6, CMD_UDP_OPEN = 8, CMD_UDP_CLOSE,
       CMD_UDP_STATE, CMD_UDP_SEND, CMD_UDP_RCV, CMD_TCP_OPEN, CMD_TCP_CLOSE, CMD_TCP_ABORT,
       CMD_TCP_STATE, CMD_TCP_SEND, CMD_TCP_RCV, CMD_CONFIG_AUTOIP = 25, CMD_CONFIG_IP,
       CMD_DNS_Q_NEW = 206, CMD_UDP_STATEX = 210 };
enum { ERR_OK, ERR_NOT_IMP, ERR_NO_NETWORK, ERR_NO_DATA, ERR_INV_PARAM, ERR_INV_IP = 6, ERR_DNS = 8,
       ERR_NO_FREE_CONN, ERR_CONN_EXISTS, ERR_NO_CONN, ERR_CONN_STATE, ERR_BUFFER, ERR_LARGE_DGRAM };
enum { CONN_FREE, CONN_UDP, CONN_TCP };
enum { PART_IDLE, PART_SIZE_HI, PART_SIZE_LO, PART_DATA };

typedef struct {
    UInt8 cmd;
    UInt8 length;
    UInt8 answer[13];
} Canned;

#define BOARD_ID 'U', 'N', '3', '2', 'B', 'M', 'S', 'X', 0

/* Commands of the module itself whose answer does not change. */
static const Canned canned[] = {
    { '?', 2,  { 'O', 'K' } },
    { 'V', 3,  { 'V', 1, 0 } },
    { 'b', 13, { 'b', ERR_OK, 0, 9, BOARD_ID } },
    { 'g', 13, { 'g', ERR_OK, 0, 9, 5, 'S', 'M', 'X', 'W', 'i', 'F', 'i', 0 } },
    { 'Q', 10, { 'Q', ERR_OK, 0, 6, 'O', 'F', 'F', ':', '3', '0' } },
    { 'c', 6,  { 'c', ERR_OK, 0, 2, 0, 0 } },
    { 's', 2,  { 's', ERR_NO_NETWORK } }, { 'G', 2, { 'G', ERR_NO_NETWORK } },
    { 'I', 2,  { 'I', ERR_NO_DATA } },
    { 'S', 2, { 'S' } }, { 'A', 2, { 'A' } },
    { 'N', 2, { 'N' } }, { 'D', 2, { 'D' } }, { 'O', 2, { 'O' } }, { 'o', 2, { 'o' } },
    { 'a', 2, { 'a' } }, { 'H', 2, { 'H' } }, { 'h', 2, { 'h' } },
    { 'B', 2, { 'B', ERR_INV_PARAM } }, { 'U', 2, { 'U', ERR_INV_PARAM } },
    { 'u', 2, { 'u', ERR_INV_PARAM } }, { 'Z', 2, { 'Z', ERR_INV_PARAM } },
    { 'Y', 2, { 'Y', ERR_INV_PARAM } }, { 'z', 2, { 'z', ERR_INV_PARAM } },
    { 'E', 2, { 'E', ERR_INV_PARAM } }, { 'd', 2, { 'd', ERR_INV_PARAM } },
    { 'w', 2, { 'w', ERR_INV_PARAM } },
};

typedef struct {
    int    type;
    SOCKET sock;        /* UDP, active TCP, or the client a passive one accepted */
    SOCKET listener;    /* shared by the passive connections on one port */
    UInt8  flags;
    UInt8  remoteIp[4];
    UInt16 remotePort;
    UInt16 localPort;
    SmxWifiTls* tls;
    UInt32 openMs;      /* emulated time of a TLS open */
    int    sendLen;     /* the part of a TCP send the socket did not take yet */
    UInt8  sendBuf[DATA_MAX + SMXWIFI_TLS_SEAL_EXTRA];
    unsigned sentNext;
    /* The last hosts or subnets a UDP connection sent to, each compared under its mask. */
    ULONG  sentTo[4];
    ULONG  sentMask[4];
} Conn;

typedef struct {
    OVERLAPPED   ov;
    ADDRINFOEXW* result;
    HANDLE       cancel;
    int          status;
    UInt32       started;
} Lookup;

typedef struct {
    SmxWifiSink sink;
    void*  ref;
    Conn   conn[CONN_MAX];
    int    part;
    UInt8  cmd;
    int    size;
    int    got;
    UInt32 partMs;
    UInt8  data[DATA_MAX];
    UInt8  pending;     /* the command whose answer waits on the network */
    int    pendingSlot;
    Lookup* lookup;
    int    queueLen;    /* whole commands that came while an answer waits */
    UInt8  queue[QUEUE_SIZE];
    int    lastLen;
    UInt8  last[ANSWER_MAX];
    UInt32 ipInfoTime;
    UInt8  ipInfo[6][4];
    volatile int busy;
    UInt32 emuMs;
    UInt32 paceEmuMs;
    UInt32 paceHostMs;
    UInt32 paceLastMs;
} SmxWifi;

static void put16(UInt8* p, int value)
{
    p[0] = (UInt8)value;
    p[1] = (UInt8)(value >> 8);
}

/* Sends a whole answer and keeps it for the resend command. */
static void answerRaw(SmxWifi* w, const UInt8* data, int length)
{
    memcpy(w->last, data, length);
    w->lastLen = length;
    w->sink(w->ref, data, length);
}

static int answer(SmxWifi* w, UInt8 cmd, const void* data, int length)
{
    UInt8 buf[ANSWER_MAX] = { 0 };

    buf[0] = cmd;
    buf[2] = (UInt8)(length >> 8);
    buf[3] = (UInt8)length;
    memcpy(buf + 4, data, length);
    answerRaw(w, buf, 4 + length);
    return ANSWERED;
}

/* An answer with no data, in the form of the command: a size for UNAPI commands, none for the module's own. */
static int answerCode(SmxWifi* w, UInt8 cmd, UInt8 err)
{
    UInt8 code[4] = { cmd, err };

    answerRaw(w, code, cmd >= 0x20 && cmd < 0x7f ? 2 : 4);
    return ANSWERED;
}

static void answerNoConn(SmxWifi* w, UInt8 reason)
{
    UInt8 noConn[5] = { CMD_TCP_OPEN, ERR_NO_CONN, 0, 1, reason };

    answerRaw(w, noConn, 5);
}

static struct sockaddr_in ipv4(const void* address, int port)
{
    struct sockaddr_in a;

    memset(&a, 0, sizeof(a));
    a.sin_family = AF_INET;
    a.sin_port = htons((u_short)port);
    memcpy(&a.sin_addr, address, 4);
    return a;
}

static const Canned* cannedFor(UInt8 cmd)
{
    int i;

    for (i = 0; i < sizeof(canned) / sizeof(canned[0]) && canned[i].cmd != cmd; i++);
    return i < sizeof(canned) / sizeof(canned[0]) ? &canned[i] : NULL;
}

/* A command followed by a two byte size and that much data. */
static int isDataCommand(UInt8 cmd)
{
    return (cmd >= CMD_GET_CAPAB && cmd <= CMD_NET_STATE) || cmd == CMD_DNS_Q ||
           (cmd >= CMD_UDP_OPEN && cmd <= CMD_TCP_RCV) || cmd == CMD_CONFIG_AUTOIP ||
           cmd == CMD_CONFIG_IP || (cmd >= 129 && cmd <= 147) || (cmd >= 200 && cmd <= 202) ||
           cmd == CMD_DNS_Q_NEW || cmd == CMD_UDP_STATEX || (cmd != 0 && strchr("ABCTUYZduz", cmd) != NULL);
}

static Conn* connOf(SmxWifi* w, int num, int type)
{
    return num >= 1 && num <= CONN_MAX && w->conn[num - 1].type == type ? &w->conn[num - 1] : NULL;
}

static int freeSlot(SmxWifi* w)
{
    int i;

    for (i = 0; i < CONN_MAX && w->conn[i].type != CONN_FREE; i++);
    return i < CONN_MAX ? i : -1;
}

static void flushSends(SmxWifi* w)
{
    Conn* c;
    int sent;

    for (c = w->conn; c < w->conn + CONN_MAX; c++) {
        if (c->sendLen > 0 && (sent = send(c->sock, (const char*)c->sendBuf, c->sendLen, 0)) > 0) {
            c->sendLen -= sent;
            memmove(c->sendBuf, c->sendBuf + sent, c->sendLen);
        }
        else if (c->sendLen > 0 && WSAGetLastError() != WSAEWOULDBLOCK) {
            c->sendLen = 0;
        }
    }
}

/* A listener shared with another passive connection stays open. */
static void closeConn(SmxWifi* w, Conn* c)
{
    Conn* other;

    if (c->sock != INVALID_SOCKET) {
        closesocket(c->sock);
    }
    for (other = w->conn; other < w->conn + CONN_MAX && (other == c || other->type == CONN_FREE ||
                                                        other->listener != c->listener); other++);
    if (c->listener != INVALID_SOCKET && other == w->conn + CONN_MAX) {
        closesocket(c->listener);
    }
    smxWifiTlsDestroy(c->tls);
    c->tls = NULL;
    c->type = CONN_FREE;
    c->sock = c->listener = INVALID_SOCKET;
    c->sendLen = 0;
}

static void closeAll(SmxWifi* w)
{
    int i;

    for (i = 0; i < CONN_MAX; i++) {
        closeConn(w, &w->conn[i]);
    }
}

/* Port 0 lets Windows choose and -1 leaves the socket unbound. A listener takes other
** devices only when the user allows it. */
static SOCKET openSocket(SmxWifi* w, int type, int listener, int port)
{
    SOCKET s = socket(AF_INET, type, type == SOCK_DGRAM ? IPPROTO_UDP : IPPROTO_TCP);
    struct sockaddr_in a = ipv4(listener && !propGetGlobalProperties()->ports.Eth.acceptOtherDevices ?
                                "\x7f\0\0\x01" : "\0\0\0\0", port);
    u_long on = 1;

    boardNoteHostUse();
    if (s != INVALID_SOCKET && (ioctlsocket(s, FIONBIO, &on) != 0 ||
                                (port >= 0 && bind(s, (struct sockaddr*)&a, sizeof(a)) != 0))) {
        closesocket(s);
        s = INVALID_SOCKET;
    }
    return s;
}

static UInt16 localPortOf(SOCKET s)
{
    struct sockaddr_in a;
    int len = sizeof(a);

    return getsockname(s, (struct sockaddr*)&a, &len) == 0 ? ntohs(a.sin_port) : 0;
}

static void noteHostUse(SmxWifi* w)
{
    int i, busy = w->pending != 0;

    for (i = 0; i < CONN_MAX; i++) {
        busy |= w->conn[i].type != CONN_FREE;
    }
    w->busy = busy;
    if (busy) {
        boardNoteHostUse();
    }
}

static void paceRestart(SmxWifi* w)
{
    w->paceEmuMs = w->emuMs;
    w->paceHostMs = archGetSystemUpTime(1000);
}

/* Under fast-forward, while the program waits on the network, holds emulated time
** near host time so its timeouts still measure real time. Data from the host restarts it. */
static void pace(SmxWifi* w)
{
    Int32 step = (Int32)(w->emuMs - w->paceLastMs);
    Int32 allow = step < PACE_WAIT_MS ? PACE_WAIT_MS : step < PACE_LEAD_MS ? step : PACE_LEAD_MS;
    Int32 lead = (Int32)(w->emuMs - w->paceEmuMs) - (Int32)(archGetSystemUpTime(1000) - w->paceHostMs);

    w->paceLastMs = w->emuMs;
    /* A lead below zero means host time ran on while the machine was paused. */
    if (!emulatorIsFastForwarding() || lead < 0) {
        paceRestart(w);
        return;
    }
    /* Lead beyond one wait (time spent between calls, a state load) is dropped by moving the base point. */
    if (lead > PACE_LEAD_MS + allow) {
        w->paceEmuMs += lead - PACE_LEAD_MS - allow;
        lead = PACE_LEAD_MS + allow;
    }
    if (lead > PACE_LEAD_MS) {
        Sleep(lead - PACE_LEAD_MS);
    }
}

static int getCapab(SmxWifi* w, const UInt8* d, int n)
{
    /* Per block: its length, then its bytes. */
    static const UInt8 blocks[4][7] = {
        { 5, 0x2c, 0x44, 0x96, 0x1c, 0x04 },
        { 6, CONN_MAX, CONN_MAX, CONN_MAX, CONN_MAX, 0, 0 },
        { 4, 1500 & 0xff, 1500 >> 8, BLOCK_MAX & 0xff, BLOCK_MAX >> 8 },
        { 5, 0xf7, 0x00, 0, 0, 0 }
    };
    UInt8 block[6];
    int i;

    if (n != 1 || d[0] < 1 || d[0] > 4) {
        return ERR_INV_PARAM;
    }
    memcpy(block, blocks[d[0] - 1] + 1, sizeof(block));
    if (d[0] == 4) {
        block[1] = (UInt8)smxWifiTlsReady();    /* bit 8: TLS on active connections */
    }
    for (i = 0; d[0] == 2 && i < CONN_MAX; i++) {
        block[2] -= w->conn[i].type != CONN_FREE;
        block[3] -= w->conn[i].type != CONN_FREE;
    }
    return answer(w, CMD_GET_CAPAB, block, blocks[d[0] - 1][0]);
}

/* The address the default route leaves from; sends nothing. 0 when there is no route. */
static ULONG defaultRouteAddress(void)
{
    struct sockaddr_in to = ipv4("\x08\x08\x08\x08", 53), from = ipv4("\0\0\0\0", 0);
    int len = sizeof(from);
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);

    if (s != INVALID_SOCKET && (connect(s, (struct sockaddr*)&to, sizeof(to)) != 0 ||
                                getsockname(s, (struct sockaddr*)&from, &len) != 0)) {
        from.sin_addr.s_addr = 0;
    }
    closesocket(s);
    return from.sin_addr.s_addr;
}

static void copyAddress(UInt8* dst, const void* address)
{
    const SOCKET_ADDRESS* a = address;

    if (a != NULL && a->lpSockaddr->sa_family == AF_INET) {
        memcpy(dst, &((struct sockaddr_in*)a->lpSockaddr)->sin_addr, 4);
    }
}

/* Address, peer (none), mask, gateway and two name servers of the interface on the
** default route, or of the first one that is up when no interface has that address. */
static void refreshIpInfo(SmxWifi* w)
{
    ULONG route = defaultRouteAddress(), size = 16384, mask, result;
    IP_ADAPTER_ADDRESSES* list = NULL;
    IP_ADAPTER_ADDRESSES *a, *pick = NULL, *first = NULL;
    IP_ADAPTER_UNICAST_ADDRESS *u, *pickU = NULL, *firstU = NULL;
    IP_ADAPTER_DNS_SERVER_ADDRESS* dns;

    if (w->ipInfoTime != 0 && GetTickCount() - w->ipInfoTime < IPINFO_CACHE_MS) {
        return;
    }
    w->ipInfoTime = GetTickCount() | 1;
    memset(w->ipInfo, 0, sizeof(w->ipInfo));
    do {
        free(list);
        list = malloc(size);
        result = GetAdaptersAddresses(AF_INET, GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_ANYCAST |
                                      GAA_FLAG_SKIP_MULTICAST, NULL, list, &size);
    } while (result == ERROR_BUFFER_OVERFLOW);

    for (a = result == NO_ERROR ? list : NULL; a != NULL; a = a->Next) {
        for (u = a->FirstUnicastAddress; u != NULL && a->OperStatus == IfOperStatusUp &&
                                         a->IfType != IF_TYPE_SOFTWARE_LOOPBACK; u = u->Next) {
            first = first != NULL ? first : a;
            firstU = firstU != NULL ? firstU : u;
            if (pickU == NULL && ((struct sockaddr_in*)u->Address.lpSockaddr)->sin_addr.s_addr == route) {
                pick = a;
                pickU = u;
            }
        }
    }
    pick = pickU != NULL ? pick : first;
    pickU = pickU != NULL ? pickU : firstU;
    if (pickU != NULL) {
        dns = pick->FirstDnsServerAddress;
        mask = pickU->OnLinkPrefixLength == 0 ? 0 : htonl(0xffffffffUL << (32 - pickU->OnLinkPrefixLength));
        memcpy(w->ipInfo[2], &mask, 4);
        copyAddress(w->ipInfo[0], &pickU->Address);
        copyAddress(w->ipInfo[3], pick->FirstGatewayAddress ? &pick->FirstGatewayAddress->Address : NULL);
        copyAddress(w->ipInfo[4], dns ? &dns->Address : NULL);
        copyAddress(w->ipInfo[5], dns && dns->Next ? &dns->Next->Address : NULL);
    }
    free(list);
    if (memcmp(w->ipInfo[4], "\0\0\0\0", 4) == 0) {
        memset(w->ipInfo[4], 8, 4);
    }
}

static void freeLookup(Lookup* lk)
{
    if (lk->result != NULL) {
        FreeAddrInfoExW(lk->result);
    }
    CloseHandle(lk->ov.hEvent);
    free(lk);
}

static void cancelLookup(SmxWifi* w)
{
    Lookup* lk = w->lookup;

    w->lookup = NULL;
    if (lk != NULL && lk->status == WSA_IO_PENDING) {
        GetAddrInfoExCancel(&lk->cancel);
        /* Windows writes into the lookup until it signals; one it does not signal is left allocated. */
        if (WaitForSingleObject(lk->ov.hEvent, 200) != WAIT_OBJECT_0) {
            return;
        }
    }
    if (lk != NULL) {
        freeLookup(lk);
    }
}

static void completeLookup(SmxWifi* w)
{
    Lookup* lk = w->lookup;
    ADDRINFOEXW* r;
    UInt8 cmd = w->pending;

    if (lk->status == WSA_IO_PENDING && WaitForSingleObject(lk->ov.hEvent, 0) != WAIT_OBJECT_0) {
        if (GetTickCount() - lk->started >= DNS_TIMEOUT_MS) {
            cancelLookup(w);
            w->pending = 0;
            answerCode(w, cmd, ERR_DNS);
        }
        return;
    }
    if (lk->status == WSA_IO_PENDING) {
        lk->status = GetAddrInfoExOverlappedResult(&lk->ov);
    }
    w->pending = 0;
    w->lookup = NULL;
    paceRestart(w);
    for (r = lk->status == 0 ? lk->result : NULL; r != NULL && r->ai_family != AF_INET; r = r->ai_next);
    if (r != NULL && ((struct sockaddr_in*)r->ai_addr)->sin_addr.s_addr != INADDR_ANY &&
        ((struct sockaddr_in*)r->ai_addr)->sin_addr.s_addr != INADDR_BROADCAST) {
        answer(w, cmd, &((struct sockaddr_in*)r->ai_addr)->sin_addr, 4);
    }
    else {
        answerCode(w, cmd, ERR_DNS);
    }
    freeLookup(lk);
}

/* Up to 15 digits and dots, three dots, each part below 256 read as decimal. */
static int dottedQuad(const UInt8* s, int n, UInt8* ip)
{
    int i, dots = 0, value = 0;

    for (i = 0; i <= n && n <= 15; i++) {
        if (i < n && s[i] >= '0' && s[i] <= '9') {
            value = value * 10 + s[i] - '0';
            if (value > 255) {
                return 0;
            }
        }
        else if ((i == n || s[i] == '.') && dots <= 3) {
            ip[dots] = (UInt8)value;
            value = 0;
            dots += i < n;
        }
        else {
            return 0;
        }
    }
    return n <= 15 && dots == 3;
}

/* DNS_Q_NEW answers a dotted quad at once. Other names, and all of DNS_Q, are answered when
** Windows has looked them up. */
static int dnsQuery(SmxWifi* w, UInt8 cmd, const UInt8* d, int n)
{
    char name[256];
    WCHAR wide[256];
    ADDRINFOEXW hints;
    struct in_addr ip;
    int flags = cmd == CMD_DNS_Q_NEW && n > 0 ? d[0] : 0;

    if (cmd == CMD_DNS_Q_NEW ? n < 2 || (flags & 0xf8) : n == 0) {
        return ERR_INV_PARAM;
    }
    if (cmd == CMD_DNS_Q_NEW) {
        d++;
        n--;
    }
    n = n < 255 ? n : 255;
    memcpy(name, d, n);
    name[n] = 0;
    /* Windows would answer an empty name with this PC's own address. */
    if (name[0] == 0) {
        return ERR_DNS;
    }
    if (cmd == CMD_DNS_Q_NEW && dottedQuad((const UInt8*)name, (int)strlen(name), (UInt8*)&ip)) {
        return answer(w, cmd, &ip, 4);
    }
    if (flags & 2) {
        return ERR_INV_IP;
    }
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    MultiByteToWideChar(CP_ACP, 0, name, -1, wide, 256);
    boardNoteHostUse();
    w->pending = cmd;
    w->lookup = calloc(1, sizeof(Lookup));
    w->lookup->ov.hEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
    w->lookup->started = GetTickCount();
    w->lookup->status = GetAddrInfoExW(wide, NULL, NS_DNS, NULL, &hints, &w->lookup->result, NULL,
                                       &w->lookup->ov, NULL, &w->lookup->cancel);
    completeLookup(w);
    return ANSWERED;
}

static int udpOpen(SmxWifi* w, const UInt8* d, int n)
{
    int port = n == 3 ? d[0] | d[1] << 8 : 0, slot;
    DWORD off = FALSE, on = TRUE, unused;
    UInt8 num;
    Conn* c;

    if (n != 3 || port == 0 || d[2] > 1 || (port >= 0xfff0 && port != 0xffff)) {
        return ERR_INV_PARAM;
    }
    if ((slot = freeSlot(w)) < 0) {
        return ERR_NO_FREE_CONN;
    }
    c = &w->conn[slot];
    if ((c->sock = openSocket(w, SOCK_DGRAM, 0, port == 0xffff ? 0 : port)) == INVALID_SOCKET) {
        return ERR_CONN_EXISTS;
    }
    /* A port that refuses a datagram would otherwise fail the next receive. */
    WSAIoctl(c->sock, SIO_UDP_CONNRESET, &off, sizeof(off), NULL, 0, &unused, NULL, NULL);
    setsockopt(c->sock, SOL_SOCKET, SO_BROADCAST, (const char*)&on, sizeof(on));
    c->type = CONN_UDP;
    c->flags = d[2] ? FLAG_RESIDENT : 0;
    c->localPort = localPortOf(c->sock);
    memset(c->sentTo, 0, sizeof(c->sentTo));
    memset(c->sentMask, 0xff, sizeof(c->sentMask));
    c->sentNext = 0;
    refreshIpInfo(w);
    num = (UInt8)(slot + 1);
    return answer(w, CMD_UDP_OPEN, &num, 1);
}

/* Unless the user allows other devices, datagrams come only from this PC, from the last hosts
** the connection has sent to, or from a subnet it has sent a broadcast to. */
static int udpAccepts(const Conn* c, const struct sockaddr_in* from)
{
    ULONG ip = from->sin_addr.s_addr;
    int i, taken = ((const UInt8*)&ip)[0] == 127 || propGetGlobalProperties()->ports.Eth.acceptOtherDevices;

    for (i = 0; i < 4 && !taken; i++) {
        taken = ((ip ^ c->sentTo[i]) & c->sentMask[i]) == 0;
    }
    return taken;
}

/* Size of the first datagram udpAccepts lets in, after dropping rejected ones ahead of it; -1 when none. */
static int udpPeek(Conn* c, char* buf, int max, struct sockaddr_in* from)
{
    int len, size;

    for (;;) {
        len = sizeof(*from);
        size = recvfrom(c->sock, buf, max, MSG_PEEK, (struct sockaddr*)from, &len);
        size = size < 0 && WSAGetLastError() == WSAEMSGSIZE ? max : size;
        if (size < 0 || udpAccepts(c, from)) {
            return size;
        }
        recv(c->sock, buf, 1, 0);
    }
}

/* UDP_STATE and the vendor command UDP_STATEX; neither takes the datagram. */
static int udpState(SmxWifi* w, UInt8 cmd, const UInt8* d, int n)
{
    UInt8 info[9] = { 0 }, state[5];
    char peek[BLOCK_MAX];
    struct sockaddr_in from;
    int size;
    Conn* c = n == 1 ? connOf(w, d[0], CONN_UDP) : NULL;

    if (c == NULL) {
        return n == 1 ? ERR_NO_CONN : ERR_INV_PARAM;
    }
    size = udpPeek(c, peek, sizeof(peek), &from);
    if (size < 0) {
        pace(w);
    }
    else {
        info[0] = 1;
        put16(info + 1, size);
        memcpy(info + 3, &from.sin_addr, 4);
        put16(info + 7, ntohs(from.sin_port));
    }
    put16(state, c->localPort);
    memcpy(state + 2, info, 3);
    return cmd == CMD_UDP_STATEX ? answer(w, cmd, info, 9) : answer(w, cmd, state, 5);
}

static int udpSend(SmxWifi* w, const UInt8* d, int n)
{
    struct sockaddr_in to;
    Conn* c = n >= 8 && d[0] >= 1 && d[0] <= CONN_MAX ? &w->conn[d[0] - 1] : NULL;
    ULONG own, mask;

    if (c == NULL || c->type == CONN_FREE) {
        return n < 8 ? ERR_INV_PARAM : ERR_NO_CONN;
    }
    if (c->type != CONN_UDP) {
        return ERR_NO_NETWORK;
    }
    if (n - 7 > DGRAM_MAX) {
        return ERR_LARGE_DGRAM;
    }
    to = ipv4(d + 1, d[5] | d[6] << 8);
    refreshIpInfo(w);
    memcpy(&own, w->ipInfo[0], 4);
    memcpy(&mask, w->ipInfo[2], 4);
    /* A broadcast to all or to this PC's subnet lets replies in from that whole subnet. */
    if (mask != 0 && (to.sin_addr.s_addr == INADDR_BROADCAST || to.sin_addr.s_addr == (own | ~mask))) {
        c->sentTo[c->sentNext] = own & mask;
        c->sentMask[c->sentNext] = mask;
    }
    else {
        c->sentTo[c->sentNext] = to.sin_addr.s_addr;
        c->sentMask[c->sentNext] = INADDR_BROADCAST;
    }
    c->sentNext = (c->sentNext + 1) & 3;
    return sendto(c->sock, (const char*)d + 7, n - 7, 0, (struct sockaddr*)&to, sizeof(to)) == n - 7 ?
           ERR_OK : ERR_NO_NETWORK;
}

static int udpRcv(SmxWifi* w, const UInt8* d, int n)
{
    UInt8 block[6 + BLOCK_MAX];
    struct sockaddr_in from;
    int len = sizeof(from), max = n == 3 ? d[1] | d[2] << 8 : 0, got;
    Conn* c = n == 3 ? connOf(w, d[0], CONN_UDP) : NULL;

    if (c == NULL) {
        return n == 3 ? ERR_NO_CONN : ERR_INV_PARAM;
    }
    max = max == 0 || max > BLOCK_MAX ? BLOCK_MAX : max;
    if (udpPeek(c, (char*)block + 6, max, &from) < 0) {
        pace(w);
        return ERR_NO_DATA;
    }
    got = recvfrom(c->sock, (char*)block + 6, max, 0, (struct sockaddr*)&from, &len);
    if (got < 0 && WSAGetLastError() != WSAEMSGSIZE) {
        return ERR_NO_DATA;
    }
    paceRestart(w);
    memcpy(block, &from.sin_addr, 4);
    put16(block + 4, ntohs(from.sin_port));
    return answer(w, CMD_UDP_RCV, block, 6 + (got >= 0 ? got : max));
}

static void completeConnect(SmxWifi* w)
{
    Conn* c = &w->conn[w->pendingSlot];
    struct timeval zero = { 0, 0 };
    fd_set done, failed;
    UInt8 num = (UInt8)(w->pendingSlot + 1), reason;
    int tls = 1;

    FD_ZERO(&done);
    FD_ZERO(&failed);
    FD_SET(c->sock, &done);
    FD_SET(c->sock, &failed);
    if (select(0, NULL, &done, &failed, &zero) <= 0) {
        return;
    }
    if (c->tls != NULL && !FD_ISSET(c->sock, &failed)) {
        tls = smxWifiTlsHandshake(c->tls, c->sock);
        tls = tls == 0 && w->emuMs - c->openMs >= HANDSHAKE_MS ? -19 : tls;
        if (tls == 0) {
            return;
        }
    }
    w->pending = 0;
    paceRestart(w);
    if (FD_ISSET(c->sock, &failed) || tls < 0) {
        reason = (UInt8)(tls < 0 ? -tls : c->tls != NULL ? 19 : 0);
        closeConn(w, c);
        answerNoConn(w, reason);
        return;
    }
    c->localPort = localPortOf(c->sock);
    answer(w, CMD_TCP_OPEN, &num, 1);
}

/* An active open is answered once the connection, and the TLS handshake when asked for, is made
** or has failed. Passive opens on one port share its listener. */
static int tcpOpen(SmxWifi* w, const UInt8* d, int n)
{
    int remotePort = n >= 11 ? d[4] | d[5] << 8 : 0;
    int local      = n >= 11 ? d[6] | d[7] << 8 : 0;
    int timeout    = n >= 11 ? d[8] | d[9] << 8 : 0;
    int flags      = n >= 11 ? d[10] : 0;
    int passive    = flags & FLAG_PASSIVE, remote = n >= 11 && memcmp(d, "\0\0\0\0", 4) != 0, slot;
    struct sockaddr_in to;
    SOCKET listener = INVALID_SOCKET;
    DWORD on = TRUE;
    char host[256] = { 0 };
    UInt8 num;
    Conn* c;

    if (n < 11 || (timeout > 1080 && timeout != 0xffff) || (flags & 0xf0) || local == 0 ||
        ((flags & FLAG_TLS) && n < 12)) {
        return ERR_INV_PARAM;
    }
    if (passive ? remote || (flags & FLAG_TLS) : remote && (flags & FLAG_TLS) && !smxWifiTlsReady()) {
        return ERR_NOT_IMP;
    }
    if (!passive && !remote) {
        return ERR_INV_PARAM;
    }
    for (c = w->conn; c < w->conn + CONN_MAX; c++) {
        if (c->type == CONN_TCP && local != 0xffff && c->localPort == local && c->listener != INVALID_SOCKET) {
            listener = c->listener;
        }
        if (c->type == CONN_TCP && local != 0xffff && c->localPort == local && !passive &&
            (c->listener != INVALID_SOCKET || (memcmp(c->remoteIp, d, 4) == 0 && c->remotePort == remotePort))) {
            return ERR_CONN_EXISTS;
        }
    }
    if ((slot = freeSlot(w)) < 0) {
        return ERR_NO_FREE_CONN;
    }
    c = &w->conn[slot];
    if (passive && listener != INVALID_SOCKET) {
        c->listener = listener;
    }
    else if ((c->sock = openSocket(w, SOCK_STREAM, passive, local == 0xffff ? (passive ? 0 : -1) : local)) ==
             INVALID_SOCKET || (passive && listen(c->sock, CONN_MAX) != 0)) {
        closeConn(w, c);
        return ERR_CONN_EXISTS;
    }
    else if (passive) {
        c->listener = c->sock;
        c->sock = INVALID_SOCKET;
    }
    c->type = CONN_TCP;
    c->flags = (UInt8)flags;
    memcpy(c->remoteIp, d, 4);
    c->remotePort = (UInt16)remotePort;
    c->localPort = localPortOf(passive ? c->listener : c->sock);
    if (passive) {
        num = (UInt8)(slot + 1);
        return answer(w, CMD_TCP_OPEN, &num, 1);
    }
    setsockopt(c->sock, IPPROTO_TCP, TCP_NODELAY, (const char*)&on, sizeof(on));
    to = ipv4(d, remotePort);
    /* With more than 12 bytes, a host name follows the parameters. It is sent to the server and,
    ** with verify, checked against the certificate. */
    if (flags & FLAG_TLS) {
        memcpy(host, d + 11, n > 12 ? (n - 11 < 255 ? n - 11 : 255) : 0);
        c->tls = smxWifiTlsCreate(host[0] ? host : NULL, flags & FLAG_VERIFY);
    }
    c->openMs = w->emuMs;
    if ((connect(c->sock, (struct sockaddr*)&to, sizeof(to)) != 0 && WSAGetLastError() != WSAEWOULDBLOCK) ||
        ((flags & FLAG_TLS) && c->tls == NULL)) {
        closeConn(w, c);
        answerNoConn(w, (flags & FLAG_TLS) ? 19 : 0);
        return ANSWERED;
    }
    w->pending = CMD_TCP_OPEN;
    w->pendingSlot = slot;
    completeConnect(w);
    return ANSWERED;
}

/* The connection numbered d[0]; a passive one still without a client takes the next one waiting. */
static Conn* tcpConn(SmxWifi* w, const UInt8* d)
{
    Conn* c = connOf(w, d[0], CONN_TCP);
    struct sockaddr_in peer;
    int len = sizeof(peer);

    if (c != NULL && c->listener != INVALID_SOCKET && c->sock == INVALID_SOCKET &&
        (c->sock = accept(c->listener, (struct sockaddr*)&peer, &len)) != INVALID_SOCKET) {
        memcpy(c->remoteIp, &peer.sin_addr, 4);
        c->remotePort = ntohs(peer.sin_port);
    }
    return c;
}

/* CLOSE_WAIT shows once the data that came before the close has been read. */
static int tcpState(SmxWifi* w, const UInt8* d, int n)
{
    UInt8 info[16] = { 0 };
    u_long avail = 0;
    char peek;
    int got = 1;
    Conn* c = n == 1 ? tcpConn(w, d) : NULL;

    if (c == NULL) {
        return n == 1 ? ERR_NO_CONN : ERR_INV_PARAM;
    }
    info[1] = TCP_LISTEN;
    if (c->tls != NULL) {
        info[0] = 1;
        got = smxWifiTlsAvail(c->tls, c->sock);
        if (got == SMXWIFI_TLS_FAILED) {
            return ERR_NO_CONN;
        }
        avail = got > 0 ? (got < BLOCK_MAX ? got : BLOCK_MAX) : 0;
        got = got == SMXWIFI_TLS_CLOSED ? 0 : 1;
    }
    else if (c->sock != INVALID_SOCKET) {
        ioctlsocket(c->sock, FIONREAD, &avail);
        avail = avail < BLOCK_MAX ? avail : BLOCK_MAX;
        got = avail == 0 ? recv(c->sock, &peek, 1, MSG_PEEK) : 1;
    }
    if (c->sock != INVALID_SOCKET) {
        info[1] = got == 0 || (got < 0 && WSAGetLastError() != WSAEWOULDBLOCK) ? TCP_CLOSE_WAIT : TCP_ESTABLISHED;
        if (info[1] == TCP_ESTABLISHED && avail == 0) {
            pace(w);
        }
        put16(info + 2, avail);
        put16(info + 6, c->sendLen > 0 ? 0 : BLOCK_MAX);
        memcpy(info + 8, c->remoteIp, 4);
        put16(info + 12, c->remotePort);
    }
    put16(info + 14, c->localPort);
    return answer(w, CMD_TCP_STATE, info, 16);
}

/* What the socket does not take now goes out on later commands and polls. */
static int tcpSend(SmxWifi* w, const UInt8* d, int n)
{
    Conn* c = n >= 3 && !(d[1] & 0xfc) ? tcpConn(w, d) : NULL;
    UInt8 sealed[DATA_MAX + SMXWIFI_TLS_SEAL_EXTRA];
    const UInt8* out = d + 2;
    int sent, len = n - 2;

    if (c == NULL) {
        return n >= 3 && (d[1] & 0xfc) ? ERR_INV_PARAM : ERR_NO_CONN;
    }
    if (c->sock == INVALID_SOCKET) {
        return ERR_CONN_STATE;
    }
    if (c->sendLen > 0) {
        return ERR_BUFFER;
    }
    if (c->tls != NULL && (len = smxWifiTlsSeal(c->tls, d + 2, n - 2, sealed)) < 0) {
        return ERR_CONN_STATE;
    }
    out = c->tls != NULL ? sealed : out;
    sent = send(c->sock, (const char*)out, len, 0);
    /* A sealed record must be sent as it is, so when the socket takes none of it, it waits in the buffer. */
    sent = sent < 0 && c->tls != NULL && WSAGetLastError() == WSAEWOULDBLOCK ? 0 : sent;
    if (sent < 0) {
        return WSAGetLastError() == WSAEWOULDBLOCK ? ERR_BUFFER : ERR_CONN_STATE;
    }
    c->sendLen = len - sent;
    memcpy(c->sendBuf, out + sent, c->sendLen);
    return ERR_OK;
}

static int tcpRcv(SmxWifi* w, const UInt8* d, int n)
{
    UInt8 block[2 + BLOCK_MAX] = { 0 };
    int max = n == 3 ? d[1] | d[2] << 8 : 0, got = 0;
    Conn* c = n == 3 ? tcpConn(w, d) : NULL;

    if (c == NULL) {
        return n == 3 ? ERR_NO_CONN : ERR_INV_PARAM;
    }
    if (c->sock != INVALID_SOCKET && max > 0) {
        got = c->tls != NULL ? smxWifiTlsRead(c->tls, c->sock, block + 2, max < BLOCK_MAX ? max : BLOCK_MAX) :
              recv(c->sock, (char*)block + 2, max < BLOCK_MAX ? max : BLOCK_MAX, 0);
    }
    if (got <= 0) {
        pace(w);
        return ERR_OK;
    }
    paceRestart(w);
    return answer(w, CMD_TCP_RCV, block, 2 + got);
}

/* TCP_CLOSE sends what a partial send left until deadline (host ms); TCP_ABORT resets. */
static void endTcp(Conn* c, UInt8 cmd, UInt32 deadline)
{
    static const struct linger reset = { 1, 0 };
    DWORD timeout = (DWORD)(deadline - GetTickCount());
    u_long off = 0;
    int drained = c->sendLen == 0;

    if (c->type != CONN_TCP || c->sock == INVALID_SOCKET) {
        return;
    }
    if (cmd == CMD_TCP_ABORT) {
        setsockopt(c->sock, SOL_SOCKET, SO_LINGER, (const char*)&reset, sizeof(reset));
        return;
    }
    if (c->sendLen > 0 && (Int32)timeout > 0 && ioctlsocket(c->sock, FIONBIO, &off) == 0 &&
        setsockopt(c->sock, SOL_SOCKET, SO_SNDTIMEO, (const char*)&timeout, sizeof(timeout)) == 0) {
        drained = send(c->sock, (const char*)c->sendBuf, c->sendLen, 0) == c->sendLen;
    }
    /* If part of a record is still unsent, close_notify would be sent in the middle of that record. */
    if (c->tls != NULL && drained) {
        smxWifiTlsShutdown(c->tls, c->sock);
    }
    shutdown(c->sock, SD_SEND);
}

/* Number 0 closes every connection of the type that was not opened as resident. */
static int closeCommand(SmxWifi* w, UInt8 cmd, int type, const UInt8* d, int n)
{
    UInt32 deadline = GetTickCount() + CLOSE_DRAIN_MS;
    Conn* c;

    if (n != 1) {
        return ERR_INV_PARAM;
    }
    if (d[0] != 0 && connOf(w, d[0], type) == NULL) {
        return ERR_NO_CONN;
    }
    for (c = w->conn; c < w->conn + CONN_MAX; c++) {
        if (c->type == type && (d[0] == 0 ? !(c->flags & FLAG_RESIDENT) : c == &w->conn[d[0] - 1])) {
            endTcp(c, cmd, deadline);
            closeConn(w, c);
        }
    }
    return ERR_OK;
}

static int execute(SmxWifi* w, UInt8 cmd, const UInt8* d, int n)
{
    static const UInt8 noLast[2] = { 'r', ERR_INV_PARAM };
    const Canned* known = cannedFor(cmd);
    UInt8 value = 2;

    flushSends(w);
    switch (cmd) {
    case 'R':
    case 'W':
        closeAll(w);
        answerRaw(w, (const UInt8*)(cmd == 'R' ? "R0Ready\r\n" : "Ready\r\n"), cmd == 'R' ? 9 : 7);
        return ANSWERED;
    case 'r':
        if (w->lastLen > 0) {
            w->sink(w->ref, w->last, w->lastLen);
        }
        else {
            answerRaw(w, noLast, 2);
        }
        return ANSWERED;
    case CMD_GET_CAPAB:  return getCapab(w, d, n);
    case CMD_GET_IPINFO:
        if (n != 1 || d[0] < 1 || d[0] > 6) {
            return ERR_INV_PARAM;
        }
        refreshIpInfo(w);
        return answer(w, cmd, w->ipInfo[d[0] - 1], 4);
    case CMD_NET_STATE:  return n == 0 ? answer(w, cmd, &value, 1) : ERR_INV_PARAM;
    case CMD_DNS_Q:
    case CMD_DNS_Q_NEW:  return dnsQuery(w, cmd, d, n);
    case CMD_UDP_OPEN:   return udpOpen(w, d, n);
    case CMD_UDP_CLOSE:  return closeCommand(w, cmd, CONN_UDP, d, n);
    case CMD_UDP_STATE:
    case CMD_UDP_STATEX: return udpState(w, cmd, d, n);
    case CMD_UDP_SEND:   return udpSend(w, d, n);
    case CMD_UDP_RCV:    return udpRcv(w, d, n);
    case CMD_TCP_OPEN:   return tcpOpen(w, d, n);
    case CMD_TCP_CLOSE:
    case CMD_TCP_ABORT:  return closeCommand(w, cmd, CONN_TCP, d, n);
    case CMD_TCP_STATE:  return tcpState(w, d, n);
    case CMD_TCP_SEND:   return tcpSend(w, d, n);
    case CMD_TCP_RCV:    return tcpRcv(w, d, n);
    case CMD_CONFIG_AUTOIP:
        /* Both the address and the name servers come automatically. */
        if (n != 2 || d[0] > 1 || d[1] > 3 || (d[0] == 1 && d[1] == 2)) {
            return ERR_INV_PARAM;
        }
        value = d[0] == 1 ? d[1] : 3;
        return answer(w, cmd, &value, 1);
    case CMD_CONFIG_IP:
        return n == 5 && d[0] >= 1 && d[0] != 2 && d[0] <= 6 ? ERR_OK : ERR_INV_PARAM;
    case 'C':
        return answerCode(w, cmd, n == 2 && d[0] <= 3 ? ERR_OK : ERR_INV_PARAM);
    case 'T':
        return answerCode(w, cmd, n == 2 ? ERR_OK : ERR_INV_PARAM);
    }
    if (known != NULL) {
        answerRaw(w, known->answer, known->length);
        return ANSWERED;
    }
    return ERR_NOT_IMP;
}

/* Runs a command; one that only reports an error code is answered with that code and no data. */
static void run(SmxWifi* w, UInt8 cmd, const UInt8* d, int n)
{
    int err = execute(w, cmd, d, n);

    if (err != ANSWERED) {
        answerCode(w, cmd, (UInt8)err);
    }
}

/* Runs a whole command, or keeps it while an earlier answer waits on the network. */
static void take(SmxWifi* w)
{
    if (w->pending == 0) {
        run(w, w->cmd, w->data, w->size);
    }
    else if (w->queueLen + 3 + w->size <= QUEUE_SIZE) {
        w->queue[w->queueLen++] = w->cmd;
        w->queue[w->queueLen++] = (UInt8)(w->size >> 8);
        w->queue[w->queueLen++] = (UInt8)w->size;
        memcpy(w->queue + w->queueLen, w->data, w->size);
        w->queueLen += w->size;
    }
    noteHostUse(w);
}

void* archSmxWifiCreate(SmxWifiSink sink, void* ref)
{
    /* Started once and never cleaned up: a cancelled lookup may still complete later. */
    static int winsockStarted;
    SmxWifi* w = calloc(1, sizeof(SmxWifi));
    WSADATA wsa;
    int i;

    if (!winsockStarted) {
        winsockStarted = WSAStartup(MAKEWORD(2, 2), &wsa) == 0;
    }
    w->sink = sink;
    w->ref = ref;
    for (i = 0; i < CONN_MAX; i++) {
        w->conn[i].sock = w->conn[i].listener = INVALID_SOCKET;
    }
    return w;
}

void archSmxWifiDestroy(void* esp)
{
    archSmxWifiReset(esp, 0);
    free(esp);
}

void archSmxWifiReset(void* esp, int pendingCmd)
{
    SmxWifi* w = esp;

    cancelLookup(w);
    closeAll(w);
    w->pending = 0;
    w->queueLen = 0;
    w->part = PART_IDLE;
    w->lastLen = 0;
    if (pendingCmd == CMD_TCP_OPEN) {
        answerNoConn(w, 0);
    }
    else if (pendingCmd != 0) {
        answerCode(w, (UInt8)pendingCmd, ERR_DNS);
    }
    noteHostUse(w);
}

/* A partial command older than 250 ms is dropped when the next byte comes. */
void archSmxWifiWrite(void* esp, UInt8 value, UInt32 emuMs)
{
    SmxWifi* w = esp;

    if (w->part != PART_IDLE && emuMs - w->partMs > PART_TIMEOUT_MS) {
        w->part = PART_IDLE;
    }
    w->partMs = emuMs;
    w->emuMs = emuMs;
    switch (w->part) {
    case PART_IDLE:
        w->cmd = value;
        w->size = 0;
        if (isDataCommand(value)) {
            w->part = PART_SIZE_HI;
        }
        else if (value == 'R' || value == 'W' || value == 'r' || cannedFor(value) != NULL) {
            take(w);
        }
        break;
    case PART_SIZE_HI:
        w->size = value << 8;
        w->part = PART_SIZE_LO;
        break;
    case PART_SIZE_LO:
        w->size |= value;
        w->got = 0;
        w->part = w->size > 0 && w->size <= DATA_MAX ? PART_DATA : PART_IDLE;
        if (w->size == 0) {
            take(w);
        }
        else if (w->size > DATA_MAX && w->pending == 0) {
            UInt8 tooLong[4] = { w->cmd, ERR_INV_PARAM };
            answerRaw(w, tooLong, 4);
        }
        break;
    default:
        w->data[w->got++] = value;
        if (w->got == w->size) {
            w->part = PART_IDLE;
            take(w);
        }
    }
}

void archSmxWifiPoll(void* esp, UInt32 emuMs)
{
    SmxWifi* w = esp;
    int pos = 0, n;

    w->emuMs = emuMs;
    flushSends(w);
    if (w->pending == CMD_TCP_OPEN) {
        completeConnect(w);
    }
    else if (w->pending != 0) {
        completeLookup(w);
    }
    if (w->pending != 0) {
        pace(w);
    }
    while (pos < w->queueLen && w->pending == 0) {
        n = w->queue[pos + 1] << 8 | w->queue[pos + 2];
        run(w, w->queue[pos], w->queue + pos + 3, n);
        pos += 3 + n;
    }
    w->queueLen -= pos;
    memmove(w->queue, w->queue + pos, w->queueLen);
    noteHostUse(w);
}

int archSmxWifiPending(void* esp)
{
    return ((SmxWifi*)esp)->pending;
}

int archSmxWifiHostUse(void* esp)
{
    return ((SmxWifi*)esp)->busy;
}
