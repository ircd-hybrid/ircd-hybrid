/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file user.c
 * \brief User related functions.
 */

#include <assert.h>
#include <errno.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "event.h"
#include "io.h"
#include "io_random.h"
#include "io_string.h"
#include "io_time.h"
#include "list.h"
#include "log.h"

#include "cap.h"
#include "channel.h"
#include "channel_member.h"
#include "channel_mode.h"
#include "channel_mode_batch.h"
#include "client.h"
#include "client_format.h"
#include "client_id.h"
#include "client_input.h"
#include "conf.h"
#include "conf_auth.h"
#include "conf_gecos.h"
#include "defaults.h"
#include "hash.h"
#include "ircd.h"
#include "ircd_hook.h"
#include "isupport.h"
#include "monitor.h"
#include "motd.h"
#include "numeric.h"
#include "packet.h"
#include "parse.h"
#include "send.h"
#include "user.h"
#include "user_mode.h"
#include "whowas.h"

bool
user_account_is_valid(const char *account)
{
  if (string_is_empty(account) || strlen(account) > ACCOUNTLEN || *account == ':')
    return false;

  for (const unsigned char *p = (const unsigned char *)account; *p; ++p)
    if (*p <= ' ' || *p == 0x7f)
      return false;

  return true;
}

static void
_user_send_account_status(struct Client *client)
{
  assert(client_is_local(client));

  const char *const nick = string_is_empty(client->name) ? "*" : client->name;
  const char *const user = string_is_empty(client->username) ? "*" : client->username;
  if (client_has_account(client))
    sendto_one_numeric(client, &me, RPL_LOGGEDIN, nick, user, client->host,
                       client->account, client->account);
  else
    sendto_one_numeric(client, &me, RPL_LOGGEDOUT, nick, user, client->host);
}

bool
user_set_account(struct Client *client, const char *account)
{
  if (!user_account_is_valid(account))
    return false;

  const bool changed = strcmp(client->account, account) != 0;
  if (changed)
    strlcpy(client->account, account, sizeof(client->account));

  /* Confirm every accepted update; notify observers only when the account changes. */
  if (client_is_local(client))
    _user_send_account_status(client);

  if (changed)
    hook_dispatch(ircd_hook_user_account_change,
                  &(ircd_hook_user_account_change_ctx){ .client = client });

  return true;
}

void
user_change_nick(struct Client *client, const char *new_nick, uintmax_t nick_timestamp,
                 user_nick_change_origin_t origin)
{
  assert(client_is_user(client));
  assert(nickname_is_valid(client->name, false));
  assert(nickname_is_valid(new_nick, false));
  assert(origin == USER_NICK_CHANGE_ORIGIN_NICK ||
         (origin == USER_NICK_CHANGE_ORIGIN_SVSNICK && client_is_local(client)));

  if (strcmp(client->name, new_nick) == 0)
    return;

  char old_nick[NICKLEN + 1];
  char new_nick_buffer[NICKLEN + 1];
  strlcpy(old_nick, client->name, sizeof(old_nick));
  strlcpy(new_nick_buffer, new_nick, sizeof(new_nick_buffer));

  const bool identity_changed = io_strcasecmp(old_nick, new_nick_buffer) != 0;
  assert(!identity_changed || nick_timestamp != 0);
  if (identity_changed)
  {
    client->nick_timestamp = nick_timestamp;

    if (client_is_local(client))
      clear_ban_cache_list(&client->channel_member_list);

    monitor_notify_signoff(client);
  }

  ircd_hook_nick_change_ctx ctx =
  {
    .client = client,
    .old_nick = old_nick,
    .new_nick = new_nick_buffer,
    .origin = origin,
    .identity_changed = identity_changed
  };
  hook_dispatch(ircd_hook_nick_change_prepare, &ctx);
  hook_dispatch(client_is_local(client) ? ircd_hook_nick_change_local : ircd_hook_nick_change_remote, &ctx);

  whowas_add_history(client, true);

  sendto_servers(client, 0, 0, ":%s NICK %s :%ju",
                 client->id, new_nick_buffer, client->nick_timestamp);
  sendto_common_channels_local(client, true, 0, 0, ":%s!%s@%s NICK :%s",
                               old_nick, client->username, client->host, new_nick_buffer);

  client_update_name(client, new_nick_buffer);

  if (identity_changed)
    monitor_notify_signon(client);
}

