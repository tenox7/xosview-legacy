/*
 *  Copyright (c) 2026 by Antoni Sawicki ( as@tenoware.com )
 *
 *  This file may be distributed under terms of the GPL
 */

#ifndef _DELLCOMPAT_H_
#define _DELLCOMPAT_H_

/*  The Dell UNIX libc predates snprintf and vsnprintf; strcasecmp,
 *  strncasecmp and usleep are only in the BSD compatibility library
 *  /usr/ucblib/libucb.a, which does not mix well with the rest of libc.
 *  dellunix/compat.c supplies all of them under names of their own, which
 *  the Makefile maps the standard names to with -D, so that the shared
 *  sources need no Dell UNIX conditionals.  */

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>

int snprintf(char *, size_t, const char *, ...);
int vsnprintf(char *, size_t, const char *, va_list);
int strcasecmp(const char *, const char *);
int strncasecmp(const char *, const char *, size_t);
int usleep(unsigned int usec);

#endif
