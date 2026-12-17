AC_DEFUN([AX_CHECK_GETENTROPY], [
  AC_CHECK_HEADERS_ONCE([sys/random.h])

  AC_CACHE_CHECK([for getentropy], [ax_cv_func_getentropy], [
    AC_LINK_IFELSE(
      [AC_LANG_PROGRAM([[
#include <unistd.h>
#ifdef HAVE_SYS_RANDOM_H
#include <sys/random.h>
#endif
      ]], [[
unsigned char byte;
int (*const fill)(void *, size_t) = getentropy;
return fill(&byte, sizeof(byte));
      ]])],
      [ax_cv_func_getentropy=yes],
      [ax_cv_func_getentropy=no]
    )
  ])

  AS_IF([test "$ax_cv_func_getentropy" = yes], [
    AC_DEFINE([HAVE_GETENTROPY], [1], [Define if getentropy is declared and available.])
  ])
])
