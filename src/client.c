/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file client.c
 * \brief Controls clients.
 */

#include <assert.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "io_socket.h"
#include "io_string.h"
#include "log.h"
#include "memory.h"
#include "misc.h"

#include "accept.h"
#include "channel_invite.h"
#include "channel_member.h"
#include "client.h"
#include "client_format.h"
#include "client_svstag.h"
#include "conf_connect.h"
#include "conf_deny.h"
#include "conf_exempt.h"
#include "conf_gecos.h"
#include "hash.h"
#include "ipcache.h"
#include "ircd.h"
#include "ircd_hook.h"
#include "list_task.h"
#include "listener.h"
#include "monitor.h"
#include "numeric.h"
#include "parse.h"
#include "send.h"
#include "server.h"
#include "user_mode.h"
#include "whowas.h"

enum client_connection_policy_result
{
  CLIENT_CONNECTION_POLICY_ALLOWED,
  CLIENT_CONNECTION_POLICY_DLINED,
  CLIENT_CONNECTION_POLICY_THROTTLED
};

list_t unknown_list;
list_t local_client_list;
list_t local_server_list;
list_t global_client_list;
list_t global_server_list;
list_t oper_list;

static list_t dead_list, abort_list;

static void _client_exit_teardown_connection(struct Client *client);
static void _client_exit_log_session(const struct Client *client, const char *reason);
static void _client_exit_cleanup_user_connection(struct Client *client, const char *reason);
static void _client_exit_cleanup_server_connection(struct Client *client, const char *reason);
static void _client_exit_cleanup_unregistered_connection(struct Client *client, const char *reason);
static void _client_exit_notify_channel_members(struct Client *client, const char *reason);
static void _client_exit_unwind_tree(struct Client *client, const char *reason);
static void _client_exit_notify_network(struct Client *client, const char *reason);
static void _client_exit_detach(struct Client *client);

bool
client_has_tls(const struct Client *client)
{
  return client_is_local(client) && client->connection->socket &&
         io_socket_tls_get_state(client->connection->socket) == IO_SOCKET_TLS_ESTABLISHED;
}

bool
client_shares_channel(const struct Client *client, const struct Client *other)
{
  const list_t *member_list = &client->channel_member_list;
  const struct Client *lookup_client = other;

  if (list_length(member_list) > list_length(&other->channel_member_list))
  {
    member_list = &other->channel_member_list;
    lookup_client = client;
  }

  const list_node_t *node;
  LIST_FOREACH(node, member_list->head)
  {
    const struct ChannelMember *const member = node->data;
    if (channel_member_find(member->channel, lookup_client))
      return true;
  }

  return false;
}

void
client_update_activity_timeout(struct Client *client)
{
  assert(client && client_is_local(client));
  assert(client->connection->socket);
  assert(client->connection->activity_timeout_event);

  uintmax_t timeout_duration_ms;
  if (client_is_unknown(client) || client_is_connecting(client) || client_is_handshake(client))
    timeout_duration_ms = ConfigGeneral.registration_timeout * 1000ULL;
  else
  {
    assert(client_is_user(client) || client_is_server(client));
    timeout_duration_ms = client_get_ping_freq(client) * 1000ULL;
  }

  if (timeout_duration_ms > 0)
    event_reschedule(client->connection->activity_timeout_event, timeout_duration_ms);
  else
    event_unschedule(client->connection->activity_timeout_event);
}

