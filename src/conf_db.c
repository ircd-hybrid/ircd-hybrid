/*
 * SPDX-FileCopyrightText: 2012-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file conf_db.c
 * \brief Includes file utilities for database handling
 */

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <jansson.h>  /**< Jansson JSON library. */

#include "list.h"
#include "log.h"

#include "conf_db.h"
#include "conf_deny.h"
#include "conf_gecos.h"
#include "conf_kill.h"
#include "conf_resv.h"
#include "ircd_defs.h"

static struct conf_db_paths conf_db_paths;
static enum
{
  CONF_DB_UNINITIALIZED,
  CONF_DB_INITIALIZED,
  CONF_DB_READY,
} conf_db_state = CONF_DB_UNINITIALIZED;

static void
_conf_db_save_kline(const char *filename)
{
  json_t *root = json_object();
  json_t *kline_array = json_array();
  json_object_set_new(root, "k_lines", kline_array);

  list_node_t *node;
  LIST_FOREACH(node, conf_kill_get_list()->head)
  {
    const struct conf_kill *const kill = node->data;
    if (kill->origin != CONF_KILL_ORIGIN_DATABASE)
      continue;

    char host[IRCD_BUFSIZE];
    const bool formatted = conf_kill_format_host(kill, host, sizeof(host));

    assert(formatted);
    if (!formatted)
    {
      log_write(LOG_TYPE_IRCD, "Unable to format K-line host for [%s] while saving database",
                kill->user);
      continue;
    }

    json_error_t error;
    json_t *entry = json_pack_ex(&error, 0, "{s:s, s:s, s:s, s:I, s:I}",
                                 "user", kill->user,
                                 "host", host,
                                 "reason", kill->reason,
                                 "created_at", kill->created_at,
                                 "expires_at", kill->expires_at);
    if (entry == NULL)
    {
      log_write(LOG_TYPE_IRCD, "Error packing kline: line %d, column %d, position %d: %s",
                error.line, error.column, error.position, error.text);
      continue;
    }

    json_array_append_new(kline_array, entry);
  }

  if (json_dump_file(root, filename, JSON_INDENT(4)))
    log_write(LOG_TYPE_IRCD, "Error writing JSON data to file '%s'", filename);

  json_decref(root);
}

static void
_conf_db_load_kline(const char *filename)
{
  json_error_t error;

  json_t *root = json_load_file(filename, 0, &error);
  if (root == NULL)
  {
    log_write(LOG_TYPE_IRCD, "Error loading JSON file '%s': %s (line %d)",
              filename, error.text, error.line);
    return;
  }

  json_t *k_lines = json_object_get(root, "k_lines");
  if (json_is_array(k_lines) == 0)
  {
    log_write(LOG_TYPE_IRCD, "Error: 'k_lines' is not an array in '%s'", filename);
    json_decref(root);
    return;
  }

  size_t index;
  json_t *entry;
  json_array_foreach(k_lines, index, entry)
  {
    const char *user, *host, *reason;
    uint64_t created_at, expires_at;
    int res = json_unpack_ex(entry, &error, 0, "{s:s, s:s, s:s, s:I, s:I}",
                             "user", &user,
                             "host", &host,
                             "reason", &reason,
                             "created_at", &created_at,
                             "expires_at", &expires_at);

    if (res)
    {
      log_write(LOG_TYPE_IRCD, "Error unpacking kline at index %zu: line %d, column %d, position %d: %s",
                index, error.line, error.column, error.position, error.text);
      continue;
    }

    const struct conf_kill_spec spec =
    {
      .user = user,
      .host = host,
      .reason = reason,
      .created_at = created_at,
      .expires_at = expires_at,
      .origin = CONF_KILL_ORIGIN_DATABASE
    };

    if (conf_kill_add(&spec) == NULL)
      log_write(LOG_TYPE_IRCD, "Unable to load kline at index %zu", index);
  }

  json_decref(root);
}

static void
_conf_db_save_dline(const char *filename)
{
  json_t *root = json_object();
  json_t *dline_array = json_array();
  json_object_set_new(root, "d_lines", dline_array);

  list_node_t *node;
  LIST_FOREACH(node, conf_deny_get_list()->head)
  {
    const struct conf_deny *const deny = node->data;
    if (deny->origin != CONF_DENY_ORIGIN_DATABASE)
      continue;

    char prefix[IRCD_BUFSIZE];
    const bool formatted =
      conf_deny_format_prefix(deny, prefix, sizeof(prefix));

    assert(formatted);
    if (!formatted)
    {
      log_write(LOG_TYPE_IRCD, "Unable to format D-line prefix while saving database");
      continue;
    }

    json_error_t error;
    json_t *entry = json_pack_ex(&error, 0, "{s:s, s:s, s:I, s:I}",
                                 "host", prefix,
                                 "reason", deny->reason,
                                 "created_at", deny->created_at,
                                 "expires_at", deny->expires_at);
    if (entry == NULL)
    {
      log_write(LOG_TYPE_IRCD,
                "Error packing dline: line %d, column %d, position %d: %s",
                error.line, error.column, error.position, error.text);
      continue;
    }

    json_array_append_new(dline_array, entry);
  }

  if (json_dump_file(root, filename, JSON_INDENT(4)))
    log_write(LOG_TYPE_IRCD,
              "Error writing JSON data to file '%s'", filename);

  json_decref(root);
}

