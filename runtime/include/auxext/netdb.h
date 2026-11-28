/* <netdb.h>: prototypes for the K&R-declared resolver functions
   (the K&R declarations themselves are hidden from C++) */
#ifndef __auxext_netdb_h
#define __auxext_netdb_h

#include <sys/socket.h>

#ifdef __cplusplus
extern "C" {
#endif

struct hostent *gethostbyname(const char *__name);
struct hostent *gethostbyaddr(const void *__addr, int __len, int __type);
struct hostent *gethostent(void);
void sethostent(int __stayopen);
void endhostent(void);
struct servent *getservbyname(const char *__name, const char *__proto);
struct servent *getservbyport(int __port, const char *__proto);
struct servent *getservent(void);
struct protoent *getprotobyname(const char *__name);
struct protoent *getprotobynumber(int __proto);
struct protoent *getprotoent(void);
struct netent *getnetbyname(const char *__name);
struct netent *getnetbyaddr(long __net, int __type);
struct netent *getnetent(void);
struct rpcent *getrpcbyname(const char *__name);
struct rpcent *getrpcbynumber(int __number);
struct rpcent *getrpcent(void);
void herror(const char *__s);
int innetgr(const char *__netgroup, const char *__host, const char *__user,
            const char *__domain);

/* RFC 3493 name lookup, IPv4 only (libaux) */
struct addrinfo
{
    int ai_flags;
    int ai_family;
    int ai_socktype;
    int ai_protocol;
    socklen_t ai_addrlen;
    struct sockaddr *ai_addr;
    char *ai_canonname;
    struct addrinfo *ai_next;
};

#define AI_PASSIVE      0x0001
#define AI_CANONNAME    0x0002
#define AI_NUMERICHOST  0x0004
#define AI_NUMERICSERV  0x0008
#define AI_V4MAPPED     0x0010
#define AI_ALL          0x0020
#define AI_ADDRCONFIG   0x0040

#define NI_NUMERICHOST  0x0001
#define NI_NUMERICSERV  0x0002
#define NI_NOFQDN       0x0004
#define NI_NAMEREQD     0x0008
#define NI_DGRAM        0x0010
#define NI_MAXHOST      1025
#define NI_MAXSERV      32

#define EAI_AGAIN       2
#define EAI_BADFLAGS    3
#define EAI_FAIL        4
#define EAI_FAMILY      5
#define EAI_MEMORY      6
#define EAI_NONAME      8
#define EAI_SERVICE     9
#define EAI_SOCKTYPE    10
#define EAI_SYSTEM      11
#define EAI_OVERFLOW    14

int getaddrinfo(const char *__node, const char *__service, const struct addrinfo *__hints,
                struct addrinfo **__res);
void freeaddrinfo(struct addrinfo *__res);
const char *gai_strerror(int __err);
int getnameinfo(const struct sockaddr *__sa, socklen_t __salen, char *__host, socklen_t __hostlen,
                char *__serv, socklen_t __servlen, int __flags);

#ifdef __cplusplus
}
#endif

#endif
