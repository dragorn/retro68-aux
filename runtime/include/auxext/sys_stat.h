/* <sys/stat.h>: fchmod, lstat and mknod */
#ifndef __auxext_sys_stat_h
#define __auxext_sys_stat_h

#ifdef __cplusplus
extern "C" {
#endif

struct stat;
int fchmod(int __fd, mode_t __mode);
int lstat(const char *__path, struct stat *__buf);
int mknod(const char *__path, mode_t __mode, dev_t __dev);

#ifdef __cplusplus
}
#endif

#endif
