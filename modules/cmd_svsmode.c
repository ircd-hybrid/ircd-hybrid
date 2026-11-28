/*
 * SPDX-FileCopyrightText: 1999 Bahamut development team
 * SPDX-FileCopyrightText: 2011-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file m_svsmode.c
 * \brief Includes required functions for processing the SVSMODE command.
 */

#include <stddef.h>
#include <stdint.h>

#include "module.h"

#include "ircd_module.h"
#include "client.h"
#include "client_find.h"
#include "parse.h"
#include "send.h"
#include "user_mode.h"

/*! \brief SVSMODE command handler
 *
 * \param source Pointer to allocated Client struct from which the message
 *                 originally comes from.  This can be a local or remote client.
 * \param parc     Integer holding the number of supplied arguments.
 * \param parv     Argument vector where parv[0] .. parv[parc-1] are non-NULL
 *                 pointers.
 * \note Valid arguments for this command are:
 *      - parv[0] = command
 *      - parv[1] = nickname
 *      - parv[2] = ignored/unused
 *      - parv[3] = modes to be added or removed
 */
static void
ms_svsmode(struct Client *source, size_t parc, char *parv[])
{
  if (!client_is_service(source) && !client_is_server(source))
    return;

  struct Client *const target = client_find_user(source, parv[1]);
  if (target == NULL)
    return;

  const uint64_t mode_flags_old = target->user_mode_flags;
  user_mode_action_t action = USER_MODE_ACTION_ADD;

  const char *const modes = parv[3];
  for (const char *m = modes; *m; ++m)
  {
    switch (*m)
    {
      case '+':
        action = USER_MODE_ACTION_ADD;
        break;
      case '-':
        action = USER_MODE_ACTION_DEL;
        break;
      default:
        user_mode_change(target, *m, USER_MODE_SOURCE_SVSMODE, action);
        break;
    }
  }

  sendto_servers(source, 0, 0, ":%s SVSMODE %s 0 %s",
                 source->id, target->id, modes);

  if (client_is_local(target))
    user_mode_send(target, mode_flags_old, USER_MODE_SEND_USER);
}

static struct Command command_table =
{
  .name = "SVSMODE",
  .handlers[COMMAND_HANDLER_UNREGISTERED] = { .handler = command_handler_reject_not_registered },
  .handlers[COMMAND_HANDLER_USER] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_SERVER] = { .handler = ms_svsmode, .args_min = 4 },
  .handlers[COMMAND_HANDLER_ENCAP] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_OPER] = { .handler = command_handler_ignore }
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
  .name = "cmd_svsmode",
  .init_handler = init_handler,
  .exit_handler = exit_handler
};
