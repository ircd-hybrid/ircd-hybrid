/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef INCLUDED_command_h
#define INCLUDED_command_h
#include <stdbool.h>
#include <stddef.h>

struct Client;

enum
{
  COMMAND_NAME_LENGTH_MAX = 32,
  COMMAND_NAME_BUFFER_SIZE = COMMAND_NAME_LENGTH_MAX + 1
};

typedef enum
{
  COMMAND_SUCCESS = 0,
  COMMAND_INVALID_NAME,
  COMMAND_ALREADY_REGISTERED
} command_result_t;

/*
 * m_functions execute protocol messages on this server:
 * int m_func(struct Client *source_p, size_t parc, char *parv[]);
 *
 * source_p is the source of the message, defined by the
 * prefix part of the message if present. If not
 * then it is the client of the physical connection.
 * Note that prefixes are only taken from servers.
 *
 * parc   number of variable parameter strings (if zero,
 *        parv is allowed to be NULL)
 *
 * parv   a NULL terminated list of parameter pointers,
 *
 *          parv[0] command
 *          parv[1]...parv[parc - 1] pointers to additional parameters
 *          parv[parc] == NULL, *always*
 *
 * note: it is guaranteed that parv[0]..parv[parc - 1] are all
 * non-NULL pointers.
 */
typedef void (*command_handler_fn)(struct Client *source, size_t parc, char *parv[]);

/** Enumerated type for client command handlers. */
enum command_handler_type
{
  COMMAND_HANDLER_UNREGISTERED,  /**< Used for unregistered clients. */
  COMMAND_HANDLER_USER,  /**< Used for local users. */
  COMMAND_HANDLER_SERVER,  /**< Used for server connections. */
  COMMAND_HANDLER_ENCAP,  /**< Used for encapsulated commands (ENCAP). */
  COMMAND_HANDLER_OPER,  /**< Used for IRC operators. */
  COMMAND_HANDLER_TYPE_COUNT,  /**< Number of handler types. */
};

struct CommandHandler
{
  bool end_grace_period;  /**< Handler ends the flood grace period */
  bool empty_last_arg;  /**< Last argument is allowed to be empty / NUL */
  size_t args_min;  /**< At least this many args must be passed or an error will
                               be sent to the user before the m_func is even called */
  size_t args_max;  /**< Maximum permitted parameters. If reached, the rest
                               of the message will be put into this last parameter */
  command_handler_fn handler;  /**< Command handler function. */
};

/*
 * Command table structure
 */
struct Command
{
  const char *name;  /**< The actual command string */
  void *extra;  /**< Extra pointer to be passed in parv[1] */
  unsigned int count;  /**< Number of times command used */
  unsigned int rcount;  /**< Number of times command used by server */
  unsigned int ecount;  /**< Number of times command has been issued via ENCAP */
  size_t bytes;  /**< Bytes received from the command token through the end of the message. */
  struct CommandHandler handlers[COMMAND_HANDLER_TYPE_COUNT];  /**< Command dispatch handlers. */
};

typedef void (*command_foreach_fn)(const struct Command *, void *);

extern void command_del(struct Command *);
extern void command_del_array(struct Command *, size_t);
extern void command_foreach(command_foreach_fn, void *);
extern void command_handler_ignore(struct Client *, size_t, char *[]);
extern void command_handler_reject_already_registered(struct Client *, size_t, char *[]);
extern void command_handler_reject_not_oper(struct Client *, size_t, char *[]);
extern void command_handler_reject_not_registered(struct Client *, size_t, char *[]);
extern bool command_name_is_valid(const char *);
extern command_result_t command_add(struct Command *);
extern command_result_t command_add_array(struct Command *, size_t, size_t *);
extern struct Command *command_find(const char *);
extern const char *command_result_to_string(command_result_t);
#endif  /* INCLUDED_command_h */
