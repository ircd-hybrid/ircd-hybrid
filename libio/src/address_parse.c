/*
 * SPDX-FileCopyrightText: 2005-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file address_parse.c
 * \brief Functions for parsing IPv4 and IPv6 address prefixes.
 */

#include <assert.h>
#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <net/if.h>
#include <netinet/in.h>

#include "address.h"
#include "io_parse.h"
#include "io_string.h"

_Static_assert(CHAR_BIT == 8, "address parsing requires 8-bit bytes");

enum
{
  ADDRESS_IPV6_MAX_PREFIX_LENGTH = sizeof(struct in6_addr) * CHAR_BIT,
  ADDRESS_IPV6_HEXTET_BITS = 16,
  ADDRESS_IPV6_HEXTET_COUNT = ADDRESS_IPV6_MAX_PREFIX_LENGTH / ADDRESS_IPV6_HEXTET_BITS
};

static bool
_address_parse_scope_id(const char *text, uint32_t *scope_id_out)
{
  const io_parse_status_t result = io_parse_uint32(text, scope_id_out);
  if (result == IO_PARSE_OK)
    return true;

  if (result != IO_PARSE_INVALID || strlen(text) >= IF_NAMESIZE || strchr(text, '%'))
    return false;

  const unsigned int interface_index = if_nametoindex(text);
  if (interface_index == 0)
    return false;

  *scope_id_out = interface_index;
  return true;
}

/* Preserve the IPv6 scope ID as stored in the sockaddr; its applicability and
 * the existence of a numerically specified interface depend on the caller. */
bool
address_from_scoped_string(const char *text, struct io_addr *addr_out)
{
  assert(text);
  assert(addr_out);

  const char *const separator = strchr(text, '%');
  if (separator == NULL)
    return address_from_string(text, addr_out);

  const size_t address_length = (size_t)(separator - text);
  char address_text[ADDRESS_STRING_BUFSIZE];
  if (address_length == 0 || address_length >= sizeof(address_text))
    return false;

  memcpy(address_text, text, address_length);
  address_text[address_length] = '\0';

  struct io_addr addr;
  uint32_t scope_id;
  if (!address_from_string(address_text, &addr) || !address_is_ipv6(&addr) ||
      !_address_parse_scope_id(separator + 1, &scope_id) ||
      !address_set_scope_id(&addr, scope_id))
    return false;

  *addr_out = addr;
  return true;
}

static const char *
_address_parse_ipv4_octet(const char *text, unsigned char *octet_out)
{
  assert(text);
  assert(octet_out);

  const char *cursor = text;
  unsigned int value = 0;
  unsigned int digit_count = 0;

  while (io_ascii_is_digit(*cursor))
  {
    if (digit_count == 3)
      return NULL;

    value = value * 10U + (unsigned int)(*cursor - '0');
    ++cursor;
    ++digit_count;
  }

  if (digit_count == 0 || value > UCHAR_MAX)
    return NULL;

  *octet_out = (unsigned char)value;
  return cursor;
}

static bool
_address_parse_ipv4_prefix(const char *text, struct io_addr *addr_out, unsigned int *prefix_length_out)
{
  assert(text);
  assert(addr_out);
  assert(prefix_length_out);

  unsigned char address_bytes[sizeof(struct in_addr)] = { 0 };
  size_t octet_count = 0;
  unsigned int prefix_length;
  const char *cursor = text;

  while (true)
  {
    if (octet_count >= sizeof(address_bytes))
      return false;

    const char *const octet_end =
      _address_parse_ipv4_octet(cursor, &address_bytes[octet_count]);
    if (octet_end == NULL)
      return false;

    ++octet_count;
    const unsigned int explicit_prefix_length = (unsigned int)(octet_count * CHAR_BIT);

    if (*octet_end == '\0')
    {
      if (octet_count < 2)
        return false;

      prefix_length = explicit_prefix_length;
      break;
    }

    if (*octet_end == '/')
    {
      if (octet_count < 2)
        return false;

      if (io_parse_uint_range(octet_end + 1, 0,
                              explicit_prefix_length, &prefix_length) != IO_PARSE_OK)
        return false;

      break;
    }

    if (*octet_end != '.')
      return false;

    cursor = octet_end + 1;
    if (*cursor == '*')
    {
      if (cursor[1] != '\0' || octet_count >= sizeof(address_bytes))
        return false;

      prefix_length = explicit_prefix_length;
      break;
    }
  }

  struct io_addr addr;
  if (!address_from_bytes(&addr, AF_INET, address_bytes, sizeof(address_bytes)))
    return false;

  *addr_out = addr;
  *prefix_length_out = prefix_length;
  return true;
}

