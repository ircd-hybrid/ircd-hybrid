/*
 * SPDX-FileCopyrightText: 2015 Attila Molnar <attilamolnar@hush.com>
 * SPDX-FileCopyrightText: 2015 Adam <Adam@anope.org>
 * SPDX-FileCopyrightText: 2005-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file tls_wolfssl.c
 * \brief Includes all wolfSSL-specific TLS functions
 */

#include "config.h"

#ifdef HAVE_LIBWOLFSSL
#include "tls_internal.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wolfssl/version.h>
#include <wolfssl/openssl/evp.h>
#include <wolfssl/wolfcrypt/sha256.h>

#include "io_hex.h"
#include "io_string.h"
#include "log.h"
#include "memory.h"

struct tls_context
{
  WOLFSSL_CTX *server_ctx;
  WOLFSSL_CTX *client_ctx;
  unsigned int ref_count;
};

static tls_context_t tls_ctx;

static void
_tls_context_free(tls_context_t context)
{
  if (context->server_ctx)
    wolfSSL_CTX_free(context->server_ctx);
  if (context->client_ctx)
    wolfSSL_CTX_free(context->client_ctx);

  io_free(context);
}

static void
_tls_context_ref(tls_context_t context)
{
  ++context->ref_count;
}

static void
_tls_context_unref(tls_context_t context)
{
  if (--context->ref_count == 0)
    _tls_context_free(context);
}

/*
 * report_crypto_errors - Dump crypto error list to log
 */
static void
report_crypto_errors(void)
{
  unsigned long e;

  while ((e = wolfSSL_ERR_get_error()))
    log_write(LOG_TYPE_IRCD, "SSL error: %s", wolfSSL_ERR_error_string(e, 0));
}

static int
_tls_verify_accept_all_cb(int preverify_ok, WOLFSSL_X509_STORE_CTX *x509_ctx)
{
  return 1;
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
  tls_context_t context = tls_ctx;

  tls_ctx = NULL;

  if (context)
    _tls_context_unref(context);
}

static tls_context_t
_tls_context_new(void)
{
  tls_context_t context = io_calloc(sizeof(*context));
  _tls_context_ref(context);

  wolfSSL_ERR_clear_error();

  context->server_ctx = wolfSSL_CTX_new(wolfTLS_server_method());
  if (context->server_ctx == NULL)
    goto fail;

  if (wolfSSL_CTX_SetMinVersion(context->server_ctx, WOLFSSL_TLSV1_2) != WOLFSSL_SUCCESS)
    goto fail;

  wolfSSL_CTX_set_session_cache_mode(context->server_ctx, WOLFSSL_SESS_CACHE_OFF);
  wolfSSL_CTX_set_verify(context->server_ctx, WOLFSSL_VERIFY_PEER | WOLFSSL_VERIFY_CLIENT_ONCE, _tls_verify_accept_all_cb);

  context->client_ctx = wolfSSL_CTX_new(wolfTLS_client_method());
  if (context->client_ctx == NULL)
    goto fail;

  if (wolfSSL_CTX_SetMinVersion(context->client_ctx, WOLFSSL_TLSV1_2) != WOLFSSL_SUCCESS)
    goto fail;

  wolfSSL_CTX_set_session_cache_mode(context->client_ctx, WOLFSSL_SESS_CACHE_OFF);
  wolfSSL_CTX_set_verify(context->client_ctx, WOLFSSL_VERIFY_PEER | WOLFSSL_VERIFY_CLIENT_ONCE, _tls_verify_accept_all_cb);

  return context;

fail:
  report_crypto_errors();
  _tls_context_unref(context);
  return NULL;
}

