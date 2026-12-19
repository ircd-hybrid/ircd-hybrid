/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file m_whois.c
 * \brief Includes required functions for processing the WHOIS command.
 */

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "io.h"
#include "io_string.h"
#include "io_time.h"
#include "list.h"
#include "misc.h"
#include "module.h"

#include "channel.h"
#include "channel_member.h"
#include "channel_mode.h"
#include "client.h"
#include "client_find.h"
#include "client_svstag.h"
#include "conf.h"
#include "ircd.h"
#include "ircd_module.h"
#include "ircd_hook.h"
#include "numeric.h"
#include "parse.h"
#include "send.h"
#include "server.h"
#include "user_mode.h"

/**
 * @enum whois_channel_visibility_t
 * @brief Enum for representing the visibility level of a channel in a WHOIS query.
 *
 * This enum defines the different levels of visibility for a channel when a WHOIS query is made.
 * Each value indicates the level of access the querying user has to the channel's information,
 * depending on their relationship to the channel and their user modes.
 */
typedef enum
{
  WHOIS_CHANNEL_VISIBILITY_FULL,  /**< Full visibility; no restrictions apply. Channel appears as "#channel". */
  WHOIS_CHANNEL_VISIBILITY_LIMITED,  /**< Channel is private (+p) or secret (+s). Channel appears as "?#channel". */
  WHOIS_CHANNEL_VISIBILITY_HIDDEN,  /**< Channel is hidden by the target's user mode (+p). Channel appears as "!#channel". */
  WHOIS_CHANNEL_VISIBILITY_NONE,  /**< Channel is not visible to the querying user. */
} whois_channel_visibility_t;

/**
 * @brief Determines the visibility level of a channel in a WHOIS query.
 *
 * This function evaluates the visibility level of a specified channel for a WHOIS query
 * based on the relationship between the source client, target client, and the channel's
 * properties. It returns a value indicating the level of access the querying user has
 * to the channel's information.
 *
 * @param channel A pointer to the Channel structure representing a channel in which the target client is a member.
 * @param source A pointer to the Client structure representing the querying user.
 * @param target A pointer to the Client structure representing the user being queried.
 * @return A whois_channel_visibility_t value indicating the visibility level of the channel.
*/
static whois_channel_visibility_t
_whois_get_channel_visibility(const struct Channel *channel, const struct Client *source, const struct Client *target)
{
  if (channel_is_public(channel) && !user_mode_has_flag(target, USER_MODE_HIDECHANS))
    return WHOIS_CHANNEL_VISIBILITY_FULL;

  if (source == target || channel_member_find(channel, source))
    return WHOIS_CHANNEL_VISIBILITY_FULL;

  if (client_is_oper(source))
  {
    if (!channel_is_public(channel))
      return WHOIS_CHANNEL_VISIBILITY_LIMITED;
    /* user_mode_has_flag(target, USER_MODE_HIDECHANS) == true */
    return WHOIS_CHANNEL_VISIBILITY_HIDDEN;
  }

  return WHOIS_CHANNEL_VISIBILITY_NONE;
}

static const char *
_whois_get_channel_visibility_prefix(whois_channel_visibility_t visibility)
{
  switch (visibility)
  {
    case WHOIS_CHANNEL_VISIBILITY_LIMITED:
      return "?";
    case WHOIS_CHANNEL_VISIBILITY_HIDDEN:
      return "!";
    case WHOIS_CHANNEL_VISIBILITY_FULL:
    case WHOIS_CHANNEL_VISIBILITY_NONE:
    default:
      return "";
  }
}

static void
_whois_send_user_numeric(struct Client *source, const struct Client *target)
{
  sendto_one_numeric(source, &me, RPL_WHOISUSER,
                     target->name, target->username, target->host, target->info);
}

static void
_whois_send_actual_host_numeric(struct Client *source, const struct Client *target)
{
  if (!client_is_oper(source) && source != target)
    return;

  sendto_one_numeric(source, &me, RPL_WHOISACTUALLY,
                     target->name, target->username, target->realhost, target->sockhost);
}

