/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file m_topic.c
 * \brief Includes required functions for processing the TOPIC command.
 */

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "io_string.h"
#include "io_time.h"
#include "list.h"
#include "module.h"

#include "channel.h"
#include "channel_member.h"
#include "channel_mode.h"
#include "client.h"
#include "conf.h"
#include "ircd.h"
#include "ircd_hook.h"
#include "ircd_module.h"
#include "isupport.h"
#include "numeric.h"
#include "parse.h"
#include "send.h"

static void
_topic_format_setter_info(const struct Client *source, char *buf, size_t buflen)
{
  if (client_is_user(source))
  {
    snprintf(buf, buflen, "%s!%s@%s",
             source->name, source->username, source->host);
    return;
  }

  strlcpy(buf, client_get_visible_server_name(source), buflen);
}

static void
_topic_notify_channel_members(const struct Client *source, const struct Channel *channel)
{
  if (client_is_user(source))
    sendto_channel_local(NULL, channel, 0, 0, 0, ":%s!%s@%s TOPIC %s :%s",
                         source->name, source->username, source->host, channel->name, string_or_empty(channel->topic));
  else
    sendto_channel_local(NULL, channel, 0, 0, 0, ":%s TOPIC %s :%s",
                         client_get_visible_server_name(source), channel->name, string_or_empty(channel->topic));
}

static void
_topic_commit(struct Client *source, struct Channel *channel, const char *topic)
{
  char topic_setter[NICKLEN + USERLEN + HOSTLEN + 3];  /* +3 for !, @, \0 */
  _topic_format_setter_info(source, topic_setter, sizeof(topic_setter));

  channel_set_topic(channel, topic, topic_setter, io_time_get(IO_TIME_REALTIME_SEC), client_is_local_user(source));

  sendto_servers(source, 0, 0, ":%s TOPIC %s :%s",
                 source->id, channel->name, string_or_empty(channel->topic));
  _topic_notify_channel_members(source, channel);
}

static void
_topic_send_current(struct Client *source, const struct Channel *channel)
{
  if (string_is_empty(channel->topic))
  {
    sendto_one_numeric(source, &me, RPL_NOTOPIC, channel->name);
    return;
  }

  sendto_one_numeric(source, &me, RPL_TOPIC,
                     channel->name, channel->topic);
  sendto_one_numeric(source, &me, RPL_TOPICWHOTIME,
                     channel->name, channel->topic_setter, channel->topic_time);
}

/*! \brief TOPIC command handler
 *
 * \param source Pointer to allocated Client struct from which the message
 *                 originally comes from.  This can be a local or remote client.
 * \param parc     Integer holding the number of supplied arguments.
 * \param parv     Argument vector where parv[0] .. parv[parc-1] are non-NULL
 *                 pointers.
 * \note Valid arguments for this command are:
 *      - parv[0] = command
 *      - parv[1] = channel name
 *      - parv[2] = topic text, if setting topic (can be an empty string)
 */
static void
m_topic(struct Client *source, size_t parc, char *parv[])
{
  const char *const channel_name = parv[1];

  struct Channel *const channel = channel_find(channel_name);
  if (channel == NULL)
  {
    sendto_one_numeric(source, &me, ERR_NOSUCHCHANNEL, channel_name);
    return;
  }

  /* Setting topic */
  if (parc > 2)
  {
    const struct ChannelMember *const member = channel_member_find(channel, source);
    if (member == NULL)
    {
      sendto_one_numeric(source, &me, ERR_NOTONCHANNEL, channel->name);
      return;
    }

    if (channel_has_mode(channel, CHANNEL_MODE_TOPICLIMIT) && channel_member_get_highest_rank(member) < CHACCESS_HALFOP)
    {
      sendto_one_numeric(source, &me, ERR_CHANOPRIVSNEEDED, channel->name);
      return;
    }

    _topic_commit(source, channel, parv[2]);
    return;
  }

  /* Only asking for topic */
  if (channel_is_secret(channel) && channel_member_find(channel, source) == NULL)
  {
    sendto_one_numeric(source, &me, ERR_NOTONCHANNEL, channel->name);
    return;
  }

  _topic_send_current(source, channel);
}

/*! \brief TOPIC command handler
 *
 * \param source Pointer to allocated Client struct from which the message
 *                 originally comes from.  This can be a local or remote client.
 * \param parc     Integer holding the number of supplied arguments.
 * \param parv     Argument vector where parv[0] .. parv[parc-1] are non-NULL
 *                 pointers.
 * \note Valid arguments for this command are:
 *      - parv[0] = command
 *      - parv[1] = channel name
 *      - parv[2] = topic text (can be an empty string)
 */
static void
ms_topic(struct Client *source, size_t parc, char *parv[])
{
  struct Channel *const channel = channel_find(parv[1]);
  if (channel == NULL)
    return;

  _topic_commit(source, channel, parv[2]);
}

static struct Command command_table =
{
  .name = "TOPIC",
  .handlers[COMMAND_HANDLER_UNREGISTERED] = { .handler = command_handler_reject_not_registered },
  .handlers[COMMAND_HANDLER_USER] = { .handler = m_topic, .args_min = 2, .end_grace_period = true },
  .handlers[COMMAND_HANDLER_SERVER] = { .handler = ms_topic, .args_min = 3, .empty_last_arg = true },
  .handlers[COMMAND_HANDLER_ENCAP] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_OPER] = { .handler = m_topic, .args_min = 2, .end_grace_period = true }
};

static isupport_result_t
_topic_update_isupport(void)
{
  return isupport_add("TOPICLEN", "%zu", ConfigChannel.max_topic_length);
}

static hook_flow_t
_topic_conf_read_hook(void *unused)
{
  const isupport_result_t result = _topic_update_isupport();
  assert(result == ISUPPORT_SUCCESS);
  (void)result;

  return HOOK_FLOW_CONTINUE;
}

static bool
init_handler(void *context, char *error_message, size_t error_message_size)
{
  if (!ircd_module_register_commands(&command_table, 1, error_message, error_message_size))
    return false;

  const isupport_result_t result = _topic_update_isupport();
  if (result != ISUPPORT_SUCCESS)
  {
    command_del(&command_table);
    snprintf(error_message, error_message_size, "Unable to register ISUPPORT TOPICLEN: %s",
             isupport_result_to_string(result));
    return false;
  }

  hook_install(ircd_hook_conf_read, _topic_conf_read_hook, HOOK_PRIORITY_DEFAULT);
  return true;
}

static void
exit_handler(void *context)
{
  hook_uninstall(ircd_hook_conf_read, _topic_conf_read_hook);
  command_del(&command_table);
  isupport_delete("TOPICLEN");
}

const struct module_descriptor module_entry_v1 =
{
  .abi_version = MODULE_DESCRIPTOR_ABI_VERSION,
  .descriptor_size = sizeof(struct module_descriptor),
  .application_abi_version = IRCD_MODULE_ABI_VERSION,
  .name = "cmd_topic",
  .init_handler = init_handler,
  .exit_handler = exit_handler
};
