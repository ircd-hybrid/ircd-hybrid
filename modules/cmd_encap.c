/*
 * SPDX-FileCopyrightText: 2003-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file m_encap.c
 * \brief Includes required functions for processing the ENCAP command.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "io_string.h"
#include "module.h"

#include "ircd_module.h"
#include "client.h"
#include "parse.h"
#include "send.h"
#include "server_capab.h"

/*
 * ms_encap()
 *
 * inputs	- destination server, subcommand, parameters
 * output	- none
 * side effects	- propagates subcommand to locally connected servers
 */
static void
ms_encap(struct Client *source, size_t parc, char *parv[])
{
  char buf[IRCD_BUFSIZE];
  char *bufptr = buf;
  size_t cur_len = 0, len;

  for (size_t i = 1; i + 1 < parc; ++i)
  {
    len = strlen(parv[i]) + 1;  /* +1 for the space */

    /* Drop the whole command if this parameter would be truncated */
    if ((cur_len + len) >= sizeof(buf))
      return;

    snprintf(bufptr, sizeof(buf) - cur_len, "%s ", parv[i]);
    cur_len += len;
    bufptr += len;
  }

  /* Preserve parameters without expanding a line that already fills the wire limit. */
  const char *const last = parv[parc - 1];
  const bool trailing = string_is_empty(last) || *last == ':' || strchr(last, ' ');
  snprintf(bufptr, sizeof(buf) - cur_len, "%s%s", trailing ? ":" : "", last);

  sendto_match_servs(source, parv[1], CAPAB_ENCAP, "ENCAP %s", buf);

  if (match(parv[1], me.name))
    return;

  struct Command *const command = command_find(parv[2]);
  if (command == NULL)
    return;

  const struct CommandHandler *const handler = &command->handlers[COMMAND_HANDLER_ENCAP];
  command->bytes += strlen(buf);
  command->ecount++;

  char **const handler_parv = parv + 2;
  const size_t handler_parc = parc - 2;

  if (handler->args_min &&
      (handler_parc < handler->args_min ||
       (!handler->empty_last_arg && string_is_empty(handler_parv[handler->args_min - 1]))))
    return;

  handler->handler(source, handler_parc, handler_parv);
}

static struct Command command_table =
{
  .name = "ENCAP",
  .handlers[COMMAND_HANDLER_UNREGISTERED] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_USER] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_SERVER] = { .handler = ms_encap, .args_min = 3 },
  .handlers[COMMAND_HANDLER_ENCAP] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_OPER] = { .handler = command_handler_ignore }
};

static bool
init_handler(void *context, char *error_message, size_t error_message_size)
{
  if (!ircd_module_register_commands(&command_table, 1, error_message, error_message_size))
    return false;

  capab_add("ENCAP", CAPAB_ENCAP, true);

  return true;
}

static void
exit_handler(void *context)
{
  command_del(&command_table);
  capab_del("ENCAP");
}

const struct module_descriptor module_entry_v1 =
{
  .abi_version = MODULE_DESCRIPTOR_ABI_VERSION,
  .descriptor_size = sizeof(struct module_descriptor),
  .application_abi_version = IRCD_MODULE_ABI_VERSION,
  .name = "cmd_encap",
  .init_handler = init_handler,
  .exit_handler = exit_handler
};
