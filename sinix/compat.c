/*
 *  Copyright (c) 2026 by Antoni Sawicki ( as@tenoware.com )
 *
 *  This file may be distributed under terms of the GPL
 */

#include "compat.h"

#undef snprintf
#undef vsnprintf

/*  Give libc one character less, so that its NUL lands on the last byte of
 *  str, and report a truncation the C99 way, as a length that does not
 *  fit.  */
int sinix_vsnprintf(char *str, size_t size, const char *fmt, va_list ap) {
  int len;

  if (!size)
    return -1;

  len = vsnprintf(str, size - 1, fmt, ap);
  if (len >= 0)
    return len;

  str[size - 1] = '\0';
  return (int)size;
}

int sinix_snprintf(char *str, size_t size, const char *fmt, ...) {
  va_list ap;
  int len;

  va_start(ap, fmt);
  len = sinix_vsnprintf(str, size, fmt, ap);
  va_end(ap);

  return len;
}
