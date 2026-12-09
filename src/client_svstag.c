/*
 * SPDX-FileCopyrightText: 2015-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file client_svstag.c
 * \brief Controls SVSTAGS.
 */

#include <stddef.h>

#include "io_string.h"
#include "list.h"
#include "memory.h"

#include "client_svstag.h"

bool
svstag_attach(list_t *list, const char *text)
{
  if (string_is_empty(text))
    return false;

  struct ServicesTag *const svstag = io_calloc(sizeof(*svstag));
  svstag->text = io_strdup(text);

  list_add_tail(svstag, &svstag->node, list);
  return true;
}

void
svstag_clear_list(list_t *list)
{
  list_node_t *node;
  while ((node = list_pop_head(list)))
  {
    struct ServicesTag *const svstag = node->data;
    io_free(svstag->text);
    io_free(svstag);
  }
}
