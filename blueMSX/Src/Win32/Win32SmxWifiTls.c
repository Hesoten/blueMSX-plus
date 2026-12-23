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
/* The project turns the certificate API off for every file; this one needs it. */
#undef NOCRYPT
#undef __WINCRYPT_H__
#include "Win32SmxWifiTls.h"
#define SECURITY_WIN32
#include <windows.h>
#include <wincrypt.h>
#include <security.h>
#include <schannel.h>
#include <stdlib.h>
#include <string.h>

#pragma comment(lib, "secur32.lib")
#pragma comment(lib, "crypt32.lib")

#define RECORD_MAX  (16384 + 2048 + 5)  /* largest TLS record as it comes from the server */
#define REQUESTS    (ISC_REQ_SEQUENCE_DETECT | ISC_REQ_REPLAY_DETECT | ISC_REQ_CONFIDENTIALITY | \
                     ISC_REQ_ALLOCATE_MEMORY | ISC_REQ_STREAM | ISC_REQ_MANUAL_CRED_VALIDATION | \
                     ISC_REQ_USE_SUPPLIED_CREDS)
#ifndef SECURITY_FLAG_IGNORE_CERT_CN_INVALID
#define SECURITY_FLAG_IGNORE_CERT_CN_INVALID 0x00001000
#endif

struct SmxWifiTls {
    CtxtHandle ctx;
    int        hasCtx;
    int        verify;
    WCHAR      host[256];
    SecPkgContext_StreamSizes sizes;
    int        inLen;       /* bytes in the buffer, from its start */
    UInt8*     data;        /* decrypted bytes not read yet, inside the buffer */
    int        dataLen;
    UInt8*     extra;       /* bytes after the decrypted record */
    int        extraLen;
    int        ended;       /* SMXWIFI_TLS_CLOSED or SMXWIFI_TLS_FAILED once the session is over */
    UInt8      in[RECORD_MAX];
};

/* Kept until the process ends. */
static CredHandle creds;
static int credsState;      /* 0 not tried, 1 ready, -1 refused */

int smxWifiTlsReady(void)
{
    SCHANNEL_CRED sc;

    if (credsState == 0) {
        memset(&sc, 0, sizeof(sc));
        sc.dwVersion = SCHANNEL_CRED_VERSION;
        sc.grbitEnabledProtocols = SP_PROT_TLS1_2_CLIENT;
        sc.dwFlags = SCH_CRED_MANUAL_CRED_VALIDATION | SCH_CRED_NO_DEFAULT_CREDS | SCH_USE_STRONG_CRYPTO;
        credsState = AcquireCredentialsHandleW(NULL, UNISP_NAME_W, SECPKG_CRED_OUTBOUND, NULL, &sc, NULL,
                                               NULL, &creds, NULL) == SEC_E_OK ? 1 : -1;
    }
    return credsState == 1;
}

SmxWifiTls* smxWifiTlsCreate(const char* host, int verify)
{
    SmxWifiTls* t = calloc(1, sizeof(SmxWifiTls));
    int i;

    for (i = 0; t != NULL && host != NULL && host[i] != 0 && i < 255; i++) {
        t->host[i] = (UInt8)host[i];
        if ((UInt8)host[i] >= 0x80) {
            free(t);
            t = NULL;
        }
    }
    if (t != NULL) {
        t->verify = verify;
    }
    return t;
}

void smxWifiTlsDestroy(SmxWifiTls* t)
{
    if (t != NULL && t->hasCtx) {
        DeleteSecurityContext(&t->ctx);
    }
    free(t);
}

/* Sends a token SChannel made and frees it. A handshake token fits in a new socket's send buffer. */
static int sendToken(SOCKET s, SecBuffer* out)
{
    int sent = 0;

    if (out->pvBuffer != NULL) {
        sent = out->cbBuffer == 0 || send(s, out->pvBuffer, out->cbBuffer, 0) == (int)out->cbBuffer ? 0 : -1;
        FreeContextBuffer(out->pvBuffer);
        out->pvBuffer = NULL;
    }
    return sent;
}

