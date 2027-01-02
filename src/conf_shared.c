/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file conf_shared.c
 * \brief Implements shared {} block configuration management.
 */

#include <assert.h>

#include "io_string.h"
#include "list.h"
#include "memory.h"

#include "conf_shared.h"

static list_t shared_list;

const list_t *
shared_get_list(void)
{
  return &shared_list;
}

static void
_shared_free(struct SharedItem *shared)
{
  io_free(shared->server);
  io_free(shared->user);
  io_free(shared->host);
  io_free(shared);
}

void
shared_clear(void)
{
  list_node_t *node;

  while ((node = list_pop_head(&shared_list)))
  {
    struct SharedItem *const shared = node->data;
    assert(shared);

    _shared_free(shared);
  }
}

struct shared_spec
shared_spec_defaults(void)
{
  return (struct shared_spec)
  {
    .server = "*",
    .user = "*",
    .host = "*",
    .type = SHARED_ALL,
  };
}

struct SharedItem *
shared_prepare(const struct shared_spec *spec)
{
  if (spec == NULL || string_is_empty(spec->server) ||
      string_is_empty(spec->user) || string_is_empty(spec->host))
    return NULL;

  struct SharedItem *const shared = io_calloc(sizeof(*shared));
  shared->server = io_strdup(spec->server);
  shared->user = io_strdup(spec->user);
  shared->host = io_strdup(spec->host);
  shared->type = spec->type;

  return shared;
}

void
shared_activate(struct SharedItem *shared)
{
  assert(shared && shared->node.data == NULL);

  list_add_tail(shared, &shared->node, &shared_list);
}

void
shared_discard(struct SharedItem *shared)
{
  assert(shared && shared->node.data == NULL);

  _shared_free(shared);
}

bool
shared_add(const struct shared_spec *spec)
{
  struct SharedItem *const shared = shared_prepare(spec);
  if (shared == NULL)
    return false;

  shared_activate(shared);
  return true;
}

const struct SharedItem *
shared_find(uint32_t type, const char *server, const char *user, const char *host)
{
  list_node_t *node;

  LIST_FOREACH(node, shared_list.head)
  {
    const struct SharedItem *const shared = node->data;
    if (shared->type & type)
      if (match(shared->server, server) == 0)
        if (match(shared->user, user) == 0 && match(shared->host, host) == 0)
          return shared;
  }

  return NULL;
}
