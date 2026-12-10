/*
 * SPDX-FileCopyrightText: 2000-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file m_monitor.c
 * \brief Includes required functions for processing the MONITOR command.
 */

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "io_string.h"
#include "list.h"
#include "module.h"

#include "client.h"
#include "client_find.h"
#include "conf.h"
#include "ircd.h"
#include "ircd_hook.h"
#include "ircd_module.h"
#include "isupport.h"
#include "monitor.h"
#include "numeric.h"
#include "parse.h"
#include "send.h"
#include "user.h"

static void
monitor_add(struct Client *source, char *list)
{
  char onbuf[IRCD_BUFSIZE];
  char ofbuf[IRCD_BUFSIZE];
  char fullbuf[IRCD_BUFSIZE];
  char *onbufptr = onbuf;
  char *ofbufptr = ofbuf;
  char *fullbufptr = fullbuf;

  /* :me.name 730 source->name :nick!user@host,...\r\n */
  /* 1       23456            78                  9 0  */
  size_t len = strlen(me.name) + strlen(source->name) + 10;

  char *saveptr = NULL;
  for (const char *name = strtok_r(list, ",", &saveptr); name;
                   name = strtok_r(NULL, ",", &saveptr))
  {
    if (!nickname_is_valid(name, true))
      continue;

    switch (monitor_subscribe(source, name, ConfigGeneral.max_monitor))
    {
      case MONITOR_SUBSCRIBE_ALREADY_EXISTS:
        continue;
      case MONITOR_SUBSCRIBE_LIMIT_EXCEEDED:
        fullbufptr += snprintf(fullbufptr, sizeof(fullbuf) - (fullbufptr - fullbuf),
                               fullbufptr != fullbuf ? ",%s" : "%s", name);
        continue;
      case MONITOR_SUBSCRIBE_SUCCESS:
        break;
    }

    const struct Client *const target = client_find_user_by_name(name);
    if (target == NULL)
    {
      const size_t masklen = strlen(name) + 1;  /* +1 for comma */
      if ((ofbufptr - ofbuf) + masklen + len > sizeof(ofbuf))
      {
        sendto_one_numeric(source, &me, RPL_MONOFFLINE, ofbuf);
        ofbufptr = ofbuf;
      }

      ofbufptr += snprintf(ofbufptr, sizeof(ofbuf) - (ofbufptr - ofbuf), ofbufptr != ofbuf ? ",%s" : "%s", name);
    }
    else
    {
      const size_t masklen = strlen(target->name) + strlen(target->username) +
                             strlen(target->host) + 3;  /* +3 for ! + @ + comma */
      if ((onbufptr - onbuf) + masklen + len > sizeof(onbuf))
      {
        sendto_one_numeric(source, &me, RPL_MONONLINE, onbuf);
        onbufptr = onbuf;
      }

      onbufptr += snprintf(onbufptr, sizeof(onbuf) - (onbufptr - onbuf), onbufptr != onbuf ? ",%s!%s@%s" : "%s!%s@%s",
                           target->name, target->username, target->host);
    }
  }

  if (onbufptr != onbuf)
    sendto_one_numeric(source, &me, RPL_MONONLINE, onbuf);
  if (ofbufptr != ofbuf)
    sendto_one_numeric(source, &me, RPL_MONOFFLINE, ofbuf);
  if (fullbufptr != fullbuf)
    sendto_one_numeric(source, &me, ERR_MONLISTFULL,
                       ConfigGeneral.max_monitor, fullbuf);
}

static void
monitor_del(struct Client *source, char *list)
{
  if (list_is_empty(&source->connection->monitor_list))
    return;

  char *saveptr = NULL;
  for (const char *name = strtok_r(list, ",", &saveptr); name;
                   name = strtok_r(NULL, ",", &saveptr))
    if (!string_is_empty(name))
      monitor_unsubscribe(source, name);
}

static void
monitor_list(struct Client *source)
{
  char buf[IRCD_BUFSIZE];
  char *bufptr = buf;

  /* :me.name 732 source->name :name1,name2,...\r\n */
  /* 1       23456            78               9 0  */
  size_t len = strlen(me.name) + strlen(source->name) + 10;

  const list_node_t *node;
  LIST_FOREACH(node, source->connection->monitor_list.head)
  {
    const struct monitor_subscription *const subscription = node->data;
    const char *const name = monitor_subscription_get_target_name(subscription);
    if ((bufptr - buf) + strlen(name) + 1 /* +1 for comma */ + len > sizeof(buf))
    {
      sendto_one_numeric(source, &me, RPL_MONLIST, buf);
      bufptr = buf;
    }

    bufptr += snprintf(bufptr, sizeof(buf) - (bufptr - buf), bufptr != buf ? ",%s" : "%s", name);
  }

  if (bufptr != buf)
    sendto_one_numeric(source, &me, RPL_MONLIST, buf);

  sendto_one_numeric(source, &me, RPL_ENDOFMONLIST);
}

