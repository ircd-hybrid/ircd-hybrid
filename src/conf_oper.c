/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include <assert.h>
#include <string.h>
#include <unistd.h>

#include "io_string.h"
#include "log.h"
#include "memory.h"

#include "client.h"
#include "conf_class.h"
#include "conf_oper.h"
#include "send.h"
#include "user_mode.h"

enum
{
  OPER_PRIV_FLAGS_MASK = OPER_FLAG_ADMIN | OPER_FLAG_CLOSE | OPER_FLAG_CONNECT |
                         OPER_FLAG_CONNECT_REMOTE | OPER_FLAG_DIE | OPER_FLAG_DLINE |
                         OPER_FLAG_GLOBOPS | OPER_FLAG_JOIN_RESV | OPER_FLAG_KILL |
                         OPER_FLAG_KILL_REMOTE | OPER_FLAG_KLINE | OPER_FLAG_LOCOPS |
                         OPER_FLAG_MODULE | OPER_FLAG_NICK_RESV | OPER_FLAG_REHASH |
                         OPER_FLAG_REHASH_REMOTE | OPER_FLAG_REMOTEBAN | OPER_FLAG_RESTART |
                         OPER_FLAG_RESV | OPER_FLAG_SQUIT | OPER_FLAG_SQUIT_REMOTE |
                         OPER_FLAG_UNDLINE | OPER_FLAG_UNKLINE | OPER_FLAG_UNRESV |
                         OPER_FLAG_UNXLINE | OPER_FLAG_XLINE | OPER_FLAG_MESSAGE_MASS |
                         OPER_FLAG_BYPASS_INPUT_FLOOD,
};

struct oper_config
{
  struct OperItem *item;
  char *class_name;
};

static list_t operator_items;

static bool
_oper_match_password(const struct OperItem *oper, const char *password)
{
  if (string_is_empty(password) || string_is_empty(oper->password))
    return false;

  const char *encr;
  if (oper->flags & OPER_CONF_FLAG_ENCRYPTED_PASSWORD)
    encr = crypt(password, oper->password);
  else
    encr = password;

  return encr && strcmp(encr, oper->password) == 0;
}

static void
_oper_free(struct OperItem *oper)
{
  if (oper->password)
    io_memzero(oper->password, strlen(oper->password));

  io_free(oper->name);
  io_free(oper->user);
  io_free(oper->host);
  io_free(oper->password);
  io_free(oper->tls_cert_fingerprint);
  io_free(oper->whois_text);
  io_free(oper->modes);
  io_free(oper);
}

void
oper_free_all(void)
{
  list_node_t *node;
  while ((node = list_pop_head(&operator_items)))
  {
    struct OperItem *const oper = node->data;
    class_config_decref(oper->klass);
    _oper_free(oper);
  }
}

static void
_oper_assign_class(struct OperItem *oper, const char *class_name)
{
  assert(oper->klass == NULL);
  assert(class_default);

  if (!string_is_empty(class_name))
    oper->klass = class_find(class_name, true);

  if (oper->klass == NULL)
  {
    oper->klass = class_default;

    sendto_clients(USER_MODE_SERVNOTICE, SEND_RECIPIENT_ADMIN, SEND_TYPE_NOTICE,
                   "Warning: Class '%s' not found for operator block '%s'. Defaulting to class '%s'.",
                   string_or_default(class_name, "<not specified>"), oper->name, oper->klass->name);
    log_write(LOG_TYPE_IRCD, "Class '%s' not found for operator block '%s'. Defaulting to class '%s'.",
              string_or_default(class_name, "<not specified>"), oper->name, oper->klass->name);
  }
}

struct oper_spec
oper_spec_defaults(void)
{
  return (struct oper_spec)
  {
    .flags = OPER_CONF_FLAG_ENCRYPTED_PASSWORD,
  };
}

