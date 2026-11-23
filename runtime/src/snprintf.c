/*
 * snprintf family.  A/UX's libc only has the unbounded sprintf/vsprintf.
 * Integer, string and pointer conversions are done here (including C99
 * length modifiers); floating point conversions are handed to A/UX's
 * sprintf one at a time with a bounded precision.
 */
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int vsnprintf(char *buf, size_t size, const char *fmt, va_list ap);

struct sink
{
    char *buf;
    size_t size;
    size_t len;
};

static void put(struct sink *s, char c)
{
    if (s->len + 1 < s->size)
        s->buf[s->len] = c;
    s->len++;
}

static void puts_n(struct sink *s, const char *p, size_t n)
{
    while (n--)
        put(s, *p++);
}

static void pad(struct sink *s, char c, int n)
{
    while (n-- > 0)
        put(s, c);
}

enum
{
    F_MINUS = 1,
    F_PLUS = 2,
    F_SPACE = 4,
    F_HASH = 8,
    F_ZERO = 16
};

enum length
{
    L_NONE, L_HH, L_H, L_L, L_LL, L_LD, L_J, L_Z, L_T
};

static void format_int(struct sink *s, unsigned long long v, int negative, int base,
                       int upper, int flags, int width, int prec)
{
    char digits[32];
    const char *set = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    int n = 0;
    while (v)
    {
        digits[n++] = set[v % base];
        v /= base;
    }
    /* "%.0d" of 0 prints nothing; "%#.0o" of 0 prints "0" */
    if (n == 0 && prec != 0)
        digits[n++] = '0';

    char prefix[3];
    int np = 0;
    if (negative)
        prefix[np++] = '-';
    else if (flags & F_PLUS)
        prefix[np++] = '+';
    else if (flags & F_SPACE)
        prefix[np++] = ' ';
    if ((flags & F_HASH) && base == 16 && n && !(n == 1 && digits[0] == '0'))
    {
        prefix[np++] = '0';
        prefix[np++] = upper ? 'X' : 'x';
    }
    int zeros = prec > n ? prec - n : 0;
    if ((flags & F_HASH) && base == 8 && zeros == 0 && (n == 0 || digits[n - 1] != '0'))
        zeros = 1;

    int total = np + zeros + n;
    if (!(flags & F_MINUS) && (flags & F_ZERO) && prec < 0)
    {
        zeros += width > total ? width - total : 0;
        total = np + zeros + n;
    }
    if (!(flags & F_MINUS))
        pad(s, ' ', width - total);
    puts_n(s, prefix, np);
    pad(s, '0', zeros);
    while (n)
        put(s, digits[--n]);
    if (flags & F_MINUS)
        pad(s, ' ', width - total);
}

static void format_float(struct sink *s, double v, char conv, int flags, int width, int prec)
{
    char spec[16], tmp[512];
    char *p = spec;
    *p++ = '%';
    if (flags & F_PLUS)
        *p++ = '+';
    if (flags & F_SPACE)
        *p++ = ' ';
    if (flags & F_HASH)
        *p++ = '#';
    *p++ = '.';
    *p++ = '*';
    *p++ = (conv == 'a') ? 'e' : (conv == 'A') ? 'E' : (conv == 'F') ? 'f' : conv;
    *p = 0;

    if (prec < 0)
        prec = 6;
    if (prec > 60)
        prec = 60;
    /* %f of a huge value can need ~310 digits before the point */
    if ((conv == 'f' || conv == 'F') && (v > 1e150 || v < -1e150))
    {
        spec[p - spec - 1] = 'e';
    }
    sprintf(tmp, spec, prec, v);

    int n = (int)strlen(tmp);
    if (!(flags & F_MINUS) && (flags & F_ZERO))
    {
        int signlen = (tmp[0] == '-' || tmp[0] == '+' || tmp[0] == ' ') ? 1 : 0;
        puts_n(s, tmp, signlen);
        pad(s, '0', width - n);
        puts_n(s, tmp + signlen, n - signlen);
        return;
    }
    if (!(flags & F_MINUS))
        pad(s, ' ', width - n);
    puts_n(s, tmp, n);
    if (flags & F_MINUS)
        pad(s, ' ', width - n);
}

