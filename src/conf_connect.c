/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>

#include "io_string.h"
#include "log.h"
#include "memory.h"
#include "resolver.h"

#include "client.h"
#include "conf_class.h"
#include "conf_connect.h"
#include "ircd_defs.h"
#include "send.h"
#include "server.h"
#include "user.h"
#include "user_mode.h"

struct connect_config
{
  struct ConnectItem *item;
  char *class_name;
};

static list_t connect_items;
static list_node_t *autoconnect_cursor;

static bool
_connect_matches_selection(const struct ConnectItem *connect, connect_selection_t selection)
{
  switch (selection)
  {
    case CONNECT_SELECT_CONFIGURED:
      return connect->active;
    case CONNECT_SELECT_RETAINED:
      return !connect->active;
    case CONNECT_SELECT_ALL:
      return true;
  }

  assert(false);
  return false;
}

static void
_connect_assign_class(struct ConnectItem *connect, const char *class_name)
{
  assert(connect->klass == NULL);
  assert(class_default);

  if (!string_is_empty(class_name))
    connect->klass = class_find(class_name, true);

  if (connect->klass == NULL)
  {
    connect->klass = class_default;

    sendto_clients(USER_MODE_SERVNOTICE, SEND_RECIPIENT_ADMIN, SEND_TYPE_NOTICE,
                   "Warning: Class '%s' not found for connect block '%s'. Defaulting to class '%s'.",
                   string_or_default(class_name, "<not specified>"), connect->name, connect->klass->name);
    log_write(LOG_TYPE_IRCD, "Class '%s' not found for connect block '%s'. Defaulting to class '%s'.",
              string_or_default(class_name, "<not specified>"), connect->name, connect->klass->name);
  }
}

void
connect_mark_all_inactive(void)
{
  autoconnect_cursor = NULL;

  list_node_t *node;
  LIST_FOREACH(node, connect_items.head)
  {
    struct ConnectItem *const connect = node->data;
    connect->active = false;
  }
}

static void
_connect_clear_mask_list(list_t *list)
{
  assert(list);

  list_node_t *node;
  while ((node = list_pop_head(list)))
  {
    assert(node->data);

    io_free(node->data);
    list_free_node(node);
  }
}

static void
_connect_free(struct ConnectItem *connect)
{
  assert(connect);
  assert(connect->active == false);
  assert(connect->ref_count == 0);

  if (connect->accept_password)
    io_memzero(connect->accept_password, strlen(connect->accept_password));
  if (connect->send_password)
    io_memzero(connect->send_password, strlen(connect->send_password));

  _connect_clear_mask_list(&connect->hub_masks);
  _connect_clear_mask_list(&connect->leaf_masks);

  io_free(connect->name);
  io_free(connect->host);
  io_free(connect->accept_password);
  io_free(connect->send_password);
  io_free(connect->tls_cert_fingerprint);
  io_free(connect);
}

static void
_connect_destroy(struct ConnectItem *connect)
{
  assert(connect);
  assert(connect->active == false);
  assert(connect->ref_count == 0);

  if (autoconnect_cursor == &connect->node)
    autoconnect_cursor = connect->node.next;

  list_remove(&connect->node, &connect_items);

  if (autoconnect_cursor == NULL)
    autoconnect_cursor = connect_items.head;

  if (connect->dns_pending)
    resolver_cancel_by_context(connect);

  class_config_decref(connect->klass);
  _connect_free(connect);
}

void
connect_sweep_inactive(void)
{
  list_node_t *node, *node_next;
  LIST_FOREACH_SAFE(node, node_next, connect_items.head)
  {
    struct ConnectItem *const connect = node->data;
    if (connect->active == false && connect->ref_count == 0)
      _connect_destroy(connect);
  }
}

static void
_connect_dns_callback(void *callback_ctx, const struct io_addr *addresses, size_t address_count)
{
  struct ConnectItem *const connect = callback_ctx;
  assert(connect);
  assert(connect->dns_pending);

  connect->dns_pending = false;

  if (addresses == NULL || address_count == 0)
  {
    assert(addresses == NULL && address_count == 0);

    address_clear(&connect->remote_addr);
    connect->dns_failed = true;
    return;
  }

  assert(address_get_family(&addresses[0]) == connect->address_family);

  /* A connect block maintains a single resolved destination address. */
  address_copy(&connect->remote_addr, &addresses[0]);
  connect->dns_failed = false;
}

