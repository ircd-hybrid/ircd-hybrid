/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file server.c
 * \brief Server related functions.
 */

#include <assert.h>
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>

#include "io_socket.h"
#include "io_string.h"
#include "io_time.h"
#include "list.h"
#include "log.h"
#include "memory.h"

#include "client.h"
#include "client_find.h"
#include "client_format.h"
#include "conf.h"
#include "conf_connect.h"
#include "hash.h"
#include "ircd.h"
#include "ircd_defs.h"
#include "packet.h"
#include "parse.h"
#include "send.h"
#include "server.h"
#include "server_capab.h"
#include "user_mode.h"

/**
 * @brief Finds the first routable client in a list matching a wildcard mask.
 *
 * This is the internal helper for `server_route_command`'s wildcard matching
 * logic. Its primary responsibility is to encapsulate the search loop and the
 * anti-looping check.
 *
 * A route is considered invalid if the target's physical link (`nexthop`) is the
 * same as the source's, as this would route the command back to its origin.
 *
 * @param list The list of clients to search.
 * @param mask The wildcard mask to match against the client's name.
 * @param source The source of the command, used as the reference for the anti-looping check.
 * @return A pointer to the first matching and routable client, or `NULL` if none is found.
 */
static struct Client *
_server_route_find_match(const list_t *list, const char *mask, const struct Client *source)
{
  list_node_t *node;

  LIST_FOREACH(node, list->head)
  {
    struct Client *const target = node->data;
    if (match(mask, target->name) == 0)
    {
      /* Anti-looping check: ensure the route is not back to the source's link. */
      if (target->nexthop == source->nexthop && !client_is_local(target))
        continue;

      return target;
    }
  }

  return NULL;
}

/**
 * @brief Routes a command to the appropriate server or client.
 *
 * This function attempts to deliver a command to the specified server or client.
 * The command is a format string that must be prefixed (e.g., ":%s COMMAND %s ...").
 * The command can have up to 8 parameters.
 *
 * @param client The client issuing the command.
 * @param command The command to be delivered.
 * @param server The index in the parv array that identifies the target server.
 * @param parv The parameter array for the command, where parv[server] is the target server identifier.
 * @return A pointer to a server_route_t structure containing the result of the routing attempt.
 */
const server_route_t *
server_route_command(struct Client *client, const char *command, size_t server, char *parv[])
{
  static server_route_t r;
  server_route_t *const route = &r;

  const char *const mask = parv[server];
  /* Assume it's this server if no target is specified. */
  if (string_is_empty(mask))
  {
    route->target = &me;
    route->result = SERVER_ROUTE_ISME;
    return route;
  }

  /* Attempt to find the target as a user or server. */
  route->target = client_find_user(client, mask);
  if (route->target == NULL)
    route->target = client_find_server(client, mask);

  /*
   * Ensure the target is not from the same upstream server as the client,
   * unless the target is directly connected to this server. This prevents
   * incorrect routing of the message back upstream.
   */
  if (route->target)
    if (route->target->nexthop == client->nexthop && !client_is_local(route->target))
      route->target = NULL;

  /* Handle wildcard matches if no exact match was found. */
  if (route->target == NULL && has_wildcards(mask))
  {
    route->target = _server_route_find_match(&global_server_list, mask, client);
    if (route->target == NULL)
      route->target = _server_route_find_match(&global_client_list, mask, client);
  }

  /* Determine the result of the routing attempt. */
  if (route->target)
  {
    assert(client_is_me(route->target) || client_is_server(route->target) || client_is_user(route->target));
    if (client_is_me(route->target) || client_is_local_user(route->target))
    {
      route->result = SERVER_ROUTE_ISME;
      return route;
    }

    parv[server] = route->target->id;
    sendto_one(route->target, command, client->id,
               parv[1], parv[2], parv[3], parv[4],
               parv[5], parv[6], parv[7], parv[8]);
    route->result = SERVER_ROUTE_PASS;
    return route;
  }

  /* Handle case where the target was not found. */
  sendto_one_numeric(client, &me, ERR_NOSUCHSERVER, mask);
  route->result = SERVER_ROUTE_NOSUCH;
  return route;
}

static bool
_server_name_is_valid_char(unsigned char ch)
{
  return (ch >= 'A' && ch <= 'Z') ||
         (ch >= 'a' && ch <= 'z') ||
         (ch >= '0' && ch <= '9') || ch == '-' || ch == '.';
}

bool
server_is_valid_name(const char *name)
{
  if (string_is_empty(name))
    return false;

  if (strlen(name) > HOSTLEN)
    return false;

  bool has_dot = false;
  bool label_start = true;
  unsigned char previous = '\0';

  for (const unsigned char *p = (const unsigned char *)name; *p; ++p)
  {
    if (!_server_name_is_valid_char(*p))
      return false;

    if (*p == '.')
    {
      if (label_start)
        return false;

      if (previous == '-')
        return false;

      has_dot = true;
      label_start = true;
    }
    else
    {
      if (label_start && *p == '-')
        return false;

      label_start = false;
    }

    previous = *p;
  }

  if (label_start)
    return false;

  if (previous == '-')
    return false;

  return has_dot;
}

