/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file conf.h
 * \brief A header for the configuration functions.
 */

#ifndef INCLUDED_conf_h
#define INCLUDED_conf_h
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "module.h"

struct Client;

enum conf_ban_type
{
  CONF_BAN_TYPE_KLINE,
  CONF_BAN_TYPE_DLINE,
  CONF_BAN_TYPE_XLINE,
};

struct conf_parser_context
{
  FILE *conf_file;
  module_config_t *module_config;
  unsigned int pass;

  bool parse_valid;          /**< No syntax, input, or semantic configuration errors detected during this read. */
  bool module_config_valid;  /**< No errors detected while building the module configuration. */
};

struct config_general_entry
{
  char *oper_umodes;
  char *sasl_service;

  uintmax_t anti_spam_exit_message_time;
  uintmax_t away_time;
  uintmax_t max_nick_time;
  uintmax_t ts_max_delta;
  uintmax_t ts_warn_delta;
  uintmax_t pace_wait;
  uintmax_t pace_wait_simple;
  uintmax_t caller_id_wait;
  uintmax_t kill_chase_time_limit;
  uintmax_t throttle_time;

  size_t max_away_length;
  size_t max_targets;

  uint32_t message_flood_count;
  uint32_t message_flood_time;
  uint32_t registration_timeout;

  unsigned int dline_min_cidr;
  unsigned int dline_min_cidr6;
  unsigned int kline_min_cidr;
  unsigned int kline_min_cidr6;
  unsigned int specials_in_ident;
  unsigned int max_accept;
  unsigned int max_monitor;
  unsigned int whowas_history_length;
  unsigned int away_count;
  unsigned int max_nick_changes;
  unsigned int min_nonwildcard;
  unsigned int min_nonwildcard_simple;
  unsigned int throttle_count;

  bool warn_no_connect_block;
  bool invisible_on_connect;
  bool stats_e_disabled;
  bool stats_u_oper_only;
  bool short_motd;
  bool opers_bypass_callerid;
  bool ping_cookie;
  bool disable_ident;
  bool disable_dns;
};

struct config_cloak_entry
{
  char *secret;
  char *suffix;
  size_t num_bits;
  unsigned int cidr_len_ipv4;
  unsigned int cidr_len_ipv6;
  bool enabled;
};

struct config_channel_entry
{
  uintmax_t invite_client_time;
  uintmax_t invite_delay_channel;
  uintmax_t invite_expire_time;
  uintmax_t knock_client_time;
  uintmax_t knock_delay_channel;

  size_t max_kick_length;
  size_t max_topic_length;

  uint32_t join_flood_count;
  uint32_t join_flood_time;
  uint32_t join_part_spam_count;
  uint32_t join_part_spam_time;

  unsigned int invite_client_count;
  unsigned int knock_client_count;
  unsigned int max_invites;
  unsigned int max_bans;
  unsigned int max_bans_large;
  unsigned int max_channels;

  bool disable_fake_channels;
};

struct config_serverhide_entry
{
  char *hidden_name;
  char *flatten_links_file;
  uint32_t flatten_links_delay;
  bool flatten_links;
  bool disable_remote_commands;
  bool hide_servers;
  bool hide_services;
  bool hidden;
};

struct config_serverinfo_entry
{
  char *sid;
  char *name;
  char *description;
  char *motd_file;
  char *network_name;
  char *network_description;
  char *tls_private_key_file;
  char *tls_certificate_file;
  size_t max_nick_length;
  uint32_t max_clients;
  bool hub;
  bool autoconnect;
};

struct config_admin_entry
{
  char *name;
  char *description;
  char *email;
};

struct config_log_entry
{
  bool use_logging;
};

extern struct conf_parser_context conf_parser_ctx;
extern struct config_log_entry ConfigLog;
extern struct config_general_entry ConfigGeneral;
extern struct config_cloak_entry ConfigCloak;
extern struct config_channel_entry ConfigChannel;
extern struct config_serverhide_entry ConfigServerHide;
extern struct config_serverinfo_entry ConfigServerInfo;
extern struct config_admin_entry ConfigAdminInfo;

extern void cleanup_tklines(void *);
extern void conf_ban_check_clients(void);
extern void conf_init(const char *);
extern void conf_lexer_destroy(void);
extern void conf_lexer_init(FILE *, const char *);
extern void conf_parser_reset(void);
extern void conf_rehash(void);
extern void conf_report_error(const char *);
extern void conf_report_file_error(const char *, const char *, int);
extern void conf_report_module_error(const char *);
extern void conf_report_warning(const char *);
extern void yyerror(const char *);
extern bool conf_ban_apply(struct Client *, enum conf_ban_type, const char *);
extern bool conf_read_files(bool);
#endif  /* INCLUDED_conf_h */
