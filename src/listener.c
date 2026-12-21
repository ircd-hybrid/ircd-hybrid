/*
 * SPDX-FileCopyrightText: 1999-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file listener.c
 * \brief Implementation for handling listening sockets.
 */

#include <assert.h>
#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "event.h"
#include "io_socket.h"
#include "io_string.h"
#include "io_time.h"
#include "log.h"
#include "memory.h"
#include "tls.h"

#include "client.h"
#include "conf.h"
#include "ircd.h"
#include "ircd_defs.h"
#include "listener.h"
#include "send.h"

static list_t listener_list;

static void _listener_accept_ready(struct io_socket *, void *);
static void _listener_close(struct Listener *);

const list_t *
listener_get_list(void)
{
  return &listener_list;
}

const char *
listener_format_endpoint(const struct Listener *listener, char *buffer, size_t buffer_size)
{
  return address_endpoint_to_string(&listener->addr, buffer, buffer_size) ? buffer : "<unknown>";
}

static struct Listener *
_listener_create(const struct io_addr *addr)
{
  struct Listener *const listener = io_calloc(sizeof(*listener));
  address_copy(&listener->addr, addr);

  list_add_tail(listener, &listener->node, &listener_list);

  return listener;
}

static void
_listener_destroy(struct Listener *listener)
{
  list_remove(&listener->node, &listener_list);
  io_free(listener->name);
  io_free(listener);
}

enum
{
  LISTENER_ACCEPT_ATTEMPT_LIMIT = 128,
  LISTENER_ACCEPT_RETRY_DELAY_MS = 1000
};

static bool
_listener_watch_accept(struct Listener *listener, struct io_socket *socket)
{
  if (io_socket_watch_read(socket, _listener_accept_ready, listener) == 0)
    return true;

  const int error = errno;
  char endpoint[ADDRESS_ENDPOINT_BUFSIZE];
  log_write(LOG_TYPE_IRCD, "Failed to register accept watcher for listener %s: %s",
            listener_format_endpoint(listener, endpoint, sizeof(endpoint)), strerror(error));
  return false;
}

static void
_listener_rearm_accept(void *context)
{
  struct Listener *const listener = context;
  assert(listener_is_active(listener));

  if (!_listener_watch_accept(listener, listener->socket))
    _listener_close(listener);
}

static void
_listener_pause_accept(struct Listener *listener, const struct io_socket_accept_result *failure)
{
  char endpoint_buffer[ADDRESS_ENDPOINT_BUFSIZE];
  const char *const endpoint = listener_format_endpoint(listener, endpoint_buffer, sizeof(endpoint_buffer));
  const char *const reason = io_socket_accept_status_to_string(failure->status);

  if (failure->system_error)
    log_write(LOG_TYPE_IRCD, "Accept paused on listener %s: %s: %s",
              endpoint, reason, strerror(failure->system_error));
  else
    log_write(LOG_TYPE_IRCD, "Accept paused on listener %s: %s", endpoint, reason);

  if (listener->accept_retry_event == NULL)
    listener->accept_retry_event =
      event_create(ircd_event_manager, "listener_accept_retry", _listener_rearm_accept,
                   LISTENER_ACCEPT_RETRY_DELAY_MS, true, listener);

  const event_status_t status = event_schedule(listener->accept_retry_event);
  if (status != EVENT_SUCCESS)
  {
    log_write(LOG_TYPE_IRCD, "Failed to schedule accept retry on listener %s: %s",
              endpoint, event_status_to_string(status));
    _listener_close(listener);
  }
}

static void
_listener_accept_ready(struct io_socket *socket, void *context)
{
  struct Listener *const listener = context;
  (void)socket;
  assert(listener);
  assert(listener->socket == socket);

  const char *const description =
    listener_has_flag(listener, LISTENER_TLS) ? "Incoming TLS connection" : "Incoming connection";
  struct io_socket_accept_result failure = { .status = IO_SOCKET_ACCEPT_SUCCESS };

  listener_retain(listener);

  for (unsigned int attempt = 0;
       attempt < LISTENER_ACCEPT_ATTEMPT_LIMIT && listener_is_active(listener); ++attempt)
  {
    struct io_addr remote_addr;

    const struct io_socket_accept_result result =
      io_socket_accept(listener->socket, &remote_addr, description);
    if (result.status != IO_SOCKET_ACCEPT_SUCCESS)
    {
      if (result.status == IO_SOCKET_ACCEPT_CONNECTION_ABORTED)
        continue;

      if (result.status != IO_SOCKET_ACCEPT_WOULD_BLOCK)
        failure = result;
      break;
    }

    struct io_socket *const client_socket = result.socket;
    char remote_addr_str[HOSTIPLEN + 1];
    if (!address_to_string(&remote_addr, remote_addr_str, sizeof(remote_addr_str)))
    {
      char endpoint[ADDRESS_ENDPOINT_BUFSIZE];
      log_write(LOG_TYPE_IRCD, "Failed to format peer address on listener %s",
                listener_format_endpoint(listener, endpoint, sizeof(endpoint)));
      io_socket_close(client_socket);
      continue;
    }

    client_process_accepted_connection(client_socket, listener, &remote_addr, remote_addr_str);
  }

  if (listener_is_active(listener))
  {
    if (failure.status == IO_SOCKET_ACCEPT_SUCCESS)
      _listener_rearm_accept(listener);
    else
      _listener_pause_accept(listener, &failure);
  }

  listener_release(listener);
}

