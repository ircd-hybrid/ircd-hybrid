/*
 * SPDX-FileCopyrightText: 2003-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file m_xline.c
 * \brief Includes required functions for processing the XLINE command.
 */

#include <assert.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "io_parse.h"
#include "io_string.h"
#include "io_time.h"
#include "list.h"
#include "log.h"
#include "misc.h"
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

static uintmax_t
_xline_expiration_time(uintmax_t created_at, uintmax_t duration_seconds)
{
  assert(duration_seconds > 0);
  return duration_seconds > UINTMAX_MAX - created_at ? UINTMAX_MAX : created_at + duration_seconds;
}

static void
xline_check(const struct conf_gecos *gecos)
{
  list_node_t *node, *node_next;

  LIST_FOREACH_SAFE(node, node_next, local_client_list.head)
  {
    struct Client *const client = node->data;
    if (client_is_dead(client))
      continue;

    if (match(gecos->mask, client->info) == 0)
      conf_ban_apply(client, CONF_BAN_TYPE_XLINE, gecos->reason);
  }
}

static void
_xline_report_added(struct Client *source, const struct conf_gecos *gecos, uintmax_t duration_minutes)
{
  client_format_oper_name_buffer_t source_name_buffer;
  const char *const source_name = client_format_oper_name(source, &source_name_buffer);

  if (duration_minutes)
  {
    sendto_clients(USER_MODE_SERVNOTICE, SEND_RECIPIENT_OPER_ALL, SEND_TYPE_NOTICE,
                   "Temporary X-line added by %s for [%s] (%ju min) [%s]",
                   source_name, gecos->mask, duration_minutes, gecos->reason);
    log_write(LOG_TYPE_XLINE,
              "Temporary X-line added by %s for [%s] (%ju min) [%s]",
              source_name, gecos->mask, duration_minutes, gecos->reason);
    return;
  }

  sendto_clients(USER_MODE_SERVNOTICE, SEND_RECIPIENT_OPER_ALL, SEND_TYPE_NOTICE,
                 "X-line added by %s for [%s] [%s]",
                 source_name, gecos->mask, gecos->reason);
  log_write(LOG_TYPE_XLINE, "X-line added by %s for [%s] [%s]",
            source_name, gecos->mask, gecos->reason);
}

static void
xline_handle(struct Client *source, const struct aline_ctx *aline)
{
  const unsigned int minimum = ConfigGeneral.min_nonwildcard_simple;

  if (!client_is_service(source) && !aline_valid_mask_simple(aline->mask, minimum))
  {
    if (client_is_user(source))
      sendto_one_notice(source, &me,
                        ":Please include at least %u non-wildcard characters with the X-line",
                        minimum);
    return;
  }

  const struct conf_gecos *const existing = conf_gecos_find(aline->mask);
  if (existing)
  {
    if (client_is_user(source))
      sendto_one_notice(source, &me, ":[%s] already X-lined by [%s] - %s",
                        aline->mask, existing->mask, existing->reason);
    return;
  }

  char reason[IRCD_BUFSIZE];
  if (aline->duration)
    snprintf(reason, sizeof(reason), "Temporary X-line %ju min. - %.*s (%s)",
             aline->duration / 60, REASONLEN, aline->reason, date_iso8601(0));
  else
    snprintf(reason, sizeof(reason), "%.*s (%s)",
             REASONLEN, aline->reason, date_iso8601(0));

  const uintmax_t created_at = io_time_get(IO_TIME_REALTIME_SEC);
  const struct conf_gecos_spec spec =
  {
    .mask = aline->mask,
    .reason = reason,
    .created_at = created_at,
    .expires_at = aline->duration ? _xline_expiration_time(created_at, aline->duration) : 0,
    .origin = CONF_GECOS_ORIGIN_DATABASE
  };

  const struct conf_gecos *const gecos = conf_gecos_add(&spec);
  if (gecos == NULL)
  {
    if (client_is_user(source))
      sendto_one_notice(source, &me, ":Unable to add X-line [%s]", aline->mask);

    log_write(LOG_TYPE_IRCD, "Unable to add X-line for [%s]", aline->mask);
    return;
  }

  if (aline->duration)
  {
    const uintmax_t duration_minutes = aline->duration / 60;

    if (client_is_user(source))
      sendto_one_notice(source, &me, ":Added temporary X-line [%s] (%ju min)",
                        gecos->mask, duration_minutes);

    _xline_report_added(source, gecos, duration_minutes);
  }
  else
  {
    if (client_is_user(source))
      sendto_one_notice(source, &me, ":Added X-line [%s]",
                        gecos->mask);

    _xline_report_added(source, gecos, 0);
  }

  xline_check(gecos);
}

static void
mo_xline(struct Client *source, size_t parc, char *parv[])
{
  if (!client_has_oper_flag(source, OPER_FLAG_XLINE))
  {
    sendto_one_numeric(source, &me, ERR_NOPRIVS, "xline");
    return;
  }

  struct aline_ctx aline = { .add = true, .simple_mask = true };
  if (!aline_parse("XLINE", source, parc, parv, &aline))
    return;

  if (aline.server)
  {
    sendto_match_servs(source, aline.server, CAPAB_CLUSTER, "XLINE %s %s %ju :%s",
                       aline.server, aline.mask, aline.duration, aline.reason);

    /* Allow ON to apply local xline as well if it matches */
    if (match(aline.server, me.name))
      return;
  }
  else
    cluster_distribute(source, "XLINE", CAPAB_CLUSTER, CLUSTER_XLINE, "%s %ju :%s",
                       aline.mask, aline.duration, aline.reason);

  xline_handle(source, &aline);
}

/*! \brief XLINE command handler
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
 *      - parv[3] = duration in seconds
 *      - parv[4] = reason
 */
static void
ms_xline(struct Client *source, size_t parc, char *parv[])
{
  uintmax_t duration;
  if (io_parse_uintmax(parv[3], &duration) != IO_PARSE_OK)
    return;

  struct aline_ctx aline =
  {
    .add = true,
    .simple_mask = true,
    .mask = parv[2],
    .reason = parv[4],
    .server = parv[1],
    .duration = duration
  };

  sendto_match_servs(source, aline.server, CAPAB_CLUSTER, "XLINE %s %s %ju :%s",
                     aline.server, aline.mask, aline.duration, aline.reason);

  if (match(aline.server, me.name))
    return;

  if (client_is_service(source) ||
      shared_find(SHARED_XLINE, source->uplink->name, source->username, source->host))
    xline_handle(source, &aline);
}

static struct Command command_table =
{
  .name = "XLINE",
  .handlers[COMMAND_HANDLER_UNREGISTERED] = { .handler = command_handler_reject_not_registered },
  .handlers[COMMAND_HANDLER_USER] = { .handler = command_handler_reject_not_oper },
  .handlers[COMMAND_HANDLER_SERVER] = { .handler = ms_xline, .args_min = 5 },
  .handlers[COMMAND_HANDLER_ENCAP] = { .handler = command_handler_ignore },
  .handlers[COMMAND_HANDLER_OPER] = { .handler = mo_xline, .args_min = 2 }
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
  .name = "cmd_xline",
  .init_handler = init_handler,
  .exit_handler = exit_handler
};
