/*
 * SPDX-FileCopyrightText: 2001-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

/*! \file address.h
 * \brief A header for the hostmask code.
 */

#ifndef INCLUDED_address_h
#define INCLUDED_address_h
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <netinet/in.h>
#include <sys/socket.h>

enum
{
  ADDRESS_STRING_BUFSIZE = INET6_ADDRSTRLEN,
  ADDRESS_PREFIX_BUFSIZE = INET6_ADDRSTRLEN + sizeof("/128") - 1,
  ADDRESS_SCOPED_STRING_BUFSIZE = INET6_ADDRSTRLEN + sizeof("%4294967295") - 1,
  ADDRESS_ENDPOINT_BUFSIZE = ADDRESS_SCOPED_STRING_BUFSIZE + sizeof("[]:65535") - 1,
  ADDRESS_REVERSE_NAME_BUFSIZE = 74
};

/**
 * @struct io_addr
 * @brief Structure to handle sockaddr_storage with compatibility for different implementations.
 *
 * This structure provides a consistent interface for sockaddr_storage with compatibility
 * for different implementations that may or may not include the ss_len member.
 */
struct io_addr
{
  struct sockaddr_storage ss;  /**< Underlying sockaddr_storage structure. */
};

extern void address_unmap_ipv4(struct io_addr *);
extern bool address_endpoint_equal(const struct io_addr *, const struct io_addr *);
extern bool address_endpoint_to_string(const struct io_addr *, char *, size_t);
extern bool address_equal(const struct io_addr *, const struct io_addr *);
extern bool address_from_bytes(struct io_addr *, int, const void *, size_t);
extern bool address_from_scoped_string(const char *, struct io_addr *);
extern bool address_from_string(const char *, struct io_addr *);
extern bool address_get_bytes(const struct io_addr *, const unsigned char **, size_t *);
extern bool address_mask(struct io_addr *, unsigned int);
extern bool address_match_prefix(const struct io_addr *, const struct io_addr *, unsigned int);
extern bool address_parse_prefix(const char *, struct io_addr *, unsigned int *);
extern bool address_prefix_to_string(const struct io_addr *, unsigned int, char *, size_t);
extern bool address_to_bytes(const struct io_addr *, void *, size_t);
extern bool address_to_reverse_name(const struct io_addr *, char *, size_t);
extern bool address_to_scoped_string(const struct io_addr *, char *, size_t);
extern bool address_to_string(const struct io_addr *, char *, size_t);

static inline bool
address_is_ipv4(const struct io_addr *addr)
{
  return addr->ss.ss_family == AF_INET;
}

static inline bool
address_is_ipv6(const struct io_addr *addr)
{
  return addr->ss.ss_family == AF_INET6;
}

static inline bool
address_is_ipv4_mapped(const struct io_addr *addr)
{
  if (!address_is_ipv6(addr))
    return false;

  const struct sockaddr_in6 *const v6 = (const struct sockaddr_in6 *)&addr->ss;
  return IN6_IS_ADDR_V4MAPPED(&v6->sin6_addr);
}

static inline bool
address_is_ipv6_link_local(const struct io_addr *addr)
{
  if (!address_is_ipv6(addr))
    return false;

  const struct sockaddr_in6 *const v6 = (const struct sockaddr_in6 *)&addr->ss;
  return IN6_IS_ADDR_LINKLOCAL(&v6->sin6_addr);
}

static inline bool
address_is_unspecified(const struct io_addr *addr)
{
  if (address_is_ipv4(addr))
  {
    const struct sockaddr_in *const v4 = (const struct sockaddr_in *)&addr->ss;
    return v4->sin_addr.s_addr == INADDR_ANY;
  }

  if (address_is_ipv6(addr))
  {
    const struct sockaddr_in6 *const v6 = (const struct sockaddr_in6 *)&addr->ss;
    return IN6_IS_ADDR_UNSPECIFIED(&v6->sin6_addr);
  }

  return false;
}

static inline bool
address_is_specified(const struct io_addr *addr)
{
  return (address_is_ipv4(addr) || address_is_ipv6(addr)) && !address_is_unspecified(addr);
}

static inline int
address_get_family(const struct io_addr *addr)
{
  return addr->ss.ss_family;
}

static inline uint16_t
address_get_port(const struct io_addr *addr)
{
  if (address_is_ipv4(addr))
  {
    const struct sockaddr_in *const v4 = (const struct sockaddr_in *)&addr->ss;
    return ntohs(v4->sin_port);
  }

  if (address_is_ipv6(addr))
  {
    const struct sockaddr_in6 *const v6 = (const struct sockaddr_in6 *)&addr->ss;
    return ntohs(v6->sin6_port);
  }

  return 0;
}

static inline bool
address_set_port(struct io_addr *addr, uint16_t port)
{
  if (address_is_ipv4(addr))
  {
    struct sockaddr_in *const v4 = (struct sockaddr_in *)&addr->ss;
    v4->sin_port = htons(port);
    return true;
  }

  if (address_is_ipv6(addr))
  {
    struct sockaddr_in6 *const v6 = (struct sockaddr_in6 *)&addr->ss;
    v6->sin6_port = htons(port);
    return true;
  }

  return false;
}

static inline uint32_t
address_get_scope_id(const struct io_addr *addr)
{
  if (!address_is_ipv6(addr))
    return 0;

  const struct sockaddr_in6 *const v6 = (const struct sockaddr_in6 *)&addr->ss;
  return v6->sin6_scope_id;
}

static inline bool
address_set_scope_id(struct io_addr *addr, uint32_t scope_id)
{
  if (!address_is_ipv6(addr))
    return false;

  struct sockaddr_in6 *const v6 = (struct sockaddr_in6 *)&addr->ss;
  v6->sin6_scope_id = scope_id;
  return true;
}

static inline const struct sockaddr *
address_get_sockaddr(const struct io_addr *addr)
{
  assert(addr);
  return (const struct sockaddr *)&addr->ss;
}

static inline socklen_t
address_get_sockaddr_length(const struct io_addr *addr)
{
  if (address_is_ipv4(addr))
    return sizeof(struct sockaddr_in);
  if (address_is_ipv6(addr))
    return sizeof(struct sockaddr_in6);

  return 0;
}

static inline unsigned int
address_get_bit_length(const struct io_addr *addr)
{
  if (address_is_ipv4(addr))
    return 32;

  if (address_is_ipv6(addr))
    return 128;

  return 0;
}

static inline void
address_clear(struct io_addr *addr)
{
  if (addr)
    memset(addr, 0, sizeof(*addr));
}

static inline void
address_copy(struct io_addr *dst, const struct io_addr *src)
{
  assert(dst);
  assert(src);

  *dst = *src;
}
#endif  /* INCLUDED_address_h */