static void
client_activity_timeout_handler(void *data)
{
  struct Client *const client = data;
  assert(client && client_is_local(client));

  /*
   * It is possible for this event to fire for a client that has already been
   * marked for termination (e.g., in the same main loop iteration). Do not
   * proceed if the client is already dead.
   */
  if (client_is_dead(client))
    return;

  /*
   * The event is a one-shot timer. It has now fired and is no longer scheduled.
   * The event handle itself remains valid for the next call to
   * client_update_activity_timeout().
   */

  if (io_socket_tls_get_state(client->connection->socket) == IO_SOCKET_TLS_HANDSHAKING)
  {
    /* The client failed to complete the TLS handshake within the allowed time. */
    client_set_dead(client);  /* Prevent client_exit() from sending on a half-open TLS connection. */
    client_exit(client, "Timeout during TLS handshake");
    return;
  }

  /* Handle timeouts for any connection that is not yet fully registered or linked. */
  if (client_is_unknown(client) || client_is_connecting(client) || client_is_handshake(client))
  {
    const char *const reason =
      client_is_unknown(client) ? "Registration timed out" : "Timeout during server handshake";
    client_exit(client, reason);
    return;
  }

  /*
   * At this point, we are dealing with a fully registered client (a user or server).
   * The timeout indicates either a period of idle activity or a failure to
   * respond to a previously sent PING.
   */
  if (client->connection->ping_sent_time > 0)
  {
    /* A PING was previously sent, and the client has not responded in time. */
    const uintmax_t time_since_ping_sent = io_time_get(IO_TIME_MONOTONIC_SEC) - client->connection->ping_sent_time;
    client_exit_fmt(client, "Ping timeout: %ju seconds", time_since_ping_sent);
  }
  else
  {
    /* The client has been idle. Send a PING to verify the connection is still alive. */
    client->connection->ping_sent_time = io_time_get(IO_TIME_MONOTONIC_SEC);
    sendto_one(client, "PING :%s", client_get_id_or_name(&me, client));

    /*
     * Reschedule the activity timer. It now serves as the timeout for the
     * PING reply. If the client remains silent, this handler will be called
     * again, but the `ping_sent_time > 0` condition will then be true.
     */
    client_update_activity_timeout(client);
  }
}

void
client_set_class(struct Client *client, struct ClassItem *new_class, enum client_class_type type)
{
  assert(client && client_is_local(client));
  assert(type == CLIENT_CLASS_BASE || type == CLIENT_CLASS_OPER);

  struct ClassItem **const class_slot =
    (type == CLIENT_CLASS_BASE) ? &client->connection->base_class :
                                  &client->connection->oper_class;
  struct ClassItem *const old_class = *class_slot;
  if (old_class == new_class)
    return;

  class_incref(new_class);
  class_decref(old_class);

  *class_slot = new_class;
}

void
client_set_state(struct Client *client, enum client_state state)
{
  assert(client);

  client->state = state;

  switch (state)
  {
    case CLIENT_STATE_UNKNOWN:
    case CLIENT_STATE_CONNECTING:
    case CLIENT_STATE_HANDSHAKE:
    case CLIENT_STATE_ME:
      client->command_handler = COMMAND_HANDLER_UNREGISTERED;
      break;
    case CLIENT_STATE_SERVER:
      client->command_handler = COMMAND_HANDLER_SERVER;
      break;
    case CLIENT_STATE_USER:
      client->command_handler = COMMAND_HANDLER_USER;
      break;
    default:
      assert(!"invalid client state");
      client->command_handler = COMMAND_HANDLER_UNREGISTERED;
      break;
  }
}

static void
_client_init_base(struct Client *client)
{
  client_set_state(client, CLIENT_STATE_UNKNOWN);

  client->id_hash_next = client;
  client->name_hash_next = client;
  strcpy(client->username, "unknown");
  strcpy(client->account, "*");
}

struct Client *
client_create_local(void)
{
  struct Client *const client = io_calloc(sizeof(*client));
  client->connection = io_calloc(sizeof(*client->connection));
  client->connection->last_receive_time = \
  client->connection->created_monotonic = io_time_get(IO_TIME_MONOTONIC_SEC);
  client->connection->created_real = io_time_get(IO_TIME_REALTIME_SEC);
  client->connection->registration_flags = REG_INIT;
  client->connection->activity_timeout_event =
    event_create(ircd_event_manager, "client_activity_timeout", client_activity_timeout_handler, 1, true, client);
  /* Local entity topology: The logical parent is this server; the entity is its own nexthop. */
  client->uplink = &me;
  client->nexthop = client;

  _client_init_base(client);
  return client;
}

struct Client *
client_create_remote(struct Client *uplink)
{
  assert(uplink);
  assert(client_is_server(uplink));
  assert(uplink->server);
  assert(uplink->nexthop);

  struct Client *const client = io_calloc(sizeof(*client));
  /* Remote entity topology: Inherit the physical route (nexthop) from the logical parent (uplink). */
  client->uplink = uplink;
  client->nexthop = uplink->nexthop;

  _client_init_base(client);
  return client;
}

