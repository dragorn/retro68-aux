/* <sys/wait.h>: wait3 */
#ifndef __auxext_sys_wait_h
#define __auxext_sys_wait_h

#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

struct rusage;
pid_t wait3(int *__status, int __options, struct rusage *__rusage);

#ifdef __cplusplus
}
#endif

#endif