static bool
_tls_context_load_credentials(tls_context_t context, const tls_config_t *config)
{
  wolfSSL_ERR_clear_error();

  if (wolfSSL_CTX_use_certificate_chain_file(context->server_ctx, config->certificate_file) != WOLFSSL_SUCCESS ||
      wolfSSL_CTX_use_certificate_chain_file(context->client_ctx, config->certificate_file) != WOLFSSL_SUCCESS)
  {
    report_crypto_errors();
    return false;
  }

  if (wolfSSL_CTX_use_PrivateKey_file(context->server_ctx, config->private_key_file, WOLFSSL_FILETYPE_PEM) != WOLFSSL_SUCCESS ||
      wolfSSL_CTX_use_PrivateKey_file(context->client_ctx, config->private_key_file, WOLFSSL_FILETYPE_PEM) != WOLFSSL_SUCCESS)
  {
    report_crypto_errors();
    return false;
  }

  if (wolfSSL_CTX_check_private_key(context->server_ctx) != WOLFSSL_SUCCESS ||
      wolfSSL_CTX_check_private_key(context->client_ctx) != WOLFSSL_SUCCESS)
  {
    report_crypto_errors();
    return false;
  }

  return true;
}

bool
tls_configure(const tls_config_t *config)
{
  if (config == NULL || config->certificate_file == NULL || config->private_key_file == NULL)
    return false;

  tls_context_t context = _tls_context_new();
  if (context == NULL)
    return false;

  if (!_tls_context_load_credentials(context, config))
  {
    _tls_context_unref(context);
    return false;
  }

  tls_context_t old_context = tls_ctx;
  tls_ctx = context;

  if (old_context)
    _tls_context_unref(old_context);

  return true;
}

void
tls_library_init(void)
{
  if (wolfSSL_Init() != WOLFSSL_SUCCESS)
    exit(EXIT_FAILURE);
}

bool
tls_session_get_cipher(const tls_data_t *tls_data, char *cipher, size_t cipher_size)
{
  if (cipher == NULL || cipher_size == 0)
    return false;

  cipher[0] = '\0';

  WOLFSSL *const ssl = tls_data->session;
  if (ssl == NULL)
    return false;

  const char *const version = wolfSSL_get_version(ssl);
  const char *const name = wolfSSL_get_cipher(ssl);
  if (string_is_empty(version) || string_is_empty(name) || strcmp(name, "None") == 0)
    return false;

  const int written = snprintf(cipher, cipher_size, "%s-%s", version, name);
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
    .name = "wolfSSL",
    .runtime_version = wolfSSL_lib_version(),
    .compile_version = LIBWOLFSSL_VERSION_STRING
  };
}

void
tls_session_deinit(tls_data_t *tls_data)
{
  if (tls_data->session == NULL)
    return;

  WOLFSSL *session = tls_data->session;
  tls_context_t context = tls_data->context;

  tls_data->session = NULL;
  tls_data->context = NULL;

  wolfSSL_free(session);
  _tls_context_unref(context);
}

ssize_t
tls_session_read(tls_data_t *tls_data, char *buf, size_t bufsize, bool *want_write)
{
  *want_write = false;

  WOLFSSL *ssl = tls_data->session;
  const int size = bufsize > INT_MAX ? INT_MAX : (int)bufsize;

  errno = 0;

  /* TODO: Use wolfSSL_read_ex() once wolfSSL >= 5.8.0 is required. */
  const int ret = wolfSSL_read(ssl, buf, size);
  if (ret > 0)
    return ret;

  const int saved_errno = errno;

  switch (wolfSSL_get_error(ssl, ret))
  {
    case WOLFSSL_ERROR_WANT_READ:
      errno = EWOULDBLOCK;
      return -1;
    case WOLFSSL_ERROR_WANT_WRITE:
      *want_write = true;
      errno = EWOULDBLOCK;
      return -1;
    case WOLFSSL_ERROR_ZERO_RETURN:
      errno = 0;
      return 0;
    case WOLFSSL_ERROR_SYSCALL:
      errno = saved_errno ? saved_errno : EIO;
      return -1;
    default:
      errno = EPROTO;
      return -1;
  }
}

ssize_t
tls_session_write(tls_data_t *tls_data, const char *buf, size_t bufsize, bool *want_read)
{
  *want_read = false;

  WOLFSSL *ssl = tls_data->session;
  const int size = bufsize > INT_MAX ? INT_MAX : (int)bufsize;

  errno = 0;

  /* TODO: Use wolfSSL_write_ex() once wolfSSL >= 5.8.0 is required. */
  const int ret = wolfSSL_write(ssl, buf, size);
  if (ret > 0)
    return ret;

  const int saved_errno = errno;

  switch (wolfSSL_get_error(ssl, ret))
  {
    case WOLFSSL_ERROR_WANT_WRITE:
      errno = EWOULDBLOCK;
      return -1;
    case WOLFSSL_ERROR_WANT_READ:
      *want_read = true;
      errno = EWOULDBLOCK;
      return -1;
    case WOLFSSL_ERROR_ZERO_RETURN:
      errno = 0;
      return 0;
    case WOLFSSL_ERROR_SYSCALL:
      errno = saved_errno ? saved_errno : EIO;
      return -1;
    default:
      errno = EPROTO;
      return -1;
  }
}

