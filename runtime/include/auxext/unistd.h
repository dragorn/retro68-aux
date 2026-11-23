/* <unistd.h>: A/UX libc functions the header leaves undeclared, plus libaux additions */
#ifndef __auxext_unistd_h
#define __auxext_unistd_h

#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

int brk(void *__addr);
void *sbrk(int __incr);
int chroot(const char *__path);
char *crypt(const char *__key, const char *__salt);
void endusershell(void);
int fchown(int __fd, uid_t __owner, gid_t __group);
int fsync(int __fd);
int ftruncate(int __fd, off_t __length);
int getdtablesize(void);
int gethostname(char *__name, int __len);
int getopt(int __argc, char *const __argv[], const char *__optstring);
int getpagesize(void);              /* libaux */
char *getpass(const char *__prompt);
char *getusershell(void);
char *getwd(char *__buf);
int nice(int __incr);
int readlink(const char *__path, char *__buf, int __size);
int setegid(gid_t __gid);
int seteuid(uid_t __uid);
int sethostname(const char *__name, int __len);
int setregid(gid_t __rgid, gid_t __egid);
int setreuid(uid_t __ruid, uid_t __euid);
void setusershell(void);
int symlink(const char *__target, const char *__path);
int truncate(const char *__path, off_t __length);
int ttyslot(void);
int usleep(unsigned int __usec);   /* libbsd */

extern char *optarg;
extern int optind, opterr, optopt;

#ifdef __cplusplus
}
#endif

#endif
