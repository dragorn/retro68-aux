/* <sys/vfs.h>: libc functions A/UX doesn't declare */
#ifndef __auxext_sys_vfs_h
#define __auxext_sys_vfs_h

#ifdef __cplusplus
extern "C" {
#endif

int statfs(const char *__path, struct statfs *__buf);
int fstatfs(int __fd, struct statfs *__buf);

#ifdef __cplusplus
}
#endif

#endif
