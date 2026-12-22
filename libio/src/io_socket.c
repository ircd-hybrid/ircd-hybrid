/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/uio.h>

#include "address.h"
#include "event.h"
#include "io_poll.h"
#include "io_socket.h"
#include "io_string.h"
#include "list.h"
#include "memory.h"
#include "tls_internal.h"

struct io_socket_connect_operation
{
  struct io_socket *socket;
  io_socket_connect_callback_fn callback;
  void *callback_context;
  event_handle_t timeout_event;
  uint64_t write_watch_id;
  bool interrupted;
};

struct io_socket_context
{
  struct io_poll *poller;
  event_manager_t event_manager;
  size_t socket_limit;
  list_t sockets;
};

struct io_socket_watch
{
  io_socket_ready_callback_fn callback;
  void *context;
};

struct io_socket_tls_handshake
{
  io_socket_tls_handshake_callback_fn callback;
  void *context;
};

enum io_socket_state
{
  IO_SOCKET_STATE_TCP_NEW,
  IO_SOCKET_STATE_TCP_CONNECTING,
  IO_SOCKET_STATE_TCP_CONNECTED,
  IO_SOCKET_STATE_TCP_FAILED,
  IO_SOCKET_STATE_LISTENING,
  IO_SOCKET_STATE_DATAGRAM
};

struct io_socket
{
  struct io_socket_context *context;
  list_node_t node;
  int fd;
  enum io_socket_state state;
  char *description;
  tls_data_t tls;
  enum io_socket_tls_state tls_state;
  struct io_socket_tls_handshake tls_handshake;
  struct io_socket_connect_operation *connect_operation;
  struct io_socket_watch read_watch;
  struct io_socket_watch write_watch;
};

struct io_socket_context *
io_socket_context_create(struct io_poll *poller, event_manager_t event_manager, size_t socket_limit)
{
  assert(poller && event_manager);

  struct io_socket_context *const context = io_calloc(sizeof(*context));
  context->poller = poller;
  context->event_manager = event_manager;
  context->socket_limit = socket_limit;
  return context;
}

int
io_socket_context_destroy(struct io_socket_context *context)
{
  if (context && !list_is_empty(&context->sockets))
  {
    errno = EBUSY;
    return -1;
  }

  io_free(context);
  return 0;
}

size_t
io_socket_context_available_slots(const struct io_socket_context *context)
{
  return context->socket_limit - list_length(&context->sockets);
}

static int
_io_socket_snapshot_compare(const void *left, const void *right)
{
  const struct io_socket_snapshot *const a = left;
  const struct io_socket_snapshot *const b = right;
  return (a->fd > b->fd) - (a->fd < b->fd);
}

int
io_socket_context_snapshot(const struct io_socket_context *context,
                           struct io_socket_snapshot **snapshot_out, size_t *count_out)
{
  const size_t count = list_length(&context->sockets);

  if (count > SIZE_MAX / sizeof(struct io_socket_snapshot))
  {
    errno = EOVERFLOW;
    return -1;
  }

  *count_out = count;
  *snapshot_out = NULL;

  if (count == 0)
    return 0;

  struct io_socket_snapshot *const snapshot = io_calloc(count * sizeof(*snapshot));
  struct io_socket_snapshot *entry = snapshot;

  const list_node_t *node;
  LIST_FOREACH(node, context->sockets.head)
  {
    const struct io_socket *const socket = node->data;
    entry->fd = socket->fd;
    strlcpy(entry->description, socket->description ? socket->description : "", sizeof(entry->description));

    if (io_socket_get_local_endpoint(socket, &entry->local_endpoint) == -1)
      address_clear(&entry->local_endpoint);
    if (io_socket_get_peer_endpoint(socket, &entry->peer_endpoint) == -1)
      address_clear(&entry->peer_endpoint);

    ++entry;
  }

  qsort(snapshot, count, sizeof(*snapshot), _io_socket_snapshot_compare);
  *snapshot_out = snapshot;
  return 0;
}

static bool
_io_socket_configure(int fd, enum io_socket_state state)
{
  if (fcntl(fd, F_SETFD, FD_CLOEXEC) == -1)
    return false;

  const int status_flags = fcntl(fd, F_GETFL, 0);
  if (status_flags == -1 || fcntl(fd, F_SETFL, status_flags | O_NONBLOCK) == -1)
    return false;

  if (state != IO_SOCKET_STATE_DATAGRAM)
  {
    const int enabled = 1;
    setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &enabled, sizeof(enabled));
  }

  return true;
}

