#ifndef EXPAT_CONFIG_H
#define EXPAT_CONFIG_H 1
/* expat_config.h
 *
 * Copyright (C) 2026 David Weenink
 *
 * This code is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 3 of the License, or (at
 * your option) any later version.
 *
 * This code is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 * See the GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this work. If not, see <http://www.gnu.org/licenses/>.
 */

/*
	Hand-written configuration for Praat's copy of expat (used only for reading xlsx files).
	Replaces the file that expat's configure/CMake would generate, so that the build
	does not depend on whatever expat_config.h happens to be installed on the build machine
	(Ubuntu's libexpat1-dev installs /usr/include/x86_64-linux-gnu/expat_config.h;
	MSYS2's mingw-w64-*-expat installs one too; Xcode's SDK has none).
*/

/* Byte order: 1234 = little-endian, 4321 = big-endian (e.g. LinuxONE / s390x). */
#if defined (__BYTE_ORDER__) && defined (__ORDER_BIG_ENDIAN__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
	#define BYTEORDER  4321
#else
	#define BYTEORDER  1234
#endif

/*
	Features: xlsx parts have no DTD and no user-defined entities.
*/
#define XML_GE  0               /* must be 0 or 1 */
/* #undef XML_DTD */            /* must stay undefined if XML_GE == 0 */
/* #undef XML_NS */
#define XML_CONTEXT_BYTES  1024

/*
	Entropy source for the hash salt (SipHash key against hash flooding, CVE-2012-0876):
	Praat's own random generator, the same on all platforms.
	The patched generate_hash_secret_salt() in xmlparse.c then calls
	praat_expat_fillHashSalt() (dwtools/Table_extensions.cpp),
	so none of the platform-dependent random_*.c files is needed.
*/

#define XML_PRAAT_ENTROPY  1

#endif /* EXPAT_CONFIG_H */