/**
 * @var LISTEN_BACKLOG
 * @brief Enumeration for the backlog argument in the listen() function.
 *
 * This enum specifies the maximum length of the queue of pending connections
 * that the listen() function can handle. When a connection request arrives
 * and the queue is full, the request may be refused, depending on the system's
 * behavior.
 */
enum { LISTEN_BACKLOG = 511 };

static bool
_listener_finalize(struct Listener *listener)
{
  char buf[HOSTIPLEN + 1];

  if (!address_to_string(&listener->addr, buf, sizeof(buf)))
  {
    log_write(LOG_TYPE_IRCD, "listener_finalize: address_to_string() failed for listener");
    return false;
  }

  if (buf[0] == ':' && buf[1] == ':')
  {
    memmove(buf + 1, buf, sizeof(buf) - 1);
    buf[0] = '0';
  }

  io_free(listener->name);
  listener->name = io_strdup(buf);

  const unsigned int listen_flags =
    listener_has_flag(listener, LISTENER_DEFER) ? IO_SOCKET_LISTEN_FLAG_DEFER_ACCEPT : 0;
  struct io_socket *const listener_socket =
    io_socket_listen(ircd_socket_context, &listener->addr, LISTEN_BACKLOG, listen_flags, "Listener socket");
  if (listener_socket == NULL)
  {
    const int error = errno;
    char endpoint[ADDRESS_ENDPOINT_BUFSIZE];
    log_write(LOG_TYPE_IRCD, "Failed to initialize listener for %s: %s",
              listener_format_endpoint(listener, endpoint, sizeof(endpoint)), strerror(error));
    return false;
  }

  if (!_listener_watch_accept(listener, listener_socket))
  {
    io_socket_close(listener_socket);
    return false;
  }

  listener->socket = listener_socket;
  return true;
}

static struct Listener *
_listener_find(const struct io_addr *addr)
{
  struct Listener *last_closed = NULL;

  list_node_t *node;
  LIST_FOREACH(node, listener_list.head)
  {
    struct Listener *const listener = node->data;
    if (!address_endpoint_equal(addr, &listener->addr))
      continue;

    /* Try to return an open listener, otherwise reuse a closed one */
    if (listener_is_active(listener))
      return listener;

    last_closed = listener;
  }

  return last_closed;
}

static void
_listener_close(struct Listener *listener)
{
  if (listener->accept_retry_event)
  {
    event_destroy(listener->accept_retry_event);
    listener->accept_retry_event = NULL;
  }

  if (listener->socket)
  {
    struct io_socket *const socket = listener->socket;
    listener->socket = NULL;
    io_socket_close(socket);
  }

  if (listener->ref_count)
    return;

  _listener_destroy(listener);
}

void
listener_close_all(void)
{
  list_node_t *node, *node_next;

  LIST_FOREACH_SAFE(node, node_next, listener_list.head)
    _listener_close(node->data);
}

void
listener_release(struct Listener *listener)
{
  assert(listener->ref_count > 0);

  if (--listener->ref_count == 0 && !listener_is_active(listener))
    _listener_close(listener);
}

void
listener_retain(struct Listener *listener)
{
  assert(listener);
  ++listener->ref_count;
}

listener_result_t
listener_add(uint16_t port, const char *addr_string, listener_flag_t flags)
{
  if (port == 0)
    return LISTENER_INVALID_PORT;

  if ((flags & LISTENER_TLS) && !tls_is_supported())
    return LISTENER_TLS_UNAVAILABLE;

  /* If ipv6 and no address specified we need to have two listeners; one for each protocol. */
  if (string_is_empty(addr_string))
  {
    const listener_result_t ipv4_result = listener_add(port, "0.0.0.0", flags);
    const listener_result_t ipv6_result = listener_add(port, "::", flags);

    if (ipv4_result == LISTENER_SUCCESS && ipv6_result == LISTENER_SUCCESS)
      return LISTENER_SUCCESS;

    if (ipv4_result == LISTENER_SUCCESS || ipv6_result == LISTENER_SUCCESS)
      return LISTENER_PARTIAL_SUCCESS;

    return LISTENER_INITIALIZATION_FAILED;
  }

  struct io_addr addr;
  if (!address_from_string(addr_string, &addr))
    return LISTENER_INVALID_ADDRESS;

  if (!address_set_port(&addr, port))
    return LISTENER_INVALID_ADDRESS;

  struct Listener *listener = _listener_find(&addr);
  if (listener == NULL)
    listener = _listener_create(&addr);

  listener->flags = flags;

  if (listener_is_active(listener))
    return LISTENER_SUCCESS;

  if (!_listener_finalize(listener))
  {
    _listener_close(listener);
    return LISTENER_INITIALIZATION_FAILED;
  }

  return LISTENER_SUCCESS;
}

const char *
listener_result_to_string(listener_result_t result)
{
  switch (result)
  {
    case LISTENER_SUCCESS:
      return "Success";
    case LISTENER_PARTIAL_SUCCESS:
      return "Only one wildcard listener could be initialized";
    case LISTENER_INVALID_PORT:
      return "Invalid port";
    case LISTENER_INVALID_ADDRESS:
      return "Invalid IP address";
    case LISTENER_TLS_UNAVAILABLE:
      return "TLS support is not available";
    case LISTENER_INITIALIZATION_FAILED:
      return "Listener initialization failed";
  }

  return "Unknown listener result";
}