static void
_whois_send_channels_numeric(struct Client *source, const struct Client *target)
{
  if (list_is_empty(&target->channel_member_list))
    return;

  /* :me.name 319 source->name target->name :~@#chan1 +#chan2 #chan3 ...\r\n */
  /* 1       23456            7            89                           0 1  */
  size_t len = strlen(target->name) + 11;
  if (client_is_local(source))
    len += strlen(me.name) + strlen(source->name);
  else
    len += io_max_size(strlen(me.name), strlen(me.id)) +
           io_max_size(strlen(source->name), strlen(source->id));

  char buf[IRCD_BUFSIZE];
  char *bufptr = buf;

  list_node_t *node;
  LIST_FOREACH(node, target->channel_member_list.head)
  {
    const struct ChannelMember *const member = node->data;
    whois_channel_visibility_t vis = _whois_get_channel_visibility(member->channel, source, target);

    if (vis == WHOIS_CHANNEL_VISIBILITY_NONE)
      continue;

    char prefix[CHANNEL_MEMBER_PREFIX_BUFFER_SIZE];
    const bool formatted = channel_member_format_prefix(member, true, prefix, sizeof(prefix));
    assert(formatted);
    (void)formatted;

    if ((bufptr - buf) + member->channel->name_len + 1 + (vis != WHOIS_CHANNEL_VISIBILITY_FULL) + strlen(prefix) + len > sizeof(buf))
    {
      sendto_one_numeric(source, &me, RPL_WHOISCHANNELS, target->name, buf);
      bufptr = buf;
    }

    const char *const channel_prefix = _whois_get_channel_visibility_prefix(vis);
    bufptr += snprintf(bufptr, sizeof(buf) - (bufptr - buf), bufptr != buf ? " %s%s%s" : "%s%s%s",
                       channel_prefix, prefix, member->channel->name);
  }

  if (bufptr != buf)
    sendto_one_numeric(source, &me, RPL_WHOISCHANNELS, target->name, buf);
}

static void
_whois_send_server_numeric(struct Client *source, const struct Client *target)
{
  if ((ConfigServerHide.hide_servers || client_is_hidden(target->uplink)) &&
      !(client_is_oper(source) || source == target))
    sendto_one_numeric(source, &me, RPL_WHOISSERVER,
                       target->name, ConfigServerHide.hidden_name, ConfigServerInfo.network_description);
  else
    sendto_one_numeric(source, &me, RPL_WHOISSERVER,
                       target->name, target->uplink->name, target->uplink->info);
}

static void
_whois_send_away_numeric(struct Client *source, const struct Client *target)
{
  if (target->away_message == NULL)
    return;

  sendto_one_numeric(source, &me, RPL_AWAY, target->name, target->away_message);
}

static void
_whois_send_operator_numeric(struct Client *source, const struct Client *target)
{
  if (!client_is_oper(target) && !client_is_service(target))
    return;

  if (user_mode_has_flag(target, USER_MODE_HIDDEN) && !client_is_oper(source))
    return;

  if (list_is_empty(&target->svstag_list))
  {
    const char *text;

    if (client_is_service(target))
      text = "is a Network Service";
    else if (client_is_admin(target))
      text = "is a Server Administrator";
    else
      text = "is an IRC Operator";

    sendto_one_numeric(source, &me, RPL_WHOISOPERATOR, target->name, text);
    return;
  }

  list_node_t *node;
  LIST_FOREACH(node, target->svstag_list.head)
  {
    const struct ServicesTag *const svstag = node->data;
    sendto_one_numeric(source, &me, RPL_WHOISOPERATOR, target->name, svstag->text);
  }
}

static void
_whois_send_modes_numeric(struct Client *source, const struct Client *target)
{
  if (!client_is_oper(source) && source != target)
    return;

  sendto_one_numeric(source, &me, RPL_WHOISMODES,
                     target->name, user_mode_to_str(target->user_mode_flags));
}

static void
_whois_send_idle_numeric(struct Client *source, const struct Client *target)
{
  if (!client_is_local(target))
    return;

  if (user_mode_has_flag(target, USER_MODE_HIDEIDLE) && !client_is_oper(source) && source != target)
    return;

  sendto_one_numeric(source, &me, RPL_WHOISIDLE,
                     target->name, client_get_idle_duration(target), target->connection->created_real);
}

static void
_whois_send_target_reply(struct Client *source, struct Client *target)
{
  _whois_send_user_numeric(source, target);
  _whois_send_actual_host_numeric(source, target);
  _whois_send_channels_numeric(source, target);
  _whois_send_server_numeric(source, target);
  _whois_send_away_numeric(source, target);
  _whois_send_operator_numeric(source, target);
  _whois_send_modes_numeric(source, target);

  hook_dispatch(ircd_hook_whois_send,
                &(ircd_hook_whois_send_ctx){ .source = source, .target = target });

  _whois_send_idle_numeric(source, target);
}

