/* multibyte functions: declared but missing from A/UX's libc; one byte per
   character.  mbtowc is in its own file so a program can supply its own. */
#include <errno.h>
#include <stdlib.h>

int mblen(const char *s, size_t n)
{
    if (!s)
        return 0;
    if (n == 0)
        return -1;
    return *s != 0;
}

int wctomb(char *s, wchar_t wc)
{
    if (!s)
        return 0;
    if (wc > 0xff)
    {
        errno = EILSEQ;
        return -1;
    }
    *s = (char)wc;
    return 1;
}

size_t mbstowcs(wchar_t *pwcs, const char *s, size_t n)
{
    size_t i;
    for (i = 0; s[i]; i++)
        if (pwcs)
        {
            if (i == n)
                return n;
            pwcs[i] = (unsigned char)s[i];
        }
    if (pwcs && i < n)
        pwcs[i] = 0;
    return i;
}

size_t wcstombs(char *s, const wchar_t *pwcs, size_t n)
{
    size_t i;
    for (i = 0; pwcs[i]; i++)
    {
        if (pwcs[i] > 0xff)
        {
            errno = EILSEQ;
            return (size_t)-1;
        }
        if (s)
        {
            if (i == n)
                return n;
            s[i] = (char)pwcs[i];
        }
    }
    if (s && i < n)
        s[i] = 0;
    return i;
}
