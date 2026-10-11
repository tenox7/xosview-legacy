/*
 *  Copyright (c) 2026 by Antoni Sawicki ( as@tenoware.com )
 *
 *  This file may be distributed under terms of the GPL
 */

#ifndef _SINIXCOMPAT_H_
#define _SINIXCOMPAT_H_

/*  The SINIX libc snprintf() and vsnprintf() take the size as the number of
 *  characters to print, store the terminating NUL past it, and return -1
 *  when the output does not fit.  The Makefile force includes this into
 *  every translation unit so that the shared xosview sources get the C99
 *  behaviour from sinix/compat.c instead.  */

#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>

int sinix_snprintf(char *, size_t, const char *, ...);
int sinix_vsnprintf(char *, size_t, const char *, va_list);

#define snprintf sinix_snprintf
#define vsnprintf sinix_vsnprintf

#endif
