/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file conf_class.c
 * \brief Configuration managment for class{} blocks
 */

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

#include "io_string.h"
#include "list.h"
#include "memory.h"
#include "patricia.h"

#include "client.h"
#include "conf_class.h"
#include "defaults.h"

struct class_ip_limit_entry
{
  unsigned int count;
};

struct class_config
{
  struct class_spec spec;
  char *name;
};

static list_t class_list;
static bool default_configured;

struct ClassItem *class_default;

static void
_class_ip_limit_entry_free(void *data)
{
  assert(data);

  io_free(data);
}

const list_t *
class_get_list(void)
{
  return &class_list;
}

struct class_spec
class_spec_defaults(void)
{
  return (struct class_spec)
  {
    .ping_freq = CLASS_DEFAULT_PING_FREQ,
    .max_sendq = CLASS_DEFAULT_MAX_SENDQ,
    .max_recvq = CLASS_DEFAULT_MAX_RECVQ,
  };
}

struct class_config *
class_prepare(const struct class_spec *spec)
{
  if (spec == NULL || string_is_empty(spec->name))
    return NULL;

  struct class_config *const config = io_calloc(sizeof(*config));
  config->name = io_strdup(spec->name);
  config->spec = *spec;
  config->spec.name = config->name;

  if (config->spec.max_recvq < CLIENT_FLOOD_MIN)
    config->spec.max_recvq = CLASS_DEFAULT_MAX_RECVQ;
  if (config->spec.cidr_bitlen_ipv4 > 32)
    config->spec.cidr_bitlen_ipv4 = 32;
  if (config->spec.cidr_bitlen_ipv6 > 128)
    config->spec.cidr_bitlen_ipv6 = 128;

  return config;
}

void
class_discard(struct class_config *config)
{
  assert(config);

  io_free(config->name);
  io_free(config);
}

static void
_class_destroy(struct ClassItem *klass)
{
  assert(klass);
  assert(klass != class_default);
  assert(klass->active == false);
  assert(klass->ref_count == 0);
  assert(klass->config_ref_count == 0);

  patricia_destroy(klass->ip_tree_v6, _class_ip_limit_entry_free);
  patricia_destroy(klass->ip_tree_v4, _class_ip_limit_entry_free);

  list_remove(&klass->node, &class_list);
  io_free(klass->name);
  io_free(klass);
}

static void
_class_maybe_destroy(struct ClassItem *klass)
{
  if (klass->active == false && klass->ref_count == 0 && klass->config_ref_count == 0)
    _class_destroy(klass);
}

void
class_init(void)
{
  assert(class_default == NULL);
  assert(list_is_empty(&class_list));

  struct class_spec spec = class_spec_defaults();
  spec.name = CLASS_DEFAULT_NAME;
  class_default = class_activate(class_prepare(&spec));
  default_configured = true;
}

struct ClassItem *
class_find(const char *name, bool active)
{
  list_node_t *node;

  LIST_FOREACH(node, class_list.head)
  {
    struct ClassItem *const klass = node->data;
    if (io_strcasecmp(klass->name, name))
      continue;

    if (active && klass->active == false)
      continue;

    return klass;
  }

  return NULL;
}

void
class_mark_all_inactive(void)
{
  default_configured = false;

  list_node_t *node;

  LIST_FOREACH(node, class_list.head)
  {
    struct ClassItem *const klass = node->data;
    if (klass == class_default)
      continue;

    klass->active = false;
  }
}

void
class_ensure_default(void)
{
  assert(class_default);
  if (default_configured)
    return;

  struct class_spec spec = class_spec_defaults();
  spec.name = CLASS_DEFAULT_NAME;
  class_configure(&spec);
}

void
class_sweep_inactive(void)
{
  list_node_t *node, *node_next;

  LIST_FOREACH_SAFE(node, node_next, class_list.head)
  {
    struct ClassItem *const klass = node->data;
    _class_maybe_destroy(klass);
  }
}

static patricia_tree_t *
_class_ip_limit_tree(const struct ClassItem *klass, const struct io_addr *addr,
                     unsigned int *prefix_length)
{
  switch (address_get_family(addr))
  {
    case AF_INET:
      *prefix_length = klass->cidr_bitlen_ipv4;
      return klass->ip_tree_v4;
    case AF_INET6:
      *prefix_length = klass->cidr_bitlen_ipv6;
      return klass->ip_tree_v6;
    default:
      *prefix_length = 0;
      return NULL;
  }
}