static bool
_address_parse_ipv6_wildcard(const char *text, const char *wildcard, struct io_addr *addr_out,
                             unsigned int *prefix_length_out)
{
  assert(text);
  assert(wildcard);
  assert(*wildcard == '*');
  assert(wildcard == strchr(text, '*'));
  assert(addr_out);
  assert(prefix_length_out);

  /*
   * Wildcard notation consists of one to seven explicit hextets
   * followed by ":*".
   */
  if (wildcard == text || wildcard[1] != '\0')
    return false;

  if (wildcard[-1] != ':' || text[0] == ':' || strstr(text, "::") || strchr(text, '/'))
    return false;

  size_t hextet_count = 0;

  for (const char *p = text; p < wildcard; ++p)
  {
    if (*p == ':')
      ++hextet_count;
  }

  if (hextet_count >= ADDRESS_IPV6_HEXTET_COUNT)
    return false;

  /*
   * Replace the wildcard with IPv6 zero compression and let the
   * regular address parser validate the explicit hextets.
   */
  char address_buffer[ADDRESS_STRING_BUFSIZE];

  const size_t wildcard_offset = (size_t)(wildcard - text);
  if (wildcard_offset > sizeof(address_buffer) - 2)
    return false;

  memcpy(address_buffer, text, wildcard_offset);
  address_buffer[wildcard_offset] = ':';
  address_buffer[wildcard_offset + 1] = '\0';

  struct io_addr addr;
  if (!address_from_string(address_buffer, &addr) || !address_is_ipv6(&addr))
    return false;

  *addr_out = addr;
  *prefix_length_out = (unsigned int)(hextet_count * ADDRESS_IPV6_HEXTET_BITS);
  return true;
}

static bool
_address_parse_ipv6_prefix(const char *text, struct io_addr *addr_out, unsigned int *prefix_length_out)
{
  assert(text);
  assert(addr_out);
  assert(prefix_length_out);

  const char *const wildcard = strchr(text, '*');
  if (wildcard)
    return _address_parse_ipv6_wildcard(text, wildcard, addr_out, prefix_length_out);

  char address_buffer[ADDRESS_STRING_BUFSIZE];
  const char *address_text = text;
  const char *const prefix_separator = strchr(text, '/');
  unsigned int prefix_length = ADDRESS_IPV6_MAX_PREFIX_LENGTH;

  if (prefix_separator)
  {
    const size_t address_text_length = (size_t)(prefix_separator - text);
    if (address_text_length == 0 || address_text_length >= sizeof(address_buffer))
      return false;

    memcpy(address_buffer, text, address_text_length);
    address_buffer[address_text_length] = '\0';
    address_text = address_buffer;

    if (io_parse_uint_range(prefix_separator + 1, 0,
                            ADDRESS_IPV6_MAX_PREFIX_LENGTH,
                            &prefix_length) != IO_PARSE_OK)
      return false;
  }

  struct io_addr addr;
  if (!address_from_string(address_text, &addr) || !address_is_ipv6(&addr))
    return false;

  *addr_out = addr;
  *prefix_length_out = prefix_length;
  return true;
}

bool
address_parse_prefix(const char *text, struct io_addr *addr_out, unsigned int *prefix_length_out)
{
  assert(text);

  struct io_addr addr;
  unsigned int prefix_length;

  if (strchr(text, ':'))
  {
    if (!_address_parse_ipv6_prefix(text, &addr, &prefix_length))
      return false;
  }
  else if (strchr(text, '.'))
  {
    if (!_address_parse_ipv4_prefix(text, &addr, &prefix_length))
      return false;
  }
  else
    return false;

  if (!address_mask(&addr, prefix_length))
    return false;

  if (addr_out)
    *addr_out = addr;
  if (prefix_length_out)
    *prefix_length_out = prefix_length;

  return true;
}
