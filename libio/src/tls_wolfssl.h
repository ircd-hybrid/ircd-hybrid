/*
 * SPDX-FileCopyrightText: 2015 Attila Molnar <attilamolnar@hush.com>
 * SPDX-FileCopyrightText: 2015 Adam <Adam@anope.org>
 * SPDX-FileCopyrightText: 2015-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file tls_wolfssl.h
 * \brief wolfSSL-specific TLS types
 */

#ifndef INCLUDED_tls_wolfssl_h
#define INCLUDED_tls_wolfssl_h

#include <wolfssl/options.h>
#include <wolfssl/ssl.h>

struct tls_context;

struct tls_session
{
  WOLFSSL *handle;
  struct tls_context *context;
};
#endif  /* INCLUDED_tls_wolfssl_h */
