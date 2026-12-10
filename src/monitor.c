/*
 * SPDX-FileCopyrightText: 1997 Jukka Santala (Donwulff)
 * SPDX-FileCopyrightText: 2005-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file monitor.c
 * \brief File including functions for MONITOR support
 */

#include <assert.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "io_string.h"
#include "list.h"
#include "memory.h"

#include "cap.h"
#include "client.h"
#include "hash.h"
#include "ircd.h"
#include "monitor.h"
#include "numeric.h"
#include "send.h"
#include "user.h"

struct monitor_target
{
  list_node_t node;
  list_t subscriptions;
  char name[];
};

struct monitor_subscription
{
  list_node_t subscriber_node;
  list_node_t target_node;
  struct Client *subscriber;
  struct monitor_target *target;
};

static list_t monitor_hash[HASHSIZE];

static struct monitor_target *
_monitor_target_find(const char *name)
{
  const list_node_t *node;

  LIST_FOREACH(node, monitor_hash[hash_string(name)].head)
  {
    struct monitor_target *const target = node->data;
    if (io_strcasecmp(target->name, name) == 0)
      return target;
  }

  return NULL;
}

static void
_monitor_target_destroy(struct monitor_target *target)
{
  assert(list_is_empty(&target->subscriptions));

  list_remove(&target->node, &monitor_hash[hash_string(target->name)]);
  io_free(target);
}

static struct monitor_subscription *
_monitor_subscription_find(const list_t *subscriptions, const struct monitor_target *target)
{
  const list_node_t *node;

  LIST_FOREACH(node, subscriptions->head)
  {
    struct monitor_subscription *const subscription = node->data;
    if (subscription->target == target)
      return subscription;
  }

  return NULL;
}

static void
_monitor_subscription_destroy(struct monitor_subscription *subscription)
{
  struct monitor_target *const target = subscription->target;

  list_remove(&subscription->subscriber_node, &subscription->subscriber->connection->monitor_list);
  list_remove(&subscription->target_node, &target->subscriptions);
  io_free(subscription);

  if (list_is_empty(&target->subscriptions))
    _monitor_target_destroy(target);
}

void
monitor_notify_extended(struct Client *client, uint32_t notification_cap, const char *format, ...)
{
  assert(client_is_user(client));
  assert(notification_cap);
  assert((notification_cap & (notification_cap - 1)) == 0);
  assert((notification_cap & CAP_EXTENDED_MONITOR) == 0);
  assert(format);

  char message[IRCD_BUFSIZE];
  va_list args;
  va_start(args, format);
  const int length = vsnprintf(message, sizeof(message), format, args);
  va_end(args);

  assert(length >= 0 && (size_t)length <= IRCD_BUFSIZE - 2);
  if (length < 0 || (size_t)length > IRCD_BUFSIZE - 2)
    return;

  const uintmax_t broadcast_id =
    sendto_common_channels_local(client, true, notification_cap, 0, "%s", message);

  const struct monitor_target *const target = _monitor_target_find(client->name);
  if (target == NULL)
    return;

  const uint32_t required_caps = CAP_EXTENDED_MONITOR | notification_cap;
  const list_node_t *node;
  LIST_FOREACH(node, target->subscriptions.head)
  {
    const struct monitor_subscription *const subscription = node->data;
    struct Client *const subscriber = subscription->subscriber;
    assert(client_is_local_user(subscriber));

    if ((subscriber->connection->cap_flags & required_caps) != required_caps)
      continue;

    if (subscriber == client || subscriber->connection->last_broadcast_id == broadcast_id)
      continue;

    sendto_one(subscriber, "%s", message);
  }
}

void
monitor_notify_signon(const struct Client *client)
{
  assert(client_is_user(client));

  const struct monitor_target *const target = _monitor_target_find(client->name);
  if (target == NULL)
    return;

  char buf[NICKLEN + USERLEN + HOSTLEN + 3];  /* +3 for !, @, \0 */
  snprintf(buf, sizeof(buf), "%s!%s@%s", client->name, client->username, client->host);

  const list_node_t *node;
  LIST_FOREACH(node, target->subscriptions.head)
  {
    const struct monitor_subscription *const subscription = node->data;
    sendto_one_numeric(subscription->subscriber, &me, RPL_MONONLINE, buf);
  }
}

void
monitor_notify_signoff(const struct Client *client)
{
  assert(client_is_user(client));

  const struct monitor_target *const target = _monitor_target_find(client->name);
  if (target == NULL)
    return;

  const list_node_t *node;
  LIST_FOREACH(node, target->subscriptions.head)
  {
    const struct monitor_subscription *const subscription = node->data;
    sendto_one_numeric(subscription->subscriber, &me, RPL_MONOFFLINE, client->name);
  }
}

monitor_subscribe_result_t
monitor_subscribe(struct Client *subscriber, const char *name, size_t limit)
{
  assert(client_is_local(subscriber));

  if (!nickname_is_valid(name, true))
    return MONITOR_SUBSCRIBE_INVALID_NAME;

  list_t *const subscriptions = &subscriber->connection->monitor_list;
  struct monitor_target *target = _monitor_target_find(name);

  if (target && _monitor_subscription_find(subscriptions, target))
    return MONITOR_SUBSCRIBE_ALREADY_EXISTS;

  if (list_length(subscriptions) >= limit)
    return MONITOR_SUBSCRIBE_LIMIT_EXCEEDED;

  struct monitor_subscription *const subscription = io_calloc(sizeof(*subscription));
  if (target == NULL)
  {
    const size_t name_size = strlen(name) + 1;
    target = io_calloc(sizeof(*target) + name_size);
    memcpy(target->name, name, name_size);

    list_add(target, &target->node, &monitor_hash[hash_string(name)]);
  }

  subscription->subscriber = subscriber;
  subscription->target = target;
  list_add(subscription, &subscription->subscriber_node, subscriptions);
  list_add(subscription, &subscription->target_node, &target->subscriptions);
  return MONITOR_SUBSCRIBE_SUCCESS;
}

void
monitor_unsubscribe(struct Client *subscriber, const char *name)
{
  assert(client_is_local(subscriber));

  const struct monitor_target *const target = _monitor_target_find(name);
  if (target == NULL)
    return;

  struct monitor_subscription *const subscription =
    _monitor_subscription_find(&subscriber->connection->monitor_list, target);
  if (subscription)
    _monitor_subscription_destroy(subscription);
}

void
monitor_unsubscribe_all(struct Client *subscriber)
{
  assert(client_is_local(subscriber));

  struct monitor_subscription *subscription;
  while ((subscription = list_peek_head(&subscriber->connection->monitor_list)))
    _monitor_subscription_destroy(subscription);
}

const char *
monitor_subscription_get_target_name(const struct monitor_subscription *subscription)
{
  return subscription->target->name;
}