/*
 * stolen from squid - its a neat (but overused! :) routine which we
 * can use to see whether we can ignore this errno or not. It is
 * generally useful for non-blocking network IO related errnos.
 *     -- adrian
 */
bool
io_socket_errno_is_transient(int error_code)
{
  switch (error_code)
  {
    case EINPROGRESS:
    case EALREADY:
    case EWOULDBLOCK:
#if EAGAIN != EWOULDBLOCK
    case EAGAIN:
#endif
    case EINTR:
#ifdef ERESTART
    case ERESTART:
#endif
      return true;
    default:
      return false;
  }
}

static void
_io_socket_connect_operation_destroy(struct io_socket_connect_operation *operation)
{
  assert(operation);

  struct io_socket *const socket = operation->socket;
  assert(socket->state == IO_SOCKET_STATE_TCP_CONNECTING);
  assert(socket->connect_operation == operation);
  socket->connect_operation = NULL;

  if (operation->timeout_event)
    event_destroy(operation->timeout_event);

  if (operation->write_watch_id)
    io_poll_unwatch_write(socket->context->poller, socket->fd, operation->write_watch_id);

  io_free(operation);
}

static void
_io_socket_connect_complete(struct io_socket_connect_operation *operation, enum io_socket_connect_status status,
                            int system_error)
{
  assert(operation);

  struct io_socket *const socket = operation->socket;
  const io_socket_connect_callback_fn callback = operation->callback;
  void *const callback_context = operation->callback_context;

  _io_socket_connect_operation_destroy(operation);
  socket->state = status == IO_SOCKET_CONNECT_SUCCESS ? IO_SOCKET_STATE_TCP_CONNECTED : IO_SOCKET_STATE_TCP_FAILED;
  callback(socket, status, system_error, callback_context);
}

static void
_io_socket_connect_on_timeout(void *context)
{
  _io_socket_connect_complete(context, IO_SOCKET_CONNECT_TIMED_OUT, 0);
}

static void
_io_socket_connect_on_write_ready(int fd, void *context)
{
  struct io_socket_connect_operation *const operation = context;
  assert(operation && operation->socket->fd == fd);

  int system_error = 0;
  socklen_t option_length = sizeof(system_error);
  if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &system_error, &option_length) == -1)
    system_error = errno;
  else if (system_error == 0 && operation->interrupted)
  {
    struct io_addr peer_endpoint;
    if (io_socket_get_peer_endpoint(operation->socket, &peer_endpoint) == -1)
      system_error = errno;
  }

  const enum io_socket_connect_status status =
    system_error == 0 ? IO_SOCKET_CONNECT_SUCCESS : IO_SOCKET_CONNECT_FAILED;
  _io_socket_connect_complete(operation, status, system_error);
}

