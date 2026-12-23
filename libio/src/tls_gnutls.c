/*
 * SPDX-FileCopyrightText: 2015 Attila Molnar <attilamolnar@hush.com>
 * SPDX-FileCopyrightText: 2015 Adam <Adam@anope.org>
 * SPDX-FileCopyrightText: 2015-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file tls_gnutls.c
 * \brief Includes all GnuTLS-specific TLS functions
 */

#include "config.h"

#ifdef HAVE_LIBGNUTLS
#include "tls_internal.h"

#include <errno.h>
#include <stdio.h>
#include <gnutls/x509.h>

#include "io_hex.h"
#include "io_string.h"
#include "log.h"
#include "memory.h"

struct tls_context
{
  gnutls_certificate_credentials_t x509_cred;
  gnutls_priority_t priorities;
  unsigned int ref_count;
};

static const char tls_priority_overrides[] =
  "-VERS-SSL3.0:"
  "-VERS-TLS1.0:"
  "-VERS-TLS1.1:"
  "%SERVER_PRECEDENCE";

static struct tls_context *tls_ctx;

static void
_tls_context_free(struct tls_context *context)
{
  if (context->priorities)
    gnutls_priority_deinit(context->priorities);
  if (context->x509_cred)
    gnutls_certificate_free_credentials(context->x509_cred);

  io_free(context);
}

static void
_tls_context_ref(struct tls_context *context)
{
  ++context->ref_count;
}

static void
_tls_context_unref(struct tls_context *context)
{
  if (--context->ref_count == 0)
    _tls_context_free(context);
}

bool
tls_is_supported(void)
{
  return true;
}

bool
tls_is_configured(void)
{
  return tls_ctx != NULL;
}

void
tls_clear_config(void)
{
  struct tls_context *const context = tls_ctx;

  tls_ctx = NULL;

  if (context)
    _tls_context_unref(context);
}

void
tls_library_init(void)
{
}

static void
_tls_report_error(const char *operation, int error)
{
  log_write(LOG_TYPE_IRCD, "GnuTLS error: %s: %s", operation, gnutls_strerror(error));
}

static struct tls_context *
_tls_context_new(void)
{
  struct tls_context *const context = io_calloc(sizeof(*context));
  _tls_context_ref(context);

  int ret = gnutls_certificate_allocate_credentials(&context->x509_cred);
  if (ret != GNUTLS_E_SUCCESS)
  {
    _tls_report_error("Could not allocate certificate credentials", ret);
    goto fail;
  }

  ret = gnutls_priority_init2(&context->priorities, tls_priority_overrides, NULL, GNUTLS_PRIORITY_INIT_DEF_APPEND);
  if (ret != GNUTLS_E_SUCCESS)
  {
    _tls_report_error("Could not initialize TLS priorities", ret);
    goto fail;
  }

  return context;

fail:
  _tls_context_unref(context);
  return NULL;
}

static bool
_tls_context_load_credentials(struct tls_context *context, const tls_config_t *config)
{
  const int ret =
    gnutls_certificate_set_x509_key_file(context->x509_cred,
                                         config->certificate_file,
                                         config->private_key_file, GNUTLS_X509_FMT_PEM);
  if (ret != GNUTLS_E_SUCCESS)
  {
    _tls_report_error("Could not load TLS certificate/private key", ret);
    return false;
  }

  return true;
}

bool
tls_configure(const tls_config_t *config)
{
  if (config == NULL || config->certificate_file == NULL || config->private_key_file == NULL)
    return false;

  struct tls_context *const context = _tls_context_new();
  if (context == NULL)
    return false;

  if (!_tls_context_load_credentials(context, config))
  {
    _tls_context_unref(context);
    return false;
  }

  struct tls_context *const old_context = tls_ctx;
  tls_ctx = context;

  if (old_context)
    _tls_context_unref(old_context);

  return true;
}

bool
tls_session_get_cipher(const struct tls_session *session, char *cipher, size_t cipher_size)
{
  if (cipher == NULL || cipher_size == 0)
    return false;

  cipher[0] = '\0';

  const gnutls_session_t handle = session->handle;
  if (handle == NULL)
    return false;

  const char *const version = gnutls_protocol_get_name(gnutls_protocol_get_version(handle));
  const char *const kx = gnutls_kx_get_name(gnutls_kx_get(handle));
  const char *const name = gnutls_cipher_get_name(gnutls_cipher_get(handle));
  const char *const mac = gnutls_mac_get_name(gnutls_mac_get(handle));
  if (string_is_empty(version) || string_is_empty(kx) || string_is_empty(name) || string_is_empty(mac))
    return false;

  const int written = snprintf(cipher, cipher_size, "%s-%s-%s-%s", version, kx, name, mac);
  if (written < 0 || (size_t)written >= cipher_size)
  {
    cipher[0] = '\0';
    return false;
  }

  return true;
}

tls_library_info_t
tls_library_get_info(void)
{
  return (tls_library_info_t)
  {
    .name = "GnuTLS",
    .runtime_version = gnutls_check_version(NULL),
    .compile_version = GNUTLS_VERSION
  };
}

void
tls_session_deinit(struct tls_session *session)
{
  if (session->handle == NULL)
    return;

  const gnutls_session_t handle = session->handle;
  struct tls_context *const context = session->context;

  session->handle = NULL;
  session->context = NULL;

  gnutls_deinit(handle);
  _tls_context_unref(context);
}

