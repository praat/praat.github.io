praat/external/zlib/READ_ME.TXT
Paul Boersma, 18 July 2026

The following changes needed to be implemented to integrate zlib into Praat:

- include the following at the top of zlib.h, in order not to have to include gdclose_w:

#define NO_GZCOMPRESS

zconf.h (added by David Weenink, 24 November 2026) is the zconf.h of the zlib 1.3.2 release
(https://github.com/madler/zlib/blob/v1.3.2/zconf.h), the version that the other files come from.
Without it, zlib.h's #include "zconf.h" silently picked up whatever zconf.h the build machine had
(/usr/include/zconf.h on Linux, the SDK's on macOS, MSYS2's on Windows), or failed if there was none.
Because there is no ./configure step, one line was changed (marked "Praat"):

#if HAVE_UNISTD_H-0 || defined(__unix__) || defined(__APPLE__)

so that gzread.c and gzlib.c see read(), close() and lseek() on Linux, FreeBSD and macOS.