/* Keeps the bytes after what SChannel used at the start of the buffer. */
static void keepExtra(SmxWifiTls* t, const SecBuffer* in)
{
    int extra = in[1].BufferType == SECBUFFER_EXTRA ? in[1].cbBuffer : 0;

    memmove(t->in, t->in + t->inLen - extra, extra);
    t->inLen = extra;
}

/* Maps a failed chain check to the UNAPI close reason. */
static int certReason(DWORD error, PCCERT_CHAIN_CONTEXT chain)
{
    if (chain->TrustStatus.dwErrorStatus & CERT_TRUST_IS_PARTIAL_CHAIN) {
        return 14;
    }
    switch (error) {
    case CERT_E_CN_NO_MATCH:
        return 11;
    case CERT_E_EXPIRED:
    case CERT_E_VALIDITYPERIODNESTING:
        return 12;
    case CERT_E_UNTRUSTEDROOT:     /* the chain ends in a self-signed certificate that is not trusted */
        return 13;
    case CERT_E_CHAINING:
    case CERT_E_UNTRUSTEDCA:
    case CERT_E_UNTRUSTEDTESTROOT:
        return 14;
    case CRYPT_E_REVOKED:
        return 15;
    case CERT_E_ROLE:
    case TRUST_E_BASIC_CONSTRAINTS:
        return 16;
    }
    return 10;
}

/* Checks the server's chain against the Windows trust store, and its name when there is one. */
static int verifyServer(SmxWifiTls* t)
{
    static LPSTR serverAuth[] = { szOID_PKIX_KP_SERVER_AUTH };
    PCCERT_CONTEXT cert = NULL;
    PCCERT_CHAIN_CONTEXT chain = NULL;
    CERT_CHAIN_PARA para;
    SSL_EXTRA_CERT_CHAIN_POLICY_PARA ssl;
    CERT_CHAIN_POLICY_PARA policy;
    CERT_CHAIN_POLICY_STATUS status;
    int reason = 10;

    if (QueryContextAttributesW(&t->ctx, SECPKG_ATTR_REMOTE_CERT_CONTEXT, &cert) != SEC_E_OK || cert == NULL) {
        return 9;
    }
    memset(&para, 0, sizeof(para));
    para.cbSize = sizeof(para);
    para.RequestedUsage.dwType = USAGE_MATCH_TYPE_AND;
    para.RequestedUsage.Usage.cUsageIdentifier = 1;
    para.RequestedUsage.Usage.rgpszUsageIdentifier = serverAuth;
    memset(&ssl, 0, sizeof(ssl));
    ssl.cbSize = sizeof(ssl);
    ssl.dwAuthType = AUTHTYPE_SERVER;
    ssl.pwszServerName = t->host;
    ssl.fdwChecks = t->host[0] == 0 ? SECURITY_FLAG_IGNORE_CERT_CN_INVALID : 0;
    memset(&policy, 0, sizeof(policy));
    policy.cbSize = sizeof(policy);
    policy.pvExtraPolicyPara = &ssl;
    memset(&status, 0, sizeof(status));
    status.cbSize = sizeof(status);
    /* Only certificates and roots Windows already has are used, so the emulation never waits on a download. */
    if (CertGetCertificateChain(NULL, cert, NULL, cert->hCertStore, &para, CERT_CHAIN_CACHE_ONLY_URL_RETRIEVAL |
                                CERT_CHAIN_DISABLE_AUTH_ROOT_AUTO_UPDATE, NULL, &chain) &&
        CertVerifyCertificateChainPolicy(CERT_CHAIN_POLICY_SSL, chain, &policy, &status)) {
        reason = status.dwError == 0 ? 0 : certReason(status.dwError, chain);
    }
    if (chain != NULL) {
        CertFreeCertificateChain(chain);
    }
    CertFreeCertificateContext(cert);
    return reason;
}

