/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file conf_cluster.c
 * @brief Implements cluster block configuration management.
 */

#include <assert.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>

#include "io_string.h"
#include "list.h"
#include "memory.h"

#include "conf_cluster.h"
#include "ircd_defs.h"
#include "send.h"
#include "server_capab.h"

static list_t cluster_list;  /**< List to manage cluster items. */

/**
 * @brief Retrieves the list of cluster items.
 *
 * This function returns a pointer to the list of cluster items.
 *
 * @return Pointer to the list of cluster items.
 */
const list_t *
cluster_get_list(void)
{
  return &cluster_list;
}

static void
_cluster_free(struct ClusterItem *cluster)
{
  io_free(cluster->server);
  io_free(cluster);
}

/**
 * @brief Clears the list of cluster items.
 *
 * This function removes all cluster items from the list and frees their memory.
 */
void
cluster_clear(void)
{
  list_node_t *node;

  while ((node = list_pop_head(&cluster_list)))
  {
    struct ClusterItem *const cluster = node->data;
    assert(cluster);

    _cluster_free(cluster);
  }
}

struct cluster_spec
cluster_spec_defaults(void)
{
  return (struct cluster_spec)
  {
    .server = "*",
    .type = CLUSTER_ALL,
  };
}

struct ClusterItem *
cluster_prepare(const struct cluster_spec *spec)
{
  if (spec == NULL || string_is_empty(spec->server))
    return NULL;

  struct ClusterItem *const cluster = io_calloc(sizeof(*cluster));
  cluster->server = io_strdup(spec->server);
  cluster->type = spec->type;

  return cluster;
}

void
cluster_activate(struct ClusterItem *cluster)
{
  assert(cluster && cluster->node.data == NULL);

  list_add_tail(cluster, &cluster->node, &cluster_list);
}

void
cluster_discard(struct ClusterItem *cluster)
{
  assert(cluster && cluster->node.data == NULL);

  _cluster_free(cluster);
}

bool
cluster_add(const struct cluster_spec *spec)
{
  struct ClusterItem *const cluster = cluster_prepare(spec);
  if (cluster == NULL)
    return false;

  cluster_activate(cluster);
  return true;
}

/**
 * @brief Distributes a command to servers in the cluster.
 *
 * This function sends a command to servers in the cluster based on the specified type
 * and pattern. It formats the command and its arguments and sends it to matching servers.
 *
 * @param client Sender client.
 * @param command IRC command to be distributed.
 * @param capab Capabilities for the command.
 * @param type Type of the command.
 * @param pattern Format string for the command arguments.
 * @param ... Additional arguments for the command.
 */
void
cluster_distribute(const void *client, const char *command, uint32_t capab, uint32_t type,
                   const char *pattern, ...)
{
  char buf[IRCD_BUFSIZE];
  va_list args;

  va_start(args, pattern);
  vsnprintf(buf, sizeof(buf), pattern, args);
  va_end(args);

  list_node_t *node;
  LIST_FOREACH(node, cluster_list.head)
  {
    const struct ClusterItem *const cluster = node->data;
    if (cluster->type & type)
      sendto_match_servs(client, cluster->server, CAPAB_CLUSTER | capab, "%s %s %s",
                         command, cluster->server, buf);
  }
}
