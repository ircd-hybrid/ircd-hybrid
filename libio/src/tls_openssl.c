/*
 * SPDX-FileCopyrightText: 2015 Attila Molnar <attilamolnar@hush.com>
 * SPDX-FileCopyrightText: 2015 Adam <Adam@anope.org>
 * SPDX-FileCopyrightText: 2005-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file tls_openssl.c
 * \brief Includes all OpenSSL-specific TLS functions
 */

#include "config.h"

#ifdef HAVE_LIBCRYPTO
#include "tls_internal.h"

#include <errno.h>
#include <stdio.h>
#include <openssl/err.h>

#include "io_hex.h"
#include "io_string.h"
#include "log.h"
#include "memory.h"

struct tls_context
{
  SSL_CTX *server_ctx;
  SSL_CTX *client_ctx;
  unsigned int ref_count;
};

static struct tls_context *tls_ctx;

static void
_tls_context_free(struct tls_context *context)
{
  if (context->server_ctx)
    SSL_CTX_free(context->server_ctx);
  if (context->client_ctx)
    SSL_CTX_free(context->client_ctx);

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

/*
 * report_crypto_errors - Dump crypto error list to log
 */
static void
report_crypto_errors(void)
{
  unsigned long e;

  while ((e = ERR_get_error()))
    log_write(LOG_TYPE_IRCD, "SSL error: %s", ERR_error_string(e, 0));
}

static int
_tls_verify_accept_all_cb(int preverify_ok, X509_STORE_CTX *x509_ctx)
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
  struct tls_context *const context = tls_ctx;

  tls_ctx = NULL;

  if (context)
    _tls_context_unref(context);
}

static struct tls_context *
_tls_context_new(void)
{
  struct tls_context *const context = io_calloc(sizeof(*context));
  _tls_context_ref(context);

  ERR_clear_error();

  context->server_ctx = SSL_CTX_new(TLS_server_method());
  if (context->server_ctx == NULL)
    goto fail;

  if (SSL_CTX_set_min_proto_version(context->server_ctx, TLS1_2_VERSION) != 1)
    goto fail;

  SSL_CTX_set_options(context->server_ctx, SSL_OP_CIPHER_SERVER_PREFERENCE | SSL_OP_NO_TICKET);
  SSL_CTX_set_verify(context->server_ctx, SSL_VERIFY_PEER | SSL_VERIFY_CLIENT_ONCE, _tls_verify_accept_all_cb);
  SSL_CTX_set_session_cache_mode(context->server_ctx, SSL_SESS_CACHE_OFF);

  context->client_ctx = SSL_CTX_new(TLS_client_method());
  if (context->client_ctx == NULL)
    goto fail;

  if (SSL_CTX_set_min_proto_version(context->client_ctx, TLS1_2_VERSION) != 1)
    goto fail;

  SSL_CTX_set_options(context->client_ctx, SSL_OP_NO_TICKET);
  SSL_CTX_set_verify(context->client_ctx, SSL_VERIFY_PEER | SSL_VERIFY_CLIENT_ONCE, _tls_verify_accept_all_cb);
  SSL_CTX_set_session_cache_mode(context->client_ctx, SSL_SESS_CACHE_OFF);

  return context;

fail:
  report_crypto_errors();
  _tls_context_unref(context);
  return NULL;
}

static int
_tls_reject_passphrase_cb(char *buffer, int size, int writing, void *context)
{
  return -1;
}

static bool
_tls_context_load_credentials(SSL_CTX *context, const tls_config_t *config)
{
  ERR_clear_error();
  SSL_CTX_set_default_passwd_cb(context, _tls_reject_passphrase_cb);

  const bool loaded =
    SSL_CTX_use_certificate_chain_file(context, config->certificate_file) == 1 &&
    SSL_CTX_use_PrivateKey_file(context, config->private_key_file, SSL_FILETYPE_PEM) == 1 &&
    SSL_CTX_check_private_key(context) == 1;

  SSL_CTX_set_default_passwd_cb(context, NULL);

  if (!loaded)
    report_crypto_errors();

  return loaded;
}

bool
tls_configure(const tls_config_t *config)
{
  if (config == NULL || config->certificate_file == NULL || config->private_key_file == NULL)
    return false;

  struct tls_context *const context = _tls_context_new();
  if (context == NULL)
    return false;

  if (!_tls_context_load_credentials(context->server_ctx, config) ||
      !_tls_context_load_credentials(context->client_ctx, config))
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

void
tls_library_init(void)
{
}

bool
tls_session_get_cipher(const struct tls_session *session, char *cipher, size_t cipher_size)
{
  if (cipher == NULL || cipher_size == 0)
    return false;

  cipher[0] = '\0';

  const SSL *const handle = session->handle;
  if (handle == NULL)
    return false;

  const SSL_CIPHER *const current_cipher = SSL_get_current_cipher(handle);
  if (current_cipher == NULL)
    return false;

  const char *const version = SSL_get_version(handle);
  const char *const name = SSL_CIPHER_get_name(current_cipher);
  if (string_is_empty(version) || string_is_empty(name))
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
    .name = "OpenSSL",
    .runtime_version = OpenSSL_version(OPENSSL_VERSION),
    .compile_version = OPENSSL_VERSION_TEXT
  };
}

