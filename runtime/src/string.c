/* String functions missing from A/UX 3.1's libc. */
#include <errno.h>
#include <stdlib.h>
#include <string.h>

extern int sys_nerr;
extern char *sys_errlist[];

void *memmove(void *dst, const void *src, size_t n)
{
    unsigned char *d = dst;
    const unsigned char *s = src;
    if (d == s || n == 0)
        return dst;
    if (d < s || d >= s + n)
        while (n--)
            *d++ = *s++;
    else
    {
        d += n;
        s += n;
        while (n--)
            *--d = *--s;
    }
    return dst;
}

char *strerror(int err)
{
    static char unknown[32];
    if (err >= 0 && err < sys_nerr && sys_errlist[err])
        return sys_errlist[err];
    if (err == EILSEQ)
        return "Illegal byte sequence";
    if (err == EOVERFLOW)
        return "Value too large for defined data type";
    char *p = unknown + sizeof unknown;
    unsigned v = err < 0 ? -(unsigned)err : (unsigned)err;
    *--p = 0;
    do
        *--p = (char)('0' + v % 10);
    while (v /= 10);
    if (err < 0)
        *--p = '-';
    static const char prefix[] = "Unknown error ";
    p -= sizeof prefix - 1;
    memcpy(p, prefix, sizeof prefix - 1);
    return p;
}

size_t strnlen(const char *s, size_t max)
{
    size_t n = 0;
    while (n < max && s[n])
        n++;
    return n;
}

char *strdup(const char *s)
{
    size_t n = strlen(s) + 1;
    char *p = malloc(n);
    if (p)
        memcpy(p, s, n);
    return p;
}

char *strndup(const char *s, size_t max)
{
    size_t n = strnlen(s, max);
    char *p = malloc(n + 1);
    if (p)
    {
        memcpy(p, s, n);
        p[n] = 0;
    }
    return p;
}

char *stpcpy(char *dst, const char *src)
{
    while ((*dst = *src++))
        dst++;
    return dst;
}

char *strsep(char **sp, const char *delim)
{
    char *s = *sp;
    if (!s)
        return NULL;
    char *e = strpbrk(s, delim);
    if (e)
        *e++ = 0;
    *sp = e;
    return s;
}

char *strtok_r(char *s, const char *delim, char **save)
{
    if (!s)
        s = *save;
    s += strspn(s, delim);
    if (!*s)
    {
        *save = s;
        return NULL;
    }
    char *e = s + strcspn(s, delim);
    if (*e)
        *e++ = 0;
    *save = e;
    return s;
}

size_t strlcpy(char *dst, const char *src, size_t size)
{
    size_t n = strlen(src);
    if (size)
    {
        size_t c = n < size - 1 ? n : size - 1;
        memcpy(dst, src, c);
        dst[c] = 0;
    }
    return n;
}

size_t strlcat(char *dst, const char *src, size_t size)
{
    size_t d = strnlen(dst, size);
    if (d == size)
        return size + strlen(src);
    return d + strlcpy(dst + d, src, size - d);
}

void *memrchr(const void *s, int c, size_t n)
{
    const unsigned char *p = (const unsigned char *)s + n;
    while (n--)
        if (*--p == (unsigned char)c)
            return (void *)p;
    return NULL;
}

/* declared but missing from libc; A/UX only has the C locale */
int strcoll(const char *a, const char *b)
{
    return strcmp(a, b);
}

size_t strxfrm(char *dst, const char *src, size_t n)
{
    size_t len = strlen(src);
    if (n)
        strlcpy(dst, src, n);
    return len;
}