int
io_socket_connect_tcp(struct io_socket *socket, const struct io_addr *remote_endpoint,
                      const struct io_addr *local_endpoint, io_socket_connect_callback_fn callback,
                      void *callback_context, uintmax_t timeout_ms)
{
  assert(socket);
  assert(remote_endpoint);
  assert(callback);

  if (socket->state != IO_SOCKET_STATE_TCP_NEW)
  {
    errno = socket->state == IO_SOCKET_STATE_TCP_CONNECTING ? EBUSY : EINVAL;
    return -1;
  }

  assert(socket->connect_operation == NULL);

  struct io_socket_connect_operation *const operation = io_calloc(sizeof(*operation));
  operation->socket = socket;
  operation->callback = callback;
  operation->callback_context = callback_context;

  socket->state = IO_SOCKET_STATE_TCP_CONNECTING;
  socket->connect_operation = operation;

  const socklen_t remote_length = address_get_sockaddr_length(remote_endpoint);
  if (remote_length == 0)
  {
    _io_socket_connect_complete(operation, IO_SOCKET_CONNECT_FAILED, EAFNOSUPPORT);
    return 0;
  }

  if (address_get_port(remote_endpoint) == 0)
  {
    _io_socket_connect_complete(operation, IO_SOCKET_CONNECT_FAILED, EINVAL);
    return 0;
  }

  if (local_endpoint)
  {
    const socklen_t local_length = address_get_sockaddr_length(local_endpoint);
    if (local_length == 0)
    {
      _io_socket_connect_complete(operation, IO_SOCKET_CONNECT_BIND_FAILED, EAFNOSUPPORT);
      return 0;
    }

    if (bind(socket->fd, address_get_sockaddr(local_endpoint), local_length) == -1)
    {
      _io_socket_connect_complete(operation, IO_SOCKET_CONNECT_BIND_FAILED, errno);
      return 0;
    }
  }

  if (timeout_ms > 0)
  {
    operation->timeout_event =
      event_create(socket->context->event_manager, "io_socket_connect_timeout", _io_socket_connect_on_timeout,
                   timeout_ms, true, operation);
    if (operation->timeout_event == NULL || event_schedule(operation->timeout_event) != EVENT_SUCCESS)
    {
      _io_socket_connect_complete(operation, IO_SOCKET_CONNECT_TIMER_FAILED, 0);
      return 0;
    }
  }

  if (connect(socket->fd, address_get_sockaddr(remote_endpoint), remote_length) == 0)
  {
    _io_socket_connect_complete(operation, IO_SOCKET_CONNECT_SUCCESS, 0);
    return 0;
  }

  const int system_error = errno;
  switch (system_error)
  {
    case EINPROGRESS:
      break;
    case EINTR:
      operation->interrupted = true;
      break;
    default:
      _io_socket_connect_complete(operation, IO_SOCKET_CONNECT_FAILED, system_error);
      return 0;
  }

  if (io_poll_watch_write(socket->context->poller, socket->fd, _io_socket_connect_on_write_ready,
                          operation, &operation->write_watch_id) == -1)
    _io_socket_connect_complete(operation, IO_SOCKET_CONNECT_WATCH_FAILED, errno);

  return 0;
}

const char *
io_socket_connect_status_to_string(enum io_socket_connect_status status)
{
  switch (status)
  {
    case IO_SOCKET_CONNECT_SUCCESS:      return "Success";
    case IO_SOCKET_CONNECT_BIND_FAILED:  return "Error during bind()";
    case IO_SOCKET_CONNECT_TIMED_OUT:    return "connect timeout";
    case IO_SOCKET_CONNECT_FAILED:       return "Error during connect()";
    case IO_SOCKET_CONNECT_TIMER_FAILED: return "Unable to schedule connect timeout";
    case IO_SOCKET_CONNECT_WATCH_FAILED: return "Unable to watch socket for connect completion";
  }

  return "Invalid socket connect status";
}

static struct io_socket *
_io_socket_adopt(struct io_socket_context *context, int fd, enum io_socket_state state,
                 const char *description, int *system_error_out)
{
  assert(state == IO_SOCKET_STATE_TCP_NEW ||
         state == IO_SOCKET_STATE_TCP_CONNECTED ||
         state == IO_SOCKET_STATE_DATAGRAM);

  *system_error_out = 0;

  if (fd >= io_poll_fd_limit(context->poller))
  {
    close(fd);
    return NULL;
  }

  if (!_io_socket_configure(fd, state))
  {
    *system_error_out = errno;
    close(fd);
    return NULL;
  }

  struct io_socket *const socket = io_calloc(sizeof(*socket));
  socket->context = context;
  socket->fd = fd;
  socket->state = state;
  if (description)
    socket->description = io_strndup(description, IO_SOCKET_DESCRIPTION_MAX);

  list_add_tail(socket, &socket->node, &context->sockets);
  return socket;
}

static struct io_socket *
_io_socket_create(struct io_socket_context *context, int family, enum io_socket_state state,
                  const char *description)
{
  assert(state == IO_SOCKET_STATE_TCP_NEW || state == IO_SOCKET_STATE_DATAGRAM);

  if (family != AF_INET && family != AF_INET6)
  {
    errno = EAFNOSUPPORT;
    return NULL;
  }

  if (io_socket_context_available_slots(context) == 0)
  {
    errno = ENFILE;
    return NULL;
  }

  const bool datagram = state == IO_SOCKET_STATE_DATAGRAM;
  const int fd = socket(family, datagram ? SOCK_DGRAM : SOCK_STREAM, datagram ? IPPROTO_UDP : IPPROTO_TCP);
  if (fd < 0)
    return NULL;

  int system_error;
  struct io_socket *const socket =
    _io_socket_adopt(context, fd, state, description, &system_error);
  if (socket == NULL)
    errno = system_error ? system_error : EMFILE;

  return socket;
}

