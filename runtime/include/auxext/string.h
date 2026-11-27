/* <string.h>: libaux additions and undeclared libc functions
   (memmove, strerror, strcoll and strxfrm are declared by A/UX) */
#ifndef __auxext_string_h
#define __auxext_string_h

#ifdef __cplusplus
extern "C" {
#endif

size_t strnlen(const char *__s, size_t __max);
char *strdup(const char *__s);
char *strndup(const char *__s, size_t __max);
char *stpcpy(char *__dst, const char *__src);
char *strsep(char **__sp, const char *__delim);
char *strtok_r(char *__s, const char *__delim, char **__save);
size_t strlcpy(char *__dst, const char *__src, size_t __size);
size_t strlcat(char *__dst, const char *__src, size_t __size);
void *memrchr(const void *__s, int __c, size_t __n);

/* in libc */
int strcasecmp(const char *__a, const char *__b);
int strncasecmp(const char *__a, const char *__b, size_t __n);
void bcopy(const void *__src, void *__dst, size_t __n);
int bcmp(const void *__a, const void *__b, size_t __n);
void bzero(void *__s, size_t __n);
int ffs(int __i);

#ifdef __cplusplus
}
#endif

#endif
