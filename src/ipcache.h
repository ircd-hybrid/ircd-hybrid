/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file ipcache.h
 * \brief Routines to count connections from particular IP addresses.
 */

#ifndef INCLUDED_ipcache_h
#define INCLUDED_ipcache_h
#include <stdbool.h>
#include <stdint.h>

#include "address.h"
#include "event.h"
#include "list.h"
#include "patricia.h"

struct ip_entry
{
  list_node_t node;  /**< List node; linked into ipcache_list */
  patricia_tree_t *trie_pointer;  /**< Pointer to 'patricia_tree_t' item */
  unsigned int count_local;  /**< Number of local users using this IP */
  unsigned int count_remote;  /**< Number of remote users using this IP */
  unsigned int throttle_allowed_count;  /**< Attempts admitted in the current throttle burst. */
  uintmax_t throttle_last_allowed_at;  /**< Last admitted attempt, in monotonic seconds. */
};

extern void ipcache_configure(unsigned int, unsigned int);
extern void ipcache_init(event_manager_t);
extern void ipcache_record_remove(const struct io_addr *, bool);
extern bool ipcache_throttle_allow(const struct io_addr *);
extern struct ip_entry *ipcache_record_find_or_add(const struct io_addr *);
#endif  /* INCLUDED_ipcache_h */
