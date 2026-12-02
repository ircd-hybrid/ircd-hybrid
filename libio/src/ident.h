/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef INCLUDED_ident_h
#define INCLUDED_ident_h
#include <stdbool.h>
#include <stdint.h>

#include "event.h"

struct io_socket;
struct io_socket_context;

typedef void (*ident_callback_fn)(void *, const char *);

extern void ident_cancel_by_context(const void *);
extern bool ident_start(struct io_socket_context *, event_manager_t, ident_callback_fn, void *, const struct io_socket *, uintmax_t);
#endif  /* INCLUDED_ident_h */
