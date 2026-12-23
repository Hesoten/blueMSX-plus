/*****************************************************************************
**
** SChannel TLS client for the SM-X WiFi.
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
#ifndef WIN32_SMXWIFI_TLS_H
#define WIN32_SMXWIFI_TLS_H

#include <winsock2.h>
#include "MsxTypes.h"

#define SMXWIFI_TLS_SEAL_EXTRA 256      /* most bytes a sealed record adds to its data */
#define SMXWIFI_TLS_CLOSED     (-1)     /* the server closed the session */
#define SMXWIFI_TLS_FAILED     (-2)

typedef struct SmxWifiTls SmxWifiTls;

/* Gets the client credentials at the first call; 0 when Windows refuses them. */
int smxWifiTlsReady(void);

/* host is sent as the server name and, with verify, checked against the certificate; NULL for none.
** Returns NULL when host has a byte above 7Fh: host names are ASCII. */
SmxWifiTls* smxWifiTlsCreate(const char* host, int verify);
void smxWifiTlsDestroy(SmxWifiTls* t);

/* 0 while the handshake runs, 1 when done, or minus the UNAPI close reason (9-16, 19). */
int smxWifiTlsHandshake(SmxWifiTls* t, SOCKET s);

/* Bytes of plaintext ready, after at most one receive; or SMXWIFI_TLS_CLOSED or SMXWIFI_TLS_FAILED. */
int smxWifiTlsAvail(SmxWifiTls* t, SOCKET s);
int smxWifiTlsRead(SmxWifiTls* t, SOCKET s, UInt8* buf, int max);

/* Encrypts n bytes into out, which has room for n + SMXWIFI_TLS_SEAL_EXTRA; returns its length or -1. */
int smxWifiTlsSeal(SmxWifiTls* t, const UInt8* data, int n, UInt8* out);

/* Sends close_notify without waiting. */
void smxWifiTlsShutdown(SmxWifiTls* t, SOCKET s);

#endif
