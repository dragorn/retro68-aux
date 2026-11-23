/*
 * getrlimit()/setrlimit() for A/UX.  Only the file size limit exists (as
 * ulimit(2)); the other limits read as unlimited and can't be changed.
 */
#include <errno.h>
#include <sys/types.h>
#include <sys/resource.h>

long ulimit(int cmd, ...);

#define UL_GETFSIZE 1
#define UL_SETFSIZE 2

int getrlimit(int resource, struct rlimit *rlp)
{
    if (resource < 0 || resource >= RLIM_NLIMITS)
    {
        errno = EINVAL;
        return -1;
    }
    rlp->rlim_cur = rlp->rlim_max = RLIM_INFINITY;
    if (resource == RLIMIT_FSIZE)
    {
        long blocks = ulimit(UL_GETFSIZE);
        if (blocks < 0)
            return -1;
        if (blocks < RLIM_INFINITY / 512)
            rlp->rlim_cur = rlp->rlim_max = (int)(blocks * 512);
    }
    return 0;
}

int setrlimit(int resource, const struct rlimit *rlp)
{
    if (resource == RLIMIT_FSIZE)
    {
        long blocks = rlp->rlim_cur == RLIM_INFINITY ? RLIM_INFINITY / 512 : rlp->rlim_cur / 512;
        return ulimit(UL_SETFSIZE, blocks) < 0 ? -1 : 0;
    }
    errno = EINVAL;
    return -1;
}