static void
monitor_status(struct Client *source)
{
  char onbuf[IRCD_BUFSIZE];
  char ofbuf[IRCD_BUFSIZE];
  char *onbufptr = onbuf;
  char *ofbufptr = ofbuf;

  /* :me.name 730 source->name :nick!user@host,...\r\n */
  /* 1       23456            78                  9 0  */
  size_t len = strlen(me.name) + strlen(source->name) + 10;

  const list_node_t *node;
  LIST_FOREACH(node, source->connection->monitor_list.head)
  {
    const struct monitor_subscription *const subscription = node->data;
    const char *const name = monitor_subscription_get_target_name(subscription);

    const struct Client *const target = client_find_user_by_name(name);
    if (target == NULL)
    {
      const size_t masklen = strlen(name) + 1;  /* +1 for comma */
      if ((ofbufptr - ofbuf) + masklen + len > sizeof(ofbuf))
      {
        sendto_one_numeric(source, &me, RPL_MONOFFLINE, ofbuf);
        ofbufptr = ofbuf;
      }

      ofbufptr += snprintf(ofbufptr, sizeof(ofbuf) - (ofbufptr - ofbuf), ofbufptr != ofbuf ? ",%s" : "%s", name);
    }
    else
    {
      const size_t masklen = strlen(target->name) + strlen(target->username) +
                             strlen(target->host) + 3;  /* +3 for ! + @ + comma */
      if ((onbufptr - onbuf) + masklen + len > sizeof(onbuf))
      {
        sendto_one_numeric(source, &me, RPL_MONONLINE, onbuf);
        onbufptr = onbuf;
      }

      onbufptr += snprintf(onbufptr, sizeof(onbuf) - (onbufptr - onbuf), onbufptr != onbuf ? ",%s!%s@%s" : "%s!%s@%s",
                           target->name, target->username, target->host);
    }
  }

  if (onbufptr != onbuf)
    sendto_one_numeric(source, &me, RPL_MONONLINE, onbuf);
  if (ofbufptr != ofbuf)
    sendto_one_numeric(source, &me, RPL_MONOFFLINE, ofbuf);
}

/*! \brief MONITOR command handler
 *
 * \param source Pointer to allocated Client struct from which the message
 *                 originally comes from.  This can be a local or remote client.
 * \param parc     Integer holding the number of supplied arguments.
 * \param parv     Argument vector where parv[0] .. parv[parc-1] are non-NULL
 *                 pointers.
 * \note Valid arguments for this command are:
 *      - parv[0] = command
 *      - parv[1] = monitor options
 *      - parv[2] = comma-separated list of nicknames 
 */
static void
m_monitor(struct Client *source, size_t parc, char *parv[])
{
  switch (*parv[1])
  {
    case '+':
      if (string_is_empty(parv[2]))
      {
        sendto_one_numeric(source, &me, ERR_NEEDMOREPARAMS, "MONITOR");
        return;
      }

      monitor_add(source, parv[2]);
      break;
    case '-':
      if (string_is_empty(parv[2]))
      {
        sendto_one_numeric(source, &me, ERR_NEEDMOREPARAMS, "MONITOR");
        return;
      }

      monitor_del(source, parv[2]);
      break;
    case 'C':
    case 'c':
      monitor_unsubscribe_all(source);
      break;
    case 'L':
    case 'l':
      monitor_list(source);
      break;
    case 'S':
    case 's':
      monitor_status(source);
      break;
  }
}

static struct Command command_table =
{
  .name = "MONITOR",
  .handlers[COMMAND_HANDLER_UNREGISTERED] = { .handler = command_handler_reject_not_registered },
  .handlers[COMMAND_HANDLER_USER] = { .handler = m_monitor, .args_min = 2 },
  .handlers[COMMAND_HANDLER_SERVER] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_ENCAP] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_OPER] = { .handler = m_monitor, .args_min = 2 }
};

static isupport_result_t
monitor_update_isupport(void)
{
  return isupport_add("MONITOR", "%u", ConfigGeneral.max_monitor);
}

static hook_flow_t
monitor_conf_read_hook(void *unused)
{
  const isupport_result_t result = monitor_update_isupport();
  assert(result == ISUPPORT_SUCCESS);
  (void)result;

  return HOOK_FLOW_CONTINUE;
}

static bool
init_handler(void *context, char *error_message, size_t error_message_size)
{
  if (!ircd_module_register_commands(&command_table, 1, error_message, error_message_size))
    return false;

  const isupport_result_t result = monitor_update_isupport();
  if (result != ISUPPORT_SUCCESS)
  {
    command_del(&command_table);
    snprintf(error_message, error_message_size, "Unable to register ISUPPORT MONITOR: %s",
             isupport_result_to_string(result));
    return false;
  }

  hook_install(ircd_hook_conf_read, monitor_conf_read_hook, HOOK_PRIORITY_DEFAULT);
  return true;
}

static void
exit_handler(void *context)
{
  hook_uninstall(ircd_hook_conf_read, monitor_conf_read_hook);
  command_del(&command_table);
  isupport_delete("MONITOR");
}

const struct module_descriptor module_entry_v1 =
{
  .abi_version = MODULE_DESCRIPTOR_ABI_VERSION,
  .descriptor_size = sizeof(struct module_descriptor),
  .application_abi_version = IRCD_MODULE_ABI_VERSION,
  .name = "cmd_monitor",
  .init_handler = init_handler,
  .exit_handler = exit_handler
};
