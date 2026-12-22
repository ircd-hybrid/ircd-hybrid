/*
 * SPDX-FileCopyrightText: 2015 Attila Molnar <attilamolnar@hush.com>
 * SPDX-FileCopyrightText: 2015 Adam <Adam@anope.org>
 * SPDX-FileCopyrightText: 2015-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file tls.h
 * \brief A header for generic TLS functions
 */

#ifndef INCLUDED_tls_h
#define INCLUDED_tls_h
#include <stdbool.h>

enum
{
  TLS_CERTFP_DIGEST_SIZE = 32,
  TLS_CERTFP_STRING_SIZE = (TLS_CERTFP_DIGEST_SIZE * 2) + 1,
  TLS_CIPHER_STRING_SIZE = 128
};

typedef enum tls_role
{
  TLS_ROLE_SERVER,
  TLS_ROLE_CLIENT
} tls_role_t;

typedef struct
{
  const char *certificate_file;
  const char *private_key_file;
} tls_config_t;

typedef struct
{
  const char *name;
  const char *runtime_version;
  const char *compile_version;
} tls_library_info_t;

extern void tls_clear_config(void);
extern void tls_library_init(void);
extern bool tls_configure(const tls_config_t *);
extern bool tls_is_configured(void);
extern bool tls_is_supported(void);
extern tls_library_info_t tls_library_get_info(void);
#endif  /* INCLUDED_tls_h */
