/* stdlib functions missing from A/UX 3.1's libc. */
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#ifndef ULLONG_MAX
#define ULLONG_MAX (~0ULL)
#define LLONG_MAX ((long long)(ULLONG_MAX >> 1))
#define LLONG_MIN (-LLONG_MAX - 1)
#endif

extern char **environ;

static unsigned long long parse_unsigned(const char *nptr, char **endptr, int base,
                                         unsigned long long limit, int *neg)
{
    const char *s = nptr;
    unsigned long long v = 0;
    int any = 0, overflow = 0;

    while (isspace((unsigned char)*s))
        s++;
    *neg = 0;
    if (*s == '-' || *s == '+')
        *neg = *s++ == '-';
    if ((base == 0 || base == 16) && s[0] == '0' && (s[1] == 'x' || s[1] == 'X') &&
        isxdigit((unsigned char)s[2]))
    {
        s += 2;
        base = 16;
    }
    else if (base == 0)
        base = s[0] == '0' ? 8 : 10;

    for (;; s++)
    {
        int d;
        if (*s >= '0' && *s <= '9')
            d = *s - '0';
        else if (*s >= 'a' && *s <= 'z')
            d = *s - 'a' + 10;
        else if (*s >= 'A' && *s <= 'Z')
            d = *s - 'A' + 10;
        else
            break;
        if (d >= base)
            break;
        any = 1;
        if (v > (limit - (unsigned)d) / (unsigned)base)
            overflow = 1;
        else
            v = v * (unsigned)base + (unsigned)d;
    }
    if (endptr)
        *endptr = (char *)(any ? s : nptr);
    if (overflow)
    {
        errno = ERANGE;
        return limit;
    }
    return v;
}

unsigned long strtoul(const char *nptr, char **endptr, int base)
{
    int neg;
    unsigned long long v = parse_unsigned(nptr, endptr, base, ULONG_MAX, &neg);
    return neg ? -(unsigned long)v : (unsigned long)v;
}

unsigned long long strtoull(const char *nptr, char **endptr, int base)
{
    int neg;
    unsigned long long v = parse_unsigned(nptr, endptr, base, ULLONG_MAX, &neg);
    return neg ? -v : v;
}

long long strtoll(const char *nptr, char **endptr, int base)
{
    int neg;
    unsigned long long v = parse_unsigned(nptr, endptr, base, ULLONG_MAX, &neg);
    if (!neg && v > (unsigned long long)LLONG_MAX)
    {
        errno = ERANGE;
        return LLONG_MAX;
    }
    if (neg && v > (unsigned long long)LLONG_MAX + 1)
    {
        errno = ERANGE;
        return LLONG_MIN;
    }
    return neg ? (long long)-v : (long long)v;
}

long long atoll(const char *s)
{
    return strtoll(s, NULL, 10);
}

div_t div(int n, int d)
{
    div_t r = { n / d, n % d };
    return r;
}

ldiv_t ldiv(long n, long d)
{
    ldiv_t r = { n / d, n % d };
    return r;
}

long long llabs(long long v)
{
    return v < 0 ? -v : v;
}

lldiv_t lldiv(long long n, long long d)
{
    lldiv_t r = { n / d, n % d };
    return r;
}

float strtof(const char *nptr, char **endptr)
{
    return (float)strtod(nptr, endptr);
}

/* only double precision */
long double strtold(const char *nptr, char **endptr)
{
    return strtod(nptr, endptr);
}

void _Exit(int status)
{
    _exit(status);
    __builtin_unreachable();
}

int setenv(const char *name, const char *value, int overwrite)
{
    if (!name || !*name || strchr(name, '='))
    {
        errno = EINVAL;
        return -1;
    }
    if (!overwrite && getenv(name))
        return 0;
    size_t nl = strlen(name), vl = strlen(value);
    char *e = malloc(nl + vl + 2);
    if (!e)
    {
        errno = ENOMEM;
        return -1;
    }
    memcpy(e, name, nl);
    e[nl] = '=';
    memcpy(e + nl + 1, value, vl + 1);
    return putenv(e);
}

int unsetenv(const char *name)
{
    size_t nl = strlen(name);
    if (!environ)
        return 0;
    char **w = environ;
    for (char **r = environ; *r; r++)
        if (!(strncmp(*r, name, nl) == 0 && (*r)[nl] == '='))
            *w++ = *r;
    *w = NULL;
    return 0;
}

/* keeps the environ array, which putenv may have allocated and later reallocs */
int clearenv(void)
{
    if (environ)
        environ[0] = NULL;
    return 0;
}

/* A/UX has random() but no srandom(); this pair replaces both. */
static unsigned long rand_state[2] = { 0x2545f491, 0x9e3779b9 };

void srandom(unsigned seed)
{
    rand_state[0] = seed ^ 0x2545f491;
    rand_state[1] = seed * 2654435761u + 1;
    for (int i = 0; i < 8; i++)
        (void)random();
}

long random(void)
{
    /* xorshift64 on two 32-bit words */
    unsigned long long x = (unsigned long long)rand_state[0] << 32 | rand_state[1];
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 17;
    rand_state[0] = (unsigned long)(x >> 32);
    rand_state[1] = (unsigned long)x;
    return (long)((x >> 33) & 0x7fffffff);
}

imaxdiv_t imaxdiv(intmax_t n, intmax_t d)
{
    imaxdiv_t r = { n / d, n % d };
    return r;
}
