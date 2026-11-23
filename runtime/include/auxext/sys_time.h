/* <sys/time.h>: A/UX declares none of the BSD time functions */
#ifndef __auxext_sys_time_h
#define __auxext_sys_time_h

#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

int gettimeofday(struct timeval *__tv, struct timezone *__tz);
int settimeofday(const struct timeval *__tv, const struct timezone *__tz);
int getitimer(int __which, struct itimerval *__value);
int setitimer(int __which, const struct itimerval *__value, struct itimerval *__ovalue);
#ifdef _BSD_SOURCE
int select(int __nfds, fd_set *__r, fd_set *__w, fd_set *__e, struct timeval *__timeout);
#endif
int utimes(const char *__path, const struct timeval __times[2]);

#ifdef __cplusplus
}
#endif

#endif