void
show_lusers(struct Client *client)
{
  if (ConfigServerHide.hide_servers == 0 || client_is_oper(client))
    sendto_one_numeric(client, &me, RPL_LUSERCLIENT, (list_length(&global_client_list) - Count.invisi),
                       Count.invisi, list_length(&global_server_list));
  else
    sendto_one_numeric(client, &me, RPL_LUSERCLIENT, (list_length(&global_client_list) - Count.invisi),
                       Count.invisi, 1);

  if (Count.oper)
    sendto_one_numeric(client, &me, RPL_LUSEROP, Count.oper);

  if (list_length(&unknown_list))
    sendto_one_numeric(client, &me, RPL_LUSERUNKNOWN, list_length(&unknown_list));

  if (list_length(channel_get_list()))
    sendto_one_numeric(client, &me, RPL_LUSERCHANNELS, list_length(channel_get_list()));

  if (ConfigServerHide.hide_servers == 0 || client_is_oper(client))
  {
    sendto_one_numeric(client, &me, RPL_LUSERME, list_length(&local_client_list), list_length(&local_server_list));
    sendto_one_numeric(client, &me, RPL_LOCALUSERS, list_length(&local_client_list), Count.max_loc);
    sendto_one_numeric(client, &me, RPL_GLOBALUSERS, list_length(&global_client_list), Count.max_tot);
    sendto_one_numeric(client, &me, RPL_STATSCONN, Count.max_loc_con, Count.max_loc, Count.totalrestartcount);
  }
  else
  {
    sendto_one_numeric(client, &me, RPL_LUSERME, list_length(&global_client_list), 0);
    sendto_one_numeric(client, &me, RPL_LOCALUSERS, list_length(&global_client_list), Count.max_tot);
    sendto_one_numeric(client, &me, RPL_GLOBALUSERS, list_length(&global_client_list), Count.max_tot);
  }
}

static void
_user_report_and_set_flags(struct Client *client, const struct conf_auth *auth)
{
  if (!string_is_empty(auth->spoof))
    sendto_one_notice(client, &me, ":*** Spoofing your IP");

  if (auth->flags & CONF_AUTH_FLAG_EXEMPT_KLINE)
  {
    client_set_flag(client, FLAGS_EXEMPTKLINE);
    sendto_one_notice(client, &me, ":*** You are exempt from K/D lines");
  }

  if (auth->flags & CONF_AUTH_FLAG_EXEMPT_XLINE)
  {
    client_set_flag(client, FLAGS_EXEMPTXLINE);
    sendto_one_notice(client, &me, ":*** You are exempt from X lines");
  }

  if (auth->flags & CONF_AUTH_FLAG_EXEMPT_RESV)
  {
    client_set_flag(client, FLAGS_EXEMPTRESV);
    sendto_one_notice(client, &me, ":*** You are exempt from resvs");
  }

  if (auth->flags & CONF_AUTH_FLAG_EXEMPT_LIMITS)
    sendto_one_notice(client, &me, ":*** You are exempt from user limits");

  if (auth->flags & CONF_AUTH_FLAG_CAN_FLOOD)
  {
    client_set_flag(client, FLAGS_CANFLOOD);
    sendto_one_notice(client, &me, ":*** You are exempt from flood protection");
  }
}

static void
user_introduce(struct Client *client)
{
  client_set_flag(client, FLAGS_INTRODUCED);

  sendto_servers(client, 0, 0, ":%s UID %s %u %ju %s %s %s %s %s %s %s :%s",
                 client->uplink->id, client->name, client->hopcount + 1,
                 client->nick_timestamp, user_mode_to_str(client->user_mode_flags),
                 client->username, client->host, client->realhost,
                 client->sockhost, client->id, client->account, client->info);

  if (!string_is_empty(client->tls_certfp))
    sendto_servers(client, 0, 0, ":%s CERTFP %s", client->id, client->tls_certfp);

  if (!string_is_empty(client->tls_cipher))
    sendto_servers(client, 0, 0, ":%s METADATA client %s cipher :%s",
                   client->uplink->id, client->id, client->tls_cipher);

  monitor_notify_signon(client);
}

