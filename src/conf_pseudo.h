/*
 * SPDX-FileCopyrightText: 2014-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/**
 * @file conf_pseudo.h
 * @brief Handles pseudo commands/service aliases.
 *
 * This file provides declarations for managing pseudo/custom commands, commonly
 * known as service aliases. Pseudo commands allow for creating custom commands
 * with specific targets and handling.
 */

#ifndef INCLUDED_conf_pseudo_h
#define INCLUDED_conf_pseudo_h
#include "list.h"

#include "command.h"

typedef enum
{
  PSEUDO_CONFIG_SUCCESS,
  PSEUDO_CONFIG_INCOMPLETE,
  PSEUDO_CONFIG_INVALID_COMMAND,
  PSEUDO_CONFIG_INVALID_TARGET,
  PSEUDO_CONFIG_INVALID_TEXT,
  PSEUDO_CONFIG_ALREADY_REGISTERED,
} pseudo_config_result_t;

struct pseudo_spec
{
  const char *name;
  const char *target;  /**< Exact nick@server or nick@SID target. */
  const char *prepend;
  const char *command;
};

/**
 * @struct PseudoItem
 * @brief Structure representing a pseudo command item.
 *
 * This structure holds information about a pseudo command, including its name,
 * associated nick, server, prepend text, and the actual command to be executed.
 */
struct PseudoItem
{
  list_node_t node;  /**< Node for linking into the pseudo command list. */
  struct Command command_struct;  /**< Command structure for handling the pseudo command. */
  char *name;  /**< Name of the pseudo command, used for error messages. */
  char *nick;  /**< Associated nick for the pseudo command. */
  char *server;  /**< Associated server for the pseudo command. */
  char *prepend;  /**< Optional text to be prepended to the user's message. */
  char *command;  /**< Actual command/alias to be executed. */
};

extern void pseudo_clear(void);
extern void pseudo_discard(struct PseudoItem *);
extern pseudo_config_result_t pseudo_activate(struct PseudoItem *);
extern pseudo_config_result_t pseudo_prepare(const struct pseudo_spec *, struct PseudoItem **);
extern pseudo_config_result_t pseudo_register(const struct pseudo_spec *);
extern const list_t *pseudo_get_list(void);
#endif  /* INCLUDED_conf_pseudo_h */
