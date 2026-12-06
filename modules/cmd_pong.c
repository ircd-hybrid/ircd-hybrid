/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file m_pong.c
 * \brief Includes required functions for processing the PONG command.
 */

#include <stddef.h>
#include <stdint.h>

#include "io_parse.h"
#include "io_string.h"
#include "module.h"

#include "client.h"
#include "client_find.h"
#include "ircd.h"
#include "ircd_module.h"
#include "numeric.h"
#include "send.h"
#include "user.h"

/*! \brief PONG command handler
 *
 * \param source Pointer to allocated Client struct from which the message
 *                 originally comes from.  This can be a local or remote client.
 * \param parc     Integer holding the number of supplied arguments.
 * \param parv     Argument vector where parv[0] .. parv[parc-1] are non-NULL
 *                 pointers.
 * \note Valid arguments for this command are:
 *      - parv[0] = command
 *      - parv[1] = origin
 *      - parv[2] = destination
 */
static void
ms_pong(struct Client *source, size_t parc, char *parv[])
{
  const char *const origin_name = parv[1];
  const char *const destination_name = parv[2];

  struct Client *const target = client_find_entity(source, destination_name);
  if (target == NULL || client_is_me(target))
    return;  /* Target doesn't exist, or it's us. The chain ends here. */

  if (target->nexthop != source->nexthop)
    sendto_one(target, ":%s PONG %s :%s",
               client_get_id_or_name(source, target), origin_name,
               client_get_id_or_name(target, target));
}

/*! \brief PONG command handler
 *
 * \param source Pointer to allocated Client struct from which the message
 *                 originally comes from.  This can be a local or remote client.
 * \param parc     Integer holding the number of supplied arguments.
 * \param parv     Argument vector where parv[0] .. parv[parc-1] are non-NULL
 *                 pointers.
 * \note Valid arguments for this command are:
 *      - parv[0] = command
 *      - parv[1] = origin/ping cookie
 */
static void
mr_pong(struct Client *source, size_t parc, char *parv[])
{
  assert(client_is_local(source));

  if (string_is_empty(parv[1]))
  {
    sendto_one_numeric(source, &me, ERR_NOORIGIN);
    return;
  }

  struct Connection *const connection = source->connection;
  if (!(connection->registration_flags & REG_NEED_PONG))
    return;
  assert(connection->ping_cookie_token);

  uint32_t received_cookie;
  if (io_parse_uint32(parv[1], &received_cookie) != IO_PARSE_OK ||
      received_cookie != connection->ping_cookie_token)
  {
    sendto_one_numeric(source, &me, ERR_WRONGPONG,
                       (unsigned int)connection->ping_cookie_token);
    return;
  }

  connection->registration_flags &= ~REG_NEED_PONG;
  if (connection->registration_flags == 0)
    user_register_local(source);
}

static struct Command command_table =
{
  .name = "PONG",
  .handlers[COMMAND_HANDLER_UNREGISTERED] = { .handler = mr_pong },
  .handlers[COMMAND_HANDLER_USER] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_SERVER] = { .handler = ms_pong, .args_min = 3 },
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
  .name = "cmd_pong",
  .init_handler = init_handler,
  .exit_handler = exit_handler
};