struct io_socket *
io_socket_create_tcp(struct io_socket_context *context, int family, const char *description)
{
  return _io_socket_create(context, family, IO_SOCKET_STATE_TCP_NEW, description);
}

struct io_socket *
io_socket_create_udp(struct io_socket_context *context, int family, const char *description)
{
  return _io_socket_create(context, family, IO_SOCKET_STATE_DATAGRAM, description);
}

static bool
_io_socket_enable_deferred_accept(int fd)
{
  (void)fd;

#ifdef TCP_DEFER_ACCEPT
  const int timeout_seconds = 1;
  if (setsockopt(fd, IPPROTO_TCP, TCP_DEFER_ACCEPT, &timeout_seconds, sizeof(timeout_seconds)) == -1)
    return false;
#endif

#ifdef SO_ACCEPTFILTER
  const struct accept_filter_arg filter = { .af_name = "dataready" };
  if (setsockopt(fd, SOL_SOCKET, SO_ACCEPTFILTER, &filter, sizeof(filter)) == -1)
    return false;
#endif

  return true;
}

struct io_socket *
io_socket_listen(struct io_socket_context *context, const struct io_addr *bind_addr, int backlog,
                 unsigned int flags, const char *description)
{
  if (backlog <= 0 || flags & ~(unsigned int)IO_SOCKET_LISTEN_FLAG_DEFER_ACCEPT)
  {
    errno = EINVAL;
    return NULL;
  }

  struct io_socket *const listener =
    io_socket_create_tcp(context, address_get_family(bind_addr), description);
  if (listener == NULL)
    return NULL;

  const int enabled = 1;
  if (setsockopt(listener->fd, SOL_SOCKET, SO_REUSEADDR, &enabled, sizeof(enabled)) == -1)
    goto fail;

#ifdef IPV6_V6ONLY
  if (address_is_ipv6(bind_addr) &&
      setsockopt(listener->fd, IPPROTO_IPV6, IPV6_V6ONLY, &enabled, sizeof(enabled)) == -1)
    goto fail;
#endif

  if (bind(listener->fd, address_get_sockaddr(bind_addr), address_get_sockaddr_length(bind_addr)) == -1 ||
      listen(listener->fd, backlog) == -1)
    goto fail;

  listener->state = IO_SOCKET_STATE_LISTENING;

  if ((flags & IO_SOCKET_LISTEN_FLAG_DEFER_ACCEPT) && !_io_socket_enable_deferred_accept(listener->fd))
    goto fail;

  return listener;

fail:
  const int error = errno;
  io_socket_close(listener);
  errno = error;
  return NULL;
}

static void
_io_socket_unwatch(struct io_socket *socket)
{
  io_poll_unwatch(socket->context->poller, socket->fd);
  socket->read_watch = (struct io_socket_watch){ 0 };
  socket->write_watch = (struct io_socket_watch){ 0 };
}

void
io_socket_close(struct io_socket *socket)
{
  struct io_socket_context *const context = socket->context;

  assert((socket->state == IO_SOCKET_STATE_TCP_CONNECTING) == (socket->connect_operation != NULL));
  assert(socket->state == IO_SOCKET_STATE_TCP_CONNECTED || socket->tls_state == IO_SOCKET_TLS_PLAINTEXT);

  _io_socket_unwatch(socket);

  if (socket->connect_operation)
    _io_socket_connect_operation_destroy(socket->connect_operation);

  if (socket->tls_state == IO_SOCKET_TLS_ESTABLISHED)
    tls_session_close_notify(&socket->tls);

  if (socket->tls_state != IO_SOCKET_TLS_PLAINTEXT)
    tls_session_deinit(&socket->tls);

  close(socket->fd);

  list_remove(&socket->node, &context->sockets);
  io_free(socket->description);
  io_free(socket);
}

