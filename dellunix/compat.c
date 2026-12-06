/*
 *  Copyright (c) 2026 by Antoni Sawicki ( as@tenoware.com )
 *
 *  This file may be distributed under terms of the GPL
 */

#include "compat.h"

#include <ctype.h>
#include <poll.h>
#include <string.h>

/*  libc has vsprintf but nothing bounded, so format into a scratch buffer
 *  big enough for anything xosview prints and copy back what fits.  */
#define SCRATCH 8192

int vsnprintf(char *str, size_t size, const char *fmt, va_list ap) {
  static char scratch[SCRATCH];
  int len = vsprintf(scratch, fmt, ap);

  if (!size)
    return len;

  if ((size_t)len < size) {
    memcpy(str, scratch, len + 1);
    return len;
  }

  memcpy(str, scratch, size - 1);
  str[size - 1] = '\0';
  return len;
}

int snprintf(char *str, size_t size, const char *fmt, ...) {
  va_list ap;
  int len;

  va_start(ap, fmt);
  len = vsnprintf(str, size, fmt, ap);
  va_end(ap);

  return len;
}

int strncasecmp(const char *a, const char *b, size_t n) {
  int ca, cb;

  for (; n > 0; n--, a++, b++) {
    ca = tolower((unsigned char)*a);
    cb = tolower((unsigned char)*b);
    if (ca != cb)
      return ca - cb;
    if (!ca)
      break;
  }

  return 0;
}

int strcasecmp(const char *a, const char *b) {
  return strncasecmp(a, b, (size_t)-1);
}

/*  poll(2) with no descriptors sleeps in milliseconds, to the next clock
 *  tick.  */
int usleep(unsigned int usec) {
  return poll((struct pollfd *)0, 0, (int)((usec + 999) / 1000)) < 0 ? -1 : 0;
}
