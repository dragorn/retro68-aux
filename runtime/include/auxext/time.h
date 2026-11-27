/* <time.h>: struct timespec and the POSIX clock functions, which A/UX lacks */
#ifndef __auxext_time_h
#define __auxext_time_h

#include <sys/types.h>

#ifndef __timespec_defined
#define __timespec_defined
struct timespec
{
    time_t tv_sec;
    long tv_nsec;
};
#endif

#ifdef __cplusplus
extern "C" {
#endif

int nanosleep(const struct timespec *__req, struct timespec *__rem);   /* libaux */

/* both clocks read gettimeofday(): A/UX has no monotonic clock (libaux) */
typedef int clockid_t;
#define CLOCK_REALTIME  0
#define CLOCK_MONOTONIC 1
int clock_gettime(clockid_t __clk, struct timespec *__tp);
int clock_getres(clockid_t __clk, struct timespec *__res);

struct tm;
time_t timegm(struct tm *__tm);
struct tm *gmtime_r(const time_t *__t, struct tm *__tm);
struct tm *localtime_r(const time_t *__t, struct tm *__tm);
char *strptime(const char *__s, const char *__fmt, struct tm *__tm);

#ifdef __cplusplus
}
#endif

#endif
