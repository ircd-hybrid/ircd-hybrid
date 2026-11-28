/*
 * SPDX-FileCopyrightText: 2003-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file m_unxline.c
 * \brief Includes required functions for processing the UNXLINE command.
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
#include "conf.h"
#include "conf_cluster.h"
#include "conf_gecos.h"
#include "conf_shared.h"
#include "ircd.h"
#include "ircd_module.h"
#include "numeric.h"
#include "parse.h"
#include "send.h"
#include "server_capab.h"
#include "user_mode.h"

static void
_unxline_report_removed(struct Client *source, const struct conf_gecos *gecos)
{
  client_format_oper_name_buffer_t source_name_buffer;
  const char *const source_name = client_format_oper_name(source, &source_name_buffer);

  sendto_clients(USER_MODE_SERVNOTICE, SEND_RECIPIENT_OPER_ALL, SEND_TYPE_NOTICE,
                 "X-line removed by %s for [%s]",
                 source_name, gecos->mask);
  log_write(LOG_TYPE_XLINE, "X-line removed by %s for [%s]",
            source_name, gecos->mask);
}

static void
_unxline_remove(struct Client *source, const struct aline_ctx *aline)
{
  const struct conf_gecos *const gecos = conf_gecos_find_active_exact(aline->mask);
  if (gecos == NULL)
  {
    if (client_is_user(source))
      sendto_one_notice(source, &me, ":No X-line for [%s] found",
                        aline->mask);
    return;
  }

  if (gecos->origin != CONF_GECOS_ORIGIN_DATABASE)
  {
    if (client_is_user(source))
      sendto_one_notice(source, &me,
                        ":X-line for [%s] is in the configuration file and must be removed by hand",
                        gecos->mask);
    return;
  }

  if (client_is_user(source))
    sendto_one_notice(source, &me, ":Removed X-line [%s]",
                      gecos->mask);

  _unxline_report_removed(source, gecos);

  const bool removed = conf_gecos_remove_active_exact(aline->mask);
  assert(removed);
  (void)removed;
}

/*! \brief UNXLINE command handler
 *
 * \param source Pointer to allocated Client struct from which the message
 *                 originally comes from.  This can be a local or remote client.
 * \param parc     Integer holding the number of supplied arguments.
 * \param parv     Argument vector where parv[0] .. parv[parc-1] are non-NULL
 *                 pointers.
 * \note Valid arguments for this command are:
 *      - parv[0] = command
 *      - parv[1] = gecos
 *      - parv[2] = "ON"
 *      - parv[3] = target server
 */
static void
mo_unxline(struct Client *source, size_t parc, char *parv[])
{
  if (!client_has_oper_flag(source, OPER_FLAG_UNXLINE))
  {
    sendto_one_numeric(source, &me, ERR_NOPRIVS, "unxline");
    return;
  }

  struct aline_ctx aline = { .add = false, .simple_mask = true };
  if (!aline_parse("UNXLINE", source, parc, parv, &aline))
    return;

  if (aline.server)
  {
    sendto_match_servs(source, aline.server, CAPAB_CLUSTER, "UNXLINE %s %s",
                       aline.server, aline.mask);

    /* Allow ON to apply local unxline as well if it matches */
    if (match(aline.server, me.name))
      return;
  }
  else
    cluster_distribute(source, "UNXLINE", CAPAB_CLUSTER, CLUSTER_UNXLINE, "%s",
                       aline.mask);

  _unxline_remove(source, &aline);
}

/*! \brief UNXLINE command handler
 *
 * \param source Pointer to allocated Client struct from which the message
 *                 originally comes from.  This can be a local or remote client.
 * \param parc     Integer holding the number of supplied arguments.
 * \param parv     Argument vector where parv[0] .. parv[parc-1] are non-NULL
 *                 pointers.
 * \note Valid arguments for this command are:
 *      - parv[0] = command
 *      - parv[1] = target server mask
 *      - parv[2] = gecos
 */
static void
ms_unxline(struct Client *source, size_t parc, char *parv[])
{
  struct aline_ctx aline =
  {
    .add = false,
    .simple_mask = true,
    .mask = parv[2],
    .server = parv[1]
  };

  sendto_match_servs(source, aline.server, CAPAB_CLUSTER, "UNXLINE %s %s",
                     aline.server, aline.mask);

  if (match(aline.server, me.name))
    return;

  if (client_is_service(source) ||
      shared_find(SHARED_UNXLINE, source->uplink->name, source->username, source->host))
    _unxline_remove(source, &aline);
}

static struct Command command_table =
{
  .name = "UNXLINE",
  .handlers[COMMAND_HANDLER_UNREGISTERED] = { .handler = command_handler_reject_not_registered },
  .handlers[COMMAND_HANDLER_USER] = { .handler = command_handler_reject_not_oper },
  .handlers[COMMAND_HANDLER_SERVER] = { .handler = ms_unxline, .args_min = 3 },
  .handlers[COMMAND_HANDLER_ENCAP] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_OPER] = { .handler = mo_unxline, .args_min = 2 }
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
  .name = "cmd_unxline",
  .init_handler = init_handler,
  .exit_handler = exit_handler
};
