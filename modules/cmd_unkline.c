/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file m_unkline.c
 * \brief Includes required functions for processing the UNKLINE command.
 */

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

#include "io_string.h"
#include "log.h"
#include "module.h"

#include "aline.h"
#include "client.h"
#include "client_format.h"
#include "conf_cluster.h"
#include "conf_kill.h"
#include "conf_oper.h"
#include "conf_shared.h"
#include "ircd.h"
#include "ircd_module.h"
#include "numeric.h"
#include "parse.h"
#include "send.h"
#include "server_capab.h"
#include "user_mode.h"

static void
_unkline_report_removed(struct Client *source, const struct conf_kill *kill, const char *host)
{
  assert(source);
  assert(kill);
  assert(!string_is_empty(host));

  client_format_oper_name_buffer_t source_name_buffer;
  const char *const source_name = client_format_oper_name(source, &source_name_buffer);

  sendto_clients(USER_MODE_SERVNOTICE, SEND_RECIPIENT_OPER_ALL, SEND_TYPE_NOTICE,
                 "K-line removed by %s for [%s@%s]",
                 source_name, kill->user, host);
  log_write(LOG_TYPE_KLINE, "K-line removed by %s for [%s@%s]",
            source_name, kill->user, host);
}

static void
_unkline_remove(struct Client *source, const struct aline_ctx *aline)
{
  assert(source);
  assert(aline);
  assert(!string_is_empty(aline->user));
  assert(!string_is_empty(aline->host));

  struct conf_kill *const kill = conf_kill_find_exact(aline->user, aline->host);
  if (kill == NULL)
  {
    if (client_is_user(source))
      sendto_one_notice(source, &me, ":No K-line for [%s@%s] found",
                        aline->user, aline->host);
    return;
  }

  char host[IRCD_BUFSIZE];
  const bool formatted = conf_kill_format_host(kill, host, sizeof(host));
  assert(formatted);

  if (!formatted)
  {
    log_write(LOG_TYPE_IRCD, "Unable to format K-line host for [%s@%s]",
              aline->user, aline->host);
    return;
  }

  switch (kill->origin)
  {
    case CONF_KILL_ORIGIN_CONFIG:
      if (client_is_user(source))
        sendto_one_notice(source, &me,
                          ":K-line for [%s@%s] is in the configuration file and must be removed by hand",
                          kill->user, host);
      return;
    case CONF_KILL_ORIGIN_DATABASE:
      break;
    case CONF_KILL_ORIGIN_INVALID:
    default:
      assert(false);
      return;
  }

  if (client_is_user(source))
    sendto_one_notice(source, &me, ":Removed K-line [%s@%s]", kill->user, host);

  _unkline_report_removed(source, kill, host);
  conf_kill_delete(kill);
}

/*! \brief UNKLINE command handler
 *
 * \param source Pointer to allocated Client struct from which the message
 *                 originally comes from.  This can be a local or remote client.
 * \param parc     Integer holding the number of supplied arguments.
 * \param parv     Argument vector where parv[0] .. parv[parc-1] are non-NULL
 *                 pointers.
 * \note Valid arguments for this command are:
 *      - parv[0] = command
 *      - parv[1] = user\@host mask
 *      - parv[2] = "ON"
 *      - parv[3] = target server
 */
static void
mo_unkline(struct Client *source, size_t parc, char *parv[])
{
  if (!client_has_oper_flag(source, OPER_FLAG_UNKLINE))
  {
    sendto_one_numeric(source, &me, ERR_NOPRIVS, "unkline");
    return;
  }

  struct aline_ctx aline = { .add = false, .simple_mask = false };
  if (!aline_parse("UNKLINE", source, parc, parv, &aline))
    return;

  if (aline.server)
  {
    sendto_match_servs(source, aline.server, CAPAB_UNKLN, "UNKLINE %s %s %s",
                       aline.server, aline.user, aline.host);

    /* Apply the UNKLINE locally as well when the ON mask matches this server. */
    if (match(aline.server, me.name))
      return;
  }
  else
    cluster_distribute(source, "UNKLINE", CAPAB_UNKLN, CLUSTER_UNKLINE, "%s %s",
                       aline.user, aline.host);

  _unkline_remove(source, &aline);
}

/*! \brief UNKLINE command handler
 *
 * \param source Pointer to allocated Client struct from which the message
 *                 originally comes from.  This can be a local or remote client.
 * \param parc     Integer holding the number of supplied arguments.
 * \param parv     Argument vector where parv[0] .. parv[parc-1] are non-NULL
 *                 pointers.
 * \note Valid arguments for this command are:
 *      - parv[0] = command
 *      - parv[1] = target server mask
 *      - parv[2] = user mask
 *      - parv[3] = host mask
 */
static void
ms_unkline(struct Client *source, size_t parc, char *parv[])
{
  struct aline_ctx aline =
  {
    .add = false,
    .simple_mask = false,
    .user = parv[2],
    .host = parv[3],
    .server = parv[1]
  };

  sendto_match_servs(source, aline.server, CAPAB_UNKLN, "UNKLINE %s %s %s",
                     aline.server, aline.user, aline.host);

  if (match(aline.server, me.name))
    return;

  if (client_is_service(source) ||
      shared_find(SHARED_UNKLINE, source->uplink->name, source->username, source->host))
    _unkline_remove(source, &aline);
}

static struct Command command_table =
{
  .name = "UNKLINE",
  .handlers[COMMAND_HANDLER_UNREGISTERED] = { .handler = command_handler_reject_not_registered },
  .handlers[COMMAND_HANDLER_USER] = { .handler = command_handler_reject_not_oper },
  .handlers[COMMAND_HANDLER_SERVER] = { .handler = ms_unkline, .args_min = 4 },
  .handlers[COMMAND_HANDLER_ENCAP] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_OPER] = { .handler = mo_unkline, .args_min = 2 }
};

static bool
init_handler(void *context, char *error_message, size_t error_message_size)
{
  if (!ircd_module_register_commands(&command_table, 1, error_message, error_message_size))
    return false;

  capab_add("UNKLN", CAPAB_UNKLN, true);

  return true;
}

static void
exit_handler(void *context)
{
  command_del(&command_table);
  capab_del("UNKLN");
}

const struct module_descriptor module_entry_v1 =
{
  .abi_version = MODULE_DESCRIPTOR_ABI_VERSION,
  .descriptor_size = sizeof(struct module_descriptor),
  .application_abi_version = IRCD_MODULE_ABI_VERSION,
  .name = "cmd_unkline",
  .init_handler = init_handler,
  .exit_handler = exit_handler
};