void
tls_session_deinit(struct tls_session *session)
{
  if (session->handle == NULL)
    return;

  SSL *const handle = session->handle;
  struct tls_context *const context = session->context;

  session->handle = NULL;
  session->context = NULL;

  SSL_free(handle);
  _tls_context_unref(context);
}

ssize_t
tls_session_read(struct tls_session *session, char *buf, size_t bufsize, bool *want_write)
{
  *want_write = false;

  ERR_clear_error();
  errno = 0;

  SSL *const handle = session->handle;
  size_t nread = 0;
  const int ret = SSL_read_ex(handle, buf, bufsize, &nread);
  if (ret == 1)
    return (ssize_t)nread;

  const int saved_errno = errno;

  switch (SSL_get_error(handle, ret))
  {
    case SSL_ERROR_WANT_READ:
      errno = EWOULDBLOCK;
      return -1;
    case SSL_ERROR_WANT_WRITE:
      *want_write = true;
      errno = EWOULDBLOCK;
      return -1;
    case SSL_ERROR_ZERO_RETURN:
      errno = 0;
      return 0;
    case SSL_ERROR_SYSCALL:
      errno = saved_errno ? saved_errno : EIO;
      return -1;
    case SSL_ERROR_SSL:
    default:
      errno = EPROTO;
      return -1;
  }
}

ssize_t
tls_session_write(struct tls_session *session, const char *buf, size_t bufsize, bool *want_read)
{
  *want_read = false;

  ERR_clear_error();
  errno = 0;

  SSL *const handle = session->handle;
  size_t nwritten = 0;
  const int ret = SSL_write_ex(handle, buf, bufsize, &nwritten);
  if (ret == 1)
    return (ssize_t)nwritten;

  const int saved_errno = errno;

  switch (SSL_get_error(handle, ret))
  {
    case SSL_ERROR_WANT_WRITE:
      errno = EWOULDBLOCK;
      return -1;
    case SSL_ERROR_WANT_READ:
      *want_read = true;
      errno = EWOULDBLOCK;
      return -1;
    case SSL_ERROR_ZERO_RETURN:
      errno = 0;
      return 0;
    case SSL_ERROR_SYSCALL:
      errno = saved_errno ? saved_errno : EIO;
      return -1;
    case SSL_ERROR_SSL:
    default:
      errno = EPROTO;
      return -1;
  }
}

void
tls_session_close_notify(struct tls_session *session)
{
  SSL *const handle = session->handle;
  SSL_set_shutdown(handle, SSL_RECEIVED_SHUTDOWN);

  if (SSL_shutdown(handle) == 0)
    SSL_shutdown(handle);
}

bool
tls_session_init(struct tls_session *session, int fd, tls_role_t role)
{
  if (tls_ctx == NULL)
    return false;

  struct tls_context *const context = tls_ctx;

  SSL_CTX *ctx;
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

  SSL *const handle = SSL_new(ctx);
  if (handle == NULL)
    goto fail;

  if (role == TLS_ROLE_SERVER)
    SSL_set_accept_state(handle);
  else
    SSL_set_connect_state(handle);

  if (SSL_set_fd(handle, fd) != 1)
    goto fail;

  session->handle = handle;
  session->context = context;
  return true;

fail:
  if (handle)
    SSL_free(handle);

  _tls_context_unref(context);
  return false;
}

tls_handshake_status_t
tls_session_handshake(struct tls_session *session, const char **errstr)
{
  if (errstr)
    *errstr = NULL;

  ERR_clear_error();

  SSL *const handle = session->handle;
  const int ret = SSL_do_handshake(handle);
  if (ret == 1)
    return TLS_HANDSHAKE_DONE;

  switch (SSL_get_error(handle, ret))
  {
    case SSL_ERROR_WANT_READ:
      return TLS_HANDSHAKE_WANT_READ;
    case SSL_ERROR_WANT_WRITE:
      return TLS_HANDSHAKE_WANT_WRITE;
    case SSL_ERROR_ZERO_RETURN:
      if (errstr)
        *errstr = "TLS connection closed during handshake";
      break;
    case SSL_ERROR_SYSCALL:
      if (errstr)
        *errstr = "System I/O error during TLS handshake";
      break;
    case SSL_ERROR_SSL:
      if (errstr)
      {
        const unsigned long code = ERR_peek_last_error();
        const char *const reason = code ? ERR_reason_error_string(code) : NULL;

        *errstr = reason ? reason : "TLS protocol error during handshake";
      }
      break;
    default:
      if (errstr)
        *errstr = "TLS handshake failed";
      break;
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

  const SSL *const handle = session->handle;

  const X509 *cert = SSL_get0_peer_certificate(handle);
  if (cert == NULL)
    return false;

  unsigned char digest[TLS_CERTFP_DIGEST_SIZE];
  unsigned int digest_len;
  if (X509_digest(cert, EVP_sha256(), digest, &digest_len) != 1)
  {
    ERR_clear_error();
    return false;
  }

  return digest_len == sizeof(digest) &&
         io_bytes_to_hex(digest, sizeof(digest), fingerprint, fingerprint_size);
}
#endif  /* HAVE_LIBCRYPTO */