static void
_whois_process_request(struct Client *source, const char *target_name)
{
  struct Client *const target = client_find_user(source, target_name);
  if (target)
    _whois_send_target_reply(source, target);
  else
    sendto_one_numeric(source, &me, ERR_NOSUCHNICK, target_name);

  sendto_one_numeric(source, &me, RPL_ENDOFWHOIS, target_name);
}

/*! \brief WHOIS command handler
 *
 * \param source Pointer to allocated Client struct from which the message
 *                 originally comes from.  This can be a local or remote client.
 * \param parc     Integer holding the number of supplied arguments.
 * \param parv     Argument vector where parv[0] .. parv[parc-1] are non-NULL
 *                 pointers.
 * \note Valid arguments for this command are:
 *      - parv[0] = command
 *      - parv[1] = nickname/servername
 *      - parv[2] = nickname
 */
static void
m_whois(struct Client *source, size_t parc, char *parv[])
{
  if (string_is_empty(parv[1]))
  {
    sendto_one_numeric(source, &me, ERR_NONICKNAMEGIVEN);
    return;
  }

  if (string_is_empty(parv[2]))
  {
    _whois_process_request(source, parv[1]);
    return;
  }

  static uintmax_t last_used = 0;

  const uintmax_t now = io_time_get(IO_TIME_MONOTONIC_SEC);
  if (now - last_used < ConfigGeneral.pace_wait_simple)
  {
    sendto_one_numeric(source, &me, RPL_LOAD2HI, "WHOIS");
    return;
  }

  last_used = now;

  /*
   * if we have serverhide enabled, they can either ask the clients
   * server, or our server.. I don't see why they would need to ask
   * anything else for info about the client.. --fl_
   */
  if (ConfigServerHide.disable_remote_commands)
    parv[1] = parv[2];

  if (server_route_command(source, ":%s WHOIS %s :%s", 1, parv)->result != SERVER_ROUTE_ISME)
    return;

  _whois_process_request(source, parv[2]);
}

/*! \brief WHOIS command handler
 *
 * \param source Pointer to allocated Client struct from which the message
 *                 originally comes from.  This can be a local or remote client.
 * \param parc     Integer holding the number of supplied arguments.
 * \param parv     Argument vector where parv[0] .. parv[parc-1] are non-NULL
 *                 pointers.
 * \note Valid arguments for this command are:
 *      - parv[0] = command
 *      - parv[1] = nickname/servername
 *      - parv[2] = nickname
 */
static void
mo_whois(struct Client *source, size_t parc, char *parv[])
{
  if (string_is_empty(parv[1]))
  {
    sendto_one_numeric(source, &me, ERR_NONICKNAMEGIVEN);
    return;
  }

  if (string_is_empty(parv[2]))
  {
    _whois_process_request(source, parv[1]);
    return;
  }

  if (server_route_command(source, ":%s WHOIS %s :%s", 1, parv)->result != SERVER_ROUTE_ISME)
    return;

  _whois_process_request(source, parv[2]);
}

static struct Command command_table =
{
  .name = "WHOIS",
  .handlers[COMMAND_HANDLER_UNREGISTERED] = { .handler = command_handler_reject_not_registered },
  .handlers[COMMAND_HANDLER_USER] = { .handler = m_whois },
  .handlers[COMMAND_HANDLER_SERVER] = { .handler = mo_whois },
  .handlers[COMMAND_HANDLER_ENCAP] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_OPER] = { .handler = mo_whois }
};

static bool
init_handler(void *context, char *error_message, size_t error_message_size)
{
  return ircd_module_register_commands(&command_table, 1, error_message, error_message_size);
}

static void
exit_handler(void *context)
{
  command_del(&command_table);
}

const struct module_descriptor module_entry_v1 =
{
  .abi_version = MODULE_DESCRIPTOR_ABI_VERSION,
  .descriptor_size = sizeof(struct module_descriptor),
  .application_abi_version = IRCD_MODULE_ABI_VERSION,
  .name = "cmd_whois",
  .init_handler = init_handler,
  .exit_handler = exit_handler
};