static void
_client_destroy_local(struct Client *client)
{
  assert(client && client_is_local(client));
  assert(client->connection->node.prev == NULL && client->connection->node.next == NULL);
  assert(client->connection->list_task == NULL);
  assert(client->connection->lookup_request == NULL);
  assert(client->connection->socket == NULL);
  assert(client->connection->listener == NULL);
  assert(client->connection->activity_timeout_event == NULL);
  assert(client->connection->flood_recalc_event == NULL);
  assert(list_is_empty(&client->connection->accept_list));
  assert(list_is_empty(&client->connection->monitor_list));
  assert(list_is_empty(&client->connection->channel_invite_list));
  assert(dbuf_queue_is_empty(&client->connection->recv_queue));
  assert(dbuf_queue_is_empty(&client->connection->send_queue));
  assert(client->connection->base_class == NULL);
  assert(client->connection->oper_class == NULL);
  assert(server_conf_get(client) == NULL);
  assert(client_has_flag(client, FLAGS_CLOSING) && client_is_dead(client));

  io_free(client->connection->password);
  client->connection->password = NULL;
  io_free(client->connection->oper_auth_name);
  client->connection->oper_auth_name = NULL;
  io_free(client->connection->scheduled_exit_reason);
  client->connection->scheduled_exit_reason = NULL;

  io_free(client->connection);
  client->connection = NULL;
}

static void
_client_destroy(struct Client *client)
{
  assert(client && !client_is_me(client));
  assert(client->name_hash_next == client);
  assert(client->id_hash_next == client);
  assert(client->global_node.prev == NULL && client->global_node.next == NULL);
  assert(client->uplink_node.prev == NULL && client->uplink_node.next == NULL);
  assert(list_is_empty(&client->whowas_list));
  assert(list_is_empty(&client->channel_member_list));
  assert(list_is_empty(&client->svstag_list));

  if (client->server)
  {
    assert(list_is_empty(&client->server->child_user_list));
    assert(list_is_empty(&client->server->child_server_list));

    server_destroy(client->server);
    client->server = NULL;
  }

  io_free(client->tls_certfp);
  client->tls_certfp = NULL;
  io_free(client->tls_cipher);
  client->tls_cipher = NULL;
  io_free(client->away_message);
  client->away_message = NULL;

  if (client_is_local(client))
    _client_destroy_local(client);

  io_free(client);
}

void
client_update_name(struct Client *client, const char *new_name)
{
  assert(client);
  assert(!string_is_empty(new_name));
  assert(strlen(new_name) < sizeof(client->name));

  if (client->name[0])
    hash_del_client(client);

  strlcpy(client->name, new_name, sizeof(client->name));

  hash_add_client(client);

  if (client_is_local(client) && client->connection->socket)
    io_socket_set_description_fmt(client->connection->socket, "Name: %s", client->name);
}

const struct Client *
client_get_visible_server(const struct Client *client)
{
  assert(client);
  assert(client_is_server(client) || client_is_me(client));

  if (client_is_hidden(client) || ConfigServerHide.hide_servers)
    return &me;

  return client;
}

const char *
client_get_visible_server_name(const struct Client *client)
{
  return client_get_visible_server(client)->name;
}

static void
_client_exit_teardown_connection(struct Client *client)
{
  assert(client && client_is_local(client));

  if (client->connection->list_task)
  {
    list_task_destroy(client->connection->list_task);
    client->connection->list_task = NULL;
  }

  if (client->connection->activity_timeout_event)
  {
    event_destroy(client->connection->activity_timeout_event);
    client->connection->activity_timeout_event = NULL;
  }

  if (client->connection->flood_recalc_event)
  {
    event_destroy(client->connection->flood_recalc_event);
    client->connection->flood_recalc_event = NULL;
  }

  /* Clean up pending async operations to prevent their callbacks from firing. */
  if (client->connection->lookup_request)
  {
    lookup_delete(client->connection->lookup_request);
    client->connection->lookup_request = NULL;
  }

  /* Release our reference to the listener this client connected to. */
  if (client->connection->listener)
  {
    listener_release(client->connection->listener);
    client->connection->listener = NULL;
  }

  /*
   * Attempt a final, best-effort flush of any pending data in the send queue.
   * We deliberately clear the BLOCKED flag to force one last write attempt,
   * giving our final ERROR message the best possible chance of being delivered.
   * This is safe because even if this write re-blocks, the very next step
   * is to close the socket anyway.
   */
  if (!client_is_dead(client))
  {
    client_unset_flag(client, FLAGS_BLOCKED);
    send_queued_write(client);
  }

  if (client->connection->socket)
  {
    struct io_socket *const socket = client->connection->socket;
    client->connection->socket = NULL;
    io_socket_close(socket);
  }

  /* Free transport-level buffer memory now that the socket is gone. */
  dbuf_queue_clear(&client->connection->send_queue);
  dbuf_queue_clear(&client->connection->recv_queue);
}

