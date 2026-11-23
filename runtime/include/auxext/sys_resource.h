/* <sys/resource.h>: getrlimit/setrlimit (libaux, on top of ulimit) */
#ifndef __auxext_sys_resource_h
#define __auxext_sys_resource_h

#ifdef __cplusplus
extern "C" {
#endif

typedef int rlim_t;

int getrlimit(int __resource, struct rlimit *__rlp);
int setrlimit(int __resource, const struct rlimit *__rlp);

#ifdef __cplusplus
}
#endif

#endif
