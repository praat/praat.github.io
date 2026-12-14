14-12-2026 djmw: Make reading of *.xlsx tables possible in Praat.

Four parts:

Part 1: the actual xlsx reader:

1.1. mkdir praat/external/xlsxio

Download from https://github.com/brechtsanders/xlsxio/tree/master/lib the files
xlsxio_read.c, xlsxio_read_sharedstrings.c, xlsxio_private.h, xlsxio_read.h,
xlsxio_read_sharedstrings.h, xlsxio_version.h to praat/external/xlsxio

1.2. Create the corresponding meson.build & Makefile
Rewrite the'-DUSE_MINIZIP' compiler switch in the xlsxio_private.h as
#if ! defined (USE_MINIZIP) && ! defined (USE_MINIZIP_NG) && ! defined (USE_LIBZIP)
	#define USE_MINIZIP  1
#endif

Part 2: Download the XML parser

2.1. mkdir praat/external/expat

$EXPAT = ~/projects/libexpat/expat/
$PRAATEXPAT = praat/external/expat/

2.2 Fetch: https://github.com/libexpat/libexpat
Save it in ~/projects/libexpat and configure it:

cd ~/projects/libexpat/expat
./buildconf.sh: runs the GNU autotools  (autoconf, automake, libtool) over
	configure.ac and theMakefile.am and turns those templates into generated scripts:
	-configure, the script we run next
	-a Makefile.in in each directory
	-expat_config.h.in, the template for the config header
	-aclocal.m4, plus libtool macros in m4/
	-helper scripts in conftools/
	-autom4te.cache/, which is just a cache
	
./configure tests your machine’s compiler and system: header files, stdint, the byte order,
	which random-number sources exist (getrandom, arc4random), and so on. From what it finds it writes:
	-expat_config.h, which turns the .in template into real #defines for my Linux machine.
	This is the only file that matters for Praat.
	- a real Makefile from each Makefile.in
	- some other files which we don´t need to mention here.
make -j4
make test
The last two are just to check that everything is ok.

2.3. Copy the xcs.c/h xmlparse.c/h xmlrole.c xmltok.c/h and the random*.h 
files from $EXPAT/lib to $PRAATEXPAT and create a Makefile and meson.build in Praat style.
We don't need the platform specific rand*.c files because we will use Praat's NUMrandom for
generating the needed 'entropy'.
	
2.4 Create special xpat_config.h file in which we define XML_PRAAT_ENTROPY and adapt two files
	to use Praat's source of randomness.
in Table_extensions.cpp ad the following C routine :

	extern "C" void praat_expat_fillHashSalt (void *target, size_t count) {
		const integer savedChannel = NUMrandom_getChannel ();
		NUMrandom_useSpareChannel ();
		unsigned char *bytes = (unsigned char *) target;
		for (size_t ibyte = 0; ibyte < count; ibyte ++)
			bytes [ibyte] = (unsigned char) NUMrandomInteger (0, 255);
		NUMrandom_setChannel (savedChannel);
	}
	
in xmplparse.c

	#if defined(_WIN32)
	#  include "random_rand_s.h"
	#endif /* defined(_WIN32) */

	becomes:

	#if defined(_WIN32) && ! defined(XML_PRAAT_ENTROPY)
	#  include "random_rand_s.h"
	#endif /* defined(_WIN32) */
		
	#if defined(XML_PRAAT_ENTROPY)
		/*
			Praat: fills the 16-byte hash salt from Praat's own random generator (NUMrandom),
		on all platforms; defined with C linkage in dwtools/Table_extensions.cpp. djmw 20261214
		*/
		void praat_expat_fillHashSalt (void *target, size_t count);
	#endif /* defined(XML_PRAAT_ENTROPY) */

	before '# error' we add:
	&& ! defined (XML_PRAAT_ENTROPY)


Part 3:

3.1 Download zip code from https://github.com/madler/zlib/blob/master/contrib/minizip/ to the external/expat
unzip.c ioapi.c unzip.h
rewrite the'-DNOUNCRYPT' switch for the build into the unzip.h  file
#ifndef NOUNCRYPT
	#define NOUNCRYPT
#endif

Part 4:

Making the parts work together and compilable on all platforms and use the Praat error mechanism:

4.1 Include an expat_config.h (written by Claude)

4.2 Include Praat's error handling which is C++ only. Currently XML parse errors are hidden by expat.
we therefore needt to adapt xlsxio_read.c to record the error to use this in our Table_readFromXLSXFile.

4.3 Make many routines static in xlsxio_read.c.



