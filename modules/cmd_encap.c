/*
 * SPDX-FileCopyrightText: 2003-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file m_encap.c
 * \brief Includes required functions for processing the ENCAP command.
 */

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>

#include "io_string.h"
#include "module.h"

#include "client.h"
#include "command.h"
#include "ircd_defs.h"
#include "ircd_module.h"
#include "parse.h"
#include "send.h"
#include "server_capab.h"

static size_t
_encap_format_subcommand(size_t parc, char *const parv[], char buffer[IRCD_BUFSIZE], size_t limit)
{
  assert(parc > 0);
  assert(!string_is_empty(parv[0]));
  assert(limit < IRCD_BUFSIZE);

  size_t length = 0;
  for (size_t i = 0; i < parc; ++i)
  {
    const char *const parameter = parv[i];
    const size_t parameter_length = strlen(parameter);
    const bool trailing = i + 1 == parc &&
      (parameter_length == 0 || *parameter == ':' || memchr(parameter, ' ', parameter_length) != NULL);
    const size_t added_length = parameter_length + (i != 0) + trailing;

    if (added_length > limit - length)
      return 0;

    if (i != 0)
      buffer[length++] = ' ';
    if (trailing)
      buffer[length++] = ':';

    memcpy(buffer + length, parameter, parameter_length);
    length += parameter_length;
  }

  buffer[length] = '\0';
  return length;
}

static void
_encap_dispatch_local(struct Client *source, size_t parc, char *parv[], size_t length)
{
  struct Command *const command = command_find(parv[0]);
  if (command == NULL)
    return;

  const struct CommandHandler *const handler = &command->handlers[COMMAND_HANDLER_ENCAP];
  if (handler->handler == NULL)
    return;
  assert(handler->args_min <= PARSE_MAX_PARAMETERS - 1);

  command->bytes += length;
  ++command->ecount;

  if (handler->args_min &&
      (parc < handler->args_min ||
       (!handler->empty_last_arg && string_is_empty(parv[handler->args_min - 1]))))
    return;

  handler->handler(source, parc, parv);
}

static void
ms_encap(struct Client *source, size_t parc, char *parv[])
{
  assert(source && source->nexthop);
  assert(client_is_server(source->nexthop));
  assert(source->id[0]);
  assert(parv);
  assert(parc >= 3 && parc <= PARSE_MAX_PARAMETERS + 1);
  assert(!string_is_empty(parv[1]));
  assert(!string_is_empty(parv[2]));
  assert(parv[parc] == NULL);

  const char *const mask = parv[1];
  const size_t subcommand_parc = parc - 2;
  char **const subcommand_parv = parv + 2;

  const size_t header_length = 1 + strlen(source->id) + (sizeof(" ENCAP ") - 1) + strlen(mask) + 1;
  if (header_length >= IRCD_BUFSIZE - 2)
    return;

  char subcommand[IRCD_BUFSIZE];
  const size_t subcommand_length =
    _encap_format_subcommand(subcommand_parc, subcommand_parv, subcommand, IRCD_BUFSIZE - 2 - header_length);
  if (subcommand_length == 0)
    return;

  sendto_match_servs(source, mask, CAPAB_ENCAP, "ENCAP %s %s", mask, subcommand);

  if (match(mask, me.name) == 0)
    _encap_dispatch_local(source, subcommand_parc, subcommand_parv, subcommand_length);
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
