AC_DEFUN([AX_ARG_ENABLE_WARNINGS], [
  AC_ARG_ENABLE([warnings], [AS_HELP_STRING([--enable-warnings], [Enable compiler warnings: 'yes', 'no', 'extra', or no argument to default to 'yes'])], [warnings="$enableval"], [warnings="no"])

  AS_IF([test "$warnings" != "no"], [
    ax_warning_flags="
      -Wall
      -Wbad-function-cast
      -Wcast-align
      -Wcast-function-type
      -Wcast-qual
      -Wclobbered
      -Wduplicated-cond
      -Wempty-body
      -Wenum-conversion
      -Wignored-qualifiers
      -Winline
      -Wlogical-op
      -Wmissing-declarations
      -Wmissing-field-initializers
      -Wmissing-include-dirs
      -Wmissing-parameter-type
      -Wmissing-prototypes
      -Wnested-externs
      -Wold-style-declaration
      -Woverride-init
      -Wpointer-arith
      -Wredundant-decls
      -Wshadow
      -Wshift-negative-value
      -Wsign-compare
      -Wswitch-enum
      -Wtype-limits
      -Wundef
      -Wuninitialized
      -Wunreachable-code-break
      -Wwrite-strings
    "

    AS_IF([test "$warnings" = "extra"], [
      ax_warning_flags="$ax_warning_flags -Wextra"
    ])

    AX_APPEND_COMPILE_FLAGS([$ax_warning_flags])
  ])
])