static int
_io_socket_validate_endpoint(const struct io_addr *endpoint, socklen_t length)
{
  const size_t family_end = offsetof(struct sockaddr_storage, ss_family) + sizeof(endpoint->ss.ss_family);
  if ((size_t)length < family_end || (size_t)length > sizeof(endpoint->ss))
    return EINVAL;

  const socklen_t expected_length = address_get_sockaddr_length(endpoint);
  if (expected_length == 0)
    return EAFNOSUPPORT;

  return length < expected_length ? EINVAL : 0;
}

struct io_socket_accept_result
io_socket_accept(struct io_socket *listener, struct io_addr *peer_endpoint, const char *description)
{
  assert(listener);
  assert(peer_endpoint);

  if (listener->state != IO_SOCKET_STATE_LISTENING)
    return (struct io_socket_accept_result)
    {
      .status = IO_SOCKET_ACCEPT_NOT_LISTENING,
      .system_error = EINVAL
    };

  struct io_socket_context *const context = listener->context;

  if (io_socket_context_available_slots(context) == 0)
    return (struct io_socket_accept_result){ .status = IO_SOCKET_ACCEPT_CONTEXT_LIMIT };

  struct io_addr endpoint;
  socklen_t endpoint_length;
  int fd;
  do
  {
    address_clear(&endpoint);

    endpoint_length = sizeof(endpoint.ss);
    fd = accept(listener->fd, (struct sockaddr *)&endpoint.ss, &endpoint_length);
  } while (fd == -1 && errno == EINTR);

  if (fd == -1)
  {
    const int system_error = errno;
    enum io_socket_accept_status status;

    switch (system_error)
    {
      case EAGAIN:
#if EAGAIN != EWOULDBLOCK
      case EWOULDBLOCK:
#endif
        status = IO_SOCKET_ACCEPT_WOULD_BLOCK;
        break;
      case ECONNABORTED:
        status = IO_SOCKET_ACCEPT_CONNECTION_ABORTED;
        break;
      default:
        status = IO_SOCKET_ACCEPT_SYSCALL_FAILED;
        break;
    }

    return (struct io_socket_accept_result){ .status = status, .system_error = system_error };
  }

  const int endpoint_error = _io_socket_validate_endpoint(&endpoint, endpoint_length);
  if (endpoint_error)
  {
    close(fd);
    return (struct io_socket_accept_result)
    {
      .status = IO_SOCKET_ACCEPT_INVALID_PEER_ENDPOINT,
      .system_error = endpoint_error
    };
  }

  address_unmap_ipv4(&endpoint);

  int system_error;
  struct io_socket *const socket =
    _io_socket_adopt(context, fd, IO_SOCKET_STATE_TCP_CONNECTED, description, &system_error);
  if (socket == NULL)
    return (struct io_socket_accept_result)
    {
      .status = system_error ? IO_SOCKET_ACCEPT_SETUP_FAILED : IO_SOCKET_ACCEPT_FD_LIMIT,
      .system_error = system_error
    };

  *peer_endpoint = endpoint;
  return (struct io_socket_accept_result){ .status = IO_SOCKET_ACCEPT_SUCCESS, .socket = socket };
}

const char *
io_socket_accept_status_to_string(enum io_socket_accept_status status)
{
  switch (status)
  {
    case IO_SOCKET_ACCEPT_SUCCESS:               return "success";
    case IO_SOCKET_ACCEPT_WOULD_BLOCK:           return "accept queue empty";
    case IO_SOCKET_ACCEPT_CONNECTION_ABORTED:    return "connection aborted";
    case IO_SOCKET_ACCEPT_CONTEXT_LIMIT:         return "socket context limit reached";
    case IO_SOCKET_ACCEPT_FD_LIMIT:              return "accepted descriptor outside poller range";
    case IO_SOCKET_ACCEPT_INVALID_PEER_ENDPOINT: return "invalid peer endpoint returned by accept()";
    case IO_SOCKET_ACCEPT_SYSCALL_FAILED:        return "accept() failed";
    case IO_SOCKET_ACCEPT_SETUP_FAILED:          return "accepted socket setup failed";
    case IO_SOCKET_ACCEPT_NOT_LISTENING:         return "socket is not listening";
  }

  return "unknown socket accept status";
}

void
io_socket_set_description_fmt(struct io_socket *socket, const char *format, ...)
{
  char *description = NULL;

  if (format)
  {
    char buffer[IO_SOCKET_DESCRIPTION_MAX + 1];
    va_list args;

    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    description = io_strdup(buffer);
  }

  io_free(socket->description);
  socket->description = description;
}

