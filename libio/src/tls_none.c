/*
 * SPDX-FileCopyrightText: 2015 Attila Molnar <attilamolnar@hush.com>
 * SPDX-FileCopyrightText: 2015 Adam <Adam@anope.org>
 * SPDX-FileCopyrightText: 2015-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file tls_none.c
 * \brief Dummy file for no TLS support
 */

#include "config.h"

#if !defined(HAVE_LIBCRYPTO) && !defined(HAVE_LIBGNUTLS) && !defined(HAVE_LIBWOLFSSL)
#include "tls_internal.h"

bool
tls_is_supported(void)
{
  return false;
}

bool
tls_is_configured(void)
{
  return false;
}

void
tls_library_init(void)
{
}

bool
tls_configure(const tls_config_t *config)
{
  return false;
}

void
tls_clear_config(void)
{
}

bool
tls_session_get_cipher(const tls_data_t *tls_data, char *cipher, size_t cipher_size)
{
  if (cipher && cipher_size > 0)
    cipher[0] = '\0';

  return false;
}

tls_library_info_t
tls_library_get_info(void)
{
  return (tls_library_info_t){ 0 };
}

void
tls_session_deinit(tls_data_t *tls_data)
{
}

ssize_t
tls_session_read(tls_data_t *tls_data, char *buf, size_t bufsize, bool *want_write)
{
  *want_write = false;
  return -1;
}

ssize_t
tls_session_write(tls_data_t *tls_data, const char *buf, size_t bufsize, bool *want_read)
{
  *want_read = false;
  return -1;
}

void
tls_session_close_notify(tls_data_t *tls_data)
{
}

bool
tls_session_init(tls_data_t *tls_data, int fd, tls_role_t role)
{
  return false;
}

tls_handshake_status_t
tls_session_handshake(tls_data_t *tls_data, const char **errstr)
{
  if (errstr)
    *errstr = NULL;

  return TLS_HANDSHAKE_ERROR;
}

bool
tls_session_get_peer_certificate_fingerprint(const tls_data_t *tls_data, char *fingerprint, size_t fingerprint_size)
{
  if (fingerprint && fingerprint_size > 0)
    fingerprint[0] = '\0';

  return false;
}
#endif
