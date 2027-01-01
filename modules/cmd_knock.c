/*
 * SPDX-FileCopyrightText: 1998-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file m_knock.c
 * \brief Includes required functions for processing the KNOCK command.
 */

#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "io_time.h"
#include "module.h"

#include "channel.h"
#include "channel_member.h"
#include "channel_mode.h"
#include "client.h"
#include "conf.h"
#include "extban.h"
#include "ircd.h"
#include "ircd_module.h"
#include "isupport.h"
#include "numeric.h"
#include "parse.h"
#include "send.h"
#include "server_capab.h"

static void
_knock_notify_channel_members(const struct Client *source, const struct Channel *channel)
{
  sendto_channel_local(NULL, channel, CHACCESS_HALFOP, 0, 0,
                       ":%s NOTICE %%%s :KNOCK: %s (%s [%s@%s] has asked for an invite)",
                       me.name, channel->name, channel->name, source->name, source->username, source->host);
}

static void
_knock_commit(const struct Client *source, struct Channel *channel, uintmax_t now)
{
  assert(client_is_user(source));

  channel_cooldown_record(&channel->knock_cooldown, now);

  sendto_servers(source, CAPAB_KNOCK, 0, ":%s KNOCK %s",
                 source->id, channel->name);

  _knock_notify_channel_members(source, channel);
}

/*! \brief KNOCK command handler
 *
 * \param source Pointer to allocated Client struct from which the message
 *                 originally comes from.  This can be a local or remote client.
 * \param parc     Integer holding the number of supplied arguments.
 * \param parv     Argument vector where parv[0] .. parv[parc-1] are non-NULL
 *                 pointers.
 * \note Valid arguments for this command are:
 *      - parv[0] = command
 *      - parv[1] = channel name
 */
static void
m_knock(struct Client *source, size_t parc, char *parv[])
{
  const char *const channel_name = parv[1];

  struct Channel *const channel = channel_find(channel_name);
  if (channel == NULL)
  {
    sendto_one_numeric(source, &me, ERR_NOSUCHCHANNEL, channel_name);
    return;
  }

  if (channel_member_find(channel, source))
  {
    sendto_one_numeric(source, &me, ERR_KNOCKONCHAN, channel->name);
    return;
  }

  if (!channel_has_mode(channel, CHANNEL_MODE_INVITEONLY))
  {
    sendto_one_numeric(source, &me, ERR_CHANOPEN, channel->name);
    return;
  }

  if (channel_has_mode(channel, CHANNEL_MODE_NOKNOCK))
  {
    sendto_one_numeric(source, &me, ERR_CANNOTKNOCK, channel->name, "knocks are not allowed (+K)");
    return;
  }

  /* Don't allow a knock if the user is banned. */
  if (is_banned(channel, source) || is_extbanned(channel, source, EXTBAN_KNOCK))
  {
    sendto_one_numeric(source, &me, ERR_CANNOTKNOCK, channel->name, "you are banned (+b)");
    return;
  }

  const uintmax_t now = io_time_get(IO_TIME_MONOTONIC_SEC);
  if (now - source->connection->knock.last_attempt > ConfigChannel.knock_client_time)
    source->connection->knock.count = 0;

  if (source->connection->knock.count > ConfigChannel.knock_client_count)
  {
    sendto_one_numeric(source, &me, ERR_TOOMANYKNOCK, channel->name, "user");
    return;
  }

  if (channel_cooldown_is_active(&channel->knock_cooldown, now, ConfigChannel.knock_delay_channel))
  {
    sendto_one_numeric(source, &me, ERR_TOOMANYKNOCK, channel->name, "channel");
    return;
  }

  sendto_one_numeric(source, &me, RPL_KNOCKDLVR, channel->name);

  source->connection->knock.last_attempt = now;
  if (source->connection->knock.count < UINT_MAX)
    ++source->connection->knock.count;

  _knock_commit(source, channel, now);
}

static void
ms_knock(struct Client *source, size_t parc, char *parv[])
{
  const char *const channel_name = parv[1];

  struct Channel *const channel = channel_find(channel_name);
  if (channel == NULL)
    return;

  if (channel_member_find(channel, source))
    return;

  _knock_commit(source, channel, io_time_get(IO_TIME_MONOTONIC_SEC));
}

static struct Command command_table =
{
  .name = "KNOCK",
  .handlers[COMMAND_HANDLER_UNREGISTERED] = { .handler = command_handler_reject_not_registered },
  .handlers[COMMAND_HANDLER_USER] = { .handler = m_knock, .args_min = 2 },
  .handlers[COMMAND_HANDLER_SERVER] = { .handler = ms_knock, .args_min = 2 },
  .handlers[COMMAND_HANDLER_ENCAP] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_OPER] = { .handler = m_knock, .args_min = 2 }
};

static bool
init_handler(void *context, char *error_message, size_t error_message_size)
{
  if (!ircd_module_register_commands(&command_table, 1, error_message, error_message_size))
    return false;

  capab_add("KNOCK", CAPAB_KNOCK, true);
  isupport_add("KNOCK", NULL);

  return true;
}

static void
exit_handler(void *context)
{
  command_del(&command_table);
  capab_del("KNOCK");
  isupport_delete("KNOCK");
}

const struct module_descriptor module_entry_v1 =
{
  .abi_version = MODULE_DESCRIPTOR_ABI_VERSION,
  .descriptor_size = sizeof(struct module_descriptor),
  .application_abi_version = IRCD_MODULE_ABI_VERSION,
  .name = "cmd_knock",
  .init_handler = init_handler,
  .exit_handler = exit_handler
};
