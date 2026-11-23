/* vsyslog() for A/UX, whose libc only has syslog() */
#include <stdio.h>
#include <syslog.h>

void vsyslog(int priority, const char *format, va_list ap)
{
    char buf[1024];
    vsnprintf(buf, sizeof buf, format, ap);
    syslog(priority, "%s", buf);
}
