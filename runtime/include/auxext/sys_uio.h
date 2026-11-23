/* <sys/uio.h>: readv/writev */
#ifndef __auxext_sys_uio_h
#define __auxext_sys_uio_h

#include <sys/types.h>

/* the 4.3BSD-derived kernel takes at most 16 iovecs per call */
#ifndef IOV_MAX
#define IOV_MAX 16
#endif
#ifndef UIO_MAXIOV
#define UIO_MAXIOV IOV_MAX
#endif

#ifdef __cplusplus
extern "C" {
#endif

ssize_t readv(int __fd, const struct iovec *__iov, int __iovcnt);
ssize_t writev(int __fd, const struct iovec *__iov, int __iovcnt);

#ifdef __cplusplus
}
#endif

#endif
