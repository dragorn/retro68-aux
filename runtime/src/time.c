/* nanosleep(), the POSIX clocks and the time conversions A/UX lacks */
#include <errno.h>
#include <sys/types.h>
#include <sys/time.h>
#include <time.h>

int nanosleep(const struct timespec *req, struct timespec *rem)
{
    if (req->tv_nsec < 0 || req->tv_nsec >= 1000000000L || req->tv_sec < 0)
    {
        errno = EINVAL;
        return -1;
    }
    struct timeval start, tv = { req->tv_sec, (req->tv_nsec + 999) / 1000 };
    if (tv.tv_usec >= 1000000)
    {
        tv.tv_sec++;
        tv.tv_usec -= 1000000;
    }
    gettimeofday(&start, NULL);
    if (select(0, NULL, NULL, NULL, &tv) == 0)
        return 0;
    if (rem)
    {
        struct timeval now;
        gettimeofday(&now, NULL);
        long long left = (long long)req->tv_sec * 1000000000LL + req->tv_nsec -
                         ((long long)(now.tv_sec - start.tv_sec) * 1000000000LL +
                          (long long)(now.tv_usec - start.tv_usec) * 1000LL);
        if (left < 0)
            left = 0;
        rem->tv_sec = (time_t)(left / 1000000000LL);
        rem->tv_nsec = (long)(left % 1000000000LL);
    }
    return -1;
}

int clock_gettime(clockid_t clk, struct timespec *tp)
{
    struct timeval tv;
    if (clk != CLOCK_REALTIME && clk != CLOCK_MONOTONIC)
    {
        errno = EINVAL;
        return -1;
    }
    gettimeofday(&tv, NULL);
    tp->tv_sec = tv.tv_sec;
    tp->tv_nsec = tv.tv_usec * 1000L;
    return 0;
}

int clock_getres(clockid_t clk, struct timespec *res)
{
    if (clk != CLOCK_REALTIME && clk != CLOCK_MONOTONIC)
    {
        errno = EINVAL;
        return -1;
    }
    if (res)
    {
        res->tv_sec = 0;
        res->tv_nsec = 1000;
    }
    return 0;
}

time_t timegm(struct tm *tm)
{
    static const short mdays[12] = { 0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334 };
    long long year = tm->tm_year + 1900LL + tm->tm_mon / 12;
    int mon = tm->tm_mon % 12;
    if (mon < 0)
    {
        mon += 12;
        year--;
    }
    /* days from 1970-01-01, counting leap days before this year */
    long long y = year - 1;
    long long days = (year - 1970) * 365 + (y / 4 - y / 100 + y / 400) - (1969 / 4 - 1969 / 100 + 1969 / 400);
    days += mdays[mon] + tm->tm_mday - 1;
    if (mon > 1 && (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)))
        days++;
    long long t = ((days * 24 + tm->tm_hour) * 60 + tm->tm_min) * 60 + tm->tm_sec;
    time_t r = (time_t)t;
    struct tm *g = gmtime(&r);
    if (g)
        *tm = *g;
    return r;
}

struct tm *gmtime_r(const time_t *t, struct tm *tm)
{
    struct tm *g = gmtime(t);
    if (!g)
        return NULL;
    *tm = *g;
    return tm;
}

struct tm *localtime_r(const time_t *t, struct tm *tm)
{
    struct tm *l = localtime(t);
    if (!l)
        return NULL;
    *tm = *l;
    return tm;
}
