/* <sys/socket.h>: A/UX declares none of the socket functions */
#ifndef __auxext_sys_socket_h
#define __auxext_sys_socket_h

#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned int socklen_t;

/* no IPv6 in the kernel: socket() fails with this family */
#ifndef AF_INET6
#define AF_INET6 24
#define PF_INET6 AF_INET6
#endif

struct sockaddr_storage
{
    short ss_family;
    char __ss_pad[126];
} __attribute__((aligned(4)));

#ifndef SHUT_RD
#define SHUT_RD 0
#define SHUT_WR 1
#define SHUT_RDWR 2
#endif

struct sockaddr;
struct msghdr;
int accept(int __fd, struct sockaddr *__addr, socklen_t *__len);
int bind(int __fd, const struct sockaddr *__addr, socklen_t __len);
int connect(int __fd, const struct sockaddr *__addr, socklen_t __len);
int getpeername(int __fd, struct sockaddr *__addr, socklen_t *__len);
int getsockname(int __fd, struct sockaddr *__addr, socklen_t *__len);
int getsockopt(int __fd, int __level, int __name, void *__val, socklen_t *__len);
int listen(int __fd, int __backlog);
ssize_t recv(int __fd, void *__buf, size_t __len, int __flags);
ssize_t recvfrom(int __fd, void *__buf, size_t __len, int __flags, struct sockaddr *__from,
                 socklen_t *__fromlen);
ssize_t recvmsg(int __fd, struct msghdr *__msg, int __flags);
ssize_t send(int __fd, const void *__buf, size_t __len, int __flags);
ssize_t sendmsg(int __fd, const struct msghdr *__msg, int __flags);
ssize_t sendto(int __fd, const void *__buf, size_t __len, int __flags, const struct sockaddr *__to,
               socklen_t __tolen);
int setsockopt(int __fd, int __level, int __name, const void *__val, socklen_t __len);
int shutdown(int __fd, int __how);
int socket(int __domain, int __type, int __protocol);
int socketpair(int __domain, int __type, int __protocol, int __sv[2]);

#ifdef __cplusplus
}
#endif

#endif
