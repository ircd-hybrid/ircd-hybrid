/*
 * SPDX-FileCopyrightText: 2015 Attila Molnar <attilamolnar@hush.com>
 * SPDX-FileCopyrightText: 2015 Adam <Adam@anope.org>
 * SPDX-FileCopyrightText: 2015-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef INCLUDED_tls_internal_h
#define INCLUDED_tls_internal_h
#include <stddef.h>
#include <sys/types.h>

#include "config.h"
#include "tls.h"

#ifdef HAVE_LIBCRYPTO
#include "tls_openssl.h"
#elif defined(HAVE_LIBGNUTLS)
#include "tls_gnutls.h"
#elif defined(HAVE_LIBWOLFSSL)
#include "tls_wolfssl.h"
#else
#include "tls_none.h"
#endif

typedef enum tls_session_handshake_status
{
  TLS_HANDSHAKE_DONE,
  TLS_HANDSHAKE_WANT_READ,
  TLS_HANDSHAKE_WANT_WRITE,
  TLS_HANDSHAKE_ERROR
} tls_handshake_status_t;

extern void tls_session_close_notify(struct tls_session *);
extern void tls_session_deinit(struct tls_session *);
extern bool tls_session_get_cipher(const struct tls_session *, char *, size_t);
extern bool tls_session_get_peer_certificate_fingerprint(const struct tls_session *, char *, size_t);
extern bool tls_session_init(struct tls_session *, int, tls_role_t);
extern ssize_t tls_session_read(struct tls_session *, char *, size_t, bool *);
extern ssize_t tls_session_write(struct tls_session *, const char *, size_t, bool *);
extern tls_handshake_status_t tls_session_handshake(struct tls_session *, const char **);
#endif  /* INCLUDED_tls_internal_h */
