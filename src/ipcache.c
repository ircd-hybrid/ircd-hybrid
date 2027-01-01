/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file ipcache.c
 * \brief Routines to count connections from particular IP addresses.
 */

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/socket.h>

#include "address.h"
#include "event.h"
#include "io_time.h"
#include "list.h"
#include "memory.h"
#include "patricia.h"

#include "ipcache.h"

static list_t ipcache_list;
static patricia_tree_t *ipcache_trie_v6;
static patricia_tree_t *ipcache_trie_v4;

static struct
{
  unsigned int max_count;
  uintmax_t interval_seconds;
} ipcache_throttle_config;

static bool
_ipcache_throttle_window_active(const struct ip_entry *entry, uintmax_t now)
{
  return entry->throttle_allowed_count != 0 &&
         now - entry->throttle_last_allowed_at < ipcache_throttle_config.interval_seconds;
}

static patricia_tree_t *
_ipcache_trie_for_addr(const struct io_addr *addr)
{
  switch (address_get_family(addr))
  {
    case AF_INET:
      return ipcache_trie_v4;
    case AF_INET6:
      return ipcache_trie_v6;
    default:
      return NULL;
  }
}

struct ip_entry *
ipcache_record_find_or_add(const struct io_addr *addr)
{
  patricia_tree_t *const trie = _ipcache_trie_for_addr(addr);
  if (trie == NULL)
    return NULL;

  const unsigned int bit_length = address_get_bit_length(addr);
  if (bit_length == 0)
    return NULL;

  patricia_node_t *const node = patricia_make_and_lookup_addr(trie, addr, bit_length);
  if (node == NULL)
    return NULL;

  struct ip_entry *entry = patricia_node_get_data(node);
  if (entry)
    return entry;

  entry = io_calloc(sizeof(*entry));
  entry->trie_pointer = trie;

  list_add(node, &entry->node, &ipcache_list);
  patricia_node_set_data(node, entry);

  return entry;
}

bool
ipcache_throttle_allow(const struct io_addr *addr)
{
  struct ip_entry *const entry = ipcache_record_find_or_add(addr);
  assert(entry);

  const uintmax_t now = io_time_get(IO_TIME_MONOTONIC_SEC);
  if (_ipcache_throttle_window_active(entry, now))
  {
    if (entry->throttle_allowed_count >= ipcache_throttle_config.max_count)
      return false;

    ++entry->throttle_allowed_count;
  }
  else
    entry->throttle_allowed_count = 1;

  entry->throttle_last_allowed_at = now;
  return true;
}

static void
_ipcache_record_delete(patricia_node_t *node)
{
  assert(node);

  struct ip_entry *const entry = patricia_node_get_data(node);
  assert(entry);

  if (entry->count_local || entry->count_remote ||
      _ipcache_throttle_window_active(entry, io_time_get(IO_TIME_MONOTONIC_SEC)))
    return;

  struct ip_entry *const removed_entry = patricia_remove(entry->trie_pointer, node);
  assert(removed_entry == entry);

  list_remove(&removed_entry->node, &ipcache_list);
  io_free(removed_entry);
}

static void
_ipcache_remove_expired_records(void *unused)
{
  list_node_t *node, *node_next;

  LIST_FOREACH_SAFE(node, node_next, ipcache_list.head)
    _ipcache_record_delete(node->data);
}

void
ipcache_record_remove(const struct io_addr *addr, bool local)
{
  patricia_tree_t *const trie = _ipcache_trie_for_addr(addr);
  if (trie == NULL)
    return;

  const unsigned int bit_length = address_get_bit_length(addr);
  if (bit_length == 0)
    return;

  patricia_node_t *const node = patricia_try_search_exact_addr(trie, addr, bit_length);
  if (node == NULL)
    return;

  struct ip_entry *const entry = patricia_node_get_data(node);
  assert(entry);
  assert(entry->count_local > 0 || entry->count_remote > 0);

  if (local)
  {
    assert(entry->count_local > 0);
    --entry->count_local;
  }
  else
  {
    assert(entry->count_remote > 0);
    --entry->count_remote;
  }

  _ipcache_record_delete(node);
}

void
ipcache_configure(unsigned int max_count, uintmax_t interval_seconds)
{
  ipcache_throttle_config.max_count = max_count;
  ipcache_throttle_config.interval_seconds = interval_seconds;
}

void
ipcache_init(event_manager_t event_manager)
{
  assert(event_manager);

  ipcache_trie_v6 = patricia_create(AF_INET6);
  ipcache_trie_v4 = patricia_create(AF_INET);

  event_handle_t event_expire_ipcache =
    event_create(event_manager, "_ipcache_remove_expired_records", _ipcache_remove_expired_records, 123000, false, NULL);
  event_schedule(event_expire_ipcache);
}