int smxWifiTlsHandshake(SmxWifiTls* t, SOCKET s)
{
    SecBuffer in[2], out[1];
    SecBufferDesc inDesc = { SECBUFFER_VERSION, 2, in }, outDesc = { SECBUFFER_VERSION, 1, out };
    SECURITY_STATUS r;
    ULONG attr;
    int got, rounds;

    for (rounds = 0; rounds < 8; rounds++) {
        if (t->hasCtx && t->inLen < RECORD_MAX) {
            got = recv(s, (char*)t->in + t->inLen, RECORD_MAX - t->inLen, 0);
            if (got == 0 || (got < 0 && WSAGetLastError() != WSAEWOULDBLOCK)) {
                return -19;
            }
            t->inLen += got > 0 ? got : 0;
            if (t->inLen == 0) {
                return 0;
            }
        }
        in[0].BufferType = SECBUFFER_TOKEN;
        in[0].pvBuffer = t->in;
        in[0].cbBuffer = t->inLen;
        in[1].BufferType = SECBUFFER_EMPTY;
        in[1].pvBuffer = NULL;
        in[1].cbBuffer = 0;
        out[0].BufferType = SECBUFFER_TOKEN;
        out[0].pvBuffer = NULL;
        out[0].cbBuffer = 0;
        r = InitializeSecurityContextW(&creds, t->hasCtx ? &t->ctx : NULL, t->host[0] ? t->host : NULL, REQUESTS,
                                       0, 0, t->hasCtx ? &inDesc : NULL, 0, &t->ctx, &outDesc, &attr, NULL);
        if (!t->hasCtx && FAILED(r)) {
            return -19;
        }
        t->hasCtx = 1;
        if (r == SEC_E_INCOMPLETE_MESSAGE) {
            if (t->inLen == RECORD_MAX) {
                return -19;
            }
            return 0;
        }
        if (r == SEC_I_INCOMPLETE_CREDENTIALS) {
            continue;
        }
        if (sendToken(s, out) != 0 || (r != SEC_E_OK && r != SEC_I_CONTINUE_NEEDED)) {
            return -19;
        }
        keepExtra(t, in);
        if (r == SEC_E_OK) {
            if (QueryContextAttributesW(&t->ctx, SECPKG_ATTR_STREAM_SIZES, &t->sizes) != SEC_E_OK) {
                return -19;
            }
            r = t->verify ? verifyServer(t) : 0;
            return r == 0 ? 1 : -(int)r;
        }
        if (t->inLen == 0) {
            return 0;
        }
    }
    return 0;
}

/* Decrypts the next record in place; receives once when no whole record is there. */
static void fill(SmxWifiTls* t, SOCKET s)
{
    SecBuffer b[4];
    SecBufferDesc desc = { SECBUFFER_VERSION, 4, b };
    SECURITY_STATUS r;
    int i, got, received = 0;

    while (t->dataLen == 0 && t->ended == 0) {
        if (t->data != NULL) {
            memmove(t->in, t->extraLen > 0 ? t->extra : t->in, t->extraLen);
            t->inLen = t->extraLen;
            t->extraLen = 0;
            t->data = NULL;
        }
        r = SEC_E_INCOMPLETE_MESSAGE;
        if (t->inLen > 0) {
            b[0].BufferType = SECBUFFER_DATA;
            b[0].pvBuffer = t->in;
            b[0].cbBuffer = t->inLen;
            for (i = 1; i < 4; i++) {
                b[i].BufferType = SECBUFFER_EMPTY;
                b[i].pvBuffer = NULL;
                b[i].cbBuffer = 0;
            }
            r = DecryptMessage(&t->ctx, &desc, 0, NULL);
        }
        if (r == SEC_E_OK) {
            for (i = 1; i < 4; i++) {
                if (b[i].BufferType == SECBUFFER_DATA) {
                    t->data = b[i].pvBuffer;
                    t->dataLen = b[i].cbBuffer;
                }
                if (b[i].BufferType == SECBUFFER_EXTRA) {
                    t->extra = b[i].pvBuffer;
                    t->extraLen = b[i].cbBuffer;
                }
            }
            /* Marks the record as used even when it carried no data. */
            t->data = t->data != NULL ? t->data : t->in;
            continue;
        }
        if (r == SEC_I_CONTEXT_EXPIRED) {
            t->ended = SMXWIFI_TLS_CLOSED;
        }
        else if (r != SEC_E_INCOMPLETE_MESSAGE || t->inLen == RECORD_MAX) {
            t->ended = SMXWIFI_TLS_FAILED;
        }
        else if (received) {
            return;
        }
        else {
            received = 1;
            got = recv(s, (char*)t->in + t->inLen, RECORD_MAX - t->inLen, 0);
            if (got > 0) {
                t->inLen += got;
            }
            else if (got == 0 || WSAGetLastError() != WSAEWOULDBLOCK) {
                t->ended = got == 0 ? SMXWIFI_TLS_CLOSED : SMXWIFI_TLS_FAILED;
            }
            else {
                return;
            }
        }
    }
}

