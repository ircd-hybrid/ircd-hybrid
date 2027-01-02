/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef INCLUDED_conf_connect_h
#define INCLUDED_conf_connect_h
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "address.h"
#include "list.h"

struct ClassItem;
struct Client;
struct connect_config;

enum
{
  CONNECT_DEFAULT_TIMEOUT_SEC = 30,
  CONNECT_DEFAULT_RETRY_DELAY_SEC = 600,
};

typedef enum
{
  CONNECT_FLAG_ALLOW_AUTO_CONN    = 1 << 0,
  CONNECT_FLAG_USE_TLS            = 1 << 1,
  CONNECT_FLAG_ENCRYPTED_PASSWORD = 1 << 2,
} connect_flags_t;

typedef enum
{
  CONNECT_CONFIG_SUCCESS,
  CONNECT_CONFIG_INCOMPLETE,
  CONNECT_CONFIG_INVALID_NAME,
  CONNECT_CONFIG_INVALID_HOST,
  CONNECT_CONFIG_PASSWORD_LEADING_COLON,
  CONNECT_CONFIG_PASSWORD_SPACE,
  CONNECT_CONFIG_PASSWORD_LINE_BREAK,
  CONNECT_CONFIG_PASSWORD_TOO_LONG,
  CONNECT_CONFIG_INVALID_ADDRESS_FAMILY,
  CONNECT_CONFIG_INVALID_TIMEOUT,
  CONNECT_CONFIG_INVALID_BIND_ADDRESS,
  CONNECT_CONFIG_BIND_FAMILY_MISMATCH,
  CONNECT_CONFIG_INVALID_FLAGS,
  CONNECT_CONFIG_INVALID_MASK,
} connect_config_result_t;

struct connect_spec
{
  const char *name;
  const char *host;
  const char *accept_password;
  const char *send_password;
  const char *tls_cert_fingerprint;
  const char *bind_address;
  const char *class_name;
  const list_t *hub_masks;  /**< List of strings, or NULL. */
  const list_t *leaf_masks;  /**< List of strings, or NULL. */
  int address_family;
  uint16_t port;
  uint32_t flags;
  uint32_t timeout;
  uintmax_t retry_delay_sec;
};

typedef enum
{
  CONNECT_AUTH_FAIL_NAME = 1,
  CONNECT_AUTH_FAIL_HOST,
  CONNECT_AUTH_FAIL_TLS,
  CONNECT_AUTH_FAIL_CERTFP,
  CONNECT_AUTH_FAIL_PASSWORD,
  CONNECT_AUTH_SUCCESS,
} connect_auth_result_t;

typedef enum
{
  CONNECT_SELECT_CONFIGURED,  /**< Entries in the current configuration. */
  CONNECT_SELECT_RETAINED,  /**< Removed entries awaiting reference release or cleanup. */
  CONNECT_SELECT_ALL
} connect_selection_t;

struct ConnectItem
{
  list_node_t node;
  struct ClassItem *klass;
  char *name;
  char *host;
  char *accept_password;
  char *send_password;
  char *tls_cert_fingerprint;
  struct io_addr remote_addr;
  struct io_addr bind_addr;
  list_t hub_masks;
  list_t leaf_masks;
  int address_family;
  uint16_t port;
  uint32_t flags;
  uint32_t timeout;
  uint32_t ref_count;
  uintmax_t retry_delay_sec;
  uintmax_t autoconnect_hold_until;
  bool active;
  bool host_is_numeric;
  bool dns_pending;
  bool dns_failed;
};

typedef void (*connect_foreach_fn)(const struct ConnectItem *, void *);

extern void connect_activate(struct connect_config *);
extern void connect_decref(struct ConnectItem *);
extern void connect_discard(struct connect_config *);
extern void connect_foreach(connect_selection_t, connect_foreach_fn, void *);
extern void connect_incref(struct ConnectItem *);
extern void connect_mark_all_inactive(void);
extern void connect_sweep_inactive(void);
extern size_t connect_count(connect_selection_t);
extern connect_auth_result_t connect_authenticate_server(const char *, const struct Client *, struct ConnectItem **);
extern connect_config_result_t connect_add(const struct connect_spec *);
extern connect_config_result_t connect_password_validate(const char *);
extern connect_config_result_t connect_prepare(const struct connect_spec *, struct connect_config **);
extern struct connect_spec connect_spec_defaults(void);
extern struct ConnectItem *connect_autoconnect_next(void);
extern struct ConnectItem *connect_find_exact(const char *, connect_selection_t);
extern struct ConnectItem *connect_find_matching(const char *, connect_selection_t);
extern const char *connect_auth_result_to_string(connect_auth_result_t);
extern const char *connect_config_result_to_string(connect_config_result_t);
#endif  /* INCLUDED_conf_connect_h */
