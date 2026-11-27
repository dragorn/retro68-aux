/* strptime() for A/UX, C locale only */
#include <ctype.h>
#include <stddef.h>
#include <string.h>
#include <strings.h>
#include <time.h>

static const char *const days[7] = {
    "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"
};
static const char *const months[12] = {
    "January", "February", "March", "April", "May", "June",
    "July", "August", "September", "October", "November", "December"
};

static const char *get_num(const char *s, int min, int max, int digits, int *out)
{
    int v = 0, n = 0;
    while (n < digits && isdigit((unsigned char)*s))
    {
        v = v * 10 + (*s++ - '0');
        n++;
    }
    if (!n || v < min || v > max)
        return NULL;
    *out = v;
    return s;
}

/* full or three-letter name */
static const char *get_name(const char *s, const char *const *names, int count, int *out)
{
    for (int i = 0; i < count; i++)
    {
        size_t len = strlen(names[i]);
        if (!strncasecmp(s, names[i], len))
        {
            *out = i;
            return s + len;
        }
        if (!strncasecmp(s, names[i], 3))
        {
            *out = i;
            return s + 3;
        }
    }
    return NULL;
}

char *strptime(const char *s, const char *fmt, struct tm *tm)
{
    int v, century = -1, year2 = -1, pm = -1;

    while (*fmt)
    {
        if (isspace((unsigned char)*fmt))
        {
            while (isspace((unsigned char)*s))
                s++;
            fmt++;
            continue;
        }
        if (*fmt != '%')
        {
            if (*s++ != *fmt++)
                return NULL;
            continue;
        }
        fmt++;
        if (*fmt == 'E' || *fmt == 'O')
            fmt++;
        switch (*fmt++)
        {
            case 'a':
            case 'A':
                s = get_name(s, days, 7, &tm->tm_wday);
                break;
            case 'b':
            case 'B':
            case 'h':
                s = get_name(s, months, 12, &tm->tm_mon);
                break;
            case 'C':
                s = get_num(s, 0, 99, 2, &century);
                break;
            case 'd':
            case 'e':
                while (isspace((unsigned char)*s))
                    s++;
                s = get_num(s, 1, 31, 2, &tm->tm_mday);
                break;
            case 'D':
                s = strptime(s, "%m/%d/%y", tm);
                break;
            case 'H':
            case 'k':
                while (isspace((unsigned char)*s))
                    s++;
                s = get_num(s, 0, 23, 2, &tm->tm_hour);
                break;
            case 'I':
            case 'l':
                while (isspace((unsigned char)*s))
                    s++;
                s = get_num(s, 1, 12, 2, &v);
                if (s)
                    tm->tm_hour = v % 12;
                break;
            case 'j':
                s = get_num(s, 1, 366, 3, &v);
                if (s)
                    tm->tm_yday = v - 1;
                break;
            case 'm':
                s = get_num(s, 1, 12, 2, &v);
                if (s)
                    tm->tm_mon = v - 1;
                break;
            case 'M':
                s = get_num(s, 0, 59, 2, &tm->tm_min);
                break;
            case 'n':
            case 't':
                while (isspace((unsigned char)*s))
                    s++;
                break;
            case 'p':
                if (!strncasecmp(s, "AM", 2))
                    pm = 0;
                else if (!strncasecmp(s, "PM", 2))
                    pm = 1;
                else
                    return NULL;
                s += 2;
                break;
            case 'R':
                s = strptime(s, "%H:%M", tm);
                break;
            case 'S':
                s = get_num(s, 0, 60, 2, &tm->tm_sec);
                break;
            case 'T':
                s = strptime(s, "%H:%M:%S", tm);
                break;
            case 'w':
                s = get_num(s, 0, 6, 1, &tm->tm_wday);
                break;
            case 'y':
                s = get_num(s, 0, 99, 2, &year2);
                break;
            case 'Y':
                if (*s == '-' || *s == '+')
                    return NULL;
                s = get_num(s, 0, 9999, 4, &v);
                if (s)
                {
                    tm->tm_year = v - 1900;
                    century = year2 = -1;
                }
                break;
            case 'z':
                /* +hhmm or -hhmm: accepted, but struct tm has nowhere to keep it */
                if (*s == 'Z')
                {
                    s++;
                    break;
                }
                if (*s != '+' && *s != '-')
                    return NULL;
                s++;
                for (int i = 0; i < 4; i++)
                    if (!isdigit((unsigned char)*s++))
                        return NULL;
                break;
            case 'Z':
                while (isalpha((unsigned char)*s))
                    s++;
                break;
            case '%':
                if (*s++ != '%')
                    return NULL;
                break;
            default:
                return NULL;
        }
        if (!s)
            return NULL;
    }

    if (century >= 0)
        tm->tm_year = century * 100 + (year2 >= 0 ? year2 : 0) - 1900;
    else if (year2 >= 0)
        tm->tm_year = year2 < 69 ? year2 + 100 : year2;
    if (pm == 1)
        tm->tm_hour += 12;
    return (char *)s;
}