int
io_socket_fd(const struct io_socket *socket)
{
  return socket->fd;
}

static int
_io_socket_get_endpoint(const struct io_socket *socket, bool peer, struct io_addr *endpoint)
{
  assert(socket);
  assert(endpoint);

  struct io_addr address = { 0 };
  socklen_t length = sizeof(address.ss);
  struct sockaddr *const storage = (struct sockaddr *)&address.ss;
  const int result = peer ? getpeername(socket->fd, storage, &length) :
                            getsockname(socket->fd, storage, &length);
  if (result == -1)
    return -1;

  const int endpoint_error = _io_socket_validate_endpoint(&address, length);
  if (endpoint_error)
  {
    errno = endpoint_error;
    return -1;
  }

  address_unmap_ipv4(&address);
  *endpoint = address;
  return 0;
}

int
io_socket_get_local_endpoint(const struct io_socket *socket, struct io_addr *endpoint)
{
  return _io_socket_get_endpoint(socket, false, endpoint);
}

int
io_socket_get_peer_endpoint(const struct io_socket *socket, struct io_addr *endpoint)
{
  return _io_socket_get_endpoint(socket, true, endpoint);
}

ssize_t
io_socket_recvfrom(struct io_socket *socket, void *buffer, size_t length, struct io_addr *source_endpoint)
{
  assert(socket);
  assert(buffer || length == 0);
  assert(source_endpoint);

  if (socket->state != IO_SOCKET_STATE_DATAGRAM)
  {
    errno = EOPNOTSUPP;
    return -1;
  }

  if (length > (size_t)SSIZE_MAX)
  {
    errno = EINVAL;
    return -1;
  }

  struct io_addr source;
  struct iovec payload = { .iov_base = buffer, .iov_len = length };
  struct msghdr message;
  ssize_t received;
  do
  {
    address_clear(&source);

    message = (struct msghdr)
    {
      .msg_name = &source.ss,
      .msg_namelen = sizeof(source.ss),
      .msg_iov = &payload,
      .msg_iovlen = 1
    };

    received = recvmsg(socket->fd, &message, 0);
  } while (received == -1 && errno == EINTR);

  if (received == -1)
    return -1;

  if (message.msg_flags & MSG_TRUNC || (size_t)received > length)
  {
    errno = EMSGSIZE;
    return -1;
  }

  if (_io_socket_validate_endpoint(&source, message.msg_namelen))
  {
    errno = EBADMSG;
    return -1;
  }

  *source_endpoint = source;
  return received;
}

ssize_t
io_socket_sendto(struct io_socket *socket, const void *buffer, size_t length,
                 const struct io_addr *destination_endpoint)
{
  assert(socket);
  assert(buffer || length == 0);
  assert(destination_endpoint);

  if (socket->state != IO_SOCKET_STATE_DATAGRAM)
  {
    errno = EOPNOTSUPP;
    return -1;
  }

  if (length > (size_t)SSIZE_MAX)
  {
    errno = EINVAL;
    return -1;
  }

  const socklen_t address_length = address_get_sockaddr_length(destination_endpoint);
  if (address_length == 0)
  {
    errno = EAFNOSUPPORT;
    return -1;
  }

  ssize_t sent;
  do
    sent = sendto(socket->fd, buffer, length, 0,
                  address_get_sockaddr(destination_endpoint), address_length);
  while (sent == -1 && errno == EINTR);

  return sent;
}

static void
_io_socket_watch_dispatch(struct io_socket *socket, struct io_socket_watch *watch)
{
  const struct io_socket_watch ready_watch = *watch;
  assert(ready_watch.callback);

  *watch = (struct io_socket_watch){ 0 };
  ready_watch.callback(socket, ready_watch.context);
}

static void
_io_socket_read_ready(int fd, void *context)
{
  struct io_socket *const socket = context;
  assert(socket->fd == fd);

  (void)fd;
  _io_socket_watch_dispatch(socket, &socket->read_watch);
}

static void
_io_socket_write_ready(int fd, void *context)
{
  struct io_socket *const socket = context;
  assert(socket->fd == fd);

  (void)fd;
  _io_socket_watch_dispatch(socket, &socket->write_watch);
}

