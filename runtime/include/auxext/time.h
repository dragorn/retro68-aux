/* <time.h>: struct timespec, which A/UX lacks */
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

#ifdef __cplusplus
}
#endif

#endif