void
client_close_local_connections(void)
{
  const list_t *const lists[] = { &unknown_list, &local_client_list, &local_server_list };

  for (size_t i = 0; i < IO_ARRAY_LENGTH(lists); ++i)
  {
    list_node_t *node;
    LIST_FOREACH(node, lists[i]->head)
      _client_exit_teardown_connection(node->data);
  }
}

static void
_client_exit_notify_channel_members(struct Client *client, const char *reason)
{
  assert(client && client_is_user(client));
  sendto_common_channels_local(client, false, 0, 0, ":%s!%s@%s QUIT :%s",
                               client->name, client->username, client->host, reason);
}

static void
_client_exit_unwind_tree(struct Client *split_root, const char *reason)
{
  assert(split_root && client_is_server(split_root));
  assert(split_root->server);

  struct Client *child_user;
  while ((child_user = list_peek_head(&split_root->server->child_user_list)))
  {
    assert(!client_is_local(child_user));
    assert(child_user->uplink == split_root);

    _client_exit_notify_channel_members(child_user, reason);
    _client_exit_detach(child_user);
  }

  struct Client *child_server;
  while ((child_server = list_peek_head(&split_root->server->child_server_list)))
  {
    assert(client_is_server(child_server));
    assert(child_server->uplink == split_root);

    _client_exit_unwind_tree(child_server, reason);
    _client_exit_detach(child_server);
  }
}

static void
_client_exit_notify_network(struct Client *client, const char *reason)
{
  if (client_is_server(client))
  {
    assert(client->server);
    assert(client->uplink);

    char split_reason[HOSTLEN + HOSTLEN + 2];  /* +2 for space and \0 */
    if (ConfigServerHide.hide_servers)
      /*
       * Set netsplit message to "*.net *.split" to still show that it's a split,
       * but hide the servers splitting.
       */
      strlcpy(split_reason, "*.net *.split", sizeof(split_reason));
    else
      snprintf(split_reason, sizeof(split_reason), "%s %s",
               client->uplink->name, client->name);

    sendto_clients(USER_MODE_EXTERNAL, SEND_RECIPIENT_OPER_ALL, SEND_TYPE_NOTICE, "Server %s split from %s",
                   client->name, client->uplink->name);

    /* Send SQUIT for 'client' in every direction. 'client' is already off of local_server_list here. */
    if (!client_has_flag(client, FLAGS_SQUIT))
      sendto_servers(NULL, 0, 0, "SQUIT %s :%s", client->id, reason);

    /* Recursively handle the departure of all entities behind this server. */
    _client_exit_unwind_tree(client, split_reason);
  }
  else if (client_is_user(client))
  {
    assert(client->nexthop);

    if (!client_has_flag(client, FLAGS_KILLED))
      sendto_servers(client->nexthop, 0, 0, ":%s QUIT :%s", client->id, reason);

    /* Notify local clients in common channels that this user has quit. */
    _client_exit_notify_channel_members(client, reason);
  }
}

