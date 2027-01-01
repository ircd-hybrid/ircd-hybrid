/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file m_away.c
 * \brief Includes required functions for processing the AWAY command.
 */

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "io_string.h"
#include "io_time.h"
#include "memory.h"
#include "module.h"

#include "client.h"
#include "conf.h"
#include "ircd.h"
#include "ircd_hook.h"
#include "ircd_module.h"
#include "isupport.h"
#include "numeric.h"
#include "parse.h"
#include "send.h"

static size_t
_away_message_stored_length(const char *message)
{
  assert(message);
  assert(ConfigGeneral.max_away_length > 0);

  size_t length = 0;
  while (length < ConfigGeneral.max_away_length && message[length])
    ++length;

  return length;
}

static bool
_away_message_is_unchanged(const struct Client *source, const char *message)
{
  assert(!string_is_empty(message));

  if (source->away_message == NULL)
    return false;

  const size_t stored_length = _away_message_stored_length(message);
  if (strlen(source->away_message) != stored_length)
    return false;

  return memcmp(source->away_message, message, stored_length) == 0;
}

static void
_away_propagate(const struct Client *source)
{
  if (source->away_message)
    sendto_servers(source, 0, 0, ":%s AWAY :%s", source->id, source->away_message);
  else
    sendto_servers(source, 0, 0, ":%s AWAY", source->id);
}

static void
_away_commit(struct Client *source, const char *message)
{
  assert(client_is_user(source));

  if (string_is_empty(message))
  {
    if (source->away_message == NULL)
      return;

    io_free(source->away_message);
    source->away_message = NULL;
  }
  else
  {
    if (_away_message_is_unchanged(source, message))
    {
      /* Repeated remote updates still need to reach the remaining servers. */
      if (!client_is_local(source))
        _away_propagate(source);
      return;
    }

    char *const away_message = io_strndup(message, ConfigGeneral.max_away_length);
    io_free(source->away_message);
    source->away_message = away_message;
  }

  _away_propagate(source);
  hook_dispatch(ircd_hook_user_away_change,
                &(ircd_hook_user_away_change_ctx){ .client = source });
}

/*! \brief AWAY command handler
 *
 * \param source Pointer to allocated Client struct from which the message
 *                 originally comes from.  This can be a local or remote client.
 * \param parc     Integer holding the number of supplied arguments.
 * \param parv     Argument vector where parv[0] .. parv[parc-1] are non-NULL
 *                 pointers.
 * \note Valid arguments for this command are:
 *      - parv[0] = command
 *      - parv[1] = away message
 */
static void
m_away(struct Client *source, size_t parc, char *parv[])
{
  assert(client_is_local_user(source));

  const char *const message = parv[1];
  if (string_is_empty(message))
  {
    _away_commit(source, message);

    sendto_one_numeric(source, &me, RPL_UNAWAY);
    return;
  }

  const uintmax_t now = io_time_get(IO_TIME_MONOTONIC_SEC);
  if (now - source->connection->away.last_attempt > ConfigGeneral.away_time)
    source->connection->away.count = 0;

  if (source->connection->away.count > ConfigGeneral.away_count)
  {
    sendto_one_numeric(source, &me, ERR_TOOMANYAWAY);
    return;
  }

  source->connection->away.last_attempt = now;
  source->connection->away.count++;

  sendto_one_numeric(source, &me, RPL_NOWAWAY);

  _away_commit(source, message);
}

static void
ms_away(struct Client *source, size_t parc, char *parv[])
{
  assert(client_is_user(source));

  const char *const message = parv[1];
  _away_commit(source, message);
}

static struct Command command_table =
{
  .name = "AWAY",
  .handlers[COMMAND_HANDLER_UNREGISTERED] = { .handler = command_handler_reject_not_registered },
  .handlers[COMMAND_HANDLER_USER] = { .handler = m_away },
  .handlers[COMMAND_HANDLER_SERVER] = { .handler = ms_away },
  .handlers[COMMAND_HANDLER_ENCAP] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_OPER] = { .handler = m_away }
};

static isupport_result_t
_away_update_isupport(void)
{
  return isupport_add("AWAYLEN", "%zu", ConfigGeneral.max_away_length);
}

static hook_flow_t
_away_conf_read_hook(void *unused)
{
  const isupport_result_t result = _away_update_isupport();
  assert(result == ISUPPORT_SUCCESS);
  (void)result;

  return HOOK_FLOW_CONTINUE;
}

static bool
init_handler(void *context, char *error_message, size_t error_message_size)
{
  if (!ircd_module_register_commands(&command_table, 1, error_message, error_message_size))
    return false;

  const isupport_result_t result = _away_update_isupport();
  if (result != ISUPPORT_SUCCESS)
  {
    command_del(&command_table);
    snprintf(error_message, error_message_size, "Unable to register ISUPPORT AWAYLEN: %s",
             isupport_result_to_string(result));
    return false;
  }

  hook_install(ircd_hook_conf_read, _away_conf_read_hook, HOOK_PRIORITY_DEFAULT);
  return true;
}

static void
exit_handler(void *context)
{
  hook_uninstall(ircd_hook_conf_read, _away_conf_read_hook);
  command_del(&command_table);
  isupport_delete("AWAYLEN");
}

const struct module_descriptor module_entry_v1 =
{
  .abi_version = MODULE_DESCRIPTOR_ABI_VERSION,
  .descriptor_size = sizeof(struct module_descriptor),
  .application_abi_version = IRCD_MODULE_ABI_VERSION,
  .name = "cmd_away",
  .init_handler = init_handler,
  .exit_handler = exit_handler
};
