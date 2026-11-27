/* <netinet/in.h>: the RFC 3493 IPv6 types.  A/UX has no IPv6, so
   socket(AF_INET6, ...) fails and getaddrinfo() returns only IPv4 */
#ifndef __auxext_netinet_in_h
#define __auxext_netinet_in_h

#include <sys/types.h>
#include <sys/socket.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef unsigned short sa_family_t;
typedef unsigned short in_port_t;
typedef unsigned long in_addr_t;

struct in6_addr
{
    union
    {
        unsigned char __u6_addr8[16];
        unsigned short __u6_addr16[8];
        unsigned long __u6_addr32[4];
    } __u6_addr;
};
#define s6_addr __u6_addr.__u6_addr8

struct sockaddr_in6
{
    short sin6_family;
    in_port_t sin6_port;
    unsigned long sin6_flowinfo;
    struct in6_addr sin6_addr;
    unsigned long sin6_scope_id;
};

#define IN6ADDR_ANY_INIT { { { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 } } }
#define IN6ADDR_LOOPBACK_INIT { { { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 } } }
extern const struct in6_addr in6addr_any;       /* libaux */
extern const struct in6_addr in6addr_loopback;

#ifndef IPPROTO_IPV6
#define IPPROTO_IPV6 41
#endif
#define IPV6_V6ONLY 26

#ifndef INET6_ADDRSTRLEN
#define INET6_ADDRSTRLEN 46
#endif

#ifdef __cplusplus
}
#endif

#endif