static void
_client_exit_detach(struct Client *client)
{
  assert(list_find(&local_client_list, client) == NULL);
  assert(list_find(&local_server_list, client) == NULL);
  assert(list_find(&unknown_list, client) == NULL);
  assert(list_find(&oper_list, client) == NULL);
  assert(list_find(&abort_list, client) == NULL);

  if (client_is_user(client))
  {
    if (client_is_oper(client))
      --Count.oper;
    if (user_mode_has_flag(client, USER_MODE_INVISIBLE))
      --Count.invisi;

    channel_member_remove_all(client);

    svstag_clear_list(&client->svstag_list);

    whowas_add_history(client, false);
    whowas_off_history(client);

    monitor_notify_signoff(client);
  }

  if (client_is_user(client))
  {
    assert(client->uplink && client->uplink->server);
    assert(list_find(&client->uplink->server->child_user_list, client));

    list_remove(&client->global_node, &global_client_list);
    list_remove(&client->uplink_node, &client->uplink->server->child_user_list);
  }
  else if (client_is_server(client))
  {
    assert(client->uplink && client->uplink->server);
    assert(list_find(&client->uplink->server->child_server_list, client));

    list_remove(&client->global_node, &global_server_list);
    list_remove(&client->uplink_node, &client->uplink->server->child_server_list);
  }

  if (client->id[0])
    hash_del_id(client);
  if (client->name[0])
    hash_del_client(client);

  if (client_has_flag(client, FLAGS_IPHASH))
  {
    client_unset_flag(client, FLAGS_IPHASH);
    ipcache_record_remove(&client->addr, client_is_local(client));
  }

  assert(list_find(&dead_list, client) == NULL);
  /* Queue the client for final destruction at the tail so dead_list preserves detach order. */
  list_add_tail(client, list_make_node(), &dead_list);
}

static void
_client_exit_log_session(const struct Client *client, const char *reason)
{
  assert(client && client_is_local(client));

  if (client_is_user(client))
  {
    log_write(LOG_TYPE_USER,
              "SESSION END: nick=\"%s\" user=\"%s\" host=\"%s\" ip=\"%s\" "
              "realhost=\"%s\" acct=\"%s\" duration=\"%s\" "
              "sent=%juB recv=%juB msgs_sent=%ju msgs_recv=%ju "
              "class=\"%s\" oper=\"%s\" reason=\"%s\"",
              client->name, client->username, client->host, client->sockhost, client->realhost, client->account,
              time_format_duration(client_get_session_duration(client)),
              client->connection->send.bytes,
              client->connection->recv.bytes,
              client->connection->send.messages,
              client->connection->recv.messages,
              client_get_class_name(client),
              client->connection->oper_auth_name ? client->connection->oper_auth_name : "-", reason);
  }
  else if (client_is_server(client))
  {
    log_write(LOG_TYPE_IRCD,
              "LINK END: name=\"%s\" ip=\"%s\" duration=\"%s\" "
              "sent=%juB recv=%juB msgs_sent=%ju msgs_recv=%ju "
              "class=\"%s\" reason=\"%s\"",
              client->name, client->sockhost,
              time_format_duration(client_get_session_duration(client)),
              client->connection->send.bytes,
              client->connection->recv.bytes,
              client->connection->send.messages,
              client->connection->recv.messages,
              client_get_class_name(client), reason);
  }
}

static void
_client_exit_cleanup_server_connection(struct Client *client, const char *reason)
{
  assert(client && client_is_local(client));
  assert(client_is_server(client));

  sendto_clients(USER_MODE_SERVNOTICE, SEND_RECIPIENT_OPER_ALL, SEND_TYPE_NOTICE,
                 "Link Closed: %s [ip=%s class=%s uptime=\"%s\" sent=%juKiB recv=%juKiB] (Reason: %s)",
                 client->name, client->sockhost, client_get_class_name(client),
                 time_format_duration(client_get_session_duration(client)),
                 (uintmax_t)(client->connection->send.bytes >> 10),
                 (uintmax_t)(client->connection->recv.bytes >> 10), reason);

  _client_exit_log_session(client, reason);

  assert(list_find(&local_server_list, client));
  list_remove(&client->connection->node, &local_server_list);

  server_conf_set(client, NULL);
  client_set_class(client, NULL, CLIENT_CLASS_BASE);
}

static void
_client_exit_cleanup_user_connection(struct Client *client, const char *reason)
{
  assert(client && client_is_local(client));
  assert(client_is_user(client));

  _client_exit_log_session(client, reason);

  assert(list_find(&local_client_list, client));
  list_remove(&client->connection->node, &local_client_list);

  if (client_is_oper(client))
  {
    list_node_t *node = list_find_remove(&oper_list, client);
    assert(node);

    if (node)
      list_free_node(node);
  }

  channel_invite_clear_client(client);
  accept_clear_list(&client->connection->accept_list);
  monitor_unsubscribe_all(client);

  client_set_class(client, NULL, CLIENT_CLASS_BASE);
  client_set_class(client, NULL, CLIENT_CLASS_OPER);
}

