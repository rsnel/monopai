AC_INIT(monopai, 0.1.0)
AC_REVISION($Id: configure.ac 20 2004-08-12 13:44:20Z rsnel $)
AC_CONFIG_SRCDIR(monopai.h)
AM_INIT_AUTOMAKE(foreign)
AM_CONFIG_HEADER(config.h)
AM_MAINTAINER_MODE

AC_PROG_CC
CFLAGS="$CFLAGS -I../ -I../../ -Wall -Werror"
if test "$GCC" = "yes"; then
	CFLAGS="$CFLAGS -Wall -Werror"
fi
AC_PROG_INSTALL
AM_PROG_CC_C_O

AC_CONFIG_FILES(Makefile)
AC_OUTPUT
