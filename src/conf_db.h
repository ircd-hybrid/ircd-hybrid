/*
 * SPDX-FileCopyrightText: 2012-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file conf_db.h
 * \brief Includes file utilities for database handling
 */

#ifndef INCLUDED_conf_db_h
#define INCLUDED_conf_db_h

struct conf_db_paths
{
  const char *kline;
  const char *dline;
  const char *xline;
  const char *resv;
};

extern void conf_db_init(const struct conf_db_paths *);
extern void conf_db_load_all(void);
extern void conf_db_save_all(void *);
#endif  /* INCLUDED_conf_db_h */
