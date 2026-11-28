/*
 * SPDX-FileCopyrightText: 2001-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file m_post.c
 * \brief Includes required functions for processing the POST/GET/PUT command.
 */

#include "io.h"
#include "module.h"

#include "ircd_module.h"
#include "client.h"
#include "client_format.h"
#include "send.h"
#include "parse.h"
#include "user_mode.h"

/*! \brief GET/POST/PUT command handler
 *
 * \param source Pointer to allocated Client struct from which the message
 *                 originally comes from.  This can be a local or remote client.
 * \param parc     Integer holding the number of supplied arguments.
 * \param parv     Argument vector where parv[0] .. parv[parc-1] are non-NULL
 *                 pointers.
 * \note Valid arguments for this command are:
 *      - parv[0] = command
 */
static void
mr_dumb_proxy(struct Client *source, size_t parc, char *parv[])
{
  client_format_name_buffer_t source_name_buffer;
  const char *const source_name =
    client_format_name(source, CLIENT_FORMAT_NAME_PUBLIC, &source_name_buffer);

  sendto_clients(USER_MODE_REJ, SEND_RECIPIENT_OPER_ALL, SEND_TYPE_NOTICE,
                 "HTTP request rejected from %s", source_name);
  client_exit(source, "HTTP request on IRC port");
}

static struct Command command_table[] =
{
  [0] = {
    .name = "GET",
    .handlers[COMMAND_HANDLER_UNREGISTERED] = { .handler = mr_dumb_proxy },
    .handlers[COMMAND_HANDLER_USER] = { .handler = command_handler_ignore },
    .handlers[COMMAND_HANDLER_SERVER] = { .handler = command_handler_ignore },
    .handlers[COMMAND_HANDLER_ENCAP] = { .handler = command_handler_ignore },
    .handlers[COMMAND_HANDLER_OPER] = { .handler = command_handler_ignore }
  },
  [1] = {
    .name = "POST",
    .handlers[COMMAND_HANDLER_UNREGISTERED] = { .handler = mr_dumb_proxy },
    .handlers[COMMAND_HANDLER_USER] = { .handler = command_handler_ignore },
    .handlers[COMMAND_HANDLER_SERVER] = { .handler = command_handler_ignore },
    .handlers[COMMAND_HANDLER_ENCAP] = { .handler = command_handler_ignore },
    .handlers[COMMAND_HANDLER_OPER] = { .handler = command_handler_ignore }
  },
  [2] = {
    .name = "PUT",
    .handlers[COMMAND_HANDLER_UNREGISTERED] = { .handler = mr_dumb_proxy },
    .handlers[COMMAND_HANDLER_USER] = { .handler = command_handler_ignore },
    .handlers[COMMAND_HANDLER_SERVER] = { .handler = command_handler_ignore },
    .handlers[COMMAND_HANDLER_ENCAP] = { .handler = command_handler_ignore },
    .handlers[COMMAND_HANDLER_OPER] = { .handler = command_handler_ignore }
  }
};

static bool
init_handler(void *context, char *error_message, size_t error_message_size)
{
  return ircd_module_register_commands(command_table, IO_ARRAY_LENGTH(command_table), error_message, error_message_size);
}

static void
exit_handler(void *context)
{
  command_del_array(command_table, IO_ARRAY_LENGTH(command_table));
}

const struct module_descriptor module_entry_v1 =
{
  .abi_version = MODULE_DESCRIPTOR_ABI_VERSION,
  .descriptor_size = sizeof(struct module_descriptor),
  .application_abi_version = IRCD_MODULE_ABI_VERSION,
  .name = "cmd_post",
  .init_handler = init_handler,
  .exit_handler = exit_handler
};
