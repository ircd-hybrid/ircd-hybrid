/*
 * SPDX-FileCopyrightText: 1997-2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef INCLUDED_io_h
#define INCLUDED_io_h
#include <limits.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @def IO_ARRAY_LENGTH
 * @brief Macro to determine the number of elements in an array.
 * @param x Array whose number of elements is to be determined.
 * @return The number of elements in the array.
 */
#define IO_ARRAY_LENGTH(x) ((sizeof(x)) / sizeof(x[0]))

#ifdef PATH_MAX
# define IO_PATH_MAX PATH_MAX
#else
# define IO_PATH_MAX 4096
#endif

#if defined(__GNUC__) || defined(__clang__)
# define IO_AFP(a, b) __attribute__((format(printf, a, b)))
#else
# define IO_AFP(a, b)
#endif

static inline int
io_min_int(int a, int b)
{
  return a < b ? a : b;
}

static inline int
io_max_int(int a, int b)
{
  return a > b ? a : b;
}

static inline size_t
io_min_size(size_t a, size_t b)
{
  return a < b ? a : b;
}

static inline size_t
io_max_size(size_t a, size_t b)
{
  return a > b ? a : b;
}

static inline uintmax_t
io_min_uintmax(uintmax_t a, uintmax_t b)
{
  return a < b ? a : b;
}

static inline uintmax_t
io_max_uintmax(uintmax_t a, uintmax_t b)
{
  return a > b ? a : b;
}
#endif  /* INCLUDED_io_h */