static int
_io_socket_watch_set(struct io_socket *socket, bool write, io_socket_ready_callback_fn callback, void *context)
{
  assert(socket);

  if (callback == NULL)
  {
    errno = EINVAL;
    return -1;
  }

  switch (socket->state)
  {
    case IO_SOCKET_STATE_TCP_NEW:
    case IO_SOCKET_STATE_TCP_FAILED:
      errno = ENOTCONN;
      return -1;
    case IO_SOCKET_STATE_TCP_CONNECTING:
      errno = EBUSY;
      return -1;
    case IO_SOCKET_STATE_LISTENING:
      if (write)
      {
        errno = EOPNOTSUPP;
        return -1;
      }
      break;
    case IO_SOCKET_STATE_TCP_CONNECTED:
    case IO_SOCKET_STATE_DATAGRAM:
      break;
  }

  switch (socket->tls_state)
  {
    case IO_SOCKET_TLS_PLAINTEXT:
    case IO_SOCKET_TLS_ESTABLISHED:
      break;
    case IO_SOCKET_TLS_HANDSHAKING:
      errno = EBUSY;
      return -1;
    case IO_SOCKET_TLS_FAILED:
      errno = ENOTCONN;
      return -1;
  }

  struct io_poll *const poller = socket->context->poller;
  const int result = write ? io_poll_watch_write(poller, socket->fd, _io_socket_write_ready, socket, NULL) :
                             io_poll_watch_read(poller, socket->fd, _io_socket_read_ready, socket);
  if (result == -1)
    return -1;

  struct io_socket_watch *const watch = write ? &socket->write_watch : &socket->read_watch;
  *watch = (struct io_socket_watch){ .callback = callback, .context = context };
  return 0;
}

int
io_socket_watch_read(struct io_socket *socket, io_socket_ready_callback_fn callback, void *context)
{
  return _io_socket_watch_set(socket, false, callback, context);
}

int
io_socket_watch_write(struct io_socket *socket, io_socket_ready_callback_fn callback, void *context)
{
  return _io_socket_watch_set(socket, true, callback, context);
}

static void
_io_socket_tls_handshake_complete(struct io_socket *socket, enum io_socket_tls_handshake_status status,
                                  int system_error, const char *tls_error)
{
  const struct io_socket_tls_handshake handshake = socket->tls_handshake;
  assert(handshake.callback);
  assert(socket->state == IO_SOCKET_STATE_TCP_CONNECTED);
  assert(socket->tls_state == IO_SOCKET_TLS_HANDSHAKING);

  socket->tls_handshake = (struct io_socket_tls_handshake){ 0 };
  socket->tls_state = status == IO_SOCKET_TLS_HANDSHAKE_SUCCESS ? IO_SOCKET_TLS_ESTABLISHED : IO_SOCKET_TLS_FAILED;
  handshake.callback(socket, status, system_error, tls_error, handshake.context);
}

static void _io_socket_tls_handshake_step(struct io_socket *);

static void
_io_socket_tls_handshake_ready(int fd, void *context)
{
  struct io_socket *const socket = context;
  assert(socket->fd == fd);

  (void)fd;
  _io_socket_tls_handshake_step(socket);
}

static void
_io_socket_tls_handshake_step(struct io_socket *socket)
{
  assert(socket->state == IO_SOCKET_STATE_TCP_CONNECTED);
  assert(socket->tls_state == IO_SOCKET_TLS_HANDSHAKING);
  assert(socket->tls_handshake.callback);

  struct io_poll *const poller = socket->context->poller;
  const char *tls_error = NULL;
  switch (tls_session_handshake(&socket->tls, &tls_error))
  {
    case TLS_HANDSHAKE_DONE:
      _io_socket_tls_handshake_complete(socket, IO_SOCKET_TLS_HANDSHAKE_SUCCESS, 0, NULL);
      return;
    case TLS_HANDSHAKE_WANT_READ:
      if (io_poll_watch_read(poller, socket->fd, _io_socket_tls_handshake_ready, socket) == 0)
        return;
      break;
    case TLS_HANDSHAKE_WANT_WRITE:
      if (io_poll_watch_write(poller, socket->fd, _io_socket_tls_handshake_ready, socket, NULL) == 0)
        return;
      break;
    case TLS_HANDSHAKE_ERROR:
      _io_socket_tls_handshake_complete(socket, IO_SOCKET_TLS_HANDSHAKE_FAILED, 0, tls_error);
      return;
  }

  _io_socket_tls_handshake_complete(socket, IO_SOCKET_TLS_HANDSHAKE_WATCH_FAILED, errno, NULL);
}