static void
user_welcome(struct Client *client)
{
#ifdef AX_BUILD_DATE
  static const char built_date[] = AX_BUILD_DATE;
#else
  static const char built_date[] = __DATE__ " at " __TIME__;
#endif

  if (client_has_tls(client))
  {
    sendto_one_notice(client, &me, ":*** Connected securely via %s",
                      string_or_default(client->tls_cipher, "an unknown cipher"));

    if (!string_is_empty(client->tls_certfp))
      sendto_one_notice(client, &me, ":*** Your client certificate fingerprint is %s",
                        client->tls_certfp);
  }

  sendto_one_numeric(client, &me, RPL_WELCOME,
                     ConfigServerInfo.network_name, client->name, client->username, client->realhost);
  sendto_one_numeric(client, &me, RPL_YOURHOST, me.name, IRCD_VERSION);
  sendto_one_numeric(client, &me, RPL_CREATED, built_date);
  sendto_one_numeric(client, &me, RPL_MYINFO,
                     me.name, IRCD_VERSION, user_mode_get_string(),
                     channel_mode_get_myinfo_modes(false), channel_mode_get_myinfo_modes(true));

  isupport_show(client);
  show_lusers(client);
  motd_signon(client, ConfigGeneral.short_motd);
}

static void
_user_register_report_rejection(struct Client *client, const char *reason_format, ...) IO_AFP(2, 3);
static void
_user_register_report_rejection(struct Client *client, const char *reason_format, ...)
{
  char reason[IRCD_BUFSIZE];

  va_list args;
  va_start(args, reason_format);
  vsnprintf(reason, sizeof(reason), reason_format, args);
  va_end(args);

  client_format_name_buffer_t client_name_buffer;
  sendto_clients(USER_MODE_REJ, SEND_RECIPIENT_OPER_ALL, SEND_TYPE_NOTICE,
                 "Client registration rejected: %s (%s)",
                 client_format_name(client, CLIENT_FORMAT_NAME_PUBLIC, &client_name_buffer), reason);
}

static void
_user_register_reject_authorization(struct Client *client, enum conf_auth_result result,
                                    const char *reason_override)
{
  assert(result != CONF_AUTH_SUCCESS);

  const char *const failure_reason =
    reason_override ? reason_override : conf_auth_result_to_string(result);

  if (result == CONF_AUTH_PASSWORD_MISMATCH)
    sendto_one_numeric(client, &me, ERR_PASSWDMISMATCH);

  _user_register_report_rejection(client, "authorization failed: %s",
                                  failure_reason);

  client_exit_fmt(client, "Connection rejected - %s", failure_reason);
}

