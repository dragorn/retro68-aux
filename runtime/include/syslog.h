/* <syslog.h> for A/UX: the constants are in <sys/syslog.h>; prototypes here */
#ifndef __auxext_syslog_h
#define __auxext_syslog_h

#include <sys/syslog.h>
#include <stdarg.h>

#ifdef __cplusplus
extern "C" {
#endif

void openlog(const char *__ident, int __option, int __facility);
void syslog(int __priority, const char *__format, ...)
    __attribute__((__format__(__printf__, 2, 3)));
void vsyslog(int __priority, const char *__format, va_list __ap)   /* libaux */
    __attribute__((__format__(__printf__, 2, 0)));
void closelog(void);
int setlogmask(int __mask);

#ifdef __cplusplus
}
#endif

#endif