struct oper_config *
oper_prepare(const struct oper_spec *spec)
{
  if (spec == NULL || string_is_empty(spec->name) ||
      string_is_empty(spec->user) || string_is_empty(spec->host) ||
      string_is_empty(spec->password))
    return NULL;

  if (spec->flags & ~(OPER_CONF_FLAG_REQUIRE_TLS | OPER_CONF_FLAG_EXEMPT_LIMITS |
                      OPER_CONF_FLAG_ENCRYPTED_PASSWORD) ||
      (spec->oper_privs & ~OPER_PRIV_FLAGS_MASK))
    return NULL;

  struct OperItem *const oper = io_calloc(sizeof(*oper));
  oper->name = io_strdup(spec->name);
  oper->user = io_strdup(spec->user);
  oper->host = io_strdup(spec->host);
  oper->password = io_strdup(spec->password);

  if (!string_is_empty(spec->tls_cert_fingerprint))
    oper->tls_cert_fingerprint = io_strdup(spec->tls_cert_fingerprint);
  if (!string_is_empty(spec->whois_text))
    oper->whois_text = io_strdup(spec->whois_text);
  if (!string_is_empty(spec->modes))
    oper->modes = io_strdup(spec->modes);

  oper->flags = spec->flags;
  oper->oper_privs = spec->oper_privs;
  address_parse_prefix(oper->host, &oper->addr, &oper->bits);

  struct oper_config *const config = io_calloc(sizeof(*config));
  config->item = oper;
  if (!string_is_empty(spec->class_name))
    config->class_name = io_strdup(spec->class_name);

  return config;
}

void
oper_discard(struct oper_config *config)
{
  assert(config);

  if (config->item)
    _oper_free(config->item);
  io_free(config->class_name);
  io_free(config);
}

void
oper_activate(struct oper_config *config)
{
  assert(config && config->item);

  struct OperItem *const oper = config->item;
  _oper_assign_class(oper, config->class_name);
  class_config_incref(oper->klass);
  list_add_tail(oper, &oper->node, &operator_items);

  config->item = NULL;
  oper_discard(config);
}

bool
oper_add(const struct oper_spec *spec)
{
  struct oper_config *const config = oper_prepare(spec);
  if (config == NULL)
    return false;

  oper_activate(config);
  return true;
}

oper_auth_result_t
oper_authenticate(const struct Client *client, const char *oper_name, const char *password, const struct OperItem **oper_out)
{
  assert(oper_out);

  *oper_out = NULL;
  oper_auth_result_t result = OPER_AUTH_FAIL_NAME;

  list_node_t *node;
  LIST_FOREACH(node, operator_items.head)
  {
    const struct OperItem *const oper = node->data;
    if (io_strcasecmp(oper->name, oper_name))
      continue;

    bool mask_matches = match(oper->user, client->username) == 0;
    if (mask_matches)
    {
      if (address_is_ipv4(&oper->addr) ||
          address_is_ipv6(&oper->addr))
        mask_matches = address_match_prefix(&client->addr, &oper->addr, oper->bits);
      else
        mask_matches =
          match(oper->host, client->realhost) == 0 ||
          match(oper->host, client->sockhost) == 0 || match(oper->host, client->host) == 0;
    }

    if (!mask_matches)
    {
      if (result < OPER_AUTH_FAIL_HOST)
        result = OPER_AUTH_FAIL_HOST;
      continue;
    }

    if ((oper->flags & OPER_CONF_FLAG_REQUIRE_TLS) && !client_has_tls(client))
    {
      if (result < OPER_AUTH_FAIL_TLS)
        result = OPER_AUTH_FAIL_TLS;
      continue;
    }

    if (!string_is_empty(oper->tls_cert_fingerprint) &&
        (string_is_empty(client->tls_certfp) || io_strcasecmp(client->tls_certfp, oper->tls_cert_fingerprint)))
    {
      if (result < OPER_AUTH_FAIL_CERTFP)
        result = OPER_AUTH_FAIL_CERTFP;
      continue;
    }

    if (!_oper_match_password(oper, password))
    {
      if (result < OPER_AUTH_FAIL_PASSWORD)
        result = OPER_AUTH_FAIL_PASSWORD;
      continue;
    }

    *oper_out = oper;
    return OPER_AUTH_SUCCESS;
  }

  return result;
}

const char *
oper_auth_result_to_string(oper_auth_result_t result)
{
  switch (result)
  {
    case OPER_AUTH_SUCCESS:          return "Success";
    case OPER_AUTH_FAIL_NAME:        return "No configured operator block";
    case OPER_AUTH_FAIL_HOST:        return "Host/ident/IP mismatch";
    case OPER_AUTH_FAIL_PASSWORD:    return "Invalid password";
    case OPER_AUTH_FAIL_TLS:         return "TLS connection required";
    case OPER_AUTH_FAIL_CERTFP:      return "Invalid TLS certificate fingerprint";
    case OPER_AUTH_FAIL_CLASS_FULL:  return "Operator class limit reached";
  }

  return "Unknown authentication result";
}

const list_t *
oper_get_list(void)
{
  return &operator_items;
}