int
io_socket_tls_handshake_async(struct io_socket *socket, tls_role_t role,
                              io_socket_tls_handshake_callback_fn callback, void *callback_context)
{
  assert(socket);

  if (callback == NULL || (role != TLS_ROLE_SERVER && role != TLS_ROLE_CLIENT))
  {
    errno = EINVAL;
    return -1;
  }

  switch (socket->state)
  {
    case IO_SOCKET_STATE_TCP_NEW:
    case IO_SOCKET_STATE_TCP_FAILED:
      errno = ENOTCONN;
      return -1;
    case IO_SOCKET_STATE_TCP_CONNECTING:
      errno = EBUSY;
      return -1;
    case IO_SOCKET_STATE_LISTENING:
    case IO_SOCKET_STATE_DATAGRAM:
      errno = EOPNOTSUPP;
      return -1;
    case IO_SOCKET_STATE_TCP_CONNECTED:
      break;
  }

  if (socket->tls_state != IO_SOCKET_TLS_PLAINTEXT)
  {
    errno = EALREADY;
    return -1;
  }

  if (socket->read_watch.callback || socket->write_watch.callback)
  {
    errno = EBUSY;
    return -1;
  }

  socket->tls_state = IO_SOCKET_TLS_HANDSHAKING;
  socket->tls_handshake = (struct io_socket_tls_handshake){ .callback = callback, .context = callback_context };

  errno = 0;
  if (!tls_session_init(&socket->tls, socket->fd, role))
  {
    _io_socket_tls_handshake_complete(socket, IO_SOCKET_TLS_HANDSHAKE_INIT_FAILED, errno, NULL);
    return 0;
  }

  _io_socket_tls_handshake_step(socket);
  return 0;
}

enum io_socket_tls_state
io_socket_tls_get_state(const struct io_socket *socket)
{
  return socket->tls_state;
}

static ssize_t
_io_socket_tls_record_result(struct io_socket *socket, ssize_t result)
{
  assert(socket->state == IO_SOCKET_STATE_TCP_CONNECTED);
  assert(socket->tls_state == IO_SOCKET_TLS_ESTABLISHED);

  if (result < 0 && !io_socket_errno_is_transient(errno))
  {
    const int system_error = errno;

    socket->tls_state = IO_SOCKET_TLS_FAILED;
    _io_socket_unwatch(socket);

    errno = system_error;
  }

  return result;
}

ssize_t
io_socket_tls_read(struct io_socket *socket, char *buffer, size_t length, bool *want_write)
{
  *want_write = false;

  if (socket->tls_state != IO_SOCKET_TLS_ESTABLISHED)
  {
    errno = ENOTCONN;
    return -1;
  }

  if (length == 0)
    return 0;

  return _io_socket_tls_record_result(socket, tls_session_read(&socket->tls, buffer, length, want_write));
}

ssize_t
io_socket_tls_write(struct io_socket *socket, const char *buffer, size_t length, bool *want_read)
{
  *want_read = false;

  if (socket->tls_state != IO_SOCKET_TLS_ESTABLISHED)
  {
    errno = ENOTCONN;
    return -1;
  }

  if (length == 0)
    return 0;

  return _io_socket_tls_record_result(socket, tls_session_write(&socket->tls, buffer, length, want_read));
}

bool
io_socket_tls_get_cipher(const struct io_socket *socket, char *cipher, size_t cipher_size)
{
  if (socket->tls_state == IO_SOCKET_TLS_ESTABLISHED)
    return tls_session_get_cipher(&socket->tls, cipher, cipher_size);

  if (cipher && cipher_size > 0)
    cipher[0] = '\0';

  return false;
}

bool
io_socket_tls_get_peer_certificate_fingerprint(struct io_socket *socket, char *fingerprint, size_t fingerprint_size)
{
  if (socket->tls_state == IO_SOCKET_TLS_ESTABLISHED)
    return tls_session_get_peer_certificate_fingerprint(&socket->tls, fingerprint, fingerprint_size);

  if (fingerprint && fingerprint_size > 0)
    fingerprint[0] = '\0';

  return false;
}
