/* the va_list scanf functions, on libc's _doscan as A/UX's sscanf uses it */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

extern int _doscan(FILE *iop, const char *fmt, va_list ap);

int vfscanf(FILE *fp, const char *fmt, va_list ap)
{
    return _doscan(fp, fmt, ap);
}

int vscanf(const char *fmt, va_list ap)
{
    return _doscan(stdin, fmt, ap);
}

int vsscanf(const char *s, const char *fmt, va_list ap)
{
    FILE f;

    memset(&f, 0, sizeof f);
    f._flag = _IOREAD;
    f._file = _NFILE;
    f._ptr = f._base = (unsigned char *)s;
    f._cnt = strlen(s);
    return _doscan(&f, fmt, ap);
}
