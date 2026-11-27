/* <stdlib.h>: libaux additions and undeclared libc functions
   (atexit, strtoul, div, ldiv and the multibyte functions are declared by A/UX) */
#ifndef __auxext_stdlib_h
#define __auxext_stdlib_h

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    long long quot;
    long long rem;
} lldiv_t;

long long strtoll(const char *__nptr, char **__endptr, int __base);
unsigned long long strtoull(const char *__nptr, char **__endptr, int __base);
long long atoll(const char *__s);
long long llabs(long long __v);
lldiv_t lldiv(long long __n, long long __d);
float strtof(const char *__nptr, char **__endptr);
long double strtold(const char *__nptr, char **__endptr);
void _Exit(int __status) __attribute__((__noreturn__));
int setenv(const char *__name, const char *__value, int __overwrite);
int unsetenv(const char *__name);
int clearenv(void);
long random(void);
void srandom(unsigned __seed);

/* in libc */
int putenv(char *__string);
int mkstemp(char *__template);
char *mktemp(char *__template);
char *realpath(const char *__path, char *__resolved);

#ifdef __cplusplus
}
#endif

#ifndef alloca
#define alloca(size) __builtin_alloca(size)
#endif

#endif
