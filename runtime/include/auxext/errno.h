/* <errno.h>: C99/POSIX error codes A/UX lacks (numbers above A/UX's own) */
#ifndef __auxext_errno_h
#define __auxext_errno_h

#ifndef EILSEQ
#define EILSEQ 103
#endif
#ifndef EOVERFLOW
#define EOVERFLOW 104
#endif
#ifndef ENOTSUP
#define ENOTSUP EOPNOTSUPP
#endif

#endif