static void
_connect_start_dns(struct ConnectItem *connect)
{
  assert(connect);
  assert(connect->address_family == AF_INET || connect->address_family == AF_INET6);
  assert(!string_is_empty(connect->host));
  assert(connect->active && !connect->dns_pending);

  if (connect->host_is_numeric)
    return;

  connect->dns_pending = true;
  connect->dns_failed = false;

  if (!resolver_lookup_name(_connect_dns_callback, connect, connect->host, connect->address_family))
  {
    connect->dns_pending = false;
    connect->dns_failed = true;
  }
}

struct connect_spec
connect_spec_defaults(void)
{
  return (struct connect_spec)
  {
    .address_family = AF_INET,
    .timeout = CONNECT_DEFAULT_TIMEOUT_SEC,
    .retry_delay_sec = CONNECT_DEFAULT_RETRY_DELAY_SEC,
  };
}

connect_config_result_t
connect_password_validate(const char *password)
{
  if (string_is_empty(password))
    return CONNECT_CONFIG_INCOMPLETE;
  if (*password == ':')
    return CONNECT_CONFIG_PASSWORD_LEADING_COLON;
  if (strchr(password, ' '))
    return CONNECT_CONFIG_PASSWORD_SPACE;
  if (strpbrk(password, "\r\n"))
    return CONNECT_CONFIG_PASSWORD_LINE_BREAK;

  return CONNECT_CONFIG_SUCCESS;
}

static bool
_connect_copy_mask_list(list_t *destination, const list_t *source)
{
  if (source == NULL)
    return true;

  list_node_t *node;
  LIST_FOREACH(node, source->head)
  {
    const char *const mask = node->data;
    if (mask == NULL)
      return false;

    list_add_tail(io_strdup(mask), list_make_node(), destination);
  }

  return true;
}

connect_config_result_t
connect_prepare(const struct connect_spec *spec, struct connect_config **config_out)
{
  assert(config_out);
  *config_out = NULL;

  if (spec == NULL || string_is_empty(spec->name) || string_is_empty(spec->host) ||
      string_is_empty(spec->accept_password) || string_is_empty(spec->send_password))
    return CONNECT_CONFIG_INCOMPLETE;
  if (!server_is_valid_name(spec->name))
    return CONNECT_CONFIG_INVALID_NAME;
  if (has_wildcards(spec->host))
    return CONNECT_CONFIG_INVALID_HOST;
  if (spec->address_family != AF_INET && spec->address_family != AF_INET6)
    return CONNECT_CONFIG_INVALID_ADDRESS_FAMILY;
  if (spec->timeout == 0)
    return CONNECT_CONFIG_INVALID_TIMEOUT;
  if (spec->flags & ~(CONNECT_FLAG_ALLOW_AUTO_CONN | CONNECT_FLAG_USE_TLS | CONNECT_FLAG_ENCRYPTED_PASSWORD))
    return CONNECT_CONFIG_INVALID_FLAGS;

  connect_config_result_t result = connect_password_validate(spec->accept_password);
  if (result != CONNECT_CONFIG_SUCCESS)
    return result;
  result = connect_password_validate(spec->send_password);
  if (result != CONNECT_CONFIG_SUCCESS)
    return result;

  const size_t max_password_length = IRCD_BUFSIZE - 2 - (sizeof("PASS ") - 1);
  if (strlen(spec->send_password) > max_password_length ||
      (!(spec->flags & CONNECT_FLAG_ENCRYPTED_PASSWORD) &&
       strlen(spec->accept_password) > max_password_length))
    return CONNECT_CONFIG_PASSWORD_TOO_LONG;

  struct io_addr remote_addr = { 0 };
  struct io_addr bind_addr = { 0 };
  const bool numeric_host = address_from_string(spec->host, &remote_addr);
  if (!numeric_host && (!hostname_is_valid(spec->host) || strchr(spec->host, ':')))
    return CONNECT_CONFIG_INVALID_HOST;

  const int family = numeric_host ? address_get_family(&remote_addr) : spec->address_family;

  if (!string_is_empty(spec->bind_address))
  {
    if (!address_from_string(spec->bind_address, &bind_addr))
      return CONNECT_CONFIG_INVALID_BIND_ADDRESS;

    if (address_get_family(&bind_addr) != family)
      return CONNECT_CONFIG_BIND_FAMILY_MISMATCH;
  }

  struct ConnectItem *const connect = io_calloc(sizeof(*connect));
  connect->name = io_strdup(spec->name);
  connect->host = io_strdup(spec->host);
  connect->accept_password = io_strdup(spec->accept_password);
  connect->send_password = io_strdup(spec->send_password);
  if (!string_is_empty(spec->tls_cert_fingerprint))
    connect->tls_cert_fingerprint = io_strdup(spec->tls_cert_fingerprint);

  connect->remote_addr = remote_addr;
  connect->bind_addr = bind_addr;
  connect->address_family = family;
  connect->host_is_numeric = numeric_host;
  connect->port = spec->port;
  connect->flags = spec->flags;
  connect->timeout = spec->timeout;
  connect->retry_delay_sec = spec->retry_delay_sec;

  if (!_connect_copy_mask_list(&connect->hub_masks, spec->hub_masks) ||
      !_connect_copy_mask_list(&connect->leaf_masks, spec->leaf_masks))
  {
    _connect_free(connect);
    return CONNECT_CONFIG_INVALID_MASK;
  }

  struct connect_config *const config = io_calloc(sizeof(*config));
  config->item = connect;
  if (!string_is_empty(spec->class_name))
    config->class_name = io_strdup(spec->class_name);

  *config_out = config;
  return CONNECT_CONFIG_SUCCESS;
}

