/* POSIX fnmatch() for A/UX: *, ?, [...] with ranges and ! or ^, and escapes */
#include <fnmatch.h>
#include <stddef.h>

/* Match c against the bracket expression after a '['; returns the pattern
   after its ']', or NULL if there is no closing ']'. */
static const char *bracket(const char *p, char c, int flags, int *matched)
{
    int negate = *p == '!' || *p == '^';
    if (negate)
        p++;
    int found = 0;
    int first = 1;
    while (first || *p != ']')
    {
        first = 0;
        char lo = *p++;
        if (lo == '\\' && !(flags & FNM_NOESCAPE))
            lo = *p++;
        if (!lo || ((flags & FNM_PATHNAME) && lo == '/'))
            return NULL;
        char hi = lo;
        if (p[0] == '-' && p[1] && p[1] != ']')
        {
            hi = p[1];
            p += 2;
            if (hi == '\\' && !(flags & FNM_NOESCAPE))
                hi = *p++;
            if (!hi)
                return NULL;
        }
        if ((unsigned char)lo <= (unsigned char)c && (unsigned char)c <= (unsigned char)hi)
            found = 1;
    }
    *matched = found != negate;
    return p + 1;
}

static int leading_period(const char *s, const char *start, int flags)
{
    return (flags & FNM_PERIOD) && *s == '.' &&
           (s == start || ((flags & FNM_PATHNAME) && s[-1] == '/'));
}

static int match(const char *p, const char *s, const char *start, int flags)
{
    for (;;)
    {
        char c = *p++;
        switch (c)
        {
        case '\0':
            return *s ? FNM_NOMATCH : 0;
        case '?':
            if (!*s || ((flags & FNM_PATHNAME) && *s == '/') || leading_period(s, start, flags))
                return FNM_NOMATCH;
            s++;
            break;
        case '*':
            while (*p == '*')
                p++;
            if (leading_period(s, start, flags))
                return FNM_NOMATCH;
            if (!*p)
            {
                if (flags & FNM_PATHNAME)
                    for (; *s; s++)
                        if (*s == '/')
                            return FNM_NOMATCH;
                return 0;
            }
            for (; *s; s++)
            {
                if (match(p, s, start, flags) == 0)
                    return 0;
                if ((flags & FNM_PATHNAME) && *s == '/')
                    return FNM_NOMATCH;
            }
            return match(p, s, start, flags);
        case '[':
        {
            if (!*s || ((flags & FNM_PATHNAME) && *s == '/') || leading_period(s, start, flags))
                return FNM_NOMATCH;
            int matched;
            const char *next = bracket(p, *s, flags, &matched);
            if (!next)
            {
                /* not a bracket expression: a literal [ */
                if (*s != '[')
                    return FNM_NOMATCH;
            }
            else
            {
                if (!matched)
                    return FNM_NOMATCH;
                p = next;
            }
            s++;
            break;
        }
        case '\\':
            if (!(flags & FNM_NOESCAPE) && *p)
                c = *p++;
            /* fall through */
        default:
            if (c != *s)
                return FNM_NOMATCH;
            s++;
            break;
        }
    }
}

int fnmatch(const char *pattern, const char *string, int flags)
{
    return match(pattern, string, string, flags);
}
