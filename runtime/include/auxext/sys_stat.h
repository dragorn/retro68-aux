/* <sys/stat.h>: fchmod and lstat */
#ifndef __auxext_sys_stat_h
#define __auxext_sys_stat_h

#ifdef __cplusplus
extern "C" {
#endif

struct stat;
int fchmod(int __fd, mode_t __mode);
int lstat(const char *__path, struct stat *__buf);

#ifdef __cplusplus
}
#endif

#endif