int smxWifiTlsAvail(SmxWifiTls* t, SOCKET s)
{
    fill(t, s);
    return t->dataLen > 0 ? t->dataLen : t->ended;
}

int smxWifiTlsRead(SmxWifiTls* t, SOCKET s, UInt8* buf, int max)
{
    int n = smxWifiTlsAvail(t, s);

    n = n < max ? n : max;
    if (n > 0) {
        memcpy(buf, t->data, n);
        t->data += n;
        t->dataLen -= n;
    }
    return n;
}

int smxWifiTlsSeal(SmxWifiTls* t, const UInt8* data, int n, UInt8* out)
{
    SecBuffer b[4];
    SecBufferDesc desc = { SECBUFFER_VERSION, 4, b };
    int header = t->sizes.cbHeader;

    if (header + t->sizes.cbTrailer > SMXWIFI_TLS_SEAL_EXTRA) {
        return -1;
    }
    memcpy(out + header, data, n);
    b[0].BufferType = SECBUFFER_STREAM_HEADER;
    b[0].pvBuffer = out;
    b[0].cbBuffer = header;
    b[1].BufferType = SECBUFFER_DATA;
    b[1].pvBuffer = out + header;
    b[1].cbBuffer = n;
    b[2].BufferType = SECBUFFER_STREAM_TRAILER;
    b[2].pvBuffer = out + header + n;
    b[2].cbBuffer = t->sizes.cbTrailer;
    b[3].BufferType = SECBUFFER_EMPTY;
    b[3].pvBuffer = NULL;
    b[3].cbBuffer = 0;
    if (EncryptMessage(&t->ctx, 0, &desc, 0) != SEC_E_OK) {
        return -1;
    }
    return b[0].cbBuffer + b[1].cbBuffer + b[2].cbBuffer;
}

void smxWifiTlsShutdown(SmxWifiTls* t, SOCKET s)
{
    DWORD type = SCHANNEL_SHUTDOWN;
    SecBuffer b[1] = { { sizeof(type), SECBUFFER_TOKEN, &type } };
    SecBufferDesc desc = { SECBUFFER_VERSION, 1, b };
    ULONG attr;

    if (!t->hasCtx || t->ended != 0 || ApplyControlToken(&t->ctx, &desc) != SEC_E_OK) {
        return;
    }
    b[0].BufferType = SECBUFFER_TOKEN;
    b[0].pvBuffer = NULL;
    b[0].cbBuffer = 0;
    InitializeSecurityContextW(&creds, &t->ctx, NULL, REQUESTS, 0, 0, NULL, 0, &t->ctx, &desc, &attr, NULL);
    sendToken(s, b);
}