void
user_register_local(struct Client *client)
{
  assert(client == client->nexthop);
  assert(client->connection->registration_flags == 0);
  assert(client_is_local(client));
  assert(client_is_unknown(client));
  assert(list_find(&unknown_list, client));
  assert(list_find(&local_client_list, client) == NULL);

  if (ConfigGeneral.ping_cookie && client->connection->ping_cookie_token == 0)
  {
    uint32_t token;
    do
    {
      if (io_random_bytes(&token, sizeof(token)) == -1)
      {
        log_write(LOG_TYPE_IRCD, "Failed to generate PING cookie: %s", strerror(errno));
        client_exit(client, "Unable to generate PING cookie");
        return;
      }
    } while (token == 0);

    client->connection->ping_cookie_token = token;
    client->connection->registration_flags |= REG_NEED_PONG;
    sendto_one(client, "PING :%u", (unsigned int)token);
    return;
  }

  enum conf_auth_result authorize_result;
  const char *reason_override;

  const struct conf_auth *const auth =
    conf_auth_authorize_client(client, &authorize_result, &reason_override);
  if (auth == NULL)
  {
    _user_register_reject_authorization(client, authorize_result, reason_override);
    return;
  }

  if (!username_is_valid(client->username, true))
  {
    _user_register_report_rejection(client, "invalid username: \"%s\"",
                                    client->username);

    client_exit(client, "Invalid username");
    return;
  }

  unsigned int max_clients = GlobalSetOptions.maxclients;
  if (auth->flags & CONF_AUTH_FLAG_EXEMPT_LIMITS)
    max_clients += MAX_BUFFER;

  const unsigned int local_client_count = list_length(&local_client_list);
  if (local_client_count >= max_clients)
  {
    _user_register_report_rejection(client, "server is full: %u/%u local clients",
                                    local_client_count, max_clients);

    client_exit(client, "Server is full - try again later");
    return;
  }

  if ((auth->flags & CONF_AUTH_FLAG_EXEMPT_XLINE) == 0)
  {
    const struct conf_gecos *const gecos = conf_gecos_find(client->info);
    if (gecos)
    {
      _user_register_report_rejection(client,
                                      "X-line match: realname=\"%s\", reason=\"%s\", ip=\"%s\"",
                                      client->info, gecos->reason, client->sockhost);

      client_exit(client, "Bad user information");
      return;
    }
  }

  hook_dispatch(ircd_hook_user_register_local_prepare, &(ircd_hook_user_register_ctx){ .client = client });
  if (client_is_dead(client))
    return;

  if (string_is_empty(client->id))
  {
    if (!client_id_allocate_uid(client))
    {
      client_exit(client, "Local client ID generator exhausted");
      return;
    }

    hash_add_id(client);
  }

  hook_dispatch(ircd_hook_user_register_local, &(ircd_hook_user_register_ctx){ .client = client });
  if (client_is_dead(client))
    return;

  client_set_state(client, CLIENT_STATE_USER);
  client_update_activity_timeout(client);

  client->connection->last_privmsg_time = io_time_get(IO_TIME_MONOTONIC_SEC);

  assert(client->connection->flood_recalc_event == NULL);
  client->connection->flood_recalc_event =
    event_create(ircd_event_manager, "client_input_flood_recalc", client_input_flood_recalc, 1000, false, client);
  event_set_priority(client->connection->flood_recalc_event, 2);
  event_schedule(client->connection->flood_recalc_event);

  list_add(client, &client->global_node, &global_client_list);
  list_add(client, &client->uplink_node, &client->uplink->server->child_user_list);
  list_move_node(&client->connection->node, &local_client_list, &unknown_list);

  if (list_length(&local_client_list) > Count.max_loc)
  {
    Count.max_loc = list_length(&local_client_list);

    if (!(Count.max_loc % 10))
      sendto_clients(USER_MODE_SERVNOTICE, SEND_RECIPIENT_OPER_ALL, SEND_TYPE_NOTICE,
                     "New peak in local client connections: %u",
                     Count.max_loc);
  }

  if ((list_length(&local_client_list) + list_length(&local_server_list)) > Count.max_loc_con)
    Count.max_loc_con = list_length(&local_client_list) + list_length(&local_server_list);

  if (list_length(&global_client_list) > Count.max_tot)
    Count.max_tot = list_length(&global_client_list);
  ++Count.totalrestartcount;

  _user_report_and_set_flags(client, auth);

  hook_dispatch(ircd_hook_user_register_local_defaults, &(ircd_hook_user_register_ctx){ .client = client });
  if (client_is_dead(client))
    return;

  user_welcome(client);

  hook_dispatch(ircd_hook_user_register_local_welcome, &(ircd_hook_user_register_ctx){ .client = client });
  if (client_is_dead(client))
    return;

  user_mode_send(client, 0, USER_MODE_SEND_USER);

  user_introduce(client);
}

void
user_register_remote(struct Client *client)
{
  assert(client->uplink->nexthop == client->nexthop);

  if (client_is_service(client->uplink))
    client_set_flag(client, FLAGS_SERVICE);

  client_set_state(client, CLIENT_STATE_USER);

  list_add(client, &client->global_node, &global_client_list);
  list_add(client, &client->uplink_node, &client->uplink->server->child_user_list);

  if (list_length(&global_client_list) > Count.max_tot)
    Count.max_tot = list_length(&global_client_list);

  hook_dispatch(ircd_hook_user_register_remote, &(ircd_hook_user_register_ctx){ .client = client });

  user_introduce(client);
}

static bool
_hostname_is_valid_char(unsigned char ch)
{
  return io_ascii_is_alnum(ch) || ch == '-' || ch == '.' || ch == ':';
}

bool
hostname_is_valid(const char *hostname)
{
  if (string_is_empty(hostname))
    return false;

  if (strlen(hostname) > HOSTLEN)
    return false;

  const unsigned char *p = (const unsigned char *)hostname;
  if (*p == '.' || *p == ':')
    return false;

  for (; *p; ++p)
    if (!_hostname_is_valid_char(*p))
      return false;

  return true;
}

static bool
_username_is_special_char(unsigned char ch)
{
  return ch == '-' || ch == '_' || ch == '.';
}

bool
username_is_valid(const char *username, bool is_local_source)
{
  if (string_is_empty(username))
    return false;

  if (strlen(username) > USERLEN)
    return false;

  const unsigned char *p = (const unsigned char *)username;
  if (*p == '~')
    ++p;

  if (!io_ascii_is_alnum(*p))
    return false;

  unsigned int special_count = 0;

  for (++p; *p; ++p)
  {
    if (io_ascii_is_alnum(*p))
      continue;

    if (!_username_is_special_char(*p))
      return false;

    if (is_local_source && ++special_count > ConfigGeneral.specials_in_ident)
      return false;
  }

  return true;
}

