/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef INCLUDED_io_socket_h
#define INCLUDED_io_socket_h
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>

#include "address.h"
#include "event.h"
#include "io.h"
#include "tls.h"

struct io_poll;
struct io_socket;
struct io_socket_context;

enum { IO_SOCKET_DESCRIPTION_MAX = 80 };

struct io_socket_snapshot
{
  int fd;
  char description[IO_SOCKET_DESCRIPTION_MAX + 1];
  struct io_addr local_endpoint;
  struct io_addr peer_endpoint;
};

enum io_socket_listen_flag
{
  IO_SOCKET_LISTEN_FLAG_DEFER_ACCEPT = 1U << 0  /**< Request deferred accept where supported. */
};

enum io_socket_accept_status
{
  IO_SOCKET_ACCEPT_SUCCESS,
  IO_SOCKET_ACCEPT_WOULD_BLOCK,
  IO_SOCKET_ACCEPT_CONNECTION_ABORTED,
  IO_SOCKET_ACCEPT_CONTEXT_LIMIT,
  IO_SOCKET_ACCEPT_FD_LIMIT,
  IO_SOCKET_ACCEPT_INVALID_PEER_ENDPOINT,
  IO_SOCKET_ACCEPT_SYSCALL_FAILED,
  IO_SOCKET_ACCEPT_SETUP_FAILED,
  IO_SOCKET_ACCEPT_NOT_LISTENING
};

struct io_socket_accept_result
{
  enum io_socket_accept_status status;
  int system_error;
  struct io_socket *socket;
};

enum io_socket_connect_status
{
  IO_SOCKET_CONNECT_SUCCESS,
  IO_SOCKET_CONNECT_BIND_FAILED,
  IO_SOCKET_CONNECT_TIMED_OUT,
  IO_SOCKET_CONNECT_FAILED,
  IO_SOCKET_CONNECT_TIMER_FAILED,
  IO_SOCKET_CONNECT_WATCH_FAILED
};

enum io_socket_tls_state
{
  IO_SOCKET_TLS_PLAINTEXT = 0,
  IO_SOCKET_TLS_HANDSHAKING,
  IO_SOCKET_TLS_ESTABLISHED,
  IO_SOCKET_TLS_FAILED  /**< Terminal state after TLS initialization, handshake or record I/O fails. */
};

enum io_socket_tls_handshake_status
{
  IO_SOCKET_TLS_HANDSHAKE_SUCCESS,
  IO_SOCKET_TLS_HANDSHAKE_INIT_FAILED,
  IO_SOCKET_TLS_HANDSHAKE_FAILED,
  IO_SOCKET_TLS_HANDSHAKE_WATCH_FAILED
};

typedef void (*io_socket_connect_callback_fn)(struct io_socket *, enum io_socket_connect_status, int, void *);
typedef void (*io_socket_ready_callback_fn)(struct io_socket *, void *);
typedef void (*io_socket_tls_handshake_callback_fn)(struct io_socket *, enum io_socket_tls_handshake_status, int, const char *, void *);

extern void io_socket_close(struct io_socket *);
extern bool io_socket_errno_is_transient(int);
extern bool io_socket_set_description_fmt(struct io_socket *, const char *, ...) IO_AFP(2,3);
extern bool io_socket_tls_get_cipher(const struct io_socket *, char *, size_t);
extern bool io_socket_tls_get_peer_certificate_fingerprint(const struct io_socket *, char *, size_t);
extern int io_socket_connect_tcp(struct io_socket *, const struct io_addr *, const struct io_addr *, io_socket_connect_callback_fn, void *, uintmax_t);
extern int io_socket_context_destroy(struct io_socket_context *);
extern int io_socket_context_snapshot(const struct io_socket_context *, struct io_socket_snapshot **, size_t *);
extern int io_socket_fd(const struct io_socket *);
extern int io_socket_get_local_endpoint(const struct io_socket *, struct io_addr *);
extern int io_socket_get_peer_endpoint(const struct io_socket *, struct io_addr *);
extern int io_socket_tls_handshake_async(struct io_socket *, tls_role_t, io_socket_tls_handshake_callback_fn, void *);
extern int io_socket_watch_read(struct io_socket *, io_socket_ready_callback_fn, void *);
extern int io_socket_watch_write(struct io_socket *, io_socket_ready_callback_fn, void *);
extern size_t io_socket_context_available_slots(const struct io_socket_context *);
extern ssize_t io_socket_recvfrom(struct io_socket *, void *, size_t, struct io_addr *);
extern ssize_t io_socket_sendto(struct io_socket *, const void *, size_t, const struct io_addr *);
extern ssize_t io_socket_tls_read(struct io_socket *, char *, size_t, bool *);
extern ssize_t io_socket_tls_write(struct io_socket *, const char *, size_t, bool *);
extern enum io_socket_tls_state io_socket_tls_get_state(const struct io_socket *);
extern struct io_socket_accept_result io_socket_accept(struct io_socket *, struct io_addr *, const char *);
extern struct io_socket *io_socket_create_tcp(struct io_socket_context *, int, const char *);
extern struct io_socket *io_socket_create_udp(struct io_socket_context *, int, const char *);
extern struct io_socket *io_socket_listen(struct io_socket_context *, const struct io_addr *, int, unsigned int, const char *);
extern struct io_socket_context *io_socket_context_create(struct io_poll *, event_manager_t, size_t);
extern const char *io_socket_accept_status_to_string(enum io_socket_accept_status);
extern const char *io_socket_connect_status_to_string(enum io_socket_connect_status);
#endif  /* INCLUDED_io_socket_h */
