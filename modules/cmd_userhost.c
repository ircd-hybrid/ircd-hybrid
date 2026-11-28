/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file m_userhost.c
 * \brief Includes required functions for processing the USERHOST command.
 */

#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "module.h"

#include "client.h"
#include "client_find.h"
#include "ircd.h"
#include "ircd_module.h"
#include "numeric.h"
#include "parse.h"
#include "send.h"
#include "user_mode.h"

/** See 5.7 Userhost message in RFC1459 */
enum { RFC1459_MAX_USERHOST_LIST = 5 };

/*! \brief USERHOST command handler
 *
 * \param source Pointer to allocated Client struct from which the message
 *                 originally comes from.  This can be a local or remote client.
 * \param parc     Integer holding the number of supplied arguments.
 * \param parv     Argument vector where parv[0] .. parv[parc-1] are non-NULL
 *                 pointers.
 * \note Valid arguments for this command are:
 *      - parv[0] = command
 *      - parv[1] = space-separated list of up to 5 nicknames
 */
static void
m_userhost(struct Client *source, size_t parc, char *parv[])
{
  char response[NICKLEN + USERLEN + HOSTLEN + 5]; /* +5 for "*=+@\0" */
  char buf[IRCD_BUFSIZE] = "";  /* Essential that buf[0] = '\0' */
  char *bufptr = buf;
  size_t masklen, i = 0;

  /* :me.name 302 source->name :n1*=+u1@h1 n2=-u2@h2 ...\r\n */
  /* 1       23456            78                        9 0  */
  const size_t len = strlen(me.name) + strlen(source->name) + 10;

  char *saveptr = NULL;
  for (const char *name = strtok_r(parv[1], " ", &saveptr); name && i++ < RFC1459_MAX_USERHOST_LIST;
                   name = strtok_r(NULL,    " ", &saveptr))
  {
    const struct Client *const target = client_find_user_by_name(name);
    if (target == NULL)
      continue;

    /*
     * Show real IP address for USERHOST on yourself.
     * This is needed for things like mIRC, which do a server-based
     * lookup (USERHOST) to figure out what the clients' local IP
     * is. Useful for things like NAT, and dynamic dial-up users.
     */
    if (target == source)
      masklen = snprintf(response, sizeof(response), "%s%s=%c%s@%s",
                         target->name,
                         client_is_oper(target) ? "*" : "",
                         target->away_message ? '-' : '+',
                         target->username,
                         target->sockhost);
    else
      masklen = snprintf(response, sizeof(response), "%s%s=%c%s@%s",
                         target->name, (client_is_oper(target) &&
                                        (!user_mode_has_flag(target, USER_MODE_HIDDEN) ||
                                         client_is_oper(source))) ? "*" : "",
                         target->away_message ? '-' : '+',
                         target->username,
                         target->host);

    if ((bufptr - buf) + masklen + len + 1 /* +1 for space */ > sizeof(buf))
      break;

    bufptr += snprintf(bufptr, sizeof(buf) - (bufptr - buf), bufptr != buf ? " %s" : "%s", response);
  }

  sendto_one_numeric(source, &me, RPL_USERHOST, buf);
}

static struct Command command_table =
{
  .name = "USERHOST",
  .handlers[COMMAND_HANDLER_UNREGISTERED] = { .handler = command_handler_reject_not_registered },
  .handlers[COMMAND_HANDLER_USER] = { .handler = m_userhost, .args_min = 2, .args_max = 1 },
  .handlers[COMMAND_HANDLER_SERVER] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_ENCAP] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_OPER] = { .handler = m_userhost, .args_min = 2, .args_max = 1 }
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
  .name = "cmd_userhost",
  .init_handler = init_handler,
  .exit_handler = exit_handler
};