void
connect_discard(struct connect_config *config)
{
  assert(config);

  if (config->item)
    _connect_free(config->item);
  io_free(config->class_name);
  io_free(config);
}

void
connect_activate(struct connect_config *config)
{
  assert(config && config->item);

  struct ConnectItem *const connect = config->item;
  _connect_assign_class(connect, config->class_name);
  class_config_incref(connect->klass);

  connect->active = true;
  list_add_tail(connect, &connect->node, &connect_items);

  config->item = NULL;
  connect_discard(config);

  _connect_start_dns(connect);
}

connect_config_result_t
connect_add(const struct connect_spec *spec)
{
  struct connect_config *config;
  const connect_config_result_t result = connect_prepare(spec, &config);
  if (result == CONNECT_CONFIG_SUCCESS)
    connect_activate(config);

  return result;
}

const char *
connect_config_result_to_string(connect_config_result_t result)
{
  switch (result)
  {
    case CONNECT_CONFIG_SUCCESS:                 return "Success";
    case CONNECT_CONFIG_INCOMPLETE:              return "Incomplete connect block";
    case CONNECT_CONFIG_INVALID_NAME:            return "Invalid server name";
    case CONNECT_CONFIG_INVALID_HOST:            return "Invalid server host";
    case CONNECT_CONFIG_PASSWORD_LEADING_COLON:  return "Server passwords cannot begin with a colon";
    case CONNECT_CONFIG_PASSWORD_SPACE:          return "Server passwords cannot contain spaces";
    case CONNECT_CONFIG_PASSWORD_LINE_BREAK:     return "Server passwords cannot contain line breaks";
    case CONNECT_CONFIG_PASSWORD_TOO_LONG:       return "Server password is too long";
    case CONNECT_CONFIG_INVALID_ADDRESS_FAMILY:  return "Invalid address family";
    case CONNECT_CONFIG_INVALID_TIMEOUT:         return "Connection timeout must be greater than zero";
    case CONNECT_CONFIG_INVALID_BIND_ADDRESS:    return "Invalid IP address for bind address";
    case CONNECT_CONFIG_BIND_FAMILY_MISMATCH:    return "Bind address does not match destination address family";
    case CONNECT_CONFIG_INVALID_FLAGS:           return "Invalid connect flags";
    case CONNECT_CONFIG_INVALID_MASK:            return "Invalid connect mask list";
  }

  return "Unknown connect configuration result";
}

static struct ConnectItem *
_connect_find(const char *query, connect_selection_t selection, int (*compare)(const char *, const char *))
{
  assert(!string_is_empty(query));

  if (string_is_empty(query))
    return NULL;

  list_node_t *node;
  LIST_FOREACH(node, connect_items.head)
  {
    struct ConnectItem *const connect = node->data;
    if (_connect_matches_selection(connect, selection) && compare(query, connect->name) == 0)
      return connect;
  }

  return NULL;
}

struct ConnectItem *
connect_find_exact(const char *name, connect_selection_t selection)
{
  return _connect_find(name, selection, io_strcasecmp);
}

struct ConnectItem *
connect_find_matching(const char *pattern, connect_selection_t selection)
{
  return _connect_find(pattern, selection, match);
}

static bool
_connect_match_password(const struct ConnectItem *connect, const char *password)
{
  if (string_is_empty(password) || string_is_empty(connect->accept_password))
    return false;

  const char *encr;
  if (connect->flags & CONNECT_FLAG_ENCRYPTED_PASSWORD)
    encr = crypt(password, connect->accept_password);
  else
    encr = password;

  return encr && strcmp(encr, connect->accept_password) == 0;
}