ssize_t
tls_session_read(struct tls_session *session, char *buf, size_t bufsize, bool *want_write)
{
  *want_write = false;

  errno = 0;

  const gnutls_session_t handle = session->handle;
  const ssize_t ret = gnutls_record_recv(handle, buf, bufsize);
  if (ret > 0)
    return ret;

  if (ret == 0)
  {
    errno = 0;
    return 0;
  }

  const int saved_errno = errno;

  switch (ret)
  {
    case GNUTLS_E_AGAIN:
    case GNUTLS_E_INTERRUPTED:
      *want_write = gnutls_record_get_direction(handle) != 0;
      errno = EWOULDBLOCK;
      return -1;
    case GNUTLS_E_PULL_ERROR:
    case GNUTLS_E_PUSH_ERROR:
      errno = saved_errno ? saved_errno : EIO;
      return -1;
    default:
      errno = EPROTO;
      return -1;
  }
}

ssize_t
tls_session_write(struct tls_session *session, const char *buf, size_t bufsize, bool *want_read)
{
  *want_read = false;

  errno = 0;

  const gnutls_session_t handle = session->handle;
  const ssize_t ret = gnutls_record_send(handle, buf, bufsize);
  if (ret > 0)
    return ret;

  if (ret == 0)
  {
    errno = EIO;
    return -1;
  }

  const int saved_errno = errno;

  switch (ret)
  {
    case GNUTLS_E_AGAIN:
    case GNUTLS_E_INTERRUPTED:
      *want_read = gnutls_record_get_direction(handle) == 0;
      errno = EWOULDBLOCK;
      return -1;
    case GNUTLS_E_PULL_ERROR:
    case GNUTLS_E_PUSH_ERROR:
      errno = saved_errno ? saved_errno : EIO;
      return -1;
    default:
      errno = EPROTO;
      return -1;
  }
}

void
tls_session_close_notify(struct tls_session *session)
{
  gnutls_bye(session->handle, GNUTLS_SHUT_WR);
}

bool
tls_session_init(struct tls_session *session, int fd, tls_role_t role)
{
  if (tls_ctx == NULL)
    return false;

  unsigned int flags;

  switch (role)
  {
    case TLS_ROLE_SERVER:
      flags = GNUTLS_SERVER | GNUTLS_NONBLOCK;
      break;
    case TLS_ROLE_CLIENT:
      flags = GNUTLS_CLIENT | GNUTLS_NONBLOCK;
      break;
    default:
      return false;
  }

  struct tls_context *const context = tls_ctx;
  _tls_context_ref(context);

  gnutls_session_t handle = NULL;
  int ret = gnutls_init(&handle, flags);
  if (ret != GNUTLS_E_SUCCESS)
  {
    _tls_context_unref(context);
    return false;
  }

  ret = gnutls_priority_set(handle, context->priorities);
  if (ret != GNUTLS_E_SUCCESS)
    goto fail;

  ret = gnutls_credentials_set(handle, GNUTLS_CRD_CERTIFICATE, context->x509_cred);
  if (ret != GNUTLS_E_SUCCESS)
    goto fail;

  gnutls_transport_set_int(handle, fd);

  if (role == TLS_ROLE_SERVER)
    gnutls_certificate_server_set_request(handle, GNUTLS_CERT_REQUEST);

  session->handle = handle;
  session->context = context;
  return true;

fail:
  gnutls_deinit(handle);
  _tls_context_unref(context);
  return false;
}

tls_handshake_status_t
tls_session_handshake(struct tls_session *session, const char **errstr)
{
  if (errstr)
    *errstr = NULL;

  const gnutls_session_t handle = session->handle;
  const int ret = gnutls_handshake(handle);
  if (ret == GNUTLS_E_SUCCESS)
    return TLS_HANDSHAKE_DONE;

  if (ret == GNUTLS_E_AGAIN || ret == GNUTLS_E_INTERRUPTED)
  {
    if (gnutls_record_get_direction(handle) == 0)
      return TLS_HANDSHAKE_WANT_READ;

    return TLS_HANDSHAKE_WANT_WRITE;
  }

  if (errstr)
  {
    if (ret == GNUTLS_E_WARNING_ALERT_RECEIVED || ret == GNUTLS_E_FATAL_ALERT_RECEIVED)
    {
      const gnutls_alert_description_t alert = gnutls_alert_get(handle);
      const char *const reason = gnutls_alert_get_name(alert);

      *errstr = reason ? reason : gnutls_strerror(ret);
    }
    else
      *errstr = gnutls_strerror(ret);
  }

  return TLS_HANDSHAKE_ERROR;
}

bool
tls_session_get_peer_certificate_fingerprint(const struct tls_session *session, char *fingerprint, size_t fingerprint_size)
{
  if (fingerprint == NULL || fingerprint_size == 0)
    return false;

  fingerprint[0] = '\0';

  if (fingerprint_size < TLS_CERTFP_STRING_SIZE || session->handle == NULL)
    return false;

  const gnutls_session_t handle = session->handle;
  if (gnutls_certificate_type_get2(handle, GNUTLS_CTYPE_PEERS) != GNUTLS_CRT_X509)
    return false;

  unsigned int cert_list_size = 0;
  const gnutls_datum_t *cert_list = gnutls_certificate_get_peers(handle, &cert_list_size);
  if (cert_list == NULL || cert_list_size == 0)
    return false;

  unsigned char digest[TLS_CERTFP_DIGEST_SIZE];
  size_t digest_len = sizeof(digest);
  if (gnutls_fingerprint(GNUTLS_DIG_SHA256, &cert_list[0], digest, &digest_len) != GNUTLS_E_SUCCESS)
    return false;

  return digest_len == sizeof(digest) &&
         io_bytes_to_hex(digest, sizeof(digest), fingerprint, fingerprint_size);
}
#endif  /* HAVE_LIBGNUTLS */
