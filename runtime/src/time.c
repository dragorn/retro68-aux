/* nanosleep() for A/UX, on top of select() */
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