static void
_client_exit_cleanup_unregistered_connection(struct Client *client, const char *reason)
{
  assert(client && client_is_local(client));
  assert(client_is_unknown(client) || client_is_connecting(client) || client_is_handshake(client));

  if (client_is_connecting(client) || client_is_handshake(client))
    sendto_clients(USER_MODE_SERVNOTICE, SEND_RECIPIENT_OPER_ALL, SEND_TYPE_NOTICE,
                   "Link Failed: %s [ip=%s] (Reason: %s)",
                   client->name, client->sockhost, reason);

  assert(list_find(&unknown_list, client));
  list_remove(&client->connection->node, &unknown_list);

  if (client_is_connecting(client) || client_is_handshake(client))
    server_conf_set(client, NULL);

  client_set_class(client, NULL, CLIENT_CLASS_BASE);
}

void
client_exit(struct Client *client, const char *reason)
{
  assert(client && !client_is_me(client));
  assert(reason);

  if (client_has_flag(client, FLAGS_CLOSING))
    return;
  client_set_flag(client, FLAGS_CLOSING);

  /* For local clients, tear down the physical connection and its resources. */
  if (client_is_local(client))
  {
    assert(client == client->nexthop);

    if (client->connection->scheduled_exit_reason)
    {
      list_node_t *const node = list_find_remove(&abort_list, client);
      assert(node);
      list_free_node(node);
    }

    /* A TLS link can be closed before its TCP connect or TLS handshake completes. */
    if (client_is_connecting(client) && !client_has_tls(client))
    {
      const struct ConnectItem *const connect = server_conf_get(client);
      assert(connect);
      if (connect->flags & CONNECT_FLAG_USE_TLS)
        client_set_dead(client);
    }

    if (client_is_server(client))
    {
      server_schedule_reconnect(client);

      /*
       * Queue a final "dying gasp" SQUIT message to inform the remote server that we
       * are the ones initiating the split. This is not sent if the exit was triggered
       * by a remote SQUIT for this link.
       */
      if (!client_has_flag(client, FLAGS_SQUIT))
        sendto_one(client, ":%s SQUIT %s :%s", me.id, me.id, reason);
    }

    sendto_one(client, "ERROR :Closing Link: %s (%s)", client->host, reason);
    _client_exit_teardown_connection(client);
  }

  client_set_dead(client);
  hook_dispatch(client_is_local(client) ? ircd_hook_client_exit_local : ircd_hook_client_exit_remote,
                &(ircd_hook_client_exit_ctx){ .client = client, .reason = reason });

  /*
   * Clean up high-level application state for local clients. This MUST be done before network
   * propagation to ensure that broadcast lists like `local_server_list` are correct before
   * they are used by sendto_servers().
   */
  if (client_is_local(client))
  {
    if (client_is_user(client))
      _client_exit_cleanup_user_connection(client, reason);
    else if (client_is_server(client))
      _client_exit_cleanup_server_connection(client, reason);
    else
      _client_exit_cleanup_unregistered_connection(client, reason);
  }

  /* Propagate the departure news across the IRC network. */
  _client_exit_notify_network(client, reason);

  /* Perform the final, irreversible detachment from all data structures and schedule the memory for deallocation. */
  _client_exit_detach(client);
}

void
client_exit_fmt(struct Client *client, const char *format, ...)
{
  char reason[IRCD_BUFSIZE];
  va_list args;

  va_start(args, format);
  vsnprintf(reason, sizeof(reason), format, args);
  va_end(args);

  client_exit(client, reason);
}

bool
client_schedule_exit(struct Client *client, const char *reason)
{
  assert(client && client_is_local(client));
  assert(reason);

  if (client_is_defunct(client))
    return false;

  client_set_dead(client);

  io_free(client->connection->scheduled_exit_reason);
  client->connection->scheduled_exit_reason = io_strdup(reason);

  dbuf_queue_clear(&client->connection->recv_queue);
  dbuf_queue_clear(&client->connection->send_queue);

  assert(list_find(&abort_list, client) == NULL);
  list_add_tail(client, list_make_node(), &abort_list);
  return true;
}