static bool
_nickname_is_valid_char(unsigned char ch)
{
  if (io_ascii_is_alnum(ch))
    return true;

  switch (ch)
  {
    case '-':
    case '[':
    case '\\':
    case ']':
    case '^':
    case '_':
    case '`':
    case '{':
    case '|':
    case '}':
      return true;
    default:
      return false;
  }
}

bool
nickname_is_valid(const char *nickname, bool is_local_source)
{
  if (string_is_empty(nickname))
    return false;

  if (strlen(nickname) > NICKLEN)
    return false;

  const unsigned char *p = (const unsigned char *)nickname;
  if (*p == '-' || (is_local_source && io_ascii_is_digit(*p)))
    return false;

  for (; *p; ++p)
    if (!_nickname_is_valid_char(*p))
      return false;

  return true;
}

static void
_user_flush_hostmask_modes(const struct Client *client, const struct Channel *channel,
                           const char *header, struct ChannelModeBatch *batch)
{
  if (batch->modes_length)
    sendto_channel_local(client, channel, 0, 0, CAP_CHGHOST, "%s%s%s%s",
                         header, batch->modes, batch->parameter_count ? " " : "", batch->parameters);

  channel_mode_batch_reset(batch);
}

void
user_set_hostmask(struct Client *client, const char *hostname, bool svshost)
{
  if (strcmp(client->host, hostname) == 0)
    return;

  assert(client_is_user(client));

  char old_host[sizeof(client->host)];
  strlcpy(old_host, client->host, sizeof(old_host));

  sendto_common_channels_local(client, false, 0, CAP_CHGHOST, ":%s!%s@%s QUIT :Changing hostname",
                               client->name, client->username, client->host);

  strlcpy(client->host, hostname, sizeof(client->host));

  if (client_is_local(client))
    clear_ban_cache_list(&client->channel_member_list);

  hook_dispatch(ircd_hook_user_host_change, &(ircd_hook_user_host_change_ctx) {
    .client = client,
    .old_host = old_host,
    .new_host = client->host
  });

  if (svshost)
    sendto_servers(client, 0, 0, ":%s SVSHOST %s 0 %s",
                   client->uplink->id, client->id, client->host);

  if (client_is_local(client))
    sendto_one_numeric(client, &me, RPL_VISIBLEHOST, client->host);

  list_node_t *node;
  LIST_FOREACH(node, client->channel_member_list.head)
  {
    const struct ChannelMember *const member = node->data;

    sendto_channel_local(client, member->channel, 0, CAP_EXTENDED_JOIN, CAP_CHGHOST, ":%s!%s@%s JOIN %s %s :%s",
                         client->name, client->username, client->host, member->channel->name,
                         client->account, client->info);
    sendto_channel_local(client, member->channel, 0, 0, CAP_EXTENDED_JOIN | CAP_CHGHOST, ":%s!%s@%s JOIN :%s",
                         client->name, client->username, client->host, member->channel->name);

    char status_modes[CHANNEL_MEMBER_STATUS_MODES_BUFFER_SIZE];
    const bool formatted = channel_member_format_status_modes(member, status_modes, sizeof(status_modes));
    assert(formatted);
    (void)formatted;

    char header[IRCD_BUFSIZE];
    const int header_length = snprintf(header, sizeof(header), ":%s MODE %s ",
                                       client->uplink->name, member->channel->name);
    assert(header_length >= 0 && (size_t)header_length < sizeof(header));

    struct ChannelModeBatch batch;
    channel_mode_batch_init(&batch, (size_t)header_length);

    for (const char *mode_letter = status_modes; *mode_letter; ++mode_letter)
    {
      channel_mode_batch_result_t result =
        channel_mode_batch_append(&batch, MODE_ADD, (unsigned char)*mode_letter, client->name);
      if (result == CHANNEL_MODE_BATCH_FULL)
      {
        _user_flush_hostmask_modes(client, member->channel, header, &batch);
        result = channel_mode_batch_append(&batch, MODE_ADD, (unsigned char)*mode_letter, client->name);
      }

      assert(result == CHANNEL_MODE_BATCH_SUCCESS);
      (void)result;
    }

    _user_flush_hostmask_modes(client, member->channel, header, &batch);
  }

  if (client->away_message)
    sendto_common_channels_local(client, false, CAP_AWAY_NOTIFY, CAP_CHGHOST, ":%s!%s@%s AWAY :%s",
                                 client->name, client->username, client->host, client->away_message);
}