struct Server *
server_get_or_create(struct Client *client)
{
  if (client->server == NULL)
    client->server = io_calloc(sizeof(*client->server));

  return client->server;
}

void
server_destroy(struct Server *server)
{
  assert(server);
  assert(server->conf == NULL);
  assert(list_is_empty(&server->child_server_list));
  assert(server->child_server_list.head == NULL);
  assert(server->child_server_list.tail == NULL);
  assert(list_is_empty(&server->child_user_list));
  assert(server->child_user_list.head == NULL);
  assert(server->child_user_list.tail == NULL);

  io_free(server->initiator_name);
  io_free(server);
}

void
server_start_irc_handshake(struct Client *client)
{
  assert(client_is_local(client));
  assert(client_is_connecting(client));

  const struct ConnectItem *const connect = server_conf_get(client);
  assert(connect);
  if (!connect->active)
  {
    client_exit(client, "Configuration removed");
    return;
  }

  client_set_class(client, connect->klass, CLIENT_CLASS_BASE);
  client_set_state(client, CLIENT_STATE_HANDSHAKE);

  /* Start the activity timer now that the link is ready for IRC traffic. */
  client_update_activity_timeout(client);

  sendto_one(client, "PASS %s", connect->send_password);
  sendto_one(client, "CAPAB :%s", capab_get(NULL, true));
  sendto_one(client, "SERVER %s 1 %s +%s :%s",
             me.name, me.id, ConfigServerHide.hidden ? "h" : "", me.info);

  /* If we get here, we're ok, so lets start reading some data */
  read_packet(client);
}

static void
_server_connect_fail(struct Client *client, const char *reason, int system_error)
{
  assert(client && client_is_local(client));
  assert(client_is_connecting(client));

  client_set_dead(client);
  if (system_error)
    client_exit_fmt(client, "Connection failed: %s: %s", reason, strerror(system_error));
  else
    client_exit_fmt(client, "Connection failed: %s", reason);
}

static void
_server_connect_callback(struct io_socket *socket, enum io_socket_connect_status status, int system_error, void *context)
{
  struct Client *const client = context;
  assert(client && client_is_local(client));
  assert(client_is_connecting(client));

  if (status != IO_SOCKET_CONNECT_SUCCESS)
  {
    _server_connect_fail(client, io_socket_connect_status_to_string(status), system_error);
    return;
  }

  assert(socket);
  assert(client->connection->socket == socket);

  const struct ConnectItem *const connect = server_conf_get(client);
  assert(connect);
  if (!(connect->flags & CONNECT_FLAG_USE_TLS))
  {
    server_start_irc_handshake(client);
    return;
  }

  if (!connect->active)
  {
    client_exit(client, "Configuration removed");
    return;
  }

  client_start_tls_handshake(client);
}

server_connect_result_t
server_connect(struct ConnectItem *connect, const struct Client *initiator)
{
  assert(connect);
  assert(connect->active);
  assert(connect->klass);
  assert(!string_is_empty(connect->name));
  assert(!string_is_empty(connect->host));
  assert(connect->timeout > 0);
  assert(client_find_entity_by_name(connect->name) == NULL);

  if (connect->dns_pending || connect->dns_failed)
  {
    const server_connect_result_t result = connect->dns_pending ?
      SERVER_CONNECT_RESULT_DNS_PENDING : SERVER_CONNECT_RESULT_DNS_FAILED;

    sendto_clients(USER_MODE_SERVNOTICE, SEND_RECIPIENT_OPER_ALL, SEND_TYPE_NOTICE,
                   "Error connecting to %s: %s.",
                   connect->name, server_connect_result_to_string(result));
    return result;
  }

  struct io_addr remote_endpoint = connect->remote_addr;
  char addr_str[HOSTIPLEN + 1];
  if (connect->port == 0 || !address_set_port(&remote_endpoint, connect->port) ||
      !address_to_string(&remote_endpoint, addr_str, sizeof(addr_str)))
  {
    log_write(LOG_TYPE_IRCD, "Unable to connect to %s: %s",
              connect->name, server_connect_result_to_string(SERVER_CONNECT_RESULT_INVALID_ENDPOINT));
    return SERVER_CONNECT_RESULT_INVALID_ENDPOINT;
  }

  log_write(LOG_TYPE_IRCD, "Connect to %s[%s] @%s", connect->name, connect->host, addr_str);

  struct io_socket *const socket =
    io_socket_create_tcp(ircd_socket_context, address_get_family(&remote_endpoint), NULL);
  if (socket == NULL)
  {
    const int error = errno;
    log_write(LOG_TYPE_IRCD, "Failed to open socket for %s[%s]: %s",
              connect->name, connect->host, strerror(error));
    return SERVER_CONNECT_RESULT_SOCKET_FAILED;
  }

  struct Client *const client = client_create_local();
  client->connection->socket = socket;

  address_copy(&client->addr, &connect->remote_addr);
  strlcpy(client->name, connect->name, sizeof(client->name));
  strlcpy(client->host, connect->host, sizeof(client->host));
  strlcpy(client->sockhost, addr_str, sizeof(client->sockhost));

  struct Server *const server = server_get_or_create(client);
  server_conf_set(client, connect);

  const char *const initiator_name = initiator ? initiator->name : "AutoConn.";
  server->initiator_name = io_strdup(initiator_name);

  client_set_state(client, CLIENT_STATE_CONNECTING);

  const bool description_set =
    io_socket_set_description_fmt(client->connection->socket, "Server: %s", client->name);
  assert(description_set);
  (void)description_set;

  list_add(client, &client->connection->node, &unknown_list);
  hash_add_client(client);

  const struct io_addr *const local_endpoint =
    address_get_family(&connect->bind_addr) == AF_UNSPEC ? NULL : &connect->bind_addr;
  if (io_socket_connect_tcp(socket, &remote_endpoint, local_endpoint,
                            _server_connect_callback, client, connect->timeout * 1000ULL) == -1)
  {
    const int error = errno;
    _server_connect_fail(client, server_connect_result_to_string(SERVER_CONNECT_RESULT_START_FAILED), error);
    return SERVER_CONNECT_RESULT_START_FAILED;
  }

  /* The callback may have already run and initiated client teardown. */
  return SERVER_CONNECT_DISPATCHED;
}

