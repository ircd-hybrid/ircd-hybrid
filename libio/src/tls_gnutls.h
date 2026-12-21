/*
 * SPDX-FileCopyrightText: 2015 Attila Molnar <attilamolnar@hush.com>
 * SPDX-FileCopyrightText: 2015 Adam <Adam@anope.org>
 * SPDX-FileCopyrightText: 2015-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file tls_gnutls.h
 * \brief GnuTLS-specific TLS types
 */

#ifndef INCLUDED_tls_gnutls_h
#define INCLUDED_tls_gnutls_h

#include <gnutls/gnutls.h>

typedef struct tls_context *tls_context_t;

typedef struct
{
  gnutls_session_t session;
  tls_context_t context;
} tls_data_t;
#endif  /* INCLUDED_tls_gnutls_h */