bool
client_schedule_exit_fmt(struct Client *client, const char *format, ...)
{
  assert(client && client_is_local(client));
  assert(format);

  if (client_is_defunct(client))
    return false;

  char reason[IRCD_BUFSIZE];
  va_list args;

  va_start(args, format);
  vsnprintf(reason, sizeof(reason), format, args);
  va_end(args);

  return client_schedule_exit(client, reason);
}

void
client_schedule_exit_on_io_failure(struct Client *client, enum client_io_operation operation,
                                   enum client_io_failure failure, int error_code)
{
  assert(client && client_is_local(client));

  if (client_is_defunct(client))
    return;

  const char *operation_name = NULL;
  switch (operation)
  {
    case CLIENT_IO_OPERATION_READ:
      operation_name = "Read";
      break;
    case CLIENT_IO_OPERATION_WRITE:
      operation_name = "Write";
      break;
    default:
      operation_name = "IO";
      break;
  }

  const char *failure_reason = NULL;
  switch (failure)
  {
    case CLIENT_IO_FAILURE_PEER_CLOSED:
      failure_reason = "Connection closed by peer";
      break;
    case CLIENT_IO_FAILURE_ERROR:
      failure_reason = error_code ? strerror(error_code) : "Unknown error";
      break;
    default:
      failure_reason = "Unknown error";
      break;
  }

  client_schedule_exit_fmt(client, "%s failed: %s", operation_name, failure_reason);
}

void
client_process_deferred_actions(void)
{
  struct Client *client;
  while ((client = list_peek_head(&abort_list)))
  {
    assert(client_is_local(client));
    assert(client_is_dead(client));

    client_exit(client, client->connection->scheduled_exit_reason);
  }

  list_node_t *node;
  while ((node = list_pop_head(&dead_list)))
  {
    client = node->data;
    assert(client);

    list_free_node(node);

    _client_destroy(client);
  }
}

static void
_client_normalize_ipv6_address_string(char *addr_string, size_t addr_string_size)
{
  assert(addr_string);
  assert(addr_string_size > 0);

  if (addr_string[0] == ':' && addr_string[1] == ':')
  {
    const size_t len = strlen(addr_string);
    if (len + 2 <= addr_string_size)
    {
      memmove(addr_string + 1, addr_string, len + 1);
      addr_string[0] = '0';
    }
  }
}

static void
_client_reject_connection_server_full(struct io_socket *client_socket, const struct Listener *listener, const char *remote_addr_str)
{
  assert(client_socket);
  assert(listener);
  assert(remote_addr_str);

  static uintmax_t rate = 0;
  char endpoint[ADDRESS_ENDPOINT_BUFSIZE];
  sendto_clients_ratelimited(&rate, "Refused connection from %s on listener %s: server full",
                             remote_addr_str, listener_format_endpoint(listener, endpoint, sizeof(endpoint)));

  io_socket_close(client_socket);
}

static enum client_connection_policy_result
_client_check_connection_policy(const struct io_addr *addr)
{
  if (conf_exempt_find(addr))
    return CLIENT_CONNECTION_POLICY_ALLOWED;

  if (conf_deny_find(addr))
    return CLIENT_CONNECTION_POLICY_DLINED;

  if (!ipcache_throttle_allow(addr))
    return CLIENT_CONNECTION_POLICY_THROTTLED;

  return CLIENT_CONNECTION_POLICY_ALLOWED;
}

static void
_client_reject_connection_by_policy(struct io_socket *client_socket, const struct Listener *listener,
                                    const char *remote_addr_str, enum client_connection_policy_result result)
{
  assert(client_socket);
  assert(listener);
  assert(remote_addr_str);
  assert(result == CLIENT_CONNECTION_POLICY_DLINED || result == CLIENT_CONNECTION_POLICY_THROTTLED);

  char endpoint[ADDRESS_ENDPOINT_BUFSIZE];
  log_write(LOG_TYPE_DEBUG, "Refused connection from %s on listener %s: %s",
            remote_addr_str, listener_format_endpoint(listener, endpoint, sizeof(endpoint)),
            result == CLIENT_CONNECTION_POLICY_DLINED ? "D-lined" : "Throttled");

  io_socket_close(client_socket);
}