const char *
server_connect_result_to_string(server_connect_result_t result)
{
  switch (result)
  {
    case SERVER_CONNECT_DISPATCHED:              return "Connection attempt dispatched";
    case SERVER_CONNECT_RESULT_DNS_PENDING:      return "DNS lookup for connect{} in progress";
    case SERVER_CONNECT_RESULT_DNS_FAILED:       return "DNS lookup for connect{} failed";
    case SERVER_CONNECT_RESULT_INVALID_ENDPOINT: return "Invalid remote endpoint";
    case SERVER_CONNECT_RESULT_SOCKET_FAILED:    return "Failed to open socket";
    case SERVER_CONNECT_RESULT_START_FAILED:     return "Failed to dispatch TCP connection";
  }

  return "Unknown server connect result";
}

static void
_server_connect_set_hold(struct ConnectItem *connect, uintmax_t now)
{
  const uintmax_t delay = connect->retry_delay_sec;
  connect->autoconnect_hold_until = delay > UINTMAX_MAX - now ? UINTMAX_MAX : now + delay;
}

void
server_connect_auto(void *unused)
{
  if (!ConfigServerInfo.autoconnect)
    return;

  const uintmax_t now = io_time_get(IO_TIME_MONOTONIC_SEC);
  for (size_t remaining = connect_count(CONNECT_SELECT_CONFIGURED); remaining > 0; --remaining)
  {
    struct ConnectItem *const connect = connect_autoconnect_next();
    if (connect == NULL)
      break;

    assert(connect->klass);
    assert(!string_is_empty(connect->name));
    assert(!string_is_empty(connect->host));

    if (connect->port == 0 || !(connect->flags & CONNECT_FLAG_ALLOW_AUTO_CONN))
      continue;

    if (connect->autoconnect_hold_until > now)
      continue;

    const struct Client *const existing = client_find_entity_by_name(connect->name);
    if (existing)
    {
      if (client_is_server(existing))
        _server_connect_set_hold(connect, now);
      continue;
    }

    if (connect->klass->ref_count >= connect->klass->max_total)
      continue;

    _server_connect_set_hold(connect, now);

    sendto_clients(USER_MODE_SERVNOTICE, SEND_RECIPIENT_ADMIN, SEND_TYPE_NOTICE, "Connection to %s[%s] activated.",
                   connect->name, connect->host);
    sendto_clients(USER_MODE_SERVNOTICE, SEND_RECIPIENT_OPER, SEND_TYPE_NOTICE, "Connection to %s activated.",
                   connect->name);
    server_connect(connect, NULL);
    return;  /* We connect only one at time... */
  }
}

void
server_schedule_reconnect(struct Client *client)
{
  assert(client && client_is_local(client));
  assert(client_is_server(client));

  struct ConnectItem *const connect = client->server ? client->server->conf : NULL;
  if (connect == NULL)
    return;

  _server_connect_set_hold(connect, io_time_get(IO_TIME_MONOTONIC_SEC));
}

const struct ConnectItem *
server_conf_get(const struct Client *client)
{
  return client->server ? client->server->conf : NULL;
}

void
server_conf_set(struct Client *client, struct ConnectItem *new_connect)
{
  struct Server *const server = client->server;
  if (server == NULL)
    return;

  struct ConnectItem *const old_connect = server->conf;
  if (old_connect == new_connect)
    return;

  connect_incref(new_connect);
  connect_decref(old_connect);

  server->conf = new_connect;
}
