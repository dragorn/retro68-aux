/* poll() for A/UX, on top of select() */
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <sys/types.h>
#include <sys/time.h>

int poll(struct pollfd *fds, nfds_t nfds, int timeout)
{
    fd_set rd, wr, ex;
    int maxfd = -1, nvalid = 0;

    FD_ZERO(&rd);
    FD_ZERO(&wr);
    FD_ZERO(&ex);
    for (nfds_t i = 0; i < nfds; i++)
    {
        int fd = fds[i].fd;
        fds[i].revents = 0;
        if (fd < 0)
            continue;
        if (fd >= FD_SETSIZE || fcntl(fd, F_GETFL) < 0)
        {
            fds[i].revents = POLLNVAL;
            nvalid++;
            continue;
        }
        if (fds[i].events & POLLIN)
            FD_SET(fd, &rd);
        if (fds[i].events & POLLOUT)
            FD_SET(fd, &wr);
        /* select's exception set is out-of-band data; errors make fds readable */
        if (fds[i].events & POLLPRI)
            FD_SET(fd, &ex);
        if (fd > maxfd)
            maxfd = fd;
    }

    struct timeval tv, *tvp = NULL;
    if (nvalid)
        timeout = 0;
    if (timeout >= 0)
    {
        tv.tv_sec = timeout / 1000;
        tv.tv_usec = (timeout % 1000) * 1000L;
        tvp = &tv;
    }

    int n = select(maxfd + 1, &rd, &wr, &ex, tvp);
    if (n < 0)
        return -1;

    n = nvalid;
    for (nfds_t i = 0; i < nfds; i++)
    {
        int fd = fds[i].fd;
        if (fd < 0 || fds[i].revents)
            continue;
        if (FD_ISSET(fd, &rd))
            fds[i].revents |= POLLIN;
        if (FD_ISSET(fd, &wr))
            fds[i].revents |= POLLOUT;
        if (FD_ISSET(fd, &ex))
            fds[i].revents |= POLLPRI;
        if (fds[i].revents)
            n++;
    }
    return n;
}
