/*
 * SPDX-FileCopyrightText: 1997 Jukka Santala (Donwulff)
 * SPDX-FileCopyrightText: 2005-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file monitor.h
 * \brief Header including structures and prototypes for MONITOR support
 */

#ifndef INCLUDED_monitor_h
#define INCLUDED_monitor_h
#include <stddef.h>
#include <stdint.h>

#include "io.h"

struct Client;
struct monitor_subscription;

typedef enum
{
  MONITOR_SUBSCRIBE_SUCCESS = 0,
  MONITOR_SUBSCRIBE_ALREADY_EXISTS,
  MONITOR_SUBSCRIBE_LIMIT_EXCEEDED,
  MONITOR_SUBSCRIBE_INVALID_NAME
} monitor_subscribe_result_t;

extern void monitor_notify_extended(struct Client *, uint32_t, const char *, ...) IO_AFP(3,4);
extern void monitor_notify_signoff(const struct Client *);
extern void monitor_notify_signon(const struct Client *);
extern void monitor_unsubscribe(struct Client *, const char *);
extern void monitor_unsubscribe_all(struct Client *);
extern monitor_subscribe_result_t monitor_subscribe(struct Client *, const char *, size_t);
extern const char *monitor_subscription_get_target_name(const struct monitor_subscription *);
#endif  /* INCLUDED_monitor_h */
