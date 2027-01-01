/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file channel.h
 * \brief Responsible for managing channels, bans and topics
 */

#ifndef INCLUDED_channel_h
#define INCLUDED_channel_h
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "address.h"
#include "channel_mode.h"
#include "ircd_defs.h"
#include "list.h"

/**
 * @enum channel_send_perm_t
 * @brief Enum for representing the send permission of a client in a channel.
 *
 * This enum lists the possible permissions indicating whether a client can send messages to a channel,
 * including their level of permission.
 */
typedef enum
{
  CHANNEL_SEND_PERM_FORBIDDEN,  /**< Client cannot send messages to the channel. */
  CHANNEL_SEND_PERM_STANDARD,  /**< Client can send messages to the channel but is not an operator. */
  CHANNEL_SEND_PERM_ELEVATED,  /**< Client can send messages to the channel as an operator, half-operator, or voiced. */
} channel_send_perm_t;

struct ChannelMember;
struct Client;

struct ChannelCooldown
{
  uintmax_t last_event_at;  /**< Monotonic time in seconds. */
  bool has_event;
};

/** Channel structure */
struct Channel
{
  list_node_t node;  /**< List node; linked into channel_list */
  struct Channel *hash_next;  /**< Pointer to the next Channel with the same hash value */
  size_t name_len;  /**< Cached string length of Channel::name */
  struct ChannelMode mode;
  char *mode_lock;
  char *topic;
  char *topic_setter;
  uintmax_t creation_time;  /**< Time the channel has been created; real time */
  uintmax_t topic_time;  /**< Modification time of the topic; real time */
  uintmax_t mode_lock_time;  /**< Real time; this gets set by services only */
  struct ChannelCooldown knock_cooldown;
  struct ChannelCooldown invite_cooldown;
  uintmax_t last_join_time;  /**< Last time a user has joined the channel; monotonic time */
  uintmax_t first_received_message_time;  /**< Channel flood control; monotonic time */
  uint32_t received_privmsg_count;
  double number_joined;  /**< Join flood bucket with fractional decay. */
  bool sent_join_flood_notice;  /**< Indicates whether a server notice about a join flood event has been sent to IRC operators. */
  bool sent_message_flood_notice;  /**< Indicates whether a server notice about a message flood event has been sent to IRC operators. */
  list_t local_member_list;  /**< List of local members on this channel */
  list_t member_list;  /**< List of members on this channel */
  list_t invite_list;  /**< List of invites on this channel */
  list_t ban_list;  /**< List of bans on this channel */
  list_t exception_list;  /**< List of ban exceptions on this channel */
  list_t invite_exception_list;  /**< List of invite exceptions on this channel */
  char name[];  /**< Unique name of the channel */
};

enum { BANSTRLEN = 200 }; /* XXX */

/** Ban structure. Used for b/e/I n!u\@h masks */
struct Ban
{
  list_node_t node;
  uint64_t extban_flags;
  bool extban_opaque;  /**< Unsupported remote extban retained without interpreting its parameter. */
  char banstr[BANSTRLEN];
  char name[NICKLEN + 1];
  char user[USERLEN + 1];
  union
  {
    char host[HOSTLEN + 1];
    char extban_parameter[BANSTRLEN];
  };
  char who[NICKLEN + USERLEN + HOSTLEN + 3];
  uintmax_t when;  /**< Time this ban has been set; real time */
  struct io_addr addr;
  unsigned int bits;
};

extern void channel_destroy(struct Channel *);
extern void channel_flood_record_join(struct Channel *, const struct Client *);
extern void channel_join(struct Client *, const char *, const char *);
extern void channel_join_list(struct Client *, char *, char *);
extern void channel_part(struct Client *, const char *, const char *);
extern void channel_part_list(struct Client *, char *, const char *);
extern void channel_send_join_local(const struct Client *, const struct Channel *);
extern void channel_send_namereply(struct Client *, const struct Channel *);
extern void channel_send_state(struct Client *, const struct Channel *);
extern void channel_set_mode_lock(struct Channel *, const char *);
extern void channel_set_topic(struct Channel *, const char *, const char *, uintmax_t, bool);
extern void channel_update_name_case(struct Channel *, const char *);
extern void remove_ban(struct Ban *, list_t *);
extern bool channel_is_valid_name(const char *, bool);
extern bool find_bmask(const struct Client *, const struct Channel *, const list_t *, uint64_t);
extern bool is_banned(const struct Channel *, const struct Client *);
extern bool is_extbanned(const struct Channel *, const struct Client *, uint64_t);
extern channel_send_perm_t channel_send_qualifies(struct Channel *, const struct Client *, struct ChannelMember *, unsigned int, const char *, bool, const char **);
extern struct Channel *channel_create(const char *);
extern struct Channel *channel_find(const char *);
extern const list_t *channel_get_list(void);

static inline bool
channel_cooldown_is_active(const struct ChannelCooldown *cooldown, uintmax_t now, uintmax_t interval)
{
  return cooldown->has_event && now - cooldown->last_event_at < interval;
}

static inline void
channel_cooldown_record(struct ChannelCooldown *cooldown, uintmax_t now)
{
  cooldown->last_event_at = now;
  cooldown->has_event = true;
}

static inline bool
channel_is_valid_prefix_char(unsigned char ch)
{
  return ch == '#';
}

static inline bool
channel_is_empty(const struct Channel *channel)
{
  assert(channel);
  return list_is_empty(&channel->member_list);
}

static inline bool
channel_has_key(const struct Channel *channel)
{
  assert(channel);
  return channel->mode.key[0] != '\0';
}

static inline bool
channel_has_member_limit(const struct Channel *channel)
{
  assert(channel);
  return channel->mode.member_limit != 0;
}

static inline bool
channel_has_mode(const struct Channel *channel, uint32_t mode)
{
  return (channel->mode.flags & mode) != 0;
}

static inline void
channel_set_mode(struct Channel *channel, uint32_t mode)
{
  channel->mode.flags |= mode;
}

static inline void
channel_unset_mode(struct Channel *channel, uint32_t mode)
{
  channel->mode.flags &= ~mode;
}

static inline bool
channel_is_public(const struct Channel *channel)
{
  return !channel_has_mode(channel, CHANNEL_MODE_PRIVATE | CHANNEL_MODE_SECRET);
}

static inline bool
channel_is_secret(const struct Channel *channel)
{
  return channel_has_mode(channel, CHANNEL_MODE_SECRET);
}

static inline bool
channel_is_private(const struct Channel *channel)
{
  return channel_has_mode(channel, CHANNEL_MODE_PRIVATE);
}
#endif  /* INCLUDED_channel_h */
