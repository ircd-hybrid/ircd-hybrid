/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file server.h
 * \brief A header for the server functions.
 */

#ifndef INCLUDED_server_h
#define INCLUDED_server_h
#include <stdbool.h>

#include "list.h"

struct Client;
struct ConnectItem;

/**
 * @enum server_ts_protocol_version_t
 * @brief Specifies the TS protocol versions used by the server.
 *
 * This enumeration defines the current and minimum supported TS protocol versions
 * to ensure compatibility between connected servers. These versions are checked
 * during the server connection process.
 */
typedef enum
{
  SERVER_TS_PROTOCOL_CURRENT = 6,  /**< The current TS protocol version supported by the server. */
  SERVER_TS_PROTOCOL_MINIMUM = 6,  /**< The minimum TS protocol version that the server can support. */
} server_ts_protocol_version_t;

typedef enum
{
  SERVER_CONNECT_DISPATCHED = 0,
  SERVER_CONNECT_RESULT_DNS_PENDING,
  SERVER_CONNECT_RESULT_DNS_FAILED,
  SERVER_CONNECT_RESULT_INVALID_ENDPOINT,
  SERVER_CONNECT_RESULT_SOCKET_FAILED,
  SERVER_CONNECT_RESULT_START_FAILED,
} server_connect_result_t;

/**
 * @enum server_route_result_t
 * @brief Enum representing the result of a server route attempt.
 *
 * This enumeration defines the possible outcomes when attempting to route a command
 * to a server or client. Each value indicates a specific result of the routing attempt.
 */
typedef enum
{
  SERVER_ROUTE_NOSUCH,  /**< Indicates the target server or client was not found. */
  SERVER_ROUTE_ISME,  /**< Indicates that this server should execute the command. */
  SERVER_ROUTE_PASS,  /**< Indicates the command was successfully passed to the target. */
} server_route_result_t;

/**
 * @struct server_route_t
 * @brief Structure representing the result of a server routing attempt.
 *
 * This structure holds the result of attempting to route a command, including the target
 * and the outcome of the routing attempt.
 */
typedef struct
{
  server_route_result_t result;  /**< The result of the routing attempt. */
  struct Client *target;  /**< Pointer to the target client or server. */
} server_route_t;

/** Server structure */
struct Server
{
  list_t child_server_list;  /**< List of servers that are directly connected to this server. */
  list_t child_user_list;  /**< List of users that are directly connected to this server. */
  char *initiator_name;  /**< The name of the oper who initiated an outbound link, or "AutoConn." */
  struct ConnectItem *conf;  /**< Pointer to the `connect {}` block that defines this server link. */
};

extern void server_conf_set(struct Client *, struct ConnectItem *);
extern void server_connect_auto(void *);
extern void server_destroy(struct Server *);
extern void server_schedule_reconnect(struct Client *);
extern void server_start_irc_handshake(struct Client *);
extern bool server_is_valid_name(const char *);
extern server_connect_result_t server_connect(struct ConnectItem *, const struct Client *);
extern const char *server_connect_result_to_string(server_connect_result_t);
extern const struct ConnectItem *server_conf_get(const struct Client *);
extern struct Server *server_get_or_create(struct Client *);
extern const server_route_t *server_route_command(struct Client *, const char *, size_t, char *[]);
#endif  /* INCLUDED_server_h */