static void
_client_tls_handshake_complete(struct io_socket *socket, enum io_socket_tls_handshake_status status,
                               int system_error, const char *tls_error, void *context)
{
  struct Client *const client = context;
  assert(client && client_is_local(client));

  if (client_is_defunct(client))
    return;

  assert(client->connection->socket == socket);

  switch (status)
  {
    case IO_SOCKET_TLS_HANDSHAKE_SUCCESS:
      break;
    case IO_SOCKET_TLS_HANDSHAKE_INIT_FAILED:
      client_set_dead(client);
      if (system_error)
        client_exit_fmt(client, "TLS session initialization failed: %s", strerror(system_error));
      else
        client_exit(client, "TLS session initialization failed");
      return;
    case IO_SOCKET_TLS_HANDSHAKE_FAILED:
      client_set_dead(client);
      client_exit_fmt(client, "%s", tls_error ? tls_error : "Error during TLS handshake");
      return;
    case IO_SOCKET_TLS_HANDSHAKE_WATCH_FAILED:
      client_schedule_exit_fmt(client, "TLS handshake watch registration failed: %s", strerror(system_error));
      return;
  }

  assert(client->tls_cipher == NULL);
  client->tls_cipher = io_strdup(io_socket_tls_get_cipher(socket));
  io_socket_tls_get_peer_certificate_fingerprint(socket, &client->tls_certfp);

  if (client_is_connecting(client))
    server_start_irc_handshake(client);
  else
  {
    assert(client_is_unknown(client));
    lookup_start(client);
  }
}

void
client_start_tls_handshake(struct Client *client)
{
  assert(client && client_is_local(client));
  assert(client_is_connecting(client) || client_is_unknown(client));

  client_update_activity_timeout(client);

  const tls_role_t role = client_is_connecting(client) ? TLS_ROLE_CLIENT : TLS_ROLE_SERVER;
  if (io_socket_tls_handshake_async(client->connection->socket, role, _client_tls_handshake_complete, client) == -1)
  {
    const int system_error = errno;
    client_set_dead(client);
    client_exit_fmt(client, "Could not start TLS handshake: %s", strerror(system_error));
  }
}

static void
_client_begin_local_connection_ingress(struct Client *client)
{
  assert(client && client_is_local(client));
  assert(client->connection->socket);
  assert(client->connection->listener);

  if (listener_has_flag(client->connection->listener, LISTENER_TLS))
  {
    client_start_tls_handshake(client);
    return;
  }

  client_update_activity_timeout(client);
  lookup_start(client);
}

static struct Client *
_client_create_accepted_local_connection(struct io_socket *client_socket, struct Listener *listener,
                                         const struct io_addr *remote_addr, const char *remote_addr_str)
{
  assert(client_socket);
  assert(listener);
  assert(remote_addr);
  assert(remote_addr_str);

  struct Client *const client = client_create_local();
  client->connection->socket = client_socket;

  address_copy(&client->addr, remote_addr);

  strlcpy(client->sockhost, remote_addr_str, sizeof(client->sockhost));
  _client_normalize_ipv6_address_string(client->sockhost, sizeof(client->sockhost));

  strlcpy(client->host, client->sockhost, sizeof(client->host));

  client->connection->listener = listener;
  listener_retain(listener);

  list_add(client, &client->connection->node, &unknown_list);

  return client;
}

void
client_process_accepted_connection(struct io_socket *client_socket, struct Listener *listener,
                                   const struct io_addr *remote_addr, const char *remote_addr_str)
{
  assert(client_socket);
  assert(listener);
  assert(remote_addr);
  assert(remote_addr_str);

  enum { CLIENT_ADMISSION_FD_RESERVE = 10 };
  if (io_socket_context_available_slots(ircd_socket_context) < CLIENT_ADMISSION_FD_RESERVE)
  {
    _client_reject_connection_server_full(client_socket, listener, remote_addr_str);
    return;
  }

  const enum client_connection_policy_result result = _client_check_connection_policy(remote_addr);
  if (result != CLIENT_CONNECTION_POLICY_ALLOWED)
  {
    _client_reject_connection_by_policy(client_socket, listener, remote_addr_str, result);
    return;
  }

  struct Client *const client =
    _client_create_accepted_local_connection(client_socket, listener, remote_addr, remote_addr_str);
  _client_begin_local_connection_ingress(client);
}
