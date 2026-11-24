/* <sys/types.h>: POSIX types A/UX lacks; FD_ZERO uses bzero, which A/UX
   declares nowhere */
#ifndef __auxext_sys_types_h
#define __auxext_sys_types_h

typedef long suseconds_t;
typedef unsigned int useconds_t;

#ifdef __cplusplus
extern "C" {
#endif

void bzero(void *__s, size_t __n);

#ifdef __cplusplus
}
#endif

#endif
