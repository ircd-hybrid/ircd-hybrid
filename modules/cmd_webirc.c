/*
 * SPDX-FileCopyrightText: 2012-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file m_webirc.c
 * \brief Includes required functions for processing the WEBIRC command.
 */

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "address.h"
#include "io_string.h"
#include "module.h"

#include "client.h"
#include "conf_auth.h"
#include "conf_deny.h"
#include "conf_exempt.h"
#include "conf_kill.h"
#include "ircd.h"
#include "ircd_module.h"
#include "parse.h"
#include "send.h"
#include "user.h"
#include "user_mode.h"

/*! \brief WEBIRC command handler
 *
 * \param source Pointer to allocated Client struct from which the message
 *                 originally comes from.  This can be a local or remote client.
 * \param parc     Integer holding the number of supplied arguments.
 * \param parv     Argument vector where parv[0] .. parv[parc-1] are non-NULL
 *                 pointers.
 * \note Valid arguments for this command are:
 *      - parv[0] = command
 *      - parv[1] = password
 *      - parv[2] = fake username (we ignore this)
 *      - parv[3] = fake hostname
 *      - parv[4] = fake ip
 */
static void
mr_webirc(struct Client *source, size_t parc, char *parv[])
{
  const char *const pass = parv[1];
  const char *const host = parv[3];
  const char *const addr = parv[4];

  assert(client_is_local(source));

  if (!hostname_is_valid(host))
  {
    client_exit(source, "Invalid WebIRC hostname");
    return;
  }

  const char *const username =
    client_has_flag(source, FLAGS_GOTID) ? source->username : "webirc";
  const struct conf_auth *auth = NULL;
  const enum conf_auth_lookup_result lookup_result =
    conf_auth_find(source->host, &source->addr, username, pass, &auth);

  if (lookup_result == CONF_AUTH_LOOKUP_NONE)
    return;
  assert(auth);

  if ((auth->flags & CONF_AUTH_FLAG_EXEMPT_KLINE) == 0 &&
      conf_kill_find(&source->addr, username, source->host))
    return;

  if ((auth->flags & CONF_AUTH_FLAG_WEBIRC) == 0)
  {
    client_exit(source, "Not a WebIRC auth block");
    return;
  }

  if (string_is_empty(auth->password))
  {
    client_exit(source, "WebIRC auth blocks must have a password");
    return;
  }

  if (lookup_result != CONF_AUTH_LOOKUP_MATCH)
  {
    assert(lookup_result == CONF_AUTH_LOOKUP_PASSWORD_MISMATCH);

    client_exit(source, "Invalid WebIRC password");
    return;
  }

  if (!address_from_string(addr, &source->addr))
  {
    client_exit(source, "Invalid WebIRC IP address");
    return;
  }

  strlcpy(source->sockhost, addr, sizeof(source->sockhost));

  if (source->sockhost[0] == ':')
  {
    memmove(source->sockhost + 1, source->sockhost, sizeof(source->sockhost) - 1);
    source->sockhost[0] = '0';
  }

  strlcpy(source->host, host, sizeof(source->host));
  strlcpy(source->realhost, host, sizeof(source->realhost));

  /* Check dlines now, k-lines will be checked on registration */
  if (conf_deny_find(&source->addr) && conf_exempt_find(&source->addr) == NULL)
  {
    client_exit(source, "D-lined");
    return;
  }

  user_mode_set_flag(source, USER_MODE_WEBIRC);
  sendto_one_notice(source, &me, ":WebIRC host/IP set to %s %s", host, addr);
}

static struct Command command_table =
{
  .name = "WEBIRC",
  .handlers[COMMAND_HANDLER_UNREGISTERED] = { .handler = mr_webirc, .args_min = 5 },
  .handlers[COMMAND_HANDLER_USER] = { .handler = command_handler_reject_already_registered },
  .handlers[COMMAND_HANDLER_SERVER] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_ENCAP] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_OPER] = { .handler = command_handler_reject_already_registered }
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
  .name = "cmd_webirc",
  .init_handler = init_handler,
  .exit_handler = exit_handler
};