int vsnprintf(char *buf, size_t size, const char *fmt, va_list ap)
{
    struct sink s = { buf, size, 0 };

    while (*fmt)
    {
        if (*fmt != '%')
        {
            put(&s, *fmt++);
            continue;
        }
        fmt++;

        int flags = 0;
        for (;; fmt++)
        {
            if (*fmt == '-') flags |= F_MINUS;
            else if (*fmt == '+') flags |= F_PLUS;
            else if (*fmt == ' ') flags |= F_SPACE;
            else if (*fmt == '#') flags |= F_HASH;
            else if (*fmt == '0') flags |= F_ZERO;
            else if (*fmt == '\'') ;
            else break;
        }

        int width = 0;
        if (*fmt == '*')
        {
            width = va_arg(ap, int);
            if (width < 0)
            {
                flags |= F_MINUS;
                width = -width;
            }
            fmt++;
        }
        else
            while (*fmt >= '0' && *fmt <= '9')
                width = width * 10 + (*fmt++ - '0');

        int prec = -1;
        if (*fmt == '.')
        {
            fmt++;
            prec = 0;
            if (*fmt == '*')
            {
                prec = va_arg(ap, int);
                if (prec < 0)
                    prec = -1;
                fmt++;
            }
            else
                while (*fmt >= '0' && *fmt <= '9')
                    prec = prec * 10 + (*fmt++ - '0');
        }

        enum length len = L_NONE;
        switch (*fmt)
        {
            case 'h':
                fmt++;
                len = L_H;
                if (*fmt == 'h') { fmt++; len = L_HH; }
                break;
            case 'l':
                fmt++;
                len = L_L;
                if (*fmt == 'l') { fmt++; len = L_LL; }
                break;
            case 'q': fmt++; len = L_LL; break;
            case 'L': fmt++; len = L_LD; break;
            case 'j': fmt++; len = L_J; break;
            case 'z': fmt++; len = L_Z; break;
            case 't': fmt++; len = L_T; break;
        }

        char conv = *fmt;
        if (!conv)
            break;
        fmt++;

        switch (conv)
        {
            case 'd':
            case 'i':
            {
                long long v;
                switch (len)
                {
                    case L_HH: v = (signed char)va_arg(ap, int); break;
                    case L_H: v = (short)va_arg(ap, int); break;
                    case L_L: v = va_arg(ap, long); break;
                    case L_LL: case L_J: v = va_arg(ap, long long); break;
                    case L_Z: v = (long)va_arg(ap, size_t); break;
                    case L_T: v = va_arg(ap, ptrdiff_t); break;
                    default: v = va_arg(ap, int); break;
                }
                unsigned long long u = v < 0 ? -(unsigned long long)v : (unsigned long long)v;
                format_int(&s, u, v < 0, 10, 0, flags, width, prec);
                break;
            }
            case 'u':
            case 'o':
            case 'x':
            case 'X':
            {
                unsigned long long v;
                switch (len)
                {
                    case L_HH: v = (unsigned char)va_arg(ap, unsigned); break;
                    case L_H: v = (unsigned short)va_arg(ap, unsigned); break;
                    case L_L: v = va_arg(ap, unsigned long); break;
                    case L_LL: case L_J: v = va_arg(ap, unsigned long long); break;
                    case L_Z: v = va_arg(ap, size_t); break;
                    case L_T: v = (unsigned long)va_arg(ap, ptrdiff_t); break;
                    default: v = va_arg(ap, unsigned); break;
                }
                int base = conv == 'u' ? 10 : conv == 'o' ? 8 : 16;
                format_int(&s, v, 0, base, conv == 'X', flags & ~(F_PLUS | F_SPACE), width, prec);
                break;
            }
            case 'p':
            {
                uintptr_t v = (uintptr_t)va_arg(ap, void *);
                format_int(&s, v, 0, 16, 0, flags | F_HASH, width, prec);
                break;
            }
            case 'c':
            {
                char c = (char)va_arg(ap, int);
                if (!(flags & F_MINUS))
                    pad(&s, ' ', width - 1);
                put(&s, c);
                if (flags & F_MINUS)
                    pad(&s, ' ', width - 1);
                break;
            }
            case 's':
            {
                const char *str = va_arg(ap, const char *);
                if (!str)
                    str = "(null)";
                size_t n = 0;
                while (str[n] && (prec < 0 || n < (size_t)prec))
                    n++;
                if (!(flags & F_MINUS))
                    pad(&s, ' ', width - (int)n);
                puts_n(&s, str, n);
                if (flags & F_MINUS)
                    pad(&s, ' ', width - (int)n);
                break;
            }
            case 'n':
                switch (len)
                {
                    case L_HH: *va_arg(ap, signed char *) = (signed char)s.len; break;
                    case L_H: *va_arg(ap, short *) = (short)s.len; break;
                    case L_LL: case L_J: *va_arg(ap, long long *) = s.len; break;
                    case L_L: *va_arg(ap, long *) = (long)s.len; break;
                    default: *va_arg(ap, int *) = (int)s.len; break;
                }
                break;
            case 'e': case 'E': case 'f': case 'F': case 'g': case 'G': case 'a': case 'A':
            {
                double v = len == L_LD ? (double)va_arg(ap, long double) : va_arg(ap, double);
                format_float(&s, v, conv, flags, width, prec);
                break;
            }
            case '%':
                put(&s, '%');
                break;
            default:
                put(&s, '%');
                put(&s, conv);
                break;
        }
    }

    if (size)
        buf[s.len < size ? s.len : size - 1] = 0;
    return (int)s.len;
}

int snprintf(char *buf, size_t size, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, size, fmt, ap);
    va_end(ap);
    return n;
}

int vasprintf(char **out, const char *fmt, va_list ap)
{
    va_list ap2;
    va_copy(ap2, ap);
    int n = vsnprintf(NULL, 0, fmt, ap2);
    va_end(ap2);
    *out = NULL;
    if (n < 0)
        return -1;
    char *p = malloc((size_t)n + 1);
    if (!p)
        return -1;
    vsnprintf(p, (size_t)n + 1, fmt, ap);
    *out = p;
    return n;
}

int asprintf(char **out, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int n = vasprintf(out, fmt, ap);
    va_end(ap);
    return n;
}

int vdprintf(int fd, const char *fmt, va_list ap)
{
    char small[256];
    va_list ap2;
    va_copy(ap2, ap);
    int n = vsnprintf(small, sizeof small, fmt, ap2);
    va_end(ap2);
    if (n < 0)
        return n;
    if ((size_t)n < sizeof small)
        return (int)write(fd, small, (size_t)n);
    char *p;
    if (vasprintf(&p, fmt, ap) < 0)
        return -1;
    n = (int)write(fd, p, (size_t)n);
    free(p);
    return n;
}

int dprintf(int fd, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int n = vdprintf(fd, fmt, ap);
    va_end(ap);
    return n;
}
