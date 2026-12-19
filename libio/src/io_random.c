/*
 * SPDX-FileCopyrightText: 2026 ircd-hybrid development team
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "config.h"

#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

#if defined(HAVE_GETENTROPY) && defined(HAVE_SYS_RANDOM_H)
#include <sys/random.h>
#endif

#include "io.h"
#include "io_random.h"

enum
{
  IO_RANDOM_CHUNK_MAX = 256
};

static int
_io_random_read_urandom(unsigned char *buffer, size_t length)
{
  int fd;
  do
    fd = open("/dev/urandom", O_RDONLY | O_CLOEXEC);
  while (fd == -1 && errno == EINTR);

  if (fd == -1)
    return -1;

  while (length)
  {
    const ssize_t count = read(fd, buffer, io_min_size(length, IO_RANDOM_CHUNK_MAX));
    if (count == -1 && errno == EINTR)
      continue;

    if (count <= 0)
    {
      const int error_code = count == 0 ? EIO : errno;
      close(fd);
      errno = error_code;
      return -1;
    }

    buffer += count;
    length -= (size_t)count;
  }

  close(fd);
  return 0;
}

int
io_random_bytes(void *buffer, size_t length)
{
  assert(buffer || length == 0);

  unsigned char *cursor = buffer;

#ifdef HAVE_GETENTROPY
  while (length)
  {
    const size_t count = io_min_size(length, IO_RANDOM_CHUNK_MAX);
    if (getentropy(cursor, count) == -1)
    {
      if (errno == EINTR)
        continue;
      if (errno == ENOSYS)
        break;

      return -1;
    }

    cursor += count;
    length -= count;
  }
#endif

  if (length == 0)
    return 0;

  return _io_random_read_urandom(cursor, length);
}
