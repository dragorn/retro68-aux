/*
 * seteuid/setegid/setreuid/setregid for A/UX.  Outside BSD mode the kernel
 * treats setreuid/setregid as setuid/setgid (so seteuid(n), which is
 * setreuid(-1, n), fails with EINVAL).  These turn on COMPAT_BSDSETUGID for
 * the call and restore the caller's compatibility mode afterwards; the ids
 * keep their new values.  setuid/setgid are left with their POSIX behaviour.
 */
#include <errno.h>
#include <sys/types.h>
#include <compat.h>
#include <syscall.h>
#include <unistd.h>

int getcompat(void);
int setcompat(int flags);
int syscall(int number, ...);

static int bsd_setid(int call, int real, int effective)
{
    int old = getcompat();
    if (!(old & COMPAT_BSDSETUGID))
        setcompat(old | COMPAT_BSDSETUGID);
    int r = syscall(call, real, effective);
    int err = errno;
    if (!(old & COMPAT_BSDSETUGID))
        setcompat(old);
    errno = err;
    return r;
}

int setreuid(uid_t ruid, uid_t euid)
{
    return bsd_setid(SYS_setreuid, ruid, euid);
}

int setregid(gid_t rgid, gid_t egid)
{
    return bsd_setid(SYS_setregid, rgid, egid);
}

int seteuid(uid_t euid)
{
    return bsd_setid(SYS_setreuid, -1, euid);
}

int setegid(gid_t egid)
{
    return bsd_setid(SYS_setregid, -1, egid);
}