static void
_conf_db_load_dline(const char *filename)
{
  json_error_t error;

  json_t *root = json_load_file(filename, 0, &error);
  if (root == NULL)
  {
    log_write(LOG_TYPE_IRCD, "Error loading JSON file '%s': %s (line %d)",
              filename, error.text, error.line);
    return;
  }

  json_t *d_lines = json_object_get(root, "d_lines");
  if (json_is_array(d_lines) == 0)
  {
    log_write(LOG_TYPE_IRCD, "Error: 'd_lines' is not an array in '%s'", filename);
    json_decref(root);
    return;
  }

  size_t index;
  json_t *entry;
  json_array_foreach(d_lines, index, entry)
  {
    const char *prefix;
    const char *reason;
    uint64_t created_at;
    uint64_t expires_at;

    const int res =
      json_unpack_ex(entry, &error, 0, "{s:s, s:s, s:I, s:I}",
                     "host", &prefix,
                     "reason", &reason,
                     "created_at", &created_at,
                     "expires_at", &expires_at);
    if (res)
    {
      log_write(LOG_TYPE_IRCD,
                "Error unpacking dline at index %zu: line %d, column %d, position %d: %s",
                index, error.line, error.column, error.position, error.text);
      continue;
    }

    const struct conf_deny_spec spec =
    {
      .prefix = prefix,
      .reason = reason,
      .created_at = created_at,
      .expires_at = expires_at,
      .origin = CONF_DENY_ORIGIN_DATABASE
    };

    if (conf_deny_add(&spec) == NULL)
      log_write(LOG_TYPE_IRCD, "Unable to load dline at index %zu", index);
  }

  json_decref(root);
}

static void
_conf_db_save_resv(const char *filename)
{
  json_t *root = json_object();
  json_t *resv_array = json_array();
  json_object_set_new(root, "resv", resv_array);

  list_node_t *node;
  LIST_FOREACH(node, conf_resv_channel_get_list()->head)
  {
    const struct conf_resv *const resv = node->data;
    if (resv->origin != CONF_RESV_ORIGIN_DATABASE)
      continue;

    json_error_t error;
    json_t *entry = json_pack_ex(&error, 0, "{s:s, s:s, s:I, s:I}",
                                 "mask", resv->mask,
                                 "reason", resv->reason,
                                 "created_at", (json_int_t)resv->created_at,
                                 "expires_at", (json_int_t)resv->expires_at);
    if (entry == NULL)
    {
      log_write(LOG_TYPE_IRCD, "Error packing resv: line %d, column %d, position %d: %s",
                error.line, error.column, error.position, error.text);
      continue;
    }

    json_array_append_new(resv_array, entry);
  }

  LIST_FOREACH(node, conf_resv_nick_get_list()->head)
  {
    const struct conf_resv *const resv = node->data;
    if (resv->origin != CONF_RESV_ORIGIN_DATABASE)
      continue;

    json_error_t error;
    json_t *entry = json_pack_ex(&error, 0, "{s:s, s:s, s:I, s:I}",
                                 "mask", resv->mask,
                                 "reason", resv->reason,
                                 "created_at", (json_int_t)resv->created_at,
                                 "expires_at", (json_int_t)resv->expires_at);
    if (entry == NULL)
    {
      log_write(LOG_TYPE_IRCD, "Error packing resv: line %d, column %d, position %d: %s",
                error.line, error.column, error.position, error.text);
      continue;
    }

    json_array_append_new(resv_array, entry);
  }

  if (json_dump_file(root, filename, JSON_INDENT(4)))
    log_write(LOG_TYPE_IRCD, "Error writing JSON data to file '%s'", filename);

  json_decref(root);
}

