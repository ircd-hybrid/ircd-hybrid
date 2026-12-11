/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file listener.h
 * \brief A header for the listener code.
 */

#ifndef INCLUDED_listener_h
#define INCLUDED_listener_h
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "address.h"
#include "event.h"
#include "list.h"

struct io_socket;

/** Listener flags */
typedef enum
{
  LISTENER_TLS    = 1 << 0,  /**< Listener accepts only TLS connections */
  LISTENER_HIDDEN = 1 << 1,  /**< Listener doesn't show up in '/stats P', except for server administrators */
  LISTENER_SERVER = 1 << 2,  /**< Listener accepts only server connections */
  LISTENER_CLIENT = 1 << 3,  /**< Listener accepts only client connections */
  LISTENER_DEFER  = 1 << 4,  /**< Listener has the TCP_DEFER_ACCEPT/SO_ACCEPTFILTER socket option enabled */
} listener_flag_t;

typedef enum
{
  LISTENER_SUCCESS = 0,
  LISTENER_PARTIAL_SUCCESS,
  LISTENER_INVALID_PORT,
  LISTENER_INVALID_ADDRESS,
  LISTENER_TLS_UNAVAILABLE,
  LISTENER_INITIALIZATION_FAILED
} listener_result_t;

/** Entry for a single listener/port */
struct Listener
{
  list_node_t node;  /**< List node; linked into listener_list */
  struct io_addr addr;  /**< Holds an IPv6 or IPv4 address */
  char *name;  /**< Holds an IPv6 or IPv4 address in string representation */
  listener_flag_t flags;  /**< Listener flags (tls, hidden, server, client, defer) */
  struct io_socket *socket;  /**< NULL if inactive. */
  event_handle_t accept_retry_event;
  uint32_t ref_count;  /**< Number of connection references */
};

extern void listener_release(struct Listener *);
extern void listener_retain(struct Listener *);
extern void listener_close_all(void);
extern listener_result_t listener_add(uint16_t, const char *, listener_flag_t);
extern const char *listener_format_endpoint(const struct Listener *, char *, size_t);
extern const char *listener_result_to_string(listener_result_t);
extern const list_t *listener_get_list(void);

static inline const char *
listener_get_name(const struct Listener *listener)
{
  return listener->name;
}

static inline uint16_t
listener_get_port(const struct Listener *listener)
{
  return address_get_port(&listener->addr);
}

static inline bool
listener_has_flag(const struct Listener *listener, listener_flag_t flags)
{
  return listener && (listener->flags & flags);
}

static inline bool
listener_is_active(const struct Listener *listener)
{
  return listener->socket != NULL;
}
#endif  /* INCLUDED_listener_h */
