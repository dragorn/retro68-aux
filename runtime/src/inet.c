/* IPv4 address conversions missing from A/UX 3.1's libc. */
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <string.h>

#ifndef AF_INET6
#define AF_INET6 (-1)
#endif

int inet_aton(const char *cp, struct in_addr *addr)
{
    unsigned long parts[4];
    int n = 0;

    for (;;)
    {
        unsigned long v = 0;
        int base = 10, any = 0;
        if (*cp == '0')
        {
            base = 8;
            cp++;
            any = 1;
            if (*cp == 'x' || *cp == 'X')
            {
                base = 16;
                cp++;
                any = 0;
            }
        }
        for (;; cp++)
        {
            int d;
            if (*cp >= '0' && *cp <= '9')
                d = *cp - '0';
            else if (base == 16 && *cp >= 'a' && *cp <= 'f')
                d = *cp - 'a' + 10;
            else if (base == 16 && *cp >= 'A' && *cp <= 'F')
                d = *cp - 'A' + 10;
            else
                break;
            if (d >= base)
                return 0;
            v = v * (unsigned)base + (unsigned)d;
            if (v > 0xffffffffUL)
                return 0;
            any = 1;
        }
        if (!any)
            return 0;
        parts[n++] = v;
        if (*cp == '.' && n < 4)
        {
            cp++;
            continue;
        }
        if (*cp != 0)
            return 0;
        break;
    }

    unsigned long a;
    switch (n)
    {
        case 1:
            a = parts[0];
            break;
        case 2:
            if (parts[0] > 0xff || parts[1] > 0xffffff)
                return 0;
            a = parts[0] << 24 | parts[1];
            break;
        case 3:
            if (parts[0] > 0xff || parts[1] > 0xff || parts[2] > 0xffff)
                return 0;
            a = parts[0] << 24 | parts[1] << 16 | parts[2];
            break;
        default:
            for (int i = 0; i < 4; i++)
                if (parts[i] > 0xff)
                    return 0;
            a = parts[0] << 24 | parts[1] << 16 | parts[2] << 8 | parts[3];
            break;
    }
    if (addr)
        addr->s_addr = htonl(a);
    return 1;
}

const char *inet_ntop(int af, const void *src, char *dst, size_t size)
{
    if (af != AF_INET)
    {
        errno = EAFNOSUPPORT;
        return NULL;
    }
    const unsigned char *b = src;
    char tmp[16];
    char *p = tmp;
    for (int i = 0; i < 4; i++)
    {
        unsigned v = b[i];
        if (v >= 100)
            *p++ = (char)('0' + v / 100);
        if (v >= 10)
            *p++ = (char)('0' + v / 10 % 10);
        *p++ = (char)('0' + v % 10);
        *p++ = i < 3 ? '.' : 0;
    }
    if ((size_t)(p - tmp) > size)
    {
        errno = ENOSPC;
        return NULL;
    }
    memcpy(dst, tmp, (size_t)(p - tmp));
    return dst;
}

int inet_pton(int af, const char *src, void *dst)
{
    if (af != AF_INET)
    {
        errno = EAFNOSUPPORT;
        return -1;
    }
    /* strictly dotted-quad decimal */
    unsigned char b[4];
    for (int i = 0; i < 4; i++)
    {
        unsigned v = 0;
        int digits = 0;
        while (*src >= '0' && *src <= '9')
        {
            v = v * 10 + (unsigned)(*src++ - '0');
            if (++digits > 3 || v > 255)
                return 0;
        }
        if (!digits || (i < 3 && *src++ != '.'))
            return 0;
        b[i] = (unsigned char)v;
    }
    if (*src)
        return 0;
    memcpy(dst, b, 4);
    return 1;
}