void
tls_session_close_notify(tls_data_t *tls_data)
{
  WOLFSSL *ssl = tls_data->session;

  int ret = wolfSSL_shutdown(ssl);
  if (ret == WOLFSSL_SHUTDOWN_NOT_DONE)
    wolfSSL_shutdown(ssl);
}

bool
tls_session_init(tls_data_t *tls_data, int fd, tls_role_t role)
{
  if (tls_ctx == NULL)
    return false;

  tls_context_t context = tls_ctx;

  WOLFSSL_CTX *ctx;
  switch (role)
  {
    case TLS_ROLE_SERVER:
      ctx = context->server_ctx;
      break;
    case TLS_ROLE_CLIENT:
      ctx = context->client_ctx;
      break;
    default:
      return false;
  }

  _tls_context_ref(context);

  WOLFSSL *session = wolfSSL_new(ctx);
  if (session == NULL)
    goto fail;

  if (role == TLS_ROLE_SERVER)
    wolfSSL_set_accept_state(session);
  else
    wolfSSL_set_connect_state(session);

  if (wolfSSL_set_fd(session, fd) != WOLFSSL_SUCCESS)
    goto fail;

  tls_data->session = session;
  tls_data->context = context;
  return true;

fail:
  if (session)
    wolfSSL_free(session);

  _tls_context_unref(context);
  return false;
}

tls_handshake_status_t
tls_session_handshake(tls_data_t *tls_data, const char **errstr)
{
  if (errstr)
    *errstr = NULL;

  WOLFSSL *ssl = tls_data->session;
  const int ret = wolfSSL_negotiate(ssl);
  if (ret == WOLFSSL_SUCCESS)
    return TLS_HANDSHAKE_DONE;

  const int error = wolfSSL_get_error(ssl, ret);
  switch (error)
  {
    case WOLFSSL_ERROR_WANT_READ:
      return TLS_HANDSHAKE_WANT_READ;
    case WOLFSSL_ERROR_WANT_WRITE:
      return TLS_HANDSHAKE_WANT_WRITE;
    case WOLFSSL_ERROR_ZERO_RETURN:
      if (errstr)
        *errstr = "TLS connection closed during handshake";
      break;
    case WOLFSSL_ERROR_SYSCALL:
      if (errstr)
        *errstr = "System I/O error during TLS handshake";
      break;
    default:
      if (errstr)
      {
        const char *const reason = wolfSSL_ERR_reason_error_string((unsigned long)error);
        *errstr = reason ? reason : "TLS handshake failed";
      }

      break;
  }

  return TLS_HANDSHAKE_ERROR;
}

bool
tls_session_get_peer_certificate_fingerprint(const tls_data_t *tls_data, char *fingerprint, size_t fingerprint_size)
{
  if (fingerprint == NULL || fingerprint_size == 0)
    return false;

  fingerprint[0] = '\0';

  if (fingerprint_size < TLS_CERTFP_STRING_SIZE || tls_data->session == NULL)
    return false;

  WOLFSSL *const ssl = tls_data->session;

  WOLFSSL_X509 *cert = wolfSSL_get_peer_certificate(ssl);
  if (cert == NULL)
    return false;

  int der_len;
  const unsigned char *const der = wolfSSL_X509_get_der(cert, &der_len);
  unsigned char digest[TLS_CERTFP_DIGEST_SIZE];
  const bool hashed = der != NULL && der_len > 0 && wc_Sha256Hash(der, (word32)der_len, digest) == 0;

  wolfSSL_X509_free(cert);

  return hashed && io_bytes_to_hex(digest, sizeof(digest), fingerprint, fingerprint_size);
}
#endif  /* HAVE_LIBWOLFSSL */