static bool
_connect_match_host(const struct ConnectItem *connect, const struct Client *client)
{
  if (!connect->host_is_numeric)
    return io_strcasecmp(connect->host, client->host) == 0 ||
           io_strcasecmp(connect->host, client->sockhost) == 0;

  struct io_addr remote = connect->remote_addr;
  struct io_addr peer = client->addr;
  address_unmap_ipv4(&remote);
  address_unmap_ipv4(&peer);

  return address_equal(&remote, &peer);
}

connect_auth_result_t
connect_authenticate_server(const char *server_name, const struct Client *client, struct ConnectItem **connect_out)
{
  assert(!string_is_empty(server_name));
  assert(client && client_is_local(client));
  assert(connect_out);

  *connect_out = NULL;
  connect_auth_result_t result = CONNECT_AUTH_FAIL_NAME;

  list_node_t *node;
  LIST_FOREACH(node, connect_items.head)
  {
    struct ConnectItem *const connect = node->data;
    if (connect->active == false)
      continue;

    if (io_strcasecmp(server_name, connect->name))
      continue;

    if (!_connect_match_host(connect, client))
    {
      if (result < CONNECT_AUTH_FAIL_HOST)
        result = CONNECT_AUTH_FAIL_HOST;
      continue;
    }

    if ((connect->flags & CONNECT_FLAG_USE_TLS) && !client_has_tls(client))
    {
      if (result < CONNECT_AUTH_FAIL_TLS)
        result = CONNECT_AUTH_FAIL_TLS;
      continue;
    }

    if (!string_is_empty(connect->tls_cert_fingerprint) &&
        (string_is_empty(client->tls_certfp) || io_strcasecmp(client->tls_certfp, connect->tls_cert_fingerprint)))
    {
      if (result < CONNECT_AUTH_FAIL_CERTFP)
        result = CONNECT_AUTH_FAIL_CERTFP;
      continue;
    }

    if (!_connect_match_password(connect, client->connection->password))
    {
      if (result < CONNECT_AUTH_FAIL_PASSWORD)
        result = CONNECT_AUTH_FAIL_PASSWORD;
      continue;
    }

    *connect_out = connect;
    return CONNECT_AUTH_SUCCESS;
  }

  return result;
}

void
connect_foreach(connect_selection_t selection, connect_foreach_fn callback, void *context)
{
  assert(callback);

  list_node_t *node;
  LIST_FOREACH(node, connect_items.head)
  {
    const struct ConnectItem *const connect = node->data;
    if (_connect_matches_selection(connect, selection))
      callback(connect, context);
  }
}

size_t
connect_count(connect_selection_t selection)
{
  if (selection == CONNECT_SELECT_ALL)
    return list_length(&connect_items);

  size_t count = 0;
  list_node_t *node;
  LIST_FOREACH(node, connect_items.head)
  {
    const struct ConnectItem *const connect = node->data;
    if (_connect_matches_selection(connect, selection))
      ++count;
  }

  return count;
}

struct ConnectItem *
connect_autoconnect_next(void)
{
  if (autoconnect_cursor == NULL)
    autoconnect_cursor = connect_items.head;

  for (size_t remaining = list_length(&connect_items); remaining > 0; --remaining)
  {
    struct ConnectItem *const connect = autoconnect_cursor->data;
    autoconnect_cursor = autoconnect_cursor->next ? autoconnect_cursor->next : connect_items.head;

    if (connect->active)
      return connect;
  }

  return NULL;
}

void
connect_incref(struct ConnectItem *connect)
{
  if (connect == NULL)
    return;

  connect->ref_count++;
}

void
connect_decref(struct ConnectItem *connect)
{
  if (connect == NULL)
    return;

  assert(connect->ref_count > 0);
  connect->ref_count--;

  if (connect->ref_count == 0 && connect->active == false)
    _connect_destroy(connect);
}

const char *
connect_auth_result_to_string(connect_auth_result_t result)
{
  switch (result)
  {
    case CONNECT_AUTH_SUCCESS:        return "Success";
    case CONNECT_AUTH_FAIL_NAME:      return "No configured connect block";
    case CONNECT_AUTH_FAIL_HOST:      return "Connecting host does not match configured host";
    case CONNECT_AUTH_FAIL_PASSWORD:  return "Invalid password";
    case CONNECT_AUTH_FAIL_TLS:       return "TLS connection required";
    case CONNECT_AUTH_FAIL_CERTFP:    return "Invalid TLS certificate fingerprint";
  }

  return "Unknown authentication result";
}
