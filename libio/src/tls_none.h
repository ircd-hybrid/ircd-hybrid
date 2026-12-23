/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file tls_none.h
 * \brief A header for builds that do not support a TLS library
 */

#ifndef INCLUDED_tls_none_h
#define INCLUDED_tls_none_h

struct tls_session
{
  unsigned char unused;
};
#endif  /* INCLUDED_tls_none_h */
