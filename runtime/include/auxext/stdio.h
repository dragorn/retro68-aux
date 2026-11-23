/* libaux additions to <stdio.h> */
#ifndef __auxext_stdio_h
#define __auxext_stdio_h

#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

int snprintf(char *__s, size_t __n, const char *__format, ...)
    __attribute__((__format__(__printf__, 3, 4)));
int vsnprintf(char *__s, size_t __n, const char *__format, va_list __ap)
    __attribute__((__format__(__printf__, 3, 0)));
int asprintf(char **__s, const char *__format, ...)
    __attribute__((__format__(__printf__, 2, 3)));
int vasprintf(char **__s, const char *__format, va_list __ap)
    __attribute__((__format__(__printf__, 2, 0)));
int dprintf(int __fd, const char *__format, ...)
    __attribute__((__format__(__printf__, 2, 3)));
int vdprintf(int __fd, const char *__format, va_list __ap)
    __attribute__((__format__(__printf__, 2, 0)));

int vfscanf(FILE *__stream, const char *__format, va_list __ap)
    __attribute__((__format__(__scanf__, 2, 0)));
int vscanf(const char *__format, va_list __ap)
    __attribute__((__format__(__scanf__, 1, 0)));
int vsscanf(const char *__s, const char *__format, va_list __ap)
    __attribute__((__format__(__scanf__, 2, 0)));

/* in libc; A/UX's header only has the macro */
int(fileno)(FILE *__stream);

#ifdef __cplusplus
}
#endif

#endif