bool
class_ip_limit_acquire(struct ClassItem *klass, struct Client *client, enum class_ip_limit_mode mode)
{
  assert(klass);
  assert(client && client_is_local(client));
  assert(mode == CLASS_IP_LIMIT_ENFORCE || mode == CLASS_IP_LIMIT_ACCOUNT_ONLY);

  struct Connection *const connection = client->connection;
  assert(connection->base_class == NULL || connection->base_class == klass);
  assert(connection->base_class_cidr_counted == false);

  const unsigned int limit = klass->number_per_cidr;
  if (limit == 0)
    return true;

  unsigned int prefix_length;
  patricia_tree_t *const tree = _class_ip_limit_tree(klass, &client->addr, &prefix_length);
  if (tree == NULL)
    return true;

  patricia_node_t *const node = patricia_make_and_lookup_addr(tree, &client->addr, prefix_length);
  if (node == NULL)
    return true;

  struct class_ip_limit_entry *entry = patricia_node_get_data(node);
  if (entry == NULL)
  {
    entry = io_calloc(sizeof(*entry));
    patricia_node_set_data(node, entry);
  }

  if (mode == CLASS_IP_LIMIT_ENFORCE && entry->count >= limit)
    return false;

  ++entry->count;
  connection->base_class_cidr_counted = true;
  return true;
}

void
class_ip_limit_release(struct Client *client)
{
  assert(client && client_is_local(client));

  struct Connection *const connection = client->connection;
  if (connection->base_class_cidr_counted == false)
    return;

  const struct ClassItem *const klass = connection->base_class;
  assert(klass);

  unsigned int prefix_length;
  patricia_tree_t *const tree = _class_ip_limit_tree(klass, &client->addr, &prefix_length);
  assert(tree);

  patricia_node_t *const node = patricia_try_search_exact_addr(tree, &client->addr, prefix_length);
  assert(node);

  struct class_ip_limit_entry *const entry = patricia_node_get_data(node);
  assert(entry);
  assert(entry->count > 0);

  connection->base_class_cidr_counted = false;
  if (--entry->count)
    return;

  struct class_ip_limit_entry *const removed_entry = patricia_remove(tree, node);
  assert(removed_entry == entry);
  io_free(removed_entry);
}

static void
_class_ip_limit_rebuild(struct ClassItem *klass)
{
  patricia_clear(klass->ip_tree_v6, _class_ip_limit_entry_free);
  patricia_clear(klass->ip_tree_v4, _class_ip_limit_entry_free);

  list_node_t *node;
  LIST_FOREACH(node, local_client_list.head)
  {
    struct Client *const client = node->data;
    if (client->connection->base_class == klass)
    {
      client->connection->base_class_cidr_counted = false;
      class_ip_limit_acquire(klass, client, CLASS_IP_LIMIT_ACCOUNT_ONLY);
    }
  }
}

struct ClassItem *
class_activate(struct class_config *config)
{
  assert(config);

  const struct class_spec *const spec = &config->spec;
  struct ClassItem *klass = class_find(spec->name, false);
  const bool is_new = klass == NULL;
  bool rebuild = false;

  if (is_new)
  {
    klass = io_calloc(sizeof(*klass));
    klass->ip_tree_v6 = patricia_create(AF_INET6);
    klass->ip_tree_v4 = patricia_create(AF_INET);
  }
  else
  {
    const bool old_enabled = klass->number_per_cidr != 0;
    const bool new_enabled = spec->number_per_cidr != 0;
    rebuild = old_enabled != new_enabled ||
              (new_enabled && (klass->cidr_bitlen_ipv4 != spec->cidr_bitlen_ipv4 ||
                               klass->cidr_bitlen_ipv6 != spec->cidr_bitlen_ipv6));
    io_free(klass->name);
  }

  klass->name = config->name;
  config->name = NULL;
  klass->ping_freq = spec->ping_freq;
  klass->max_perip_local = spec->max_perip_local;
  klass->max_perip_global = spec->max_perip_global;
  klass->max_total = spec->max_total;
  klass->max_sendq = spec->max_sendq;
  klass->max_recvq = spec->max_recvq;
  klass->max_channels = spec->max_channels;
  klass->cidr_bitlen_ipv4 = spec->cidr_bitlen_ipv4;
  klass->cidr_bitlen_ipv6 = spec->cidr_bitlen_ipv6;
  klass->number_per_cidr = spec->number_per_cidr;

  if (rebuild)
    _class_ip_limit_rebuild(klass);

  klass->active = true;
  if (is_new)
    list_add_tail(klass, &klass->node, &class_list);
  if (klass == class_default)
    default_configured = true;

  class_discard(config);
  return klass;
}

bool
class_configure(const struct class_spec *spec)
{
  struct class_config *const config = class_prepare(spec);
  if (config == NULL)
    return false;

  class_activate(config);
  return true;
}

void
class_config_incref(struct ClassItem *klass)
{
  assert(klass);
  ++klass->config_ref_count;
}

void
class_config_decref(struct ClassItem *klass)
{
  assert(klass);
  assert(klass->config_ref_count > 0);
  --klass->config_ref_count;

  _class_maybe_destroy(klass);
}

void
class_incref(struct ClassItem *klass)
{
  if (klass == NULL)
    return;

  klass->ref_count++;
}

void
class_decref(struct ClassItem *klass)
{
  if (klass == NULL)
    return;

  assert(klass->ref_count > 0);
  klass->ref_count--;

  _class_maybe_destroy(klass);
}
