/*
 * SPDX-FileCopyrightText: 2014-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file conf_pseudo.c
 * @brief Manages pseudo commands and service aliases in the IRC daemon.
 *
 * This file contains functions and structures responsible for handling pseudo
 * commands and service aliases within the IRC daemon.
 */

#include <assert.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "io_string.h"
#include "memory.h"

#include "client.h"
#include "client_id.h"
#include "client_find.h"
#include "conf_pseudo.h"
#include "numeric.h"
#include "parse.h"
#include "send.h"
#include "server.h"
#include "user.h"

static list_t pseudo_list;  /**< List to manage pseudo items. */

/**
 * @brief Retrieves the list of pseudo items.
 *
 * This function returns a pointer to the list of pseudo items.
 *
 * @return Pointer to the list of pseudo items.
 */
const list_t *
pseudo_get_list(void)
{
  return &pseudo_list;
}

static const struct Client *
_pseudo_find_target_server(const char *name)
{
  if (client_id_is_valid_sid(name))
    return client_find_server_by_sid(name);

  return client_find_server_by_name(name);
}

static struct Client *
_pseudo_find_target(const struct PseudoItem *pseudo)
{
  struct Client *const target = client_find_user_by_name(pseudo->nick);
  if (target == NULL)
    return NULL;

  const struct Client *const server = _pseudo_find_target_server(pseudo->server);
  if (server == NULL)
    return NULL;

  if (client_is_me(server))
    return NULL;

  if (target->uplink != server)
    return NULL;

  return target;
}

static const char *
_pseudo_format_message(const struct PseudoItem *pseudo, const char *message, char *buffer, size_t buffer_size)
{
  if (pseudo->prepend == NULL)
    return message;

  snprintf(buffer, buffer_size, "%s%s", pseudo->prepend, message);
  return buffer;
}

/**
 * @brief Handles incoming pseudo messages and forwards them accordingly.
 *
 * This function processes incoming pseudo messages and forwards them to the
 * appropriate target based on the pseudo configuration.
 *
 * @param source Source client sending the pseudo message.
 * @param parc Number of parameters in the message.
 * @param parv Array of parameters in the message.
 */
static void
_pseudo_message_handler(struct Client *source, size_t parc, char *parv[])
{
  const struct PseudoItem *const pseudo = (const struct PseudoItem *)parv[1];  /* XXX */

  const char *const message = parv[parc - 1];
  if (parc < 3 || string_is_empty(message))
  {
    sendto_one_numeric(source, &me, ERR_NOTEXTTOSEND);
    return;
  }

  struct Client *const target = _pseudo_find_target(pseudo);
  if (target == NULL)
  {
    sendto_one_numeric(source, &me, ERR_SERVICESDOWN, pseudo->name);
    return;
  }

  char message_buffer[IRCD_BUFSIZE];
  const char *const dispatch_message =
    _pseudo_format_message(pseudo, message, message_buffer, sizeof(message_buffer));

  sendto_one_command(target, source, "PRIVMSG", ":%s", dispatch_message);
}

static void
_pseudo_free(struct PseudoItem *pseudo)
{
  io_free(pseudo->name);
  io_free(pseudo->nick);
  io_free(pseudo->server);
  io_free(pseudo->prepend);
  io_free(pseudo->command);
  io_free(pseudo);
}

