/* RetroFW / RS-97 Plus build of 7kaa 2.15.7. Hand-written, not autoconf. */
#ifndef CONFIG_H
#define CONFIG_H

#define DISABLE_MULTI_PLAYER 1
#define HAVE_CXX11 1
#define HAVE_INTTYPES_H 1
#define HAVE_MEMORY_H 1
#define HAVE_SETENV 1
#define HAVE_STDINT_H 1
#define HAVE_STDLIB_H 1
#define HAVE_STRINGS_H 1
#define HAVE_STRING_H 1
#define HAVE_STRINGS_STRCASECMP 1
#define HAVE_STRING_STRCASECMP 1
#define HAVE_SYS_STAT_H 1
#define HAVE_SYS_TYPES_H 1
#define HAVE_UNISTD_H 1
#define NO_MEM_CLASS 1
#define PACKAGE "7kaa"
#define PACKAGE_BUGREPORT "the3dfxdude@gmail.com"
#define PACKAGE_NAME "7kaa"
#define PACKAGE_STRING "7kaa 2.15.7-retrofw"
#define PACKAGE_TARNAME "7kaa"
#define PACKAGE_URL "http://7kfans.com/"
#define PACKAGE_VERSION "2.15.7"
#define REGISTER register
#define STDC_HEADERS 1
#define USE_POSIX 1
#define USE_SDL 1
#define VERSION "2.15.7"
#define PACKAGE_DATA_WITH_EXE 1

#include <unaligned.h>

/* ENABLE_NLS left undefined — English only. */
/* USE_OPENAL left undefined — silent / SDL stub audio. */
/* USE_ENET / HAVE_LIBCURL left undefined — no multiplayer. */
/* USE_FHS left undefined — data lives next to the binary. */
/* USE_ASM left undefined — portable C imgfun. */

#endif
