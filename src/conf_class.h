/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file conf_class.h
 * @brief Configuration management for class {} blocks.
 *
 * This file defines structures and functions related to the configuration
 * management of class {} blocks in the IRC daemon.
 */

#ifndef INCLUDED_conf_class_h
#define INCLUDED_conf_class_h

#include <stdbool.h>

#include "list.h"
#include "patricia.h"

struct Client;
struct class_config;

#define CLASS_DEFAULT_NAME "default"

enum
{
  CLASS_DEFAULT_PING_FREQ = 120,  /**< Default ping frequency in seconds. */
  CLASS_DEFAULT_MAX_SENDQ = 512 * 1024,  /**< Default max send queue size in bytes. */
  CLASS_DEFAULT_MAX_RECVQ = 2560,  /**< Default max receive queue size in bytes. */
};

enum class_ip_limit_mode
{
  CLASS_IP_LIMIT_ENFORCE,
  CLASS_IP_LIMIT_ACCOUNT_ONLY,
};

struct class_spec
{
  const char *name;
  unsigned int max_sendq;
  unsigned int max_recvq;
  unsigned int ping_freq;
  unsigned int max_total;
  unsigned int max_perip_local;
  unsigned int max_perip_global;
  unsigned int max_channels;
  unsigned int cidr_bitlen_ipv4;
  unsigned int cidr_bitlen_ipv6;
  unsigned int number_per_cidr;
};

/**
 * @struct ClassItem
 * @brief Structure representing a class configuration.
 *
 * This structure contains information about a class configuration,
 * including its name, ping interval, send/receive queue sizes, and IP address limits.
 */
struct ClassItem
{
  char *name;  /**< Name of the class. */
  list_node_t node;  /**< List node for linking into class_list. */
  bool active;  /**< Indicates if the class is active. */
  patricia_tree_t *ip_tree_v6;  /**< Pointer to IPv6 patricia_tree_t item. */
  patricia_tree_t *ip_tree_v4;  /**< Pointer to IPv4 patricia_tree_t item. */
  unsigned int ref_count;  /**< Client class references, used for admission limits. */
  unsigned int config_ref_count;  /**< Lifetime references from configuration items. */
  unsigned int max_sendq;  /**< Maximum send queue size for clients in this class. */
  unsigned int max_recvq;  /**< Maximum receive queue size for clients in this class. */
  unsigned int ping_freq;  /**< Ping frequency for clients in this class. */
  unsigned int max_total;  /**< Maximum total number of clients in this class. */
  unsigned int max_perip_local;  /**< Maximum number of local clients per IP in this class. */
  unsigned int max_perip_global;  /**< Maximum number of global clients per IP in this class. */
  unsigned int max_channels;  /**< Maximum number of channels clients in this class can join. */
  unsigned int cidr_bitlen_ipv4;  /**< CIDR bit length for IPv4 subnets. */
  unsigned int cidr_bitlen_ipv6;  /**< CIDR bit length for IPv6 subnets. */
  unsigned int number_per_cidr;  /**< Maximum number of clients allowed per CIDR subnet; 0 disables the limit. */
};

/**
 * @brief Pointer to the default class configuration.
 */
extern struct ClassItem *class_default;

extern void class_config_decref(struct ClassItem *);
extern void class_config_incref(struct ClassItem *);
extern void class_decref(struct ClassItem *);
extern void class_discard(struct class_config *);
extern void class_ensure_default(void);
extern void class_incref(struct ClassItem *);
extern void class_init(void);
extern void class_ip_limit_release(struct Client *);
extern void class_mark_all_inactive(void);
extern void class_sweep_inactive(void);
extern bool class_configure(const struct class_spec *);
extern bool class_ip_limit_acquire(struct ClassItem *, struct Client *, enum class_ip_limit_mode);
extern struct ClassItem *class_activate(struct class_config *);
extern struct ClassItem *class_find(const char *, bool);
extern struct class_config *class_prepare(const struct class_spec *);
extern struct class_spec class_spec_defaults(void);
extern const list_t *class_get_list(void);

static inline unsigned int
class_get_max_channels(const struct ClassItem *klass)
{
  return klass->max_channels;
}

static inline unsigned int
class_get_max_recvq(const struct ClassItem *klass)
{
  return klass->max_recvq;
}

static inline unsigned int
class_get_max_sendq(const struct ClassItem *klass)
{
  return klass->max_sendq;
}

static inline const char *
class_get_name(const struct ClassItem *klass)
{
  return klass->name;
}

static inline unsigned int
class_get_ping_freq(const struct ClassItem *klass)
{
  return klass->ping_freq;
}
#endif  /* INCLUDED_conf_class_h */