pseudo_config_result_t
pseudo_prepare(const struct pseudo_spec *spec, struct PseudoItem **pseudo_out)
{
  assert(pseudo_out);
  *pseudo_out = NULL;

  if (spec == NULL || string_is_empty(spec->name) || string_is_empty(spec->target) ||
      string_is_empty(spec->command))
    return PSEUDO_CONFIG_INCOMPLETE;

  if (!command_name_is_valid(spec->command))
    return PSEUDO_CONFIG_INVALID_COMMAND;

  if (strpbrk(spec->name, "\r\n") ||
      (spec->prepend && strpbrk(spec->prepend, "\r\n")))
    return PSEUDO_CONFIG_INVALID_TEXT;

  const char *const separator = strchr(spec->target, '@');
  if (separator == NULL || separator == spec->target)
    return PSEUDO_CONFIG_INVALID_TARGET;

  const size_t nick_length = (size_t)(separator - spec->target);
  if (nick_length > NICKLEN)
    return PSEUDO_CONFIG_INVALID_TARGET;

  char nick[NICKLEN + 1];
  memcpy(nick, spec->target, nick_length);
  nick[nick_length] = '\0';

  const char *const server = separator + 1;
  if (!nickname_is_valid(nick, false) ||
      (!server_is_valid_name(server) && !client_id_is_valid_sid(server)))
    return PSEUDO_CONFIG_INVALID_TARGET;

  struct PseudoItem *const pseudo = io_calloc(sizeof(*pseudo));
  pseudo->name = io_strdup(spec->name);
  pseudo->nick = io_strdup(nick);
  pseudo->server = io_strdup(server);
  pseudo->command = io_strdup(spec->command);
  if (!string_is_empty(spec->prepend))
    pseudo->prepend = io_strdup(spec->prepend);

  pseudo->command_struct = (struct Command) {
    .name = pseudo->command,
    .extra = pseudo,
    .handlers[COMMAND_HANDLER_UNREGISTERED] = { .handler = command_handler_reject_not_registered },
    .handlers[COMMAND_HANDLER_USER] = { .handler = _pseudo_message_handler, .args_max = 2 },
    .handlers[COMMAND_HANDLER_SERVER] = { .handler = command_handler_ignore },
    .handlers[COMMAND_HANDLER_ENCAP] = { .handler = command_handler_ignore },
    .handlers[COMMAND_HANDLER_OPER] = { .handler = _pseudo_message_handler, .args_max = 2 }
  };

  *pseudo_out = pseudo;
  return PSEUDO_CONFIG_SUCCESS;
}

void
pseudo_discard(struct PseudoItem *pseudo)
{
  assert(pseudo && pseudo->node.data == NULL);

  _pseudo_free(pseudo);
}

pseudo_config_result_t
pseudo_activate(struct PseudoItem *pseudo)
{
  assert(pseudo && pseudo->node.data == NULL);

  switch (command_add(&pseudo->command_struct))
  {
    case COMMAND_SUCCESS:
      list_add_tail(pseudo, &pseudo->node, &pseudo_list);
      return PSEUDO_CONFIG_SUCCESS;
    case COMMAND_INVALID_NAME:
      return PSEUDO_CONFIG_INVALID_COMMAND;
    case COMMAND_ALREADY_REGISTERED:
      return PSEUDO_CONFIG_ALREADY_REGISTERED;
  }

  assert(false);
  return PSEUDO_CONFIG_INVALID_COMMAND;
}

pseudo_config_result_t
pseudo_register(const struct pseudo_spec *spec)
{
  struct PseudoItem *pseudo;
  pseudo_config_result_t result = pseudo_prepare(spec, &pseudo);
  if (result != PSEUDO_CONFIG_SUCCESS)
    return result;

  result = pseudo_activate(pseudo);
  if (result != PSEUDO_CONFIG_SUCCESS)
    pseudo_discard(pseudo);

  return result;
}

/**
 * @brief Clears the list of pseudo commands and service aliases.
 *
 * This function removes all registered pseudo commands and service aliases from
 * the list and frees their memory.
 */
void
pseudo_clear(void)
{
  list_node_t *node;

  while ((node = list_pop_head(&pseudo_list)))
  {
    struct PseudoItem *const pseudo = node->data;
    assert(pseudo);
    assert(command_find(pseudo->command_struct.name) == &pseudo->command_struct);

    command_del(&pseudo->command_struct);
    _pseudo_free(pseudo);
  }
}