static void
_conf_db_load_resv(const char *filename)
{
  json_error_t error;

  json_t *root = json_load_file(filename, 0, &error);
  if (root == NULL)
  {
    log_write(LOG_TYPE_IRCD, "Error loading JSON file '%s': %s (line %d)",
              filename, error.text, error.line);
    return;
  }

  json_t *resv_array = json_object_get(root, "resv");
  if (json_is_array(resv_array) == 0)
  {
    log_write(LOG_TYPE_IRCD, "Error: 'resv' is not an array in '%s'", filename);
    json_decref(root);
    return;
  }

  size_t index;
  json_t *entry;
  json_array_foreach(resv_array, index, entry)
  {
    const char *mask, *reason;
    json_int_t created_at, expires_at;
    int res = json_unpack_ex(entry, &error, 0, "{s:s, s:s, s:I, s:I}",
                             "mask", &mask,
                             "reason", &reason,
                             "created_at", &created_at,
                             "expires_at", &expires_at);
    if (res)
    {
      log_write(LOG_TYPE_IRCD, "Error unpacking resv at index %zu: line %d, column %d, position %d: %s",
                index, error.line, error.column, error.position, error.text);
      continue;
    }

    const struct conf_resv_spec spec =
    {
      .mask = mask,
      .reason = reason,
      .created_at = (uintmax_t)created_at,
      .expires_at = (uintmax_t)expires_at,
      .origin = CONF_RESV_ORIGIN_DATABASE
    };

    if (conf_resv_add(&spec) == NULL)
      log_write(LOG_TYPE_IRCD, "Unable to load reservation at index %zu", index);
  }

  json_decref(root);
}

static void
_conf_db_save_xline(const char *filename)
{
  json_t *root = json_object();
  json_t *xline_array = json_array();
  json_object_set_new(root, "x_lines", xline_array);

  list_node_t *node;
  LIST_FOREACH(node, conf_gecos_get_list()->head)
  {
    const struct conf_gecos *const gecos = node->data;
    if (gecos->origin != CONF_GECOS_ORIGIN_DATABASE)
      continue;

    json_error_t error;
    json_t *entry = json_pack_ex(&error, 0, "{s:s, s:s, s:I, s:I}",
                                 "mask", gecos->mask,
                                 "reason", gecos->reason,
                                 "created_at", (json_int_t)gecos->created_at,
                                 "expires_at", (json_int_t)gecos->expires_at);
    if (entry == NULL)
    {
      log_write(LOG_TYPE_IRCD, "Error packing xline: line %d, column %d, position %d: %s",
                error.line, error.column, error.position, error.text);
      continue;
    }

    json_array_append_new(xline_array, entry);
  }

  if (json_dump_file(root, filename, JSON_INDENT(4)))
    log_write(LOG_TYPE_IRCD, "Error writing JSON data to file '%s'", filename);

  json_decref(root);
}

static void
_conf_db_load_xline(const char *filename)
{
  json_error_t error;

  json_t *root = json_load_file(filename, 0, &error);
  if (root == NULL)
  {
    log_write(LOG_TYPE_IRCD, "Error loading JSON file '%s': %s (line %d)",
              filename, error.text, error.line);
    return;
  }

  json_t *x_lines = json_object_get(root, "x_lines");
  if (json_is_array(x_lines) == 0)
  {
    log_write(LOG_TYPE_IRCD, "Error: 'x_lines' is not an array in '%s'", filename);
    json_decref(root);
    return;
  }

  size_t index;
  json_t *entry;
  json_array_foreach(x_lines, index, entry)
  {
    const char *mask, *reason;
    json_int_t created_at, expires_at;
    int res = json_unpack_ex(entry, &error, 0, "{s:s, s:s, s:I, s:I}",
                             "mask", &mask,
                             "reason", &reason,
                             "created_at", &created_at,
                             "expires_at", &expires_at);
    if (res)
    {
      log_write(LOG_TYPE_IRCD, "Error unpacking xline at index %zu: line %d, column %d, position %d: %s",
                index, error.line, error.column, error.position, error.text);
      continue;
    }

    const struct conf_gecos_spec spec =
    {
      .mask = mask,
      .reason = reason,
      .created_at = (uintmax_t)created_at,
      .expires_at = (uintmax_t)expires_at,
      .origin = CONF_GECOS_ORIGIN_DATABASE
    };

    if (conf_gecos_add(&spec) == NULL)
      log_write(LOG_TYPE_IRCD, "Unable to load X-line at index %zu", index);
  }

  json_decref(root);
}

void
conf_db_init(const struct conf_db_paths *paths)
{
  assert(conf_db_state == CONF_DB_UNINITIALIZED);
  assert(paths && paths->kline && paths->dline && paths->xline && paths->resv);

  conf_db_paths = *paths;
  conf_db_state = CONF_DB_INITIALIZED;
}

void
conf_db_load_all(void)
{
  assert(conf_db_state == CONF_DB_INITIALIZED);

  _conf_db_load_kline(conf_db_paths.kline);
  _conf_db_load_dline(conf_db_paths.dline);
  _conf_db_load_xline(conf_db_paths.xline);
  _conf_db_load_resv(conf_db_paths.resv);

  conf_db_state = CONF_DB_READY;
}

void
conf_db_save_all(void *unused)
{
  if (conf_db_state != CONF_DB_READY)
    return;

  _conf_db_save_kline(conf_db_paths.kline);
  _conf_db_save_dline(conf_db_paths.dline);
  _conf_db_save_xline(conf_db_paths.xline);
  _conf_db_save_resv(conf_db_paths.resv);
}
